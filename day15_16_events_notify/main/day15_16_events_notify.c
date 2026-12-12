// Task 15

// #include <stdio.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/event_groups.h"

// //   1 = Chờ BẤT KỲ 2 trong 3 Task hoàn thành (xong ở giây thứ 4)
// //   2 = Chờ TẤT CẢ 3 Task hoàn thành - pdTRUE (xong ở giây thứ 6)
// //   3 = Chỉ cần 1 Task bất kỳ xong - pdFALSE (xong ở giây thứ 2)
// #define WAIT_MODE 1

// #define BIT_TASK_A (1 << 0)
// #define BIT_TASK_B (1 << 1)
// #define BIT_TASK_C (1 << 2)
// #define ALL_BITS   (BIT_TASK_A | BIT_TASK_B | BIT_TASK_C)

// static EventGroupHandle_t sync_evt = NULL;

// static int count_set_bits(EventBits_t bits) {
//     int count = 0;
//     if (bits & BIT_TASK_A) count++;
//     if (bits & BIT_TASK_B) count++;
//     if (bits & BIT_TASK_C) count++;
//     return count;
// }

// void taskA(void *pv) {
//     vTaskDelay(pdMS_TO_TICKS(2000));
//     printf("[Task A] Hoan thanh sau 2 giay -> Bat co BIT_TASK_A\n");
//     xEventGroupSetBits(sync_evt, BIT_TASK_A);
//     vTaskDelete(NULL);
// }

// void taskB(void *pv) {
//     vTaskDelay(pdMS_TO_TICKS(4000));
//     printf("[Task B] Hoan thanh sau 4 giay -> Bat co BIT_TASK_B\n");
//     xEventGroupSetBits(sync_evt, BIT_TASK_B);
//     vTaskDelete(NULL);
// }

// void taskC(void *pv) {
//     vTaskDelay(pdMS_TO_TICKS(6000));
//     printf("[Task C] Hoan thanh sau 6 giay -> Bat co BIT_TASK_C\n");
//     xEventGroupSetBits(sync_evt, BIT_TASK_C);
//     vTaskDelete(NULL);
// }

// void coordinator_task(void *pv) {
// #if (WAIT_MODE == 1)
//     printf("[Coordinator] CHE DO 1: Cho BAT KY 2 trong 3 Task hoan thanh...\n");
//     EventBits_t done = 0;

//     // Mỗi vòng chỉ ngủ chờ các bit CÒN LẠI
//     while (count_set_bits(done) < 2) {
//         EventBits_t remaining = ALL_BITS & ~done;
//         xEventGroupWaitBits(sync_evt, remaining, pdFALSE, pdFALSE, portMAX_DELAY);
//         done = xEventGroupGetBits(sync_evt) & ALL_BITS;
//         printf("[Coordinator] Tien do: %d/3 Task xong (A=%d, B=%d, C=%d)\n",
//                count_set_bits(done),
//                (done & BIT_TASK_A) ? 1 : 0,
//                (done & BIT_TASK_B) ? 1 : 0,
//                (done & BIT_TASK_C) ? 1 : 0);
//     }
//     printf(">>> [Coordinator] Du 2/3 Task hoan thanh! Tiep tuc he thong (khong can cho Task C)!\n");

// #elif (WAIT_MODE == 2)
//     printf("[Coordinator] CHE DO 2 (xWaitForAllBits = pdTRUE): Cho CA 3 Task...\n");
//     EventBits_t bits = xEventGroupWaitBits(sync_evt, ALL_BITS, pdTRUE, pdTRUE, portMAX_DELAY);
//     if ((bits & ALL_BITS) == ALL_BITS) {
//         printf(">>> [Coordinator] Ca 3 Task (A, B, C) da xong! Tiep tuc he thong!\n");
//     }

