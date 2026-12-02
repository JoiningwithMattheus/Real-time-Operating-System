// FreeRTOS
#include <FreeRTOS.h>
#include <task.h>
#include <semphr.h>

// C
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>

// Pico SDK
#include "pico/stdlib.h"
#include "pico/rand.h"
#include "pico/stdio.h"
#include "pico/stdio_usb.h"

static uint32_t ticks_to_ms(TickType_t ticks) {
    return (uint32_t)(((uint64_t)ticks * 1000ULL) / (uint64_t)configTICK_RATE_HZ);
}

#define N 5

#define THINK_MS 150
#define PICK_GAP_MS 200
#define EAT_MS 100
#define STARTUP_DELAY_MS 100
#define STARTUP_STAGGER_MS 25
#define PHILOSOPHER_STACK_WORDS (configMINIMAL_STACK_SIZE * 2U)

// Deadlock avoidance modes
#define PHILO_MODE_ASYMMETRIC 1
#define PHILO_MODE_ROOM_LIMIT 2
#define PHILO_MODE_BACKOFF 3

#ifndef PHILO_MODE
#define PHILO_MODE PHILO_MODE_ASYMMETRIC
#endif

#define BACKOFF_TIMEOUT_MS 50
#define BACKOFF_DELAY_MIN_MS 50
#define BACKOFF_DELAY_RANGE_MS 150

#if (PHILO_MODE != PHILO_MODE_ASYMMETRIC) && \
    (PHILO_MODE != PHILO_MODE_ROOM_LIMIT) && \
    (PHILO_MODE != PHILO_MODE_BACKOFF)
#error Invalid PHILO_MODE selected.
#endif

static SemaphoreHandle_t forks[N];
#if PHILO_MODE == PHILO_MODE_ROOM_LIMIT
static SemaphoreHandle_t room_sem = NULL;
#endif

static uint32_t now_ms(void) {
    return ticks_to_ms(xTaskGetTickCount());
}

static void log_printf(const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
}

static const char *fork_side_name(int fork, int left) {
    return (fork == left) ? "left" : "right";
}

static TickType_t random_backoff_ticks(void) {
    uint32_t delay_ms = (get_rand_32() % BACKOFF_DELAY_RANGE_MS) + BACKOFF_DELAY_MIN_MS;
    return pdMS_TO_TICKS(delay_ms);
}

static void take_forks_blocking(int id, int left, int first, int second) {
    log_printf("[%6lu ms] Philosopher %d tries %s fork first.\n",
               (unsigned long)now_ms(), id, fork_side_name(first, left));
    xSemaphoreTake(forks[first], portMAX_DELAY);
    log_printf("[%6lu ms] Philosopher %d got %s fork first.\n",
               (unsigned long)now_ms(), id, fork_side_name(first, left));

    vTaskDelay(pdMS_TO_TICKS(PICK_GAP_MS));

    log_printf("[%6lu ms] Philosopher %d tries %s fork second.\n",
               (unsigned long)now_ms(), id, fork_side_name(second, left));
    xSemaphoreTake(forks[second], portMAX_DELAY);
    log_printf("[%6lu ms] Philosopher %d got %s fork second.\n",
               (unsigned long)now_ms(), id, fork_side_name(second, left));
}

static bool take_forks_backoff(int id, int left, int first, int second) {
    log_printf("[%6lu ms] Philosopher %d tries %s fork first.\n",
               (unsigned long)now_ms(), id, fork_side_name(first, left));

    if (xSemaphoreTake(forks[first], pdMS_TO_TICKS(BACKOFF_TIMEOUT_MS)) != pdPASS) {
        log_printf("[%6lu ms] Philosopher %d could not get first fork, backing off.\n",
                   (unsigned long)now_ms(), id);
        vTaskDelay(random_backoff_ticks());
        return false;
    }

    log_printf("[%6lu ms] Philosopher %d got %s fork first.\n",
               (unsigned long)now_ms(), id, fork_side_name(first, left));
    log_printf("[%6lu ms] Philosopher %d tries %s fork second.\n",
               (unsigned long)now_ms(), id, fork_side_name(second, left));

    if (xSemaphoreTake(forks[second], pdMS_TO_TICKS(BACKOFF_TIMEOUT_MS)) != pdPASS) {
        log_printf("[%6lu ms] Philosopher %d could not get second fork, releasing first and backing off.\n",
                   (unsigned long)now_ms(), id);
        xSemaphoreGive(forks[first]);
        vTaskDelay(random_backoff_ticks());
        return false;
    }

    log_printf("[%6lu ms] Philosopher %d got %s fork second.\n",
               (unsigned long)now_ms(), id, fork_side_name(second, left));
    return true;
}

