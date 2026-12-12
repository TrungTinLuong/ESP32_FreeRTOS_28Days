
// Task 12

// #include <stdio.h>
// #include <inttypes.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/semphr.h"
// #include "esp_timer.h"

// // Đổi 1 <-> 0 để so sánh 
// //   1 = Có Mutex bảo vệ (từng khối 3 dòng in sạch sẽ)
// //   0 = Không có Mutex (các dòng bị xen kẽ lộn xộn)
// #define USE_MUTEX 1

// static SemaphoreHandle_t uart_mutex = NULL;
// static SemaphoreHandle_t rec_mutex  = NULL;

// // --- PHẦN 1: Demo Recursive Mutex (hàm ngoài gọi hàm trong cùng khóa 1 mutex) ---
// static void ham_trong(void) {
//     if (xSemaphoreTakeRecursive(rec_mutex, portMAX_DELAY) == pdTRUE) {
//         printf("  [Recursive] Ham TRONG da khoa lan 2 (KHONG bi deadlock!)\n");
//         xSemaphoreGiveRecursive(rec_mutex);
//         printf("  [Recursive] Ham TRONG da mo khoa lan 1.\n");
//     }
// }

// static void ham_ngoai(void) {
//     if (xSemaphoreTakeRecursive(rec_mutex, portMAX_DELAY) == pdTRUE) {
//         printf("[Recursive] Ham NGOAI da khoa lan 1.\n");
//         ham_trong(); // Gọi lồng hàm có khóa cùng mutex đó
//         xSemaphoreGiveRecursive(rec_mutex);
//         printf("[Recursive] Ham NGOAI da mo khoa lan 2 -> Hoan tat an toan!\n\n");
//     }
// }

// // --- PHẦN 2: Demo 3 Task tranh nhau ghi UART ---
// static void writer_task(void *pvParameter) {
//     const char *name = (const char *)pvParameter;
//     while (1) {
// #if USE_MUTEX
//         xSemaphoreTake(uart_mutex, portMAX_DELAY);
// #endif
//         for (int i = 0; i < 3; i++) {
//             printf("[%s] Dang ghi dong %d/3\n", name, i + 1);
//             vTaskDelay(pdMS_TO_TICKS(150)); // Dừng ngắn giữa các dòng để dễ thấy xen kẽ nếu tắt Mutex
//         }
// #if USE_MUTEX
//         xSemaphoreGive(uart_mutex);
// #endif
//         vTaskDelay(pdMS_TO_TICKS(1000));
//     }
// }

// static void timestamp_task(void *pvParameter) {
//     while (1) {
// #if USE_MUTEX
//         xSemaphoreTake(uart_mutex, portMAX_DELAY);
// #endif
//         int64_t ms = esp_timer_get_time() / 1000;
//         for (int i = 0; i < 2; i++) {
//             printf("[TimeLogger] Moc thoi gian = %" PRId64 " ms (dong %d/2)\n", ms, i + 1);
//             vTaskDelay(pdMS_TO_TICKS(120));
//         }
// #if USE_MUTEX
//         xSemaphoreGive(uart_mutex);
// #endif
//         vTaskDelay(pdMS_TO_TICKS(1500));
//     }
// }

// void app_main(void) {
//     uart_mutex = xSemaphoreCreateMutex();
//     rec_mutex  = xSemaphoreCreateRecursiveMutex();
//     configASSERT(uart_mutex != NULL && rec_mutex != NULL);

//     printf("=== [DAY12] Demo Recursive Mutex ===\n");
//     ham_ngoai();

//     printf("=== [DAY12] Demo Mutex bao ve UART (USE_MUTEX=%d) ===\n", USE_MUTEX);
//     xTaskCreate(writer_task,    "TaskA",   4096, "Task A", 5, NULL);
//     xTaskCreate(writer_task,    "TaskB",   4096, "Task B", 5, NULL);
//     xTaskCreate(timestamp_task, "TimeLog", 4096, NULL,     5, NULL);
// }






// Task 13

// #include <stdio.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/semphr.h"
// #include "esp_timer.h"

// #define LOW_PRIO   2
// #define MED_PRIO   5
// #define HIGH_PRIO  10
// #define CORE_ID    0   // Ghim cùng Core 0 để tái hiện chuẩn xác trên chip 2 nhân

// static SemaphoreHandle_t s_lock = NULL;