// #else
//     printf("[Coordinator] CHE DO 3 (xWaitForAllBits = pdFALSE): Chi can 1 Task xong...\n");
//     EventBits_t bits = xEventGroupWaitBits(sync_evt, ALL_BITS, pdTRUE, pdFALSE, portMAX_DELAY);
//     printf(">>> [Coordinator] Da co Task xong (bits=0x%02x)! Tiep tuc ngay!\n", (unsigned)bits);
// #endif

//     vTaskDelete(NULL);
// }

// void app_main(void) {
//     sync_evt = xEventGroupCreate();
//     configASSERT(sync_evt != NULL);

//     xTaskCreate(taskA,            "TaskA",       4096, NULL, 5, NULL);
//     xTaskCreate(taskB,            "TaskB",       4096, NULL, 5, NULL);
//     xTaskCreate(taskC,            "TaskC",       4096, NULL, 5, NULL);
//     xTaskCreate(coordinator_task, "Coordinator", 4096, NULL, 6, NULL);
// }



// Task 16

#include <stdio.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

#define BUTTON_GPIO    GPIO_NUM_8   
#define LED_GPIO       GPIO_NUM_48  
#define DEBOUNCE_TICKS pdMS_TO_TICKS(250)

static TaskHandle_t button_task_handle = NULL;
static volatile TickType_t last_isr_tick = 0;

// Ngắt nút bấm SW1 -> gửi trực tiếp Task Notification tới button_task
static void IRAM_ATTR button_isr_handler(void *arg) {
    TickType_t now = xTaskGetTickCountFromISR();
    if ((now - last_isr_tick) < DEBOUNCE_TICKS) {
        return;
    }
    last_isr_tick = now;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    // Cộng +1 thông báo trực tiếp cho ButtonTask 
    vTaskNotifyGiveFromISR(button_task_handle, &xHigherPriorityTaskWoken);

    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

// Task nhận thông báo và đếm tổng số lần
void button_task(void *pvParameter) {
    uint32_t total_presses = 0;
    int led_state = 0;

    while (1) {
        // pdTRUE: lấy xong toàn bộ số thông báo đang chờ rồi reset bộ đếm về 0
        uint32_t n = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        total_presses += n;
        led_state = !led_state;
        gpio_set_level(LED_GPIO, led_state);

        printf("[ButtonTask] Nhan duoc %u thong bao moi -> Tong cong da bam: %u lan (LED=%d)\n",
               (unsigned)n, (unsigned)total_presses, led_state);
    }
}

void simulator_task(void *pvParameter) {
    vTaskDelay(pdMS_TO_TICKS(2000)); // Đợi 2s sau khi khởi động mới bắt đầu giả lập

    while (1) {
        printf("[Simulator ] Gia lap bam 1 lan bang xTaskNotify(eIncrement)...\n");
        xTaskNotify(button_task_handle, 0, eIncrement);
        vTaskDelay(pdMS_TO_TICKS(3000));

        printf("[Simulator ] Gia lap bam LIEN TIEP 3 lan (burst)...\n");
        for (int i = 0; i < 3; i++) {
            xTaskNotify(button_task_handle, 0, eIncrement);
        }
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}

void app_main(void) {
    gpio_reset_pin(LED_GPIO);
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_GPIO, 0);

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf));

    // Tạo ButtonTask trước và LƯU HANDLE lại 
    xTaskCreate(button_task, "ButtonTask", 4096, NULL, 10, &button_task_handle);

    // Tạo SimulatorTask (ưu tiên 11 cao hơn 10 để chạy xong trọn vòng lặp 3 lần trước khi ButtonTask đọc -> thấy được gộp n=3!)
    xTaskCreate(simulator_task, "SimulatorTask", 4096, NULL, 11, NULL);

    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(BUTTON_GPIO, button_isr_handler, NULL));

    printf("[DAY16] San sang! Bam nut SW1 (GPIO 8) bat ky luc nao hoac xem Simulator chay...\n");
}

