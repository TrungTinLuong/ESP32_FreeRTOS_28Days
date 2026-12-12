#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"

#define BUTTON1_GPIO  GPIO_NUM_8
#define BUTTON2_GPIO  GPIO_NUM_9
#define LED_GPIO      GPIO_NUM_48  // Đèn D13 

#define MODULE_ACTIVE_HIGH  0
#define PRESSED_LEVEL       (MODULE_ACTIVE_HIGH ? 1 : 0)

#define DEBOUNCE_TICKS pdMS_TO_TICKS(150) // Thời gian nghỉ chống dội phím 150 ms

static QueueHandle_t button_queue = NULL;

// Hàm phục vụ ngắt (ISR)
static void IRAM_ATTR button_isr_handler(void *arg) {
    uint32_t gpio_num = (uint32_t)(uintptr_t)arg;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    xQueueSendFromISR(button_queue, &gpio_num, &xHigherPriorityTaskWoken);

    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

// Task nhận sự kiện từ Queue, lọc nhiễu xuyên âm & dội phím, rồi điều khiển đèn
void button_task(void *pvParameter) {
    uint32_t io_num = 0;
    TickType_t last_tick_btn1 = 0;
    TickType_t last_tick_btn2 = 0;

    while (1) {
        if (xQueueReceive(button_queue, &io_num, portMAX_DELAY) == pdPASS) {
            TickType_t now = xTaskGetTickCount();

            if (io_num == BUTTON1_GPIO) {
                if ((now - last_tick_btn1) < DEBOUNCE_TICKS) continue;
                vTaskDelay(pdMS_TO_TICKS(15)); // Chờ 15 ms cho hết rung & nhiễu cáp
                if (gpio_get_level(BUTTON1_GPIO) != PRESSED_LEVEL) continue; // 
                last_tick_btn1 = xTaskGetTickCount();

                gpio_set_level(LED_GPIO, 1);
                printf("[DAY9] NUT 1 (GPIO %" PRIu32 ") da bam -> BAT den D13!\n", io_num);
            } else if (io_num == BUTTON2_GPIO) {
                if ((now - last_tick_btn2) < DEBOUNCE_TICKS) continue;
                vTaskDelay(pdMS_TO_TICKS(15)); // Chờ 15 ms cho hết rung & nhiễu cáp
                if (gpio_get_level(BUTTON2_GPIO) != PRESSED_LEVEL) continue; 
                last_tick_btn2 = xTaskGetTickCount();

                gpio_set_level(LED_GPIO, 0);
                printf("[DAY9] NUT 2 (GPIO %" PRIu32 ") da bam -> TAT den D13!\n", io_num);
            }
        }
    }
}

void app_main(void) {
    button_queue = xQueueCreate(10, sizeof(uint32_t));
    if (button_queue == NULL) {
        printf("Loi: Khong tao duoc Queue!\n");
        return;
    }

    // Cấu hình đèn LED D13
    gpio_reset_pin(LED_GPIO);
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_GPIO, 0);

    // Cấu hình 2 chân nút nhấn
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON1_GPIO) | (1ULL << BUTTON2_GPIO),
        .mode = GPIO_MODE_INPUT,
#if MODULE_ACTIVE_HIGH
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type    = GPIO_INTR_POSEDGE,
#else
        .pull_up_en   = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_NEGEDGE,
#endif
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf));

    printf("[DAY9] Trang thai luc chua bam: GPIO8=%d, GPIO9=%d\n",
           gpio_get_level(BUTTON1_GPIO), gpio_get_level(BUTTON2_GPIO));

    xTaskCreate(button_task, "ButtonTask", 4096, NULL, 10, NULL);

    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(BUTTON1_GPIO, button_isr_handler, (void *)(uintptr_t)BUTTON1_GPIO));
    ESP_ERROR_CHECK(gpio_isr_handler_add(BUTTON2_GPIO, button_isr_handler, (void *)(uintptr_t)BUTTON2_GPIO));

    printf("[DAY9] San sang! Hay bam thu 2 nut o cong D6-D5 (GPIO 8 & 9).\n");
}