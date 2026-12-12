#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

// Mạch Yolo UNO (ESP32-S3) có sẵn đèn LED D13 gắn tại GPIO 48
#define LED_GPIO GPIO_NUM_48

// Task 1 (Day 1 Challenge): Chớp tắt LED D13 mỗi 500 ms
void led_blink_task(void *pvParameters) {
    // Khởi tạo chân GPIO 48 ở chế độ xuất tín hiệu (Output)
    gpio_reset_pin(LED_GPIO);
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);

    int led_state = 0;
    while (1) {
        led_state = !led_state;                 // Đảo trạng thái 0 <-> 1
        gpio_set_level(LED_GPIO, led_state);    // Bật hoặc tắt đèn D13
        vTaskDelay(pdMS_TO_TICKS(500));         // Ngủ 500 ms, nhường CPU cho task khác
    }
}

// Task 2 (Day 2 Challenge): In thông báo kèm bộ đếm mỗi 2 giây
void hello_task(void *pvParameters) {
    int count = 0;
    while (1) {
        count++;
        printf("[2s] Hello from task (count = %d)\n", count);
        vTaskDelay(pdMS_TO_TICKS(2000));        // Ngủ 2000 ms (2 giây)
    }
}

void app_main(void) {
    // Tạo Task nháy LED (Stack 2048 bytes, độ ưu tiên 5)
    xTaskCreate(
        led_blink_task,
        "LedBlinkTask",
        4096,
        NULL,
        5,
        NULL
    );

    // Tạo Task in chuỗi đếm (Stack 2048 bytes, độ ưu tiên 5)
    xTaskCreate(
        hello_task,
        "HelloTask",
        4096,
        NULL,
        5,
        NULL
    );
}