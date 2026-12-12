#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "esp_timer.h"

#define BUTTON1_GPIO     GPIO_NUM_8   // Nút SW1 -> Dùng Task Notification (Short press)
#define BUTTON2_GPIO     GPIO_NUM_9   // Nút SW2 -> Dùng Queue (Long press / gửi kèm dữ liệu)
#define LED_GPIO         GPIO_NUM_48  // Đèn D13 trên Yolo UNO (và LED chân 48 trên Velxio)

#define ISR_BOUNCE_TICKS pdMS_TO_TICKS(20)   // Chống ngập Queue trong ISR
#define COOLDOWN_TICKS   pdMS_TO_TICKS(150)  // Chống dội phím trong Task

typedef struct {
    uint32_t gpio_num;
    int64_t  t_isr_us;
} btn_event_t;

static TaskHandle_t  notify_task_handle = NULL;
static QueueHandle_t gpio_evt_queue     = NULL;

static volatile int64_t    s_t_isr_notify  = 0;
static volatile TickType_t last_isr_tick_1 = 0;
static volatile TickType_t last_isr_tick_2 = 0;

// ISR 1 (SW1 - GPIO 8): Dùng Task Notification 
static void IRAM_ATTR button1_isr_handler(void *arg) {
    TickType_t now = xTaskGetTickCountFromISR();
    if ((now - last_isr_tick_1) < ISR_BOUNCE_TICKS) return;
    last_isr_tick_1 = now;

    s_t_isr_notify = esp_timer_get_time(); // Bấm giờ ngay trong ISR

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    vTaskNotifyGiveFromISR(notify_task_handle, &xHigherPriorityTaskWoken);

    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

// ISR 2 (SW2 - GPIO 9): Dùng Queue (gửi cấu trúc gồm số GPIO + thời điểm ISR)
static void IRAM_ATTR button2_isr_handler(void *arg) {
    TickType_t now = xTaskGetTickCountFromISR();
    if ((now - last_isr_tick_2) < ISR_BOUNCE_TICKS) return;
    last_isr_tick_2 = now;

    btn_event_t evt = {
        .gpio_num = (uint32_t)(uintptr_t)arg,
        .t_isr_us = esp_timer_get_time() // Bấm giờ ngay trong ISR
    };

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xQueueSendFromISR(gpio_evt_queue, &evt, &xHigherPriorityTaskWoken);

    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

// Task 1: Chờ đánh thức bằng Task Notification (ưu tiên 10)
void notify_handler_task(void *pvParameter) {
    TickType_t last_accepted = 0;

    while (1) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        int64_t t_wake = esp_timer_get_time(); // Ghi nhận thời điểm vừa thức dậy!
        int latency_us = (int)(t_wake - s_t_isr_notify);

        TickType_t now = xTaskGetTickCount();
        if ((now - last_accepted) < COOLDOWN_TICKS) continue;

        vTaskDelay(pdMS_TO_TICKS(15)); // Lọc nhiễu xuyên âm & nhả phím
        if (gpio_get_level(BUTTON1_GPIO) != 0) continue;
        last_accepted = xTaskGetTickCount();

        gpio_set_level(LED_GPIO, 1);
        printf("[Notification - Short Press] SW1 (GPIO 8) -> BAT den D13 | Do tre danh thuc: %d us\n",
               latency_us);
    }
}

// Task 2: Chờ nhận dữ liệu từ Queue 
void queue_handler_task(void *pvParameter) {
    btn_event_t evt;
    TickType_t last_accepted = 0;

    while (1) {
        if (xQueueReceive(gpio_evt_queue, &evt, portMAX_DELAY) == pdPASS) {
            int64_t t_wake = esp_timer_get_time(); // Ghi nhận thời điểm vừa nhận xong từ Queue!
            int latency_us = (int)(t_wake - evt.t_isr_us);

            TickType_t now = xTaskGetTickCount();
            if ((now - last_accepted) < COOLDOWN_TICKS) continue;

            vTaskDelay(pdMS_TO_TICKS(15)); // Lọc nhiễu xuyên âm & nhả phím
            if (gpio_get_level(BUTTON2_GPIO) != 0) continue;
            last_accepted = xTaskGetTickCount();

            gpio_set_level(LED_GPIO, 0);
            printf("[Queue        - Long Press ] SW2 (GPIO %" PRIu32 ") -> TAT den D13 | Do tre danh thuc: %d us\n",
                   evt.gpio_num, latency_us);
        }
    }
}

static void configure_button(gpio_num_t pin) {
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << pin),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf));
}

void app_main(void) {
    gpio_reset_pin(LED_GPIO);
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_GPIO, 0);

    configure_button(BUTTON1_GPIO);
    configure_button(BUTTON2_GPIO);

    // Tạo Queue và 2 Task TRƯỚC khi gắn ngắt
    gpio_evt_queue = xQueueCreate(10, sizeof(btn_event_t));
    configASSERT(gpio_evt_queue != NULL);

    xTaskCreate(notify_handler_task, "NotifyTask", 4096, NULL, 10, &notify_task_handle);
    xTaskCreate(queue_handler_task,  "QueueTask",  4096, NULL, 10, NULL);

    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(BUTTON1_GPIO, button1_isr_handler, NULL));
    ESP_ERROR_CHECK(gpio_isr_handler_add(BUTTON2_GPIO, button2_isr_handler, (void *)(uintptr_t)BUTTON2_GPIO));

    printf("[DAY20] San sang! Bam SW1 (Notification) vs SW2 (Queue) de so sanh do tre!\n");
}