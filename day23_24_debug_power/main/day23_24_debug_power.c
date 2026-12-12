// Task 23


#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"

// Đổi 0 -> 1 
#define TEST_STACK_OVERFLOW 1

static TaskHandle_t h_busy = NULL;
static TaskHandle_t h_idle = NULL;

// Task 1: Chạy việc tốn nhiều CPU hơn (nhưng vẫn nhường CPU định kỳ để không bị Watchdog)
void busy_task(void *pvParameters) {
    while (1) {
        for (volatile int i = 0; i < 150000; i++) { }
        vTaskDelay(pdMS_TO_TICKS(15));
    }
}

// Task 2: Ngủ là chính (tốn rất ít CPU)
void idle_like_task(void *pvParameters) {
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

#if TEST_STACK_OVERFLOW
// Task cố tình khai báo mảng lớn hơn kích thước Stack để kích hoạt lỗi tràn Stack
void tiny_overflow_task(void *pvParameters) {
    vTaskDelay(pdMS_TO_TICKS(3000));
    printf("\n>>> [TinyTask] Chuan bi lam tran Stack de xem Crash Report...\n");
    volatile char big_buf[1500];
    for (int i = 0; i < 1500; i++) {
        big_buf[i] = (char)(i & 0xFF);
    }
    printf("Gia tri cuoi: %d\n", big_buf[1499]);
    vTaskDelete(NULL);
}
#endif

// Task 3: In thông số Debug định kỳ mỗi 4 giây
void debug_task(void *pvParameters) {
    char buffer[1024];

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(4000));

        printf("\n==================== [DAY23] FREE-RTOS DEBUG STATS ====================\n");
        printf("[Stack High-Water Mark] BusyTask du: %u B | IdleLike du: %u B | DebugTask du: %u B\n",
               (unsigned)uxTaskGetStackHighWaterMark(h_busy),
               (unsigned)uxTaskGetStackHighWaterMark(h_idle),
               (unsigned)uxTaskGetStackHighWaterMark(NULL));
        printf("[Heap] Con trong: %u bytes | Thap nhat tung dat: %u bytes | Tong so Task: %u\n",
               (unsigned)xPortGetFreeHeapSize(),
               (unsigned)xPortGetMinimumEverFreeHeapSize(),
               (unsigned)uxTaskGetNumberOfTasks());

#if defined(CONFIG_FREERTOS_USE_TRACE_FACILITY) && defined(CONFIG_FREERTOS_USE_STATS_FORMATTING_FUNCTIONS)
        vTaskList(buffer);
        printf("\n--- Task List (Ten | TrangThai | UuTien | StackDu | SoThuTu | Core) ---\n%s", buffer);
#else
        printf("\n[Luu y] vTaskList() can bat TRACE_FACILITY + STATS_FORMATTING trong menuconfig.\n");
#endif

#if defined(CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS) && defined(CONFIG_FREERTOS_USE_STATS_FORMATTING_FUNCTIONS)
        vTaskGetRunTimeStats(buffer);
        printf("\n--- Runtime Stats (Thoi gian chay & %% CPU moi Task) ---\n%s", buffer);
#else
        printf("[Luu y] vTaskGetRunTimeStats() can bat GENERATE_RUN_TIME_STATS trong menuconfig.\n");
#endif
        printf("=======================================================================\n");
    }
}

void app_main(void) {
    xTaskCreate(busy_task,      "BusyTask",  4096, NULL, 5, &h_busy);
    xTaskCreate(idle_like_task, "IdleLike",  4096, NULL, 4, &h_idle);
    xTaskCreate(debug_task,     "DebugTask", 4096, NULL, 3, NULL);

#if TEST_STACK_OVERFLOW
    // Cấp Stack siêu nhỏ (768 bytes) rồi dùng mảng 1500 bytes -> Tràn Stack ngay
    xTaskCreate(tiny_overflow_task, "TinyTask", 768, NULL, 5, NULL);
#endif
}













// Task 24

// #include <stdio.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_sleep.h"
// #include "driver/gpio.h"
// #include "driver/rtc_io.h"

// // Đổi 2 <-> 1 để test cả 2 chế độ ngủ
// //   2 = Deep Sleep 10s + đánh thức bằng nút BOOT (GPIO 0) hoặc Timer
// //   1 = Light Sleep mỗi 5s + Task đọc cảm biến giả lập
// #define PM_MODE 2

