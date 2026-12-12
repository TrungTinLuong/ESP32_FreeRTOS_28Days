// Task 10

// #include <stdio.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/semphr.h"
// #include "freertos/event_groups.h"
// #include "driver/gpio.h"

// //   0 = Binary Semaphore (1 lần bấm -> chỉ 1 Task thức dậy)
// //   1 = Event Group      (1 lần bấm -> CẢ 2 Task thức dậy cùng lúc)
// #define USE_EVENT_GROUP  0

// #define BUTTON_GPIO      GPIO_NUM_8   // Nút SW1 
// #define LED_GPIO         GPIO_NUM_48  // Đèn D13 
// #define DEBOUNCE_TICKS   pdMS_TO_TICKS(250) // Chặn dội phím nhấn/nhả trong 250 ms

// #define BIT_TASK_1       (1 << 0)
// #define BIT_TASK_2       (1 << 1)

// static SemaphoreHandle_t  btn_sem = NULL;
// static EventGroupHandle_t btn_evt = NULL;
// static volatile TickType_t last_isr_tick = 0;

// static void IRAM_ATTR button_isr_handler(void *arg) {
//     TickType_t now = xTaskGetTickCountFromISR();
//     if ((now - last_isr_tick) < DEBOUNCE_TICKS) {
//         return; // Bỏ qua xung dội
//     }
//     last_isr_tick = now;

//     BaseType_t xHigherPriorityTaskWoken = pdFALSE;

// #if (USE_EVENT_GROUP == 0)
//     xSemaphoreGiveFromISR(btn_sem, &xHigherPriorityTaskWoken);
// #else
//     xEventGroupSetBitsFromISR(btn_evt, BIT_TASK_1 | BIT_TASK_2, &xHigherPriorityTaskWoken);
// #endif

//     if (xHigherPriorityTaskWoken == pdTRUE) {
//         portYIELD_FROM_ISR();
//     }
// }

// void worker_task_1(void *pvParameter) {
//     int count = 0;
//     while (1) {
// #if (USE_EVENT_GROUP == 0)
//         if (xSemaphoreTake(btn_sem, portMAX_DELAY) == pdTRUE) {
// #else
//         EventBits_t bits = xEventGroupWaitBits(btn_evt, BIT_TASK_1, pdTRUE, pdTRUE, portMAX_DELAY);
//         if (bits & BIT_TASK_1) {
// #endif
//             count++;
//             gpio_set_level(LED_GPIO, count % 2);
//             printf("[Task 1] Thuc day xu ly su kien! (lan %d)\n", count);
//         }
//     }
// }

// void worker_task_2(void *pvParameter) {
//     int count = 0;
//     while (1) {
// #if (USE_EVENT_GROUP == 0)
//         if (xSemaphoreTake(btn_sem, portMAX_DELAY) == pdTRUE) {
// #else
//         EventBits_t bits = xEventGroupWaitBits(btn_evt, BIT_TASK_2, pdTRUE, pdTRUE, portMAX_DELAY);
//         if (bits & BIT_TASK_2) {
// #endif
//             count++;
//             printf("[Task 2] Thuc day xu ly su kien! (lan %d)\n", count);
//         }
//     }
// }

// void app_main(void) {
//     gpio_reset_pin(LED_GPIO);
//     gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
//     gpio_set_level(LED_GPIO, 0);

//     gpio_config_t io_conf = {
//         .pin_bit_mask = (1ULL << BUTTON_GPIO),
//         .mode = GPIO_MODE_INPUT,
//         .pull_up_en = GPIO_PULLUP_ENABLE,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_NEGEDGE
//     };
//     ESP_ERROR_CHECK(gpio_config(&io_conf));

// #if (USE_EVENT_GROUP == 0)
//     btn_sem = xSemaphoreCreateBinary();
//     configASSERT(btn_sem != NULL);
//     printf("[DAY10] Che do: BINARY SEMAPHORE -> Moi lan bam SW1 chi 1 Task day!\n");
// #else
//     btn_evt = xEventGroupCreate();
//     configASSERT(btn_evt != NULL);
//     printf("[DAY10] Che do: EVENT GROUP -> Moi lan bam SW1 CA 2 Task cung day!\n");
// #endif

