// Task  17

// #include <stdio.h>
// #include <string.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/stream_buffer.h"
// #include "freertos/message_buffer.h"

// #define STREAM_BUF_SIZE   16
// #define ISR_BUF_SIZE      16
// #define MSG_BUF_SIZE      32

// static StreamBufferHandle_t  stream_buf     = NULL;
// static StreamBufferHandle_t  isr_stream_buf = NULL;
// static MessageBufferHandle_t msg_buf        = NULL;

// // Task 1: Producer gửi dòng byte vào Stream Buffer và gửi từng gói tin vào Message Buffer
// void producer_task(void *pvParameter) {
//     const char *chunk1 = "ABCDEFGHIJ"; // 10 bytes
//     const char *chunk2 = "KLMNOPQRST"; // 10 bytes (10 + 10 > 16 -> sẽ bị chặn chờ!)
//     const char *msg1 = "Hello";
//     const char *msg2 = "World";

//     while (1) {
//         printf("[Producer] Dang gui 20 bytes vao Stream Buffer (dung luong chi %d bytes)...\n", STREAM_BUF_SIZE);
//         size_t s1 = xStreamBufferSend(stream_buf, chunk1, strlen(chunk1), portMAX_DELAY);
//         size_t s2 = xStreamBufferSend(stream_buf, chunk2, strlen(chunk2), portMAX_DELAY);
//         printf("[Producer] Da gui xong Stream: %u + %u bytes!\n", (unsigned)s1, (unsigned)s2);

//         // Gửi 2 thông điệp rời rạc (kèm ký tự kết thúc '\0') vào Message Buffer
//         xMessageBufferSend(msg_buf, msg1, strlen(msg1) + 1, portMAX_DELAY);
//         xMessageBufferSend(msg_buf, msg2, strlen(msg2) + 1, portMAX_DELAY);
//         printf("[Producer] Da gui 2 goi tin roi rac (\"%s\", \"%s\") vao Message Buffer.\n", msg1, msg2);

//         vTaskDelay(pdMS_TO_TICKS(2500));
//     }
// }

// // Task 2: Giả lập ISR đẩy byte vào buffer bằng hàm ISR-safe xStreamBufferSendFromISR()
// void isr_sim_task(void *pvParameter) {
//     const char isr_data[] = "ISR!";
//     while (1) {
//         BaseType_t woken = pdFALSE;
//         size_t sent = xStreamBufferSendFromISR(isr_stream_buf, isr_data, 4, &woken);
//         printf("[ISR-Sim ] xStreamBufferSendFromISR() da day %u bytes (\"ISR!\")\n", (unsigned)sent);
//         vTaskDelay(pdMS_TO_TICKS(1200));
//     }
// }

// // Task 3: Consumer đọc cả 3 buffer và đếm số lượng Message đã xử lý
// void consumer_task(void *pvParameter) {
//     char rx_stream[32];
//     char rx_isr[32];
//     char rx_msg[32];
//     size_t msg_count = 0;

//     while (1) {
//         // 1. Đọc luồng byte từ Stream Buffer (chỉ trả về các byte hiện có, không giữ ranh giới gói)
//         size_t n = xStreamBufferReceive(stream_buf, rx_stream, sizeof(rx_stream) - 1, pdMS_TO_TICKS(300));
//         if (n > 0) {
//             rx_stream[n] = '\0';
//             printf("  <-- [Consumer] Stream Buffer nhan %u bytes: \"%s\"\n", (unsigned)n, rx_stream);
//         }

//         // 2. Đọc byte từ ISR Stream Buffer
//         n = xStreamBufferReceive(isr_stream_buf, rx_isr, sizeof(rx_isr) - 1, pdMS_TO_TICKS(100));
//         if (n > 0) {
//             rx_isr[n] = '\0';
//             printf("  <-- [Consumer] ISR Stream nhan %u bytes: \"%s\"\n", (unsigned)n, rx_isr);
//         }

