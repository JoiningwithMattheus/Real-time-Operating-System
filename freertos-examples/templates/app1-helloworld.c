// FreeRTOS
#include <FreeRTOS.h>
#include <task.h>
#include <semphr.h>

// C
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>

// Pico SDK
#include "pico/stdlib.h"

volatile uint32_t delay_value_ms = 1000;

static TaskHandle_t g_hello1_handle = NULL;
static TaskHandle_t g_hello2_handle = NULL;
static SemaphoreHandle_t g_print_mutex = NULL;

static uint32_t ticks_to_ms(TickType_t ticks) {
    return (uint32_t)(((uint64_t)ticks * 1000ULL) / (uint64_t)configTICK_RATE_HZ);
}

static void log_printf(const char* tag, const char* fmt, ...) {
    if (g_print_mutex != NULL) {
        xSemaphoreTake(g_print_mutex, portMAX_DELAY);
    }

    printf("[%6lu ms] %s ", (unsigned long)ticks_to_ms(xTaskGetTickCount()), tag);
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    printf("\n");

    if (g_print_mutex != NULL) {
        xSemaphoreGive(g_print_mutex);
    }
}

void vHelloTask(void* unused_arg) {
    const char* task_label = (const char*)unused_arg;
    if (task_label == NULL) {
        task_label = "HELLO_TASK";
    }

    log_printf("[HELLO]", "Starting task %s", task_label);
    while (true) {
        log_printf("[HELLO]", "This is %s saying: Hello, world!", task_label);

        vTaskDelay(pdMS_TO_TICKS(delay_value_ms));
    }
}

void vDeleteAfterDelayTask(void* target_handle_arg) {
    TaskHandle_t target = (TaskHandle_t)target_handle_arg;
    log_printf("[DELETE]", "Will delete a hello task after 20 seconds...");
    vTaskDelay(pdMS_TO_TICKS(20000));
    if (target != NULL) {
        log_printf("[DELETE]", "Deleting target task now.");
        vTaskDelete(target);
    } else {
        log_printf("[DELETE]", "Target task handle is NULL. Nothing to delete.");
    }
    vTaskDelete(NULL);
}

void vOneShotTask(void* unused_arg) {
    (void)unused_arg;
    log_printf("[ONESHOT]", "Will print after 10 seconds and self-delete...");
    vTaskDelay(pdMS_TO_TICKS(10000));
    log_printf("[ONESHOT]", "10 seconds elapsed. Self-deleting now.");
    vTaskDelete(NULL);
}

void vSuspendResumeTask(void* target_handle_arg) {
    TaskHandle_t target = (TaskHandle_t)target_handle_arg;
    log_printf("[SUSPEND]", "Will suspend a task for 5 seconds...");
    vTaskDelay(pdMS_TO_TICKS(5000));
    if (target != NULL) {
        log_printf("[SUSPEND]", "Suspending target task now.");
        vTaskSuspend(target);
        vTaskDelay(pdMS_TO_TICKS(5000));
        log_printf("[SUSPEND]", "Resuming target task now.");
        vTaskResume(target);
    } else {
        log_printf("[SUSPEND]", "Target task handle is NULL. Cannot suspend.");
    }
    vTaskDelete(NULL);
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

    g_print_mutex = xSemaphoreCreateMutex();
    log_printf("[MAIN]", "Starting Hello World FreeRTOS Demo...");

    const char* task1_name = "HELLO_TASK_1";
    const char* task2_name = "HELLO_TASK_2";
    BaseType_t result1 = xTaskCreate(vHelloTask, task1_name, 512, (void*)task1_name, 1, &g_hello1_handle);
    BaseType_t result2 = xTaskCreate(vHelloTask, task2_name, 512, (void*)task2_name, 1, &g_hello2_handle);

    if (result1 != pdPASS || result2 != pdPASS) {
        log_printf("[MAIN]", "Task creation FAILED!");
        while (1);
    } else {
        log_printf("[MAIN]", "Task creation SUCCESS!");
    }

    xTaskCreate(vDeleteAfterDelayTask, "DELETE_TASK", 512, (void*)g_hello1_handle, 1, NULL);
    xTaskCreate(vOneShotTask, "ONESHOT_TASK", 512, NULL, 1, NULL);
    xTaskCreate(vSuspendResumeTask, "SUSPEND_TASK", 512, (void*)g_hello2_handle, 1, NULL);
    
    vTaskStartScheduler();

    while (true) {
        log_printf("[MAIN]", "Running main..");
        sleep_ms(2000);
    }
}