static void release_forks(int id, int first, int second) {
    xSemaphoreGive(forks[second]);
    xSemaphoreGive(forks[first]);
    log_printf("[%6lu ms] Philosopher %d put down both forks.\n",
               (unsigned long)now_ms(), id);
}

void vPhilosopher(void *num) {
    int id = (int)(intptr_t)num;
    int left = id;
    int right = (id + 1) % N;
    int first = left;
    int second = right;

#if PHILO_MODE == PHILO_MODE_ASYMMETRIC
    if (id != 0) {
        first = right;
        second = left;
    }
#endif

    vTaskDelay(pdMS_TO_TICKS(STARTUP_DELAY_MS + (id * STARTUP_STAGGER_MS)));

    while (1) {
        log_printf("[%6lu ms] Philosopher %d is thinking...\n",
                   (unsigned long)now_ms(), id);
        vTaskDelay(pdMS_TO_TICKS(THINK_MS));

        log_printf("[%6lu ms] Philosopher %d is hungry...\n",
                   (unsigned long)now_ms(), id);

#if PHILO_MODE == PHILO_MODE_ROOM_LIMIT
        log_printf("[%6lu ms] Philosopher %d is waiting to enter the room.\n",
                   (unsigned long)now_ms(), id);
        xSemaphoreTake(room_sem, portMAX_DELAY);
        log_printf("[%6lu ms] Philosopher %d entered the room.\n",
                   (unsigned long)now_ms(), id);
#endif

#if PHILO_MODE == PHILO_MODE_BACKOFF
        if (!take_forks_backoff(id, left, first, second)) {
            continue;
        }
#else
        take_forks_blocking(id, left, first, second);
#endif

        log_printf("[%6lu ms] Philosopher %d is eating...\n",
                   (unsigned long)now_ms(), id);
        vTaskDelay(pdMS_TO_TICKS(EAT_MS));

        release_forks(id, first, second);

#if PHILO_MODE == PHILO_MODE_ROOM_LIMIT
        xSemaphoreGive(room_sem);
        log_printf("[%6lu ms] Philosopher %d left the room.\n",
                   (unsigned long)now_ms(), id);
#endif
    }
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char* pcTaskName) {
    panic("Stack overflow. Task: %s\n", pcTaskName);
}

void vApplicationMallocFailedHook() {
    panic("malloc failed\n");
}

int main() {
    stdio_init_all();

    sleep_ms(2000);
    for (uint32_t waited_ms = 0; !stdio_usb_connected() && waited_ms < 10000; waited_ms += 100) {
        sleep_ms(100);
    }

    log_printf("Starting Philosophers FreeRTOS Demo (N=%d)\n", N);
#if PHILO_MODE == PHILO_MODE_ASYMMETRIC
    log_printf("Mode: Asymmetric (one left-first, others right-first)\n");
#elif PHILO_MODE == PHILO_MODE_ROOM_LIMIT
    log_printf("Mode: Room limit (N-1 philosophers)\n");
#elif PHILO_MODE == PHILO_MODE_BACKOFF
    log_printf("Mode: Backoff (timeout + random delay)\n");
#endif

    for (int i = 0; i < N; i++) {
        forks[i] = xSemaphoreCreateMutex();
        if (forks[i] == NULL) {
            printf("Fork mutex creation FAILED at index %d\n", i);
            while (true) {
            }
        }
    }

#if PHILO_MODE == PHILO_MODE_ROOM_LIMIT
    room_sem = xSemaphoreCreateCounting(N - 1, N - 1);
    if (room_sem == NULL) {
        printf("Room semaphore creation FAILED!\n");
        while (true) {
        }
    }
#endif

    for (int i = 0; i < N; i++) {
        char task_name[configMAX_TASK_NAME_LEN];
        snprintf(task_name, sizeof(task_name), "P%d", i);
        if (xTaskCreate(vPhilosopher,
                        task_name,
                        PHILOSOPHER_STACK_WORDS,
                        (void *)(intptr_t)i,
                        1,
                        NULL) != pdPASS) {
            printf("Task creation FAILED for philosopher %d\n", i);
            while (true) {
            }
        }
    }

    vTaskStartScheduler();
    printf("Scheduler start FAILED or returned unexpectedly!\n");
    while (true) {
    }
}