//         // 3. Đọc trọn vẹn TỪNG gói tin từ Message Buffer
//         while ((n = xMessageBufferReceive(msg_buf, rx_msg, sizeof(rx_msg), pdMS_TO_TICKS(100))) > 0) {
//             msg_count++;
//             printf("  <-- [Consumer] Message Buffer nhan goi #%u: \"%s\" (%u bytes)\n",
//                    (unsigned)msg_count, rx_msg, (unsigned)n);
//         }

//         vTaskDelay(pdMS_TO_TICKS(800)); // Đọc hơi chậm để thấy Stream Buffer đầy -> chặn Producer
//     }
// }

// void app_main(void) {
//     stream_buf     = xStreamBufferCreate(STREAM_BUF_SIZE, 1); // trigger level = 1 byte
//     isr_stream_buf = xStreamBufferCreate(ISR_BUF_SIZE, 1);
//     msg_buf        = xMessageBufferCreate(MSG_BUF_SIZE);
//     configASSERT(stream_buf && isr_stream_buf && msg_buf);

//     xTaskCreate(producer_task, "Producer", 4096, NULL, 5, NULL);
//     xTaskCreate(consumer_task, "Consumer", 4096, NULL, 5, NULL);
//     xTaskCreate(isr_sim_task,  "ISR_Sim",  4096, NULL, 6, NULL);
// }







// Task 18

// #include <stdio.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/timers.h"
// #include "driver/gpio.h"

// #define LED_GPIO     GPIO_NUM_48 

// #define BIT_PERIODIC (1 << 0)
// #define BIT_STOPPED  (1 << 1)
// #define BIT_ONESHOT  (1 << 2)

// static TimerHandle_t one_shot_timer = NULL;
// static TimerHandle_t periodic_timer = NULL;
// static TaskHandle_t  log_task_handle = NULL;

// static volatile int g_led_state    = 0;
// static volatile int g_toggle_count = 0;

// // Callback 1: Periodic Timer mỗi 500 ms -> đảo đèn 10 lần rồi tự dừng 
// void periodic_callback(TimerHandle_t xTimer) {
//     g_led_state = !g_led_state;
//     gpio_set_level(LED_GPIO, g_led_state);
//     g_toggle_count++;

//     uint32_t flags = BIT_PERIODIC;
//     if (g_toggle_count >= 10) {
//         xTimerStop(xTimer, 0); // Dừng timer định kỳ sau 10 lần đảo đèn
//         flags |= BIT_STOPPED;
//     }

//     if (log_task_handle) {
//         xTaskNotify(log_task_handle, flags, eSetBits);
//     }
// }

// // Callback 2: One-shot Timer sau 5 giây -> đảo đèn đúng 1 lần duy nhất rồi tự nghỉ
// void one_shot_callback(TimerHandle_t xTimer) {
//     g_led_state = !g_led_state;
//     gpio_set_level(LED_GPIO, g_led_state);

//     if (log_task_handle) {
//         xTaskNotify(log_task_handle, BIT_ONESHOT, eSetBits);
//     }
// }

// // Task chuyên in log (Stack 4096 bytes an toàn) khi nhận tín hiệu từ Timer Callback
// void log_task(void *pv) {
//     uint32_t bits = 0;
//     while (1) {
//         xTaskNotifyWait(0, 0xFFFFFFFF, &bits, portMAX_DELAY);

//         if (bits & BIT_PERIODIC) {
//             printf("[Periodic 500ms] Lan dao den #%d/10 -> LED = %d\n",
//                    g_toggle_count, g_led_state);
//         }
//         if (bits & BIT_STOPPED) {
//             printf(">>> [Periodic 500ms] Da du 10 lan -> Goi xTimerStop() dung timer!\n");
//         }
//         if (bits & BIT_ONESHOT) {
//             printf(">>> [One-Shot 5s  ] Het 5 giay! Dao den 1 lan duy nhat -> LED = %d\n",
//                    g_led_state);
//         }
//     }
// }

