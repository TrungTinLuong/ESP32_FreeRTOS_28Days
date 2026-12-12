// Task 27


// #include <stdio.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_task_wdt.h"
// #include "esp_log.h"
// #include "esp_system.h"

// #define TAG "DAY27"

// // Đổi 0 -> 1 
// #define TEST_STACK_OVERFLOW 0

// // 1. Task khỏe mạnh: Cho Watchdog ăn đều đặn mỗi 1 giây
// static void healthy_task(void *pv) {
//     ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
//     while (1) {
//         printf("[Healthy] Dang hoat dong tot -> Cho WDT an (reset WDT)\n");
//         ESP_ERROR_CHECK(esp_task_wdt_reset());
//         vTaskDelay(pdMS_TO_TICKS(1000));
//     }
// }

// // 2. Task chập chờn (Challenge): Lúc bình thường cho ăn 3 lần, sau đó giả vờ treo 6.5s (> 5s timeout)
// static void flaky_task(void *pv) {
//     ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
//     int cycle = 1;

//     while (1) {
//         for (int i = 1; i <= 3; i++) {
//             printf("[Flaky  ] Chu ky %d: Cho WDT an binh thuong (%d/3)\n", cycle, i);
//             ESP_ERROR_CHECK(esp_task_wdt_reset());
//             vTaskDelay(pdMS_TO_TICKS(1000));
//         }

//         printf("\n>>> [Flaky  ] Chu ky %d: GIA LAP BI TREO 6.5 giay (quen cho WDT an)...\n", cycle);
//         vTaskDelay(pdMS_TO_TICKS(6500)); // Vượt ngưỡng 5000 ms -> TWDT sẽ báo động ở giây thứ 5!

//         printf("<<< [Flaky  ] Da thoat treo (mach KHONG bi reset nho trigger_panic=false) & cho an lai!\n\n");
//         ESP_ERROR_CHECK(esp_task_wdt_reset());
//         cycle++;
//     }
// }

// #if TEST_STACK_OVERFLOW
// // 3. Task có Stack siêu nhỏ để cố tình gây tràn Stack
// static void tiny_stack_task(void *pv) {
//     vTaskDelay(pdMS_TO_TICKS(2500));
//     ESP_EARLY_LOGW(TAG, "[TinyTask] Chuan bi dot Stack gay tran...");
//     volatile uint8_t big_arr[1536];
//     for (int i = 0; i < 1536; i += 32) {
//         big_arr[i] = (uint8_t)i;
//     }
//     printf("Done: %d\n", big_arr[0]);
//     vTaskDelete(NULL);
// }
// #endif

// // Hook ghi đè hàm xử lý tràn Stack mặc định của FreeRTOS
// void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
//     (void)xTask;
//     ESP_EARLY_LOGE(TAG, "!!! [CUSTOM STACK HOOK] Phat hien TRAN STACK tai Task: %s !!!",
//                    pcTaskName ? pcTaskName : "(unknown)");
//     esp_system_abort("Stack overflow caught by vApplicationStackOverflowHook");
// }

// void app_main(void) {
//     // Cấu hình Task Watchdog: 5 giây timeout, KHÔNG panic/reset (chỉ log cảnh báo Task vi phạm)
//     static const esp_task_wdt_config_t twdt_cfg = {
//         .timeout_ms     = 5000,
//         .idle_core_mask = (1 << portNUM_PROCESSORS) - 1,
//         .trigger_panic  = false,
//     };

//     esp_err_t err = esp_task_wdt_init(&twdt_cfg);
//     if (err == ESP_ERR_INVALID_STATE) {
//         // Nếu TWDT đã được khởi tạo lúc boot -> cập nhật lại cấu hình bằng reconfigure()
//         ESP_ERROR_CHECK(esp_task_wdt_reconfigure(&twdt_cfg));
//     } else {
//         ESP_ERROR_CHECK(err);
//     }

//     xTaskCreate(healthy_task, "HealthyTask", 4096, NULL, 5, NULL);
//     xTaskCreate(flaky_task,   "FlakyTask",   4096, NULL, 5, NULL);

// #if TEST_STACK_OVERFLOW
//     xTaskCreate(tiny_stack_task, "TinyStackTask", 768, NULL, 4, NULL);
// #endif

//     printf("[DAY27] TWDT da cau hinh (timeout=5s, trigger_panic=false).\n");
// }











// Task 28

#include <stdio.h>
#include <inttypes.h>
#include <string.h>
#include <limits.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "esp_timer.h"

// Đổi 1 <-> 2 để so sánh hiệu năng 
#define OPT_MODE        2

#define PRODUCER_MS     10    // Tần suất cao 100 Hz (mỗi 10 ms)
#define WORK_US         1000  // Giả lập xử lý 1 ms mỗi gói
#define LOG_MSG_MAX     64

static TaskHandle_t      s_consumer_handle = NULL;
static QueueHandle_t     s_data_queue      = NULL;
static QueueHandle_t     s_log_queue       = NULL;
static SemaphoreHandle_t s_uart_mutex      = NULL;

static volatile int64_t  s_t_send_us  = 0;
static volatile uint32_t s_processed  = 0;
static volatile int64_t  s_sum_lat_us = 0;

