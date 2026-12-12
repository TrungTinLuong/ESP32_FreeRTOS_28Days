// Task 21



// #include <stdio.h>
// #include <inttypes.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/timers.h"
// #include "driver/gpio.h"
// #include "esp_timer.h"
// #include "esp_freertos_hooks.h"

// #define LED_GPIO GPIO_NUM_48  

// static TimerHandle_t timer_1s = NULL;
// static TimerHandle_t timer_3s = NULL;
// static TaskHandle_t  log_task_handle = NULL;

// // Logic nháy đèn không block (chạy bên trong Idle Hook mỗi ~250 ms)
// static void idle_blink_step(void) {
//     static int led_level = 0;
//     static int64_t last_toggle_us = 0;

//     int64_t now = esp_timer_get_time();
//     if ((now - last_toggle_us) >= 250000) {
//         led_level ^= 1;
//         gpio_set_level(LED_GPIO, led_level);
//         last_toggle_us = now;
//     }
// }

// #ifdef CONFIG_FREERTOS_USE_IDLE_HOOK
// // Dùng chuẩn FreeRTOS Legacy Idle Hook khi đã bật configUSE_IDLE_HOOK trong menuconfig
// void vApplicationIdleHook(void) {
//     if (xPortGetCoreID() != 0) return; // Chỉ để Core 0 nháy tránh 2 nhân xung đột
//     idle_blink_step();
// }
// #else
// // Tự động chạy khi build trên Velxio (không cần chỉnh menuconfig)
// static bool esp_idle_cb(void) {
//     idle_blink_step();
//     return true; // Chỉ gọi 1 lần mỗi nhịp để tiết kiệm CPU
// }
// #endif

// // Callback chạy trong Timer Daemon Task -> gửi cờ cho LogTask in an toàn (tránh tràn stack Tmr Svc)
// static void timer_cb(TimerHandle_t xTimer) {
//     uint32_t period_ms = (uint32_t)(uintptr_t)pvTimerGetTimerID(xTimer);
//     if (log_task_handle) {
//         xTaskNotify(log_task_handle, period_ms, eSetBits);
//     }
// }

// // Task chỉ ngủ chờ tín hiệu từ Daemon Task để in ra Terminal
// static void log_task(void *pv) {
//     uint32_t flags = 0;
//     while (1) {
//         xTaskNotifyWait(0, 0xFFFFFFFF, &flags, portMAX_DELAY);
//         uint32_t t_ms = (uint32_t)(esp_timer_get_time() / 1000);

//         if (flags & 1000) {
//             printf("[%6" PRIu32 " ms] [Daemon Task] Software Timer 1000 ms (1s) da no!\n", t_ms);
//         }
//         if (flags & 3000) {
//             printf("[%6" PRIu32 " ms] >>> [Daemon Task] Software Timer 3000 ms (3s) da no!\n", t_ms);
//         }
//     }
// }

// void app_main(void) {
//     gpio_reset_pin(LED_GPIO);
//     gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
//     gpio_set_level(LED_GPIO, 0);

//     xTaskCreate(log_task, "LogTask", 4096, NULL, 5, &log_task_handle);

// #ifndef CONFIG_FREERTOS_USE_IDLE_HOOK
//     esp_register_freertos_idle_hook_for_cpu(esp_idle_cb, 0);
//     printf("[DAY21] Dang dung ESP-IDF Idle Hook (Core 0).\n");
// #else
//     printf("[DAY21] Dang dung vApplicationIdleHook() tu menuconfig.\n");
// #endif

//     // Tạo 2 auto-reload timer (chạy trong Daemon Task)
//     timer_1s = xTimerCreate("Timer1s", pdMS_TO_TICKS(1000), pdTRUE, (void *)(uintptr_t)1000, timer_cb);
//     timer_3s = xTimerCreate("Timer3s", pdMS_TO_TICKS(3000), pdTRUE, (void *)(uintptr_t)3000, timer_cb);
//     configASSERT(timer_1s && timer_3s);

//     xTimerStart(timer_1s, 0);
//     xTimerStart(timer_3s, 0);