// // Đốt CPU 
// static void busy_ms(int ms) {
//     int64_t end = esp_timer_get_time() + (int64_t)ms * 1000;
//     while (esp_timer_get_time() < end) { }
// }

// static void low_task(void *pv) {
//     if (xSemaphoreTake(s_lock, portMAX_DELAY) == pdTRUE) {
//         printf("[LOW  | prio=%2u] Da chiem khoa. Bat dau xu ly 600 ms...\n",
//                (unsigned)uxTaskPriorityGet(NULL));

//         busy_ms(200); // Sau 150ms đầu, HighTask sẽ thức dậy và chờ khóa này
//         busy_ms(400); // Phần việc còn lại (sau 250ms, MedTask cũng thức dậy)

//         printf("[LOW  | prio=%2u] Sap tra khoa! (Nhin xem prio co duoc nang len 10 khong!)\n",
//                (unsigned)uxTaskPriorityGet(NULL));
//         xSemaphoreGive(s_lock);
//         printf("[LOW  | prio=%2u] Da tra khoa.\n", (unsigned)uxTaskPriorityGet(NULL));
//     }
//     vTaskDelete(NULL);
// }

// static void high_task(void *pv) {
//     vTaskDelay(pdMS_TO_TICKS(150)); // Dậy sau Low 150 ms

//     printf("[HIGH | prio=%2u] Can dung tai nguyen -> Dang cho khoa...\n",
//            (unsigned)uxTaskPriorityGet(NULL));
//     int64_t t0 = esp_timer_get_time();

//     if (xSemaphoreTake(s_lock, portMAX_DELAY) == pdTRUE) {
//         int waited_ms = (int)((esp_timer_get_time() - t0) / 1000);
//         printf(">>> [HIGH] Da lay duoc khoa sau khi cho: %d ms <<<\n", waited_ms);
//         busy_ms(50);
//         xSemaphoreGive(s_lock);
//     }
//     vTaskDelete(NULL);
// }

// static void med_task(void *pv) {
//     vTaskDelay(pdMS_TO_TICKS(250)); // Dậy sau High 100 ms

//     printf("[MED  | prio=%2u] Bat dau chay tac vu CPU nang 1500 ms...\n",
//            (unsigned)uxTaskPriorityGet(NULL));
//     busy_ms(1500);
//     printf("[MED  | prio=%2u] Da chay xong 1500 ms.\n",
//            (unsigned)uxTaskPriorityGet(NULL));
//     vTaskDelete(NULL);
// }

// static void runner_task(void *pv) {
//     int phase = 0;
//     while (1) {
//         if (phase == 0) {
//             printf("\n========================================================\n");
//             printf("PHA 1: Dung BINARY SEMAPHORE (Khong co Priority Inheritance)\n");
//             printf("-> Du doan: MED (prio 5) cuop CPU cua LOW -> HIGH bi cho oan ~1950 ms!\n");
//             printf("========================================================\n");
//             s_lock = xSemaphoreCreateBinary();
//             xSemaphoreGive(s_lock); // Mở sẵn khóa lần đầu
//         } else {
//             printf("\n========================================================\n");
//             printf("PHA 2: Dung MUTEX (Co Priority Inheritance)\n");
//             printf("-> Du doan: LOW duoc nang len prio 10 -> HIGH chi cho ~450 ms!\n");
//             printf("========================================================\n");
//             s_lock = xSemaphoreCreateMutex();
//         }

//         xTaskCreatePinnedToCore(low_task,  "LowTask",  4096, NULL, LOW_PRIO,  NULL, CORE_ID);
//         xTaskCreatePinnedToCore(med_task,  "MedTask",  4096, NULL, MED_PRIO,  NULL, CORE_ID);
//         xTaskCreatePinnedToCore(high_task, "HighTask", 4096, NULL, HIGH_PRIO, NULL, CORE_ID);

//         // Chờ 3.5 giây cho cả 3 task chạy xong hoàn toàn rồi mới dọn khóa chuyển pha
//         vTaskDelay(pdMS_TO_TICKS(3500));
//         vSemaphoreDelete(s_lock);
//         s_lock = NULL;

//         phase = !phase;
//         vTaskDelay(pdMS_TO_TICKS(1000));
//     }
// }

// void app_main(void) {
//     xTaskCreatePinnedToCore(runner_task, "Runner", 4096, NULL, 15, NULL, CORE_ID);
// }






// Task 14

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"

