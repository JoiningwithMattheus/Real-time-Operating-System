// FreeRTOS
#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>
#include <semphr.h>

// C
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

// Pico SDK
#include "pico/stdlib.h"

typedef struct {
    const char* sender;
    uint32_t count;
} QueueMessage;

static QueueHandle_t g_queue = NULL;
static SemaphoreHandle_t g_button_sem = NULL;
static TaskHandle_t g_button_notify_task = NULL;

// Button configuration (active-low with pull-up)
#define BUTTON_GPIO 14
#define BUTTON_EVENTS GPIO_IRQ_EDGE_FALL

static void vButtonIrqHandler(uint gpio, uint32_t events) {
    (void)events;
    if (gpio != BUTTON_GPIO) {
        return;
    }

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    if (g_button_sem != NULL) {
        xSemaphoreGiveFromISR(g_button_sem, &xHigherPriorityTaskWoken);
    }
    if (g_button_notify_task != NULL) {
        vTaskNotifyGiveFromISR(g_button_notify_task, &xHigherPriorityTaskWoken);
    }
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void vSenderTask(void* sender_name_arg) {
    const char* sender_name = (const char*)sender_name_arg;
    QueueMessage msg = {0};
    TickType_t last_wake = xTaskGetTickCount();

    msg.sender = sender_name;
    msg.count = 0;

    while (true) {
        msg.count++;
        if (g_queue != NULL) {
            xQueueSend(g_queue, &msg, portMAX_DELAY);
        }
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1000));
    }
}

void vReceiverTask(void* unused_arg) {
    (void)unused_arg;
    QueueMessage msg;

    while (true) {
        if (g_queue != NULL && xQueueReceive(g_queue, &msg, portMAX_DELAY) == pdPASS) {
            printf("Received from %s: message #%lu\n", msg.sender, (unsigned long)msg.count);
        }
    }
}

void vButtonSemaphoreTask(void* unused_arg) {
    (void)unused_arg;
    while (true) {
        if (g_button_sem != NULL && xSemaphoreTake(g_button_sem, portMAX_DELAY) == pdPASS) {
            printf("[SEM ] The button was pressed!\n");
        }
    }
}

void vButtonNotifyTask(void* unused_arg) {
    (void)unused_arg;
    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        printf("[NTFY] The button was pressed!\n");
    }
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char* pcTaskName) {
    panic("Stack overflow. Task: %s\n", pcTaskName);
}

void vApplicationMallocFailedHook() {
    panic("malloc failed");
}

int main() {

    stdio_init_all();

    sleep_ms(2000);

    printf("Starting Queue FreeRTOS Demo...\n");

    g_queue = xQueueCreate(8, sizeof(QueueMessage));
    if (g_queue == NULL) {
        printf("Queue creation FAILED!\n");
        while (1);
    }

    xTaskCreate(vSenderTask, "SENDER_TASK_1", 512, (void*)"SENDER_1", 1, NULL);
    xTaskCreate(vSenderTask, "SENDER_TASK_2", 512, (void*)"SENDER_2", 1, NULL);
    xTaskCreate(vReceiverTask, "RECEIVER_TASK", 512, NULL, 1, NULL);

    g_button_sem = xSemaphoreCreateBinary();
    if (g_button_sem == NULL) {
        printf("Button semaphore creation FAILED!\n");
        while (1);
    }
    xTaskCreate(vButtonSemaphoreTask, "BTN_SEM_TASK", 512, NULL, 1, NULL);
    xTaskCreate(vButtonNotifyTask, "BTN_NTFY_TASK", 512, NULL, 1, &g_button_notify_task);

    gpio_init(BUTTON_GPIO);
    gpio_set_dir(BUTTON_GPIO, GPIO_IN);
    gpio_pull_up(BUTTON_GPIO);
    gpio_set_irq_enabled_with_callback(BUTTON_GPIO, BUTTON_EVENTS, true, &vButtonIrqHandler);

    vTaskStartScheduler();

    while (true) {
        // Empty loop
    }
}