//     printf("[DAY21] Den D13 dang chop qua Idle Hook (250ms), Timer 1s & 3s chay qua Daemon Task!\n");
// }








// Task 22


#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_freertos_hooks.h"

#define LED_GPIO GPIO_NUM_48  

static TaskHandle_t s_task_100ms  = NULL;
static TaskHandle_t s_task_1000ms = NULL;
static volatile uint32_t s_ms_since_boot = 0;

// Logic chạy trong ngắt mỗi nhịp Tick (mặc định 10 ms/lần) -> PHẢI gắn IRAM_ATTR
static void IRAM_ATTR tick_step(void) {
    s_ms_since_boot += portTICK_PERIOD_MS;

    static uint32_t acc_100  = 0;
    static uint32_t acc_1000 = 0;

    acc_100  += portTICK_PERIOD_MS;
    acc_1000 += portTICK_PERIOD_MS;

    BaseType_t woken_any = pdFALSE;

    // Cứ đủ 100 ms -> gửi Notification đánh thức Task A
    if (acc_100 >= 100) {
        acc_100 -= 100;
        if (s_task_100ms != NULL) {
            BaseType_t w = pdFALSE;
            vTaskNotifyGiveFromISR(s_task_100ms, &w);
            if (w == pdTRUE) woken_any = pdTRUE;
        }
    }

    // Cứ đủ 1000 ms -> gửi Notification đánh thức Task B
    if (acc_1000 >= 1000) {
        acc_1000 -= 1000;
        if (s_task_1000ms != NULL) {
            BaseType_t w = pdFALSE;
            vTaskNotifyGiveFromISR(s_task_1000ms, &w);
            if (w == pdTRUE) woken_any = pdTRUE;
        }
    }

    if (woken_any == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

#ifdef CONFIG_FREERTOS_USE_TICK_HOOK
// Dùng chuẩn FreeRTOS Tick Hook khi đã bật configUSE_TICK_HOOK trong menuconfig
void IRAM_ATTR vApplicationTickHook(void) {
    if (xPortGetCoreID() != 0) return; // Chỉ đếm từ Core 0 để không bị nhanh gấp đôi
    tick_step();
}
#else
// Tự động chạy khi build trên Velxio (không cần chỉnh menuconfig)
static void IRAM_ATTR esp_tick_cb(void) {
    tick_step();
}
#endif

// Task A (100 ms): Đảo LED D13 siêu nhanh (~5 Hz) và in mốc thời gian
static void tick_task_100ms(void *arg) {
    int led_on = 0;
    while (1) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        led_on = !led_on;
        gpio_set_level(LED_GPIO, led_on);
        printf("[100ms ] LED=%d | ~%" PRIu32 " ms\n", led_on, s_ms_since_boot);
    }
}

// Task B (1000 ms): In nhịp tim 1 Hz mỗi giây
static void tick_task_1000ms(void *arg) {
    while (1) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        printf(">>> [1000ms] ~%" PRIu32 " ms (1 Hz Heartbeat) <<<\n", s_ms_since_boot);
    }
}

void app_main(void) {
    gpio_reset_pin(LED_GPIO);
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_GPIO, 0);

    xTaskCreate(tick_task_100ms,  "Tick100ms",  4096, NULL, 6, &s_task_100ms);
    xTaskCreate(tick_task_1000ms, "Tick1000ms", 4096, NULL, 6, &s_task_1000ms);

#ifndef CONFIG_FREERTOS_USE_TICK_HOOK
    ESP_ERROR_CHECK(esp_register_freertos_tick_hook_for_cpu(esp_tick_cb, 0));
    printf("[DAY22] Dang dung ESP-IDF Tick Hook (TICK_RATE_HZ=%d, 1 tick=%d ms)\n",
           configTICK_RATE_HZ, (int)portTICK_PERIOD_MS);
#else
    printf("[DAY22] Dang dung vApplicationTickHook() tu menuconfig (TICK_RATE_HZ=%d, 1 tick=%d ms)\n",
           configTICK_RATE_HZ, (int)portTICK_PERIOD_MS);
#endif
}