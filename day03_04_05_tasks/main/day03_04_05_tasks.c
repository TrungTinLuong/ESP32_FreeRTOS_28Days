// Task 3

// #include <stdio.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"

// void task_unpinned(void *pvParameters) {
//     while (1) {
//         printf("[Unpinned Task] dang chay tren Core %d\n", (int)xPortGetCoreID());
//         vTaskDelay(pdMS_TO_TICKS(1000));
//     }
// }

// void task_pinned_core1(void *pvParameters) {
//     while (1) {
//         printf("[Pinned Task  ] dang chay tren Core %d\n", (int)xPortGetCoreID());
//         vTaskDelay(pdMS_TO_TICKS(1000));
//     }
// }

// void task_pinned_core0(void *pvParameters) {
//     while (1) {
//         printf("[Pinned Task  ] dang chay tren Core %d\n", (int)xPortGetCoreID());
//         vTaskDelay(pdMS_TO_TICKS(1000));
//     }
// }

// void app_main(void) {
//     printf("app_main dang chay tren Core %d\n", (int)xPortGetCoreID());

//     xTaskCreate(task_unpinned, "TaskUnpinned", 4096, NULL, 5, NULL);

//     xTaskCreatePinnedToCore(task_pinned_core0, "TaskCore0", 4096, NULL, 5, NULL, 0);
//     xTaskCreatePinnedToCore(task_pinned_core1, "TaskCore1", 4096, NULL, 5, NULL, 1);
// }




//Task 4

// #include <stdio.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "driver/gpio.h"

// #define LED_GPIO        GPIO_NUM_48   
// #define MANAGER_WAIT_MS 5000      

// TaskHandle_t blink_task_handle = NULL;

// void blink_task(void *pvParameters) {
//     gpio_reset_pin(LED_GPIO);
//     gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);

//     for (int blink = 1; blink <= 10; blink++) {
//         gpio_set_level(LED_GPIO, 1);
//         printf("[Blink Task] Lan chop thu %d (LED ON)\n", blink);
//         vTaskDelay(pdMS_TO_TICKS(500));

//         gpio_set_level(LED_GPIO, 0);
//         printf("[Blink Task] Lan chop thu %d (LED OFF)\n", blink);
//         vTaskDelay(pdMS_TO_TICKS(500));
//     }

//     printf("[Blink Task] Da chop du 10 lan -> Tu xoa chinh minh!\n");
//     blink_task_handle = NULL;   
//     vTaskDelete(NULL);          
// }

// void manager_task(void *pvParameters) {
//     printf("[Manager Task] Dang cho %d ms...\n", MANAGER_WAIT_MS);
//     vTaskDelay(pdMS_TO_TICKS(MANAGER_WAIT_MS));

//     if (blink_task_handle != NULL) {
//         printf("[Manager Task] Het %d ms, Blink Task van dang chay -> Tien hanh XOA Blink Task!\n", MANAGER_WAIT_MS);
//         vTaskDelete(blink_task_handle);
//         blink_task_handle = NULL;
//         gpio_set_level(LED_GPIO, 0);    
//     } else {
//         printf("[Manager Task] Blink Task da tu xoa truoc do roi!\n");
//     }

//     printf("[Manager Task] Hoan thanh nhiem vu -> Tu xoa!\n");
//     vTaskDelete(NULL);
// }

// void app_main(void) {
//     xTaskCreate(blink_task,   "BlinkTask",   4096, NULL, 5, &blink_task_handle);
//     xTaskCreate(manager_task, "ManagerTask", 4096, NULL, 4, NULL);
// }





// Task 5

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

TaskHandle_t low_task_handle  = NULL;
TaskHandle_t med_task_handle  = NULL;
TaskHandle_t high_task_handle = NULL;

void low_priority_task(void *pvParameter) {
    while (1) {
        printf("[LOW  | prio=%u] Dang chay (moi 1s)\n", (unsigned)uxTaskPriorityGet(NULL));
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void medium_priority_task(void *pvParameter) {
    while (1) {
        printf("[MED  | prio=%u] Dang chay (moi 500ms)\n", (unsigned)uxTaskPriorityGet(NULL));
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void high_priority_task(void *pvParameter) {
    for (int i = 1; i <= 5; i++) {
        printf("[HIGH | prio=%u] Lan chay uu tien %d/5\n", (unsigned)uxTaskPriorityGet(NULL), i);
        vTaskDelay(pdMS_TO_TICKS(500));
    }

    printf("\n>>> [HIGH] Da xong 5 lan! Tu ha uu tien tu 3 xuong 1 (thap nhat)...\n\n");
    vTaskPrioritySet(NULL, 1); 

    while (1) {
        printf("[HIGH | prio=%u] (Luc nay da thanh uu tien thap) van dang chay moi 2s\n",
               (unsigned)uxTaskPriorityGet(NULL));
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void app_main(void) {
    xTaskCreate(low_priority_task,    "LowTask",  4096, NULL, 1, &low_task_handle);
    xTaskCreate(medium_priority_task, "MedTask",  4096, NULL, 2, &med_task_handle);
    xTaskCreate(high_priority_task,   "HighTask", 4096, NULL, 3, &high_task_handle);
}