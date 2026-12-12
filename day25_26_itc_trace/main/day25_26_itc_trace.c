// Task 25



// #include <stdio.h>
// #include <stdlib.h>
// #include <stdarg.h>
// #include <inttypes.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/queue.h"
// #include "freertos/semphr.h"
// #include "freertos/event_groups.h"
// #include "driver/gpio.h"
// #include "esp_freertos_hooks.h"

// #define BUTTON_GPIO     GPIO_NUM_8   
// #define LED_GPIO        GPIO_NUM_48 
// #define DEBOUNCE_TICKS  pdMS_TO_TICKS(250)

// #define BIT_SENSOR_READY     (1 << 0)
// #define BIT_PROCESSOR_READY  (1 << 1)

// static QueueHandle_t      sensor_queue       = NULL;
// static SemaphoreHandle_t  sample_sem         = NULL;
// static SemaphoreHandle_t  uart_mutex         = NULL;
// static EventGroupHandle_t system_event_group = NULL;
// static SemaphoreHandle_t  emergency_sem      = NULL;
// static TaskHandle_t       watchdog_handle    = NULL;

// static volatile TickType_t last_isr_tick = 0;

// // Hàm in an toàn dùng Mutex bảo vệ 
// static void safe_log(const char *fmt, ...) {
//     if (uart_mutex && xSemaphoreTake(uart_mutex, portMAX_DELAY) == pdTRUE) {
//         va_list args;
//         va_start(args, fmt);
//         vprintf(fmt, args);
//         va_end(args);
//         xSemaphoreGive(uart_mutex);
//     }
// }

// // 1. Sensor Task: Sinh nhiệt độ mỗi 1s -> Queue + Counting Sem + Event Group
// static void sensor_task(void *pv) {
//     while (1) {
//         int temp = 22 + (rand() % 10); // Nhiệt độ giả lập 22..31 độ C
//         xQueueSend(sensor_queue, &temp, portMAX_DELAY);
//         xSemaphoreGive(sample_sem);
//         xEventGroupSetBits(system_event_group, BIT_SENSOR_READY);
//         safe_log("[Sensor   ] Doc nhiet do: %d C -> gui Queue\n", temp);
//         vTaskDelay(pdMS_TO_TICKS(1000));
//     }
// }

// // 2. Processor Task: Chờ Counting Sem -> Lấy Queue -> Tính trung bình mỗi 5 mẫu
// static void processor_task(void *pv) {
//     int val = 0, sum = 0, count = 0;
//     while (1) {
//         if (xSemaphoreTake(sample_sem, portMAX_DELAY) == pdTRUE) {
//             if (xQueueReceive(sensor_queue, &val, 0) == pdTRUE) {
//                 sum += val;
//                 count++;
//                 if (count == 5) {
//                     int avg = sum / 5;
//                     sum = 0;
//                     count = 0;
//                     safe_log(">>> [Processor] Trung binh 5 mau = %d C -> Bat co PROCESSOR_READY!\n", avg);
//                     xEventGroupSetBits(system_event_group, BIT_PROCESSOR_READY);
//                 }
//             }
//         }
//     }
// }

// // 3. Logger Task: Đợi cả Sensor & Processor đều sẵn sàng qua Event Group mới in
// static void logger_task(void *pv) {
//     while (1) {
//         EventBits_t bits = xEventGroupWaitBits(
//             system_event_group,
//             BIT_SENSOR_READY | BIT_PROCESSOR_READY,
//             pdFALSE,
//             pdTRUE,
//             portMAX_DELAY
//         );
//         if ((bits & (BIT_SENSOR_READY | BIT_PROCESSOR_READY)) ==
//             (BIT_SENSOR_READY | BIT_PROCESSOR_READY)) {
//             safe_log("[Logger   ] He thong ON DINH (Sensor + Processor deu hoat dong!)\n");
//             vTaskDelay(pdMS_TO_TICKS(2500));
//         }
//     }
// }