//     xTaskCreate(worker_task_1, "Task1", 4096, NULL, 10, NULL);
//     xTaskCreate(worker_task_2, "Task2", 4096, NULL, 10, NULL);

//     ESP_ERROR_CHECK(gpio_install_isr_service(0));
//     ESP_ERROR_CHECK(gpio_isr_handler_add(BUTTON_GPIO, button_isr_handler, NULL));
// }




// Task 11

#include <stdio.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

// Đổi 1 <-> 2 để chạy cả 2 bài của Day 11:
//   1 = Example   (Resource Pool: 5 Worker tranh nhau 3 tài nguyên)
//   2 = Challenge (Producer-Consumer: Đếm sự kiện tích lũy khi Consumer chậm)
#define DAY11_MODE 1

#if (DAY11_MODE == 1)
#define MAX_RESOURCES 3
static SemaphoreHandle_t resource_sem = NULL;

void worker_task(void *pvParameters) {
    int id = (int)(uintptr_t)pvParameters;
    while (1) {
        if (xSemaphoreTake(resource_sem, portMAX_DELAY) == pdTRUE) {
            printf("[Worker %d] Da chiem duoc tai nguyen! (Con lai: %u/%d)\n",
                   id, (unsigned)uxSemaphoreGetCount(resource_sem), MAX_RESOURCES);

            vTaskDelay(pdMS_TO_TICKS(2000)); // Giả lập dùng tài nguyên mất 2 giây

            printf("[Worker %d] Tra lai tai nguyen.\n", id);
            xSemaphoreGive(resource_sem);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void) {
    // Khởi tạo: Tối đa 3 tài nguyên, ban đầu có sẵn cả 3
    resource_sem = xSemaphoreCreateCounting(MAX_RESOURCES, MAX_RESOURCES);
    configASSERT(resource_sem != NULL);

    printf("[DAY11 - Mode 1] Resource Pool: 5 Worker tranh 3 tai nguyen!\n");
    for (int i = 1; i <= 5; i++) {
        char name[16];
        snprintf(name, sizeof(name), "Worker%d", i);
        xTaskCreate(worker_task, name, 4096, (void *)(uintptr_t)i, 5, NULL);
    }
}

#else
#define MAX_EVENTS 10
static SemaphoreHandle_t event_sem = NULL;

// Producer: Cứ 500 ms phát ra 1 sự kiện
void producer_task(void *pvParameters) {
    int event_id = 0;
    while (1) {
        event_id++;
        if (xSemaphoreGive(event_sem) == pdTRUE) {
            printf("[Producer] Phat su kien #%2d | So su kien tich luy: %u/%d\n",
                   event_id, (unsigned)uxSemaphoreGetCount(event_sem), MAX_EVENTS);
        } else {
            printf("[Producer] Bo dem su kien da DAY (%d/%d)!\n", MAX_EVENTS, MAX_EVENTS);
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

// Consumer: Xử lý chậm (1500 ms/lần) -> sẽ thấy Semaphore tích lũy tăng dần lên 10/10
void consumer_task(void *pvParameters) {
    int id = (int)(uintptr_t)pvParameters;
    while (1) {
        if (xSemaphoreTake(event_sem, portMAX_DELAY) == pdTRUE) {
            printf("  --> [Consumer %d] Xu ly 1 su kien (Con ton dong: %u)\n",
                   id, (unsigned)uxSemaphoreGetCount(event_sem));
            vTaskDelay(pdMS_TO_TICKS(1500));
        }
    }
}

void app_main(void) {
    // Khởi tạo: Tối đa 10 sự kiện, ban đầu 0
    event_sem = xSemaphoreCreateCounting(MAX_EVENTS, 0);
    configASSERT(event_sem != NULL);

    printf("[DAY11 - Mode 2] Producer (500ms) vs 2 Slow Consumers (1500ms)!\n");
    xTaskCreate(producer_task, "Producer",  4096, NULL, 6, NULL);
    xTaskCreate(consumer_task, "Consumer1", 4096, (void *)(uintptr_t)1, 5, NULL);
    xTaskCreate(consumer_task, "Consumer2", 4096, (void *)(uintptr_t)2, 5, NULL);
}
#endif