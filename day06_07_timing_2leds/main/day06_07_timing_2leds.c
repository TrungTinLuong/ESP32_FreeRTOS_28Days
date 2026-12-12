
// Task 6

// #include <stdio.h>
// #include <inttypes.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_timer.h"
// #include "driver/gpio.h"

// #define LED_GPIO            GPIO_NUM_48  
// #define SAMPLING_PERIOD_MS  200          
// #define BLINK_PERIOD_MS     1000      

// static void simulate_work_ms(int ms) {
//     int64_t end = esp_timer_get_time() + (int64_t)ms * 1000;
//     while (esp_timer_get_time() < end) {
//     }
// }

// void sensor_sampling_task(void *arg) {
//     const TickType_t period_ticks = pdMS_TO_TICKS(SAMPLING_PERIOD_MS);
//     TickType_t last_wake = xTaskGetTickCount();
//     int64_t t_prev_us = esp_timer_get_time();

//     while (1) {
//         vTaskDelayUntil(&last_wake, period_ticks);

//         int64_t now_us = esp_timer_get_time();
//         double dt_ms = (double)(now_us - t_prev_us) / 1000.0;
//         t_prev_us = now_us;

//         simulate_work_ms(25);

//         printf("[vTaskDelayUntil] Chu ky thuc te = %.2f ms (Muc tieu: 200 ms)\n", dt_ms);
//     }
// }

// void led_blink_task(void *arg) {
//     gpio_reset_pin(LED_GPIO);
//     gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);

//     int level = 0;
//     int64_t t_prev_us = esp_timer_get_time();

//     while (1) {
//         level = !level;
//         gpio_set_level(LED_GPIO, level);

//         simulate_work_ms(25);

//         int64_t now_us = esp_timer_get_time();
//         double dt_ms = (double)(now_us - t_prev_us) / 1000.0;
//         t_prev_us = now_us;

//         printf("[vTaskDelay     ] LED=%d | Chu ky thuc te = %.2f ms (Bi troi!)\n", level, dt_ms);

//         vTaskDelay(pdMS_TO_TICKS(BLINK_PERIOD_MS));
//     }
// }

// void app_main(void) {
//     xTaskCreate(sensor_sampling_task, "SensorTask", 4096, NULL, 6, NULL);
//     xTaskCreate(led_blink_task,       "BlinkTask",  4096, NULL, 4, NULL);
// }









// Task 7

#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"

// LED 1: Đèn D13 tích hợp sẵn trên Yolo UNO (GPIO 48)
#define LED1_GPIO    GPIO_NUM_48

// LED 2: Cổng D4-D3 trên Yolo UNO (GPIO 6 và GPIO 7)

#define LED2_PIN_A   GPIO_NUM_6
#define LED2_PIN_B   GPIO_NUM_7

static void simulate_work_ms(int ms) {
    int64_t end = esp_timer_get_time() + (int64_t)ms * 1000;
    while (esp_timer_get_time() < end) { }
}

static void configure_output(gpio_num_t pin) {
    gpio_reset_pin(pin);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, 0);
}

static void set_led2(int state) {
    gpio_set_level(LED2_PIN_A, state);
    gpio_set_level(LED2_PIN_B, state);
}

void taskA_delay(void *pv) {
    int state = 0;
    uint32_t iter = 0;

    while (1) {
        state = !state;
        gpio_set_level(LED1_GPIO, state);
        iter++;

        simulate_work_ms(30);

        uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000);
        printf("[Task A - vTaskDelay     ] LED1=%d | t = %6" PRIu32 " ms | iter=%" PRIu32 "\n",
               state, now_ms, iter);

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void taskB_delay_until(void *pv) {
    const TickType_t period_ticks = pdMS_TO_TICKS(1000);
    TickType_t last_wake = xTaskGetTickCount();
    int state = 0;
    uint32_t iter = 0;

    while (1) {
        vTaskDelayUntil(&last_wake, period_ticks);

        state = !state;
        set_led2(state);
        iter++;

        simulate_work_ms(30);

        uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000);
        printf("[Task B - vTaskDelayUntil] LED2=%d | t = %6" PRIu32 " ms | iter=%" PRIu32 "\n",
               state, now_ms, iter);
    }
}

void task_status(void *pv) {
    const TickType_t period_ticks = pdMS_TO_TICKS(2000);
    TickType_t last_wake = xTaskGetTickCount();
    uint32_t sec = 0;

    while (1) {
        vTaskDelayUntil(&last_wake, period_ticks);
        sec += 2;
        printf("--- [STATUS] Uptime: %" PRIu32 " giay ---\n", sec);
    }
}

void app_main(void) {
    configure_output(LED1_GPIO);
    configure_output(LED2_PIN_A);
    configure_output(LED2_PIN_B);

    xTaskCreate(taskA_delay,       "TaskA_Delay",      4096, NULL, 5, NULL);
    xTaskCreate(taskB_delay_until, "TaskB_DelayUntil", 4096, NULL, 5, NULL);
    xTaskCreate(task_status,       "TaskStatus",       4096, NULL, 3, NULL);
}