// // 4. Button ISR -> Binary Semaphore -> Emergency Task
// static void IRAM_ATTR button_isr_handler(void *arg) {
//     TickType_t now = xTaskGetTickCountFromISR();
//     if ((now - last_isr_tick) < DEBOUNCE_TICKS) return;
//     last_isr_tick = now;

//     BaseType_t woken = pdFALSE;
//     xSemaphoreGiveFromISR(emergency_sem, &woken);
//     if (woken == pdTRUE) portYIELD_FROM_ISR();
// }

// static void emergency_task(void *pv) {
//     int led = 0;
//     while (1) {
//         if (xSemaphoreTake(emergency_sem, portMAX_DELAY) == pdTRUE) {
//             led = !led;
//             gpio_set_level(LED_GPIO, led);
//             safe_log("!!! [EMERGENCY] Nut SW1 (Binary Sem) da bam -> Dao den D13 (LED=%d) !!!\n", led);
//         }
//     }
// }

// // 5. Tick Hook (2s) -> Task Notification -> Watchdog Task
// static void IRAM_ATTR tick_watchdog_step(void) {
//     static uint32_t acc_ms = 0;
//     acc_ms += portTICK_PERIOD_MS;
//     if (acc_ms >= 2000) {
//         acc_ms -= 2000;
//         if (watchdog_handle != NULL) {
//             BaseType_t woken = pdFALSE;
//             vTaskNotifyGiveFromISR(watchdog_handle, &woken);
//             if (woken == pdTRUE) portYIELD_FROM_ISR();
//         }
//     }
// }

// #ifdef CONFIG_FREERTOS_USE_TICK_HOOK
// void IRAM_ATTR vApplicationTickHook(void) {
//     if (xPortGetCoreID() != 0) return;
//     tick_watchdog_step();
// }
// #else
// static void IRAM_ATTR esp_tick_cb(void) {
//     tick_watchdog_step();
// }
// #endif

// static void watchdog_task(void *pv) {
//     while (1) {
//         ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
//         safe_log("[Watchdog ] Task Notification moi 2s: Giam sat he thong OK!\n");
//     }
// }

// void app_main(void) {
//     gpio_reset_pin(LED_GPIO);
//     gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
//     gpio_set_level(LED_GPIO, 0);

//     gpio_config_t io = {
//         .pin_bit_mask = (1ULL << BUTTON_GPIO),
//         .mode = GPIO_MODE_INPUT,
//         .pull_up_en = GPIO_PULLUP_ENABLE,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_NEGEDGE
//     };
//     ESP_ERROR_CHECK(gpio_config(&io));

//     sensor_queue       = xQueueCreate(10, sizeof(int));
//     sample_sem         = xSemaphoreCreateCounting(10, 0);
//     uart_mutex         = xSemaphoreCreateMutex();
//     system_event_group = xEventGroupCreate();
//     emergency_sem      = xSemaphoreCreateBinary();
//     configASSERT(sensor_queue && sample_sem && uart_mutex && system_event_group && emergency_sem);

//     xTaskCreate(sensor_task,    "SensorTask",    4096, NULL, 5, NULL);
//     xTaskCreate(processor_task, "ProcessorTask", 4096, NULL, 6, NULL);
//     xTaskCreate(logger_task,    "LoggerTask",    4096, NULL, 4, NULL);
//     xTaskCreate(emergency_task, "EmergencyTask", 4096, NULL, 7, NULL);
//     xTaskCreate(watchdog_task,  "WatchdogTask",  4096, NULL, 5, &watchdog_handle);

// #ifndef CONFIG_FREERTOS_USE_TICK_HOOK
//     ESP_ERROR_CHECK(esp_register_freertos_tick_hook_for_cpu(esp_tick_cb, 0));
// #endif

//     ESP_ERROR_CHECK(gpio_install_isr_service(0));
//     ESP_ERROR_CHECK(gpio_isr_handler_add(BUTTON_GPIO, button_isr_handler, NULL));