static void busy_us(uint32_t us) {
    int64_t end = esp_timer_get_time() + (int64_t)us;
    while (esp_timer_get_time() < end) { }
}

#if (OPT_MODE == 2)
// Task chuyên ghi log bảo vệ bằng Mutex (tách khỏi đường xử lý thời gian thực!)
static void logging_task(void *pv) {
    char msg[LOG_MSG_MAX];
    while (1) {
        if (xQueueReceive(s_log_queue, msg, portMAX_DELAY) == pdTRUE) {
            if (xSemaphoreTake(s_uart_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
                printf("%s\n", msg);
                xSemaphoreGive(s_uart_mutex);
            }
        }
    }
}
#endif

// Producer Task (ưu tiên 4, ghim Core 0) - 100 Hz
static void producer_task(void *pv) {
    uint32_t count = 0;
    while (1) {
        count++;
        s_t_send_us = esp_timer_get_time();

#if (OPT_MODE == 1)
        xQueueSend(s_data_queue, &count, 0);
#else
        if (s_consumer_handle) {
            xTaskNotify(s_consumer_handle, count, eSetValueWithOverwrite);
        }
#endif
        vTaskDelay(pdMS_TO_TICKS(PRODUCER_MS));
    }
}

// Consumer Task (ưu tiên 5 > Producer 4, ghim Core 0 để phản hồi tức thì!)
static void consumer_task(void *pv) {
    uint32_t val = 0;
    uint32_t local_cnt = 0;

    while (1) {
#if (OPT_MODE == 1)
        if (xQueueReceive(s_data_queue, &val, portMAX_DELAY) == pdTRUE) {
#else
        if (xTaskNotifyWait(0, ULONG_MAX, &val, portMAX_DELAY) == pdTRUE) {
#endif
            int64_t lat = esp_timer_get_time() - s_t_send_us;
            s_sum_lat_us += lat;
            s_processed++;
            local_cnt++;

            busy_us(WORK_US); // Xử lý dữ liệu 1 ms

            // Mỗi 100 gói (~1 giây) mới đẩy 1 dòng tóm tắt sang Logger để tránh nghẽn UART
            if ((local_cnt % 100) == 0) {
#if (OPT_MODE == 1)
                printf("[Queue Mode] Da xu ly goi #%" PRIu32 " (do tre tuc thoi: %lld us)\n",
                       val, (long long)lat);
#else
                char line[LOG_MSG_MAX];
                snprintf(line, sizeof(line),
                         "[Notify+MutexLog] Da xu ly goi #%" PRIu32 " (do tre: %lld us)",
                         val, (long long)lat);
                xQueueSend(s_log_queue, line, 0);
#endif
            }
        }
    }
}

// Task thống kê hiệu năng mỗi 4 giây
static void stats_task(void *pv) {
    char buffer[1024];

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(4000));

        uint32_t cnt = s_processed;
        int64_t  sum = s_sum_lat_us;
        double avg_lat = (cnt > 0) ? ((double)sum / (double)cnt) : 0.0;

#if (OPT_MODE == 2)
        if (xSemaphoreTake(s_uart_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
#endif
            printf("\n==================== [DAY28 - OPT_MODE=%d] BENCHMARK ====================\n", OPT_MODE);
            printf("Che do: %s\n", (OPT_MODE == 1) ? "QUEUE (chua toi uu)" : "TASK NOTIFICATION + MUTEX LOGGER (toi uu)");
            printf("Tong goi xu ly: %" PRIu32 " | Do tre trung binh: %.2f us | Heap con trong: %u B\n",
                   cnt, avg_lat, (unsigned)xPortGetFreeHeapSize());

#if defined(CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS) && defined(CONFIG_FREERTOS_USE_STATS_FORMATTING_FUNCTIONS)
            vTaskGetRunTimeStats(buffer);
            printf("\n--- Bang %s CPU (Runtime Stats) ---\n%s", "tai", buffer);
#endif
            printf("=========================================================================\n\n");

#if (OPT_MODE == 2)
            xSemaphoreGive(s_uart_mutex);
        }
#endif
    }
}

void app_main(void) {
#if (OPT_MODE == 1)
    s_data_queue = xQueueCreate(10, sizeof(uint32_t));
    configASSERT(s_data_queue != NULL);
#else
    s_uart_mutex = xSemaphoreCreateMutex();
    s_log_queue  = xQueueCreate(10, sizeof(char[LOG_MSG_MAX]));
    configASSERT(s_uart_mutex && s_log_queue);
    xTaskCreate(logging_task, "Logger", 4096, NULL, 3, NULL);
#endif

    xTaskCreatePinnedToCore(consumer_task, "Consumer", 4096, NULL, 5, &s_consumer_handle, 0);
    xTaskCreatePinnedToCore(producer_task, "Producer", 4096, NULL, 4, NULL, 0);
    xTaskCreate(stats_task, "Stats", 4096, NULL, 3, NULL);

    printf("[DAY28] Bat dau do hieu nang OPT_MODE=%d (100 Hz)...\n", OPT_MODE);
}