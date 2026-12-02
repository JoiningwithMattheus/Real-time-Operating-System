// FreeRTOS
#include <FreeRTOS.h>
#include <task.h>

// C
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

// Pico SDK
#include "pico/stdlib.h"

volatile uint32_t delay_value_ms = 1000;

void vHelloTask(void* unused_arg) {
    const char* task_label = (const char*)unused_arg;
    if (task_label == NULL) {
        task_label = "HELLO_TASK";
    }

    printf("Starting Hello Task %s...\n", task_label);
    while (true) {
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "This is %s saying: Hello, world!\n", task_label);
        
        // Print character by character
        for (int i = 0; i < (int)sizeof(buffer) && buffer[i] != '\0'; i++) {
            printf("%c", buffer[i]);
        }

        vTaskDelay(delay_value_ms);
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

    printf("Starting Hello World FreeRTOS Demo...\n");

    const char* task1_name = "HELLO_TASK_1";
    const char* task2_name = "HELLO_TASK_2";
    BaseType_t result1 = xTaskCreate(vHelloTask, task1_name, 512, (void*)task1_name, 1, NULL);
    BaseType_t result2 = xTaskCreate(vHelloTask, task2_name, 512, (void*)task2_name, 1, NULL);

    if (result1 != pdPASS || result2 != pdPASS) {
        printf("Task creation FAILED!\n");
        while (1);
    } else {
        printf("Task creation SUCCESS!\n");
    }
    
    vTaskStartScheduler();

    while (true) {
        printf("Running main..\n");
        sleep_ms(2000);
    }
}
