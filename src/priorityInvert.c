#include <stdio.h>

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/cyw43_arch.h"


SemaphoreHandle_t xSemaphore;

#define SUPERVISOR_TASK_PRIORITY   ( tskIDLE_PRIORITY + 4UL )
#define PREEMPT1_TASK_PRIORITY     ( tskIDLE_PRIORITY + 3UL )
#define PREEMPT2_TASK_PRIORITY     ( tskIDLE_PRIORITY + 2UL )
#define PREEMPT3_TASK_PRIORITY     ( tskIDLE_PRIORITY + 1UL )
#define SUPERVISOR_TASK_STACK_SIZE configMINIMAL_STACK_SIZE
#define PREEMPT_TASK_STACK_SIZE configMINIMAL_STACK_SIZE


void preemptive_task_three(__unused void *params) 
{
    // printf("Task three attempting to take semaphore\n");
    // if (xSemaphoreTake(xSemaphore, (TickType_t) 0) == pdTRUE) {
    //     printf("Task three successfully took semaphore\n");
    //     for (int i = 0; i < 10000; i++) {
    //         int currentTick = xTaskGetTickCount() * (1/configTICK_RATE_HZ) * 1000;
    //         printf("It is now %d and I'm on task three\n", currentTick);
    //     }  
    // }
    // else
    // {
    //     printf("Task three failed to take semaphore\n");
    // }
    if (xSemaphoreTake(xSemaphore, (TickType_t) 10) == pdTRUE) {
        int currentTick = xTaskGetTickCount() * (1/configTICK_RATE_HZ) * 1000;
        printf("It is now %d and I'm on task two\n", currentTick);
        xSemaphoreGive(xSemaphore);
    }  
    while (1)
    {
        vTaskDelay(1);
    }
}

void preemptive_task_two(__unused void *params) 
{
    printf("Task two taking up computing resources\n");
    while(1)
    {
        int currentTick = xTaskGetTickCount() * (1/configTICK_RATE_HZ) * 1000;
        printf("It is now %d and I'm on task two\n", currentTick);
    }
}

void preemptive_task_one(__unused void *params) 
{
    printf("Task one attempting to take semaphore\n");
    if (xSemaphoreTake(xSemaphore, (TickType_t) 100) == pdTRUE) 
    {
        printf("Task two successfully took semaphore\n");
        for (int i = 0; i < 100; i++) 
        {
            int currentTick = xTaskGetTickCount() * (1/configTICK_RATE_HZ) * 1000;
            printf("It is now %d and I'm on task one\n", currentTick);
        } 
    }
    else
    {
        printf("Task one failed to take semaphore\n");
    }
    while (1)
    {
        vTaskDelay(1);
    }

}


void supervisor_task(__unused void *params) 
{
    printf("Began supervisor task!");
    // Start task 3 first so that it claims the semaphore
    xTaskCreate(preemptive_task_three, "Preempt3Thread",
                PREEMPT_TASK_STACK_SIZE, NULL, PREEMPT3_TASK_PRIORITY, NULL);
    
    printf("Created task three!");

    vTaskDelay(500 / portTICK_PERIOD_MS);

    // Take processing resources from task 3, inducing priority inversion
    //xTaskCreate(preemptive_task_two, "Preempt2Thread",
    //            PREEMPT_TASK_STACK_SIZE, NULL, PREEMPT2_TASK_PRIORITY, NULL);

    // Let task 1 block after attempting to claim semaphore
    xTaskCreate(preemptive_task_one, "Preempt1Thread",
                PREEMPT_TASK_STACK_SIZE, NULL, PREEMPT1_TASK_PRIORITY, NULL);

    while(1)
    {
        taskYIELD();
    }
}

int main( void )
{
    stdio_init_all();
    sleep_ms(5000);

    xSemaphore = xSemaphoreCreateBinary();
    if (xSemaphore)
    {
        printf("Created semaphore\n");
    }
    else
    {
        printf("Failed to create semaphore\n");
        return 0;
    }
    const char *rtos_name;
    rtos_name = "FreeRTOS";
    TaskHandle_t task;
    xTaskCreate(supervisor_task, "SupervisorThread",
                SUPERVISOR_TASK_STACK_SIZE, NULL, SUPERVISOR_TASK_PRIORITY, &task);
    vTaskStartScheduler();
    return 0;
}
