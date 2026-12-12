#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#define QUEUE_LENGTH 5

static QueueHandle_t num_queue = NULL;
static TaskHandle_t producer_handle = NULL;
static volatile bool producer_paused = false;

// Sinh số ngẫu nhiên mỗi 200 ms gửi vào Queue
// Nếu Queue đầy -> tự Suspend chính mình 
void producer_task(void *pvParameters) {
    while (1) {
        int num = rand() % 100; 

        if (xQueueSend(num_queue, &num, 0) == pdPASS) {
            printf("[Producer] Da gui so: %2d (Queue dang co: %u/%d)\n",
                   num, (unsigned)uxQueueMessagesWaiting(num_queue), QUEUE_LENGTH);
            vTaskDelay(pdMS_TO_TICKS(200));
        } else {
            printf("\n>>> [Producer] Queue DAY (%d/%d)! Tu tam dung (vTaskSuspend)...\n\n",
                   QUEUE_LENGTH, QUEUE_LENGTH);
            producer_paused = true;
            vTaskSuspend(NULL); 

            printf("\n<<< [Producer] Da duoc Consumer danh thuc (vTaskResume)!\n\n");
        }
    }
}

// Consumer - Đọc số mỗi 600 ms (chậm hơn để Queue kịp đầy),
// kiểm tra Chẵn/Lẻ và đánh thức Producer khi có chỗ trống
void consumer_task(void *pvParameters) {
    int value = 0;

    while (1) {
        if (xQueueReceive(num_queue, &value, pdMS_TO_TICKS(1000)) == pdPASS) {
            const char *loai = (value % 2 == 0) ? "CHAN (Even)" : "LE (Odd)";
            printf("[Consumer] Nhan so: %2d -> %-11s | Cho trong con lai: %u/%d\n",
                   value, loai, (unsigned)uxQueueSpacesAvailable(num_queue), QUEUE_LENGTH);

            if (producer_paused && uxQueueSpacesAvailable(num_queue) >= 3) {
                producer_paused = false;
                printf("+++ [Consumer] Da giai phong >= 3 cho trong -> Goi vTaskResume(Producer)!\n");
                vTaskResume(producer_handle);
            } else if (uxQueueSpacesAvailable(num_queue) == QUEUE_LENGTH) {
                vTaskResume(producer_handle);
            }
        } else {
            printf("[Consumer] Queue rong!\n");
        }

        vTaskDelay(pdMS_TO_TICKS(600));
    }
}

void monitor_task(void *pvParameters) {
    while (1) {
        UBaseType_t waiting = uxQueueMessagesWaiting(num_queue);
        printf("--- [Monitor ] So phan tu dang cho trong Queue: %u / %d ---\n",
               (unsigned)waiting, QUEUE_LENGTH);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void) {
    num_queue = xQueueCreate(QUEUE_LENGTH, sizeof(int));
    if (num_queue == NULL) {
        printf("Loi: Khong tao duoc Queue!\n");
        return;
    }

    xTaskCreate(producer_task, "Producer", 4096, NULL, 5, &producer_handle);
    xTaskCreate(consumer_task, "Consumer", 4096, NULL, 4, NULL);
    xTaskCreate(monitor_task,  "Monitor",  4096, NULL, 3, NULL);
}