//     safe_log("[DAY25] He thong tong hop 6 co che da san sang! Hay bam thu nut SW1 (GPIO 8).\n");
// }















// Task 26

#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_timer.h"

#define QUEUE_LEN            16
#define TASK_STACK_BYTES     4096

#define PRODUCER_PRIO        5
#define CONSUMER_PRIO        5

static TaskHandle_t  h_producer = NULL;
static TaskHandle_t  h_consumer = NULL;
static TaskHandle_t  h_monitor  = NULL;
static QueueHandle_t s_queue    = NULL;

static volatile uint32_t g_msg_processed = 0;

// Đốt CPU đúng micro-giây để giả lập tải xử lý thật (không phụ thuộc tối ưu compiler)
static void busy_us(uint32_t us) {
    int64_t end = esp_timer_get_time() + (int64_t)us;
    while (esp_timer_get_time() < end) { }
}

static void producer_task(void *pv) {
    uint32_t val = 0;
    while (1) {
        busy_us(3000); // Giả lập tính toán 3 ms mỗi lần gửi (~15% CPU Core 0)
        xQueueSend(s_queue, &val, pdMS_TO_TICKS(5));
        val++;
        vTaskDelay(pdMS_TO_TICKS(20)); // Tần suất ~50 Hz
    }
}

static void consumer_task(void *pv) {
    uint32_t rx = 0;
    while (1) {
        if (xQueueReceive(s_queue, &rx, portMAX_DELAY) == pdPASS) {
            busy_us(3000); // Giả lập xử lý 3 ms mỗi gói tin (~15% CPU Core 0)
            g_msg_processed++;
        }
    }
}

static void print_stack_row(const char *name, TaskHandle_t handle) {
    UBaseType_t hwm = uxTaskGetStackHighWaterMark(handle);
    float used_pct = 100.0f * (1.0f - ((float)hwm / (float)TASK_STACK_BYTES));
    printf("  %-10s | Con du it nhat: %4u / %d bytes (Da dung toi da: ~%.1f%%)\n",
           name, (unsigned)hwm, TASK_STACK_BYTES, used_pct);
}

static void monitor_task(void *pv) {
    char buffer[1024];

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(4000));

        printf("\n==================== [DAY26] TRACE & STACK MONITOR ====================\n");
        printf("Tong goi tin qua Queue da xu ly: %" PRIu32 " | Dang cho trong Queue: %u/%d\n\n",
               g_msg_processed, (unsigned)uxQueueMessagesWaiting(s_queue), QUEUE_LEN);

        printf("--- 1. Giam sat Stack (High-Water Mark) ---\n");
        print_stack_row("Producer", h_producer);
        print_stack_row("Consumer", h_consumer);
        print_stack_row("Monitor",  NULL);

#if defined(CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS) && defined(CONFIG_FREERTOS_USE_STATS_FORMATTING_FUNCTIONS)
        vTaskGetRunTimeStats(buffer);
        printf("\n--- 2. Bang tai CPU tung Task (Runtime Stats) ---\n%s", buffer);
#else
        printf("\n[Luu y] Dang chay che do mac dinh (khong co menuconfig Runtime Stats).\n");
#endif
        printf("=======================================================================\n");
    }
}

void app_main(void) {
    s_queue = xQueueCreate(QUEUE_LEN, sizeof(uint32_t));
    configASSERT(s_queue != NULL);

    // Ghim Producer và Consumer cùng lên Core 0 để dễ quan sát % CPU trên 1 nhân
    xTaskCreatePinnedToCore(producer_task, "Producer", TASK_STACK_BYTES, NULL, PRODUCER_PRIO, &h_producer, 0);
    xTaskCreatePinnedToCore(consumer_task, "Consumer", TASK_STACK_BYTES, NULL, CONSUMER_PRIO, &h_consumer, 0);
    xTaskCreate(monitor_task, "Monitor", TASK_STACK_BYTES, NULL, 3, &h_monitor);

    printf("[DAY26] Bat dau do tai CPU & Stack voi Queue (50 Hz)...\n");
}