#define LOG_MODE_DIRECT        0  // Không bảo vệ -> Chữ bị xé đan xen
#define LOG_MODE_DIRECT_MUTEX  1  // Bảo vệ bằng Mutex (Mặc định Mini Project)
#define LOG_MODE_QUEUE         2  // Đẩy vào Queue -> 1 Task Logger duy nhất xuất ra UART

#define LOG_MODE LOG_MODE_DIRECT_MUTEX

#define LOG_LINE_MAX 128

static SemaphoreHandle_t g_uart_mutex = NULL;
static QueueHandle_t     g_log_queue  = NULL;

typedef struct {
    char line[LOG_LINE_MAX];
} LogMsg_t;

// Hàm ghi từng cụm ký tự ra Serial (có nhường CPU giữa câu để tái hiện lỗi đụng độ UART)
static void serial_write_line_raw(const char *msg) {
    for (int i = 0; msg[i] != '\0'; i++) {
        putchar(msg[i]);
        if ((i % 6) == 5) {
            fflush(stdout);
            vTaskDelay(1); // Nhường CPU 1 tick giữa câu
        }
    }
    putchar('\n');
    fflush(stdout);
}

static void uart_logger(const char *fmt, ...) {
    char buf[LOG_LINE_MAX];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

#if (LOG_MODE == LOG_MODE_DIRECT)
    // Ghi thẳng không khóa -> các task cắt ngang nhau
    serial_write_line_raw(buf);

#elif (LOG_MODE == LOG_MODE_DIRECT_MUTEX)
    // Khóa Mutex trước khi ghi trọn vẹn 1 dòng, ghi xong mới mở khóa
    if (xSemaphoreTake(g_uart_mutex, portMAX_DELAY) == pdTRUE) {
        serial_write_line_raw(buf);
        xSemaphoreGive(g_uart_mutex);
    }

#elif (LOG_MODE == LOG_MODE_QUEUE)
    // Đóng gói gửi vào Queue cho logger_task xử lý tuần tự
    LogMsg_t item;
    snprintf(item.line, sizeof(item.line), "%s", buf);
    xQueueSend(g_log_queue, &item, portMAX_DELAY);
#endif
}

#if (LOG_MODE == LOG_MODE_QUEUE)
static void logger_task(void *pv) {
    LogMsg_t item;
    while (1) {
        if (xQueueReceive(g_log_queue, &item, portMAX_DELAY) == pdTRUE) {
            serial_write_line_raw(item.line); // Chỉ 1 task độc quyền ghi -> không cần Mutex!
        }
    }
}
#endif

static void taskA(void *pv) {
    int cnt = 0;
    while (1) {
        cnt++;
        uart_logger("[Task A] Dang gui ban tin log so #%d (chu ky 500ms)...", cnt);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

static void taskB(void *pv) {
    int cnt = 0;
    while (1) {
        cnt++;
        uart_logger("[Task B] Dang gui ban tin log so #%d (chu ky 700ms)...", cnt);
        vTaskDelay(pdMS_TO_TICKS(700));
    }
}

static void taskT(void *pv) {
    while (1) {
        uint32_t ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
        uart_logger("[Task T] >>> Thoi gian he thong: %lu ms <<<", (unsigned long)ms);
        vTaskDelay(pdMS_TO_TICKS(1500));
    }
}

void app_main(void) {
#if (LOG_MODE == LOG_MODE_DIRECT)
    printf("\n=== [DAY14] CHE DO 0: KHONG CO MUTEX (Chu bi xe dan xen!) ===\n\n");
#elif (LOG_MODE == LOG_MODE_DIRECT_MUTEX)
    printf("\n=== [DAY14] CHE DO 1: UART LOGGER DUNG MUTEX (Sach se, khong xe chu!) ===\n\n");
    g_uart_mutex = xSemaphoreCreateMutex();
    configASSERT(g_uart_mutex != NULL);
#elif (LOG_MODE == LOG_MODE_QUEUE)
    printf("\n=== [DAY14] CHE DO 2: LOGGER TAP TRUNG DUNG QUEUE ===\n\n");
    g_log_queue = xQueueCreate(16, sizeof(LogMsg_t));
    configASSERT(g_log_queue != NULL);
    xTaskCreate(logger_task, "LoggerTask", 4096, NULL, 6, NULL);
#endif

    xTaskCreate(taskA, "TaskA", 4096, NULL, 5, NULL);
    xTaskCreate(taskB, "TaskB", 4096, NULL, 5, NULL);
    xTaskCreate(taskT, "TaskT", 4096, NULL, 5, NULL);
}