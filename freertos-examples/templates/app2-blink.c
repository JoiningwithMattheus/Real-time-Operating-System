// FreeRTOS
#include <FreeRTOS.h>
#include <task.h>

// C
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

// Pico SDK
#include "pico/stdlib.h"

typedef struct {
    uint gpio;
    TickType_t delay_ticks;
    const char* task_name;
} BlinkTaskParams;

void vBlink(void* params_arg) {
    const BlinkTaskParams* params = (const BlinkTaskParams*)params_arg;
    bool state = false;

    while (true) {
        state = !state;
        gpio_put(params->gpio, state ? 1 : 0);
        printf("%s toggled GPIO %u -> %s\n",
               params->task_name,
               params->gpio,
               state ? "ON" : "OFF");
        vTaskDelay(params->delay_ticks);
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

    gpio_init(12);
    gpio_init(13);
    gpio_set_dir(12, GPIO_OUT);
    gpio_set_dir(13, GPIO_OUT);

    sleep_ms(2000);

    printf("Starting Blink FreeRTOS Demo...\n");

    static const BlinkTaskParams blink1 = {
        .gpio = 12,
        .delay_ticks = pdMS_TO_TICKS(1000),
        .task_name = "BLINK_1_TASK",
    };
    static const BlinkTaskParams blink2 = {
        .gpio = 13,
        .delay_ticks = pdMS_TO_TICKS(123),
        .task_name = "BLINK_2_TASK",
    };

    xTaskCreate(vBlink, blink1.task_name, 512, (void*)&blink1, 1, NULL);
    xTaskCreate(vBlink, blink2.task_name, 512, (void*)&blink2, 1, NULL);
    
    vTaskStartScheduler();

    while (true) {
        // Empty loop
    }
}