// void app_main(void) {
//     gpio_reset_pin(LED_GPIO);
//     gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
//     gpio_set_level(LED_GPIO, 0);

//     xTaskCreate(log_task, "LogTask", 4096, NULL, 5, &log_task_handle);

//     // Tạo One-shot timer (5000 ms, pdFALSE = chạy 1 lần)
//     one_shot_timer = xTimerCreate("OneShot5s", pdMS_TO_TICKS(5000), pdFALSE, NULL, one_shot_callback);

//     // Tạo Periodic timer (500 ms, pdTRUE = tự động lặp lại)
//     periodic_timer = xTimerCreate("Periodic500ms", pdMS_TO_TICKS(500), pdTRUE, NULL, periodic_callback);

//     configASSERT(one_shot_timer && periodic_timer);

//     printf("[DAY18] Bat dau: Periodic 500ms (10 lan) & One-Shot 5s...\n");
//     xTimerStart(periodic_timer, 0);
//     xTimerStart(one_shot_timer, 0);
// }








// Task 19

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"

#define DYN_STACK_BYTES   4096
#define STAT_STACK_BYTES  4096

// Vùng nhớ khai báo TĨNH sẵn cho Static Task (không lấy từ Heap)
static StaticTask_t s_static_tcb;
static StackType_t  s_static_stack[STAT_STACK_BYTES];

void worker_task(void *pvParameters) {
    const char *label = (const char *)pvParameters;
    while (1) {
        UBaseType_t stack_free = uxTaskGetStackHighWaterMark(NULL);
        printf("[%s] Stack con du it nhat (High-Water Mark): %u / 4096 bytes\n",
               label, (unsigned)stack_free);
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}

// Task giám sát Heap định kỳ
void heap_monitor_task(void *pvParameters) {
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(3000));
        printf("--- [Heap Monitor] Trong hien tai: %u bytes | Thap nhat tung dat: %u bytes | 8-bit cap: %u bytes ---\n",
               (unsigned)xPortGetFreeHeapSize(),
               (unsigned)xPortGetMinimumEverFreeHeapSize(),
               (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT));
    }
}

void app_main(void) {
    // In 1 dòng trước khi đo để tránh cấp phát bộ đệm stdout làm lệch kết quả đo
    printf("\n=== [DAY19] So sanh Dynamic (xTaskCreate) vs Static (xTaskCreateStatic) ===\n");

    // 1. Đo Heap ban đầu và tạo Task ĐỘNG
    size_t heap_before_dyn = xPortGetFreeHeapSize();
    xTaskCreate(worker_task, "DynTask", DYN_STACK_BYTES, "DynamicTask", 5, NULL);
    size_t heap_after_dyn = xPortGetFreeHeapSize();

    printf("[1. Dynamic] Heap truoc: %u bytes -> sau: %u bytes (Sut mat: -%u bytes tu Heap!)\n",
           (unsigned)heap_before_dyn, (unsigned)heap_after_dyn,
           (unsigned)(heap_before_dyn - heap_after_dyn));

    // 2. Đo Heap và tạo Task TĨNH
    size_t heap_before_stat = xPortGetFreeHeapSize();
    TaskHandle_t stat_handle = xTaskCreateStatic(
        worker_task,
        "StaticTask",
        STAT_STACK_BYTES,
        "StaticTask ",
        5,
        s_static_stack,
        &s_static_tcb
    );
    configASSERT(stat_handle != NULL);
    size_t heap_after_stat = xPortGetFreeHeapSize();

    printf("[2. Static ] Heap truoc: %u bytes -> sau: %u bytes (Sut mat: %d bytes -> KHONG TON HEAP!)\n\n",
           (unsigned)heap_before_stat, (unsigned)heap_after_stat,
           (int)(heap_before_stat - heap_after_stat));

    xTaskCreate(heap_monitor_task, "HeapMon", 4096, NULL, 4, NULL);
}