// #define LED_GPIO  GPIO_NUM_48  
// #define WAKE_PIN  GPIO_NUM_0   

// static void blink_pattern(int times, int on_ms, int off_ms) {
//     for (int i = 0; i < times; i++) {
//         gpio_set_level(LED_GPIO, 1);
//         vTaskDelay(pdMS_TO_TICKS(on_ms));
//         gpio_set_level(LED_GPIO, 0);
//         vTaskDelay(pdMS_TO_TICKS(off_ms));
//     }
// }

// #if (PM_MODE == 2)
// // === CHẾ ĐỘ 2: DEEP SLEEP + TIMER 10s + EXT0 (GPIO 0) ===
// void app_main(void) {
//     gpio_reset_pin(LED_GPIO);
//     gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
//     gpio_set_level(LED_GPIO, 0);

//     // Đọc nguyên nhân vừa đánh thức chip
//     esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
//     const char *cause_str = "Khoi dong lan dau / Reset nguon (POWER-ON)";

//     if (cause == ESP_SLEEP_WAKEUP_TIMER) {
//         cause_str = "RTC TIMER (Da ngu du 10 giay!)";
//         blink_pattern(1, 600, 200); // Nháy 1 lần dài = Timer đánh thức
//     } else if (cause == ESP_SLEEP_WAKEUP_EXT0) {
//         cause_str = "EXT0 - NUT BOOT GPIO 0 (Bam nut danh thuc som!)";
//         blink_pattern(3, 150, 150); // Nháy 3 lần nhanh = Nút BOOT đánh thức
//     } else {
//         blink_pattern(2, 200, 200); // Nháy 2 lần = Mới cấp nguồn
//     }

//     // Cấu hình nguồn đánh thức: 10 giây Timer + EXT0 (GPIO 0 mức LOW)
//     ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(10ULL * 1000000ULL));

//     ESP_ERROR_CHECK(rtc_gpio_pullup_en(WAKE_PIN));
//     ESP_ERROR_CHECK(rtc_gpio_pulldown_dis(WAKE_PIN));
//     ESP_ERROR_CHECK(esp_sleep_enable_ext0_wakeup(WAKE_PIN, 0));

//     // Giữ thức 5 giây và in lặp lại để kịp bắt log 
//     for (int sec = 5; sec >= 1; sec--) {
//         printf("[DAY24 - DeepSleep] Nguyen nhan thuc day: %s | Ngu lai sau %ds...\n", cause_str, sec);
//         vTaskDelay(pdMS_TO_TICKS(1000));
//     }

//     printf("[DAY24 - DeepSleep] Bat dau vao DEEP SLEEP 10s! (Bam nut BOOT GPIO0 de danh thuc som)\n");
//     fflush(stdout);
//     vTaskDelay(pdMS_TO_TICKS(100));

//     esp_deep_sleep_start(); // Chip ngủ sâu tại đây (tắt CPU, khi dậy chạy lại từ đầu app_main)
// }

// #else
// // === CHẾ ĐỘ 1: LIGHT SLEEP 5s + SENSOR TASK ===
// static void sensor_task(void *pv) {
//     while (1) {
//         printf("[SensorTask] Dang doc cam bien...\n");
//         vTaskDelay(pdMS_TO_TICKS(1000));
//     }
// }

// void app_main(void) {
//     gpio_reset_pin(LED_GPIO);
//     gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);

//     ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(5000000ULL)); // Hẹn ngủ 5 giây
//     xTaskCreate(sensor_task, "SensorTask", 4096, NULL, 5, NULL);

//     while (1) {
//         vTaskDelay(pdMS_TO_TICKS(2000));
//         printf("[DAY24 - LightSleep] Chuan bi vao Light Sleep 5s...\n");
//         fflush(stdout);
//         vTaskDelay(pdMS_TO_TICKS(50));

//         gpio_set_level(LED_GPIO, 0);
//         esp_light_sleep_start(); // Tạm dừng CPU 5s, giữ nguyên RAM

//         gpio_set_level(LED_GPIO, 1);
//         printf("[DAY24 - LightSleep] Da tinh day tu Light Sleep! (RAM van con nguyen)\n");
//     }
// }
// #endif