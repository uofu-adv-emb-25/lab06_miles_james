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
#define PREEMPT_TASK_STACK_SIZE (configMINIMAL_STACK_SIZE)

#define MS(ms) pdMS_TO_TICKS(ms)

void preemptive_task_three(__unused void *params) 
{
    printf("Task three attempting to take semaphore\n");
    if (xSemaphoreTake(xSemaphore, (TickType_t) 10) == pdTRUE) 
    {
        printf("Task three successfully took semaphore\n");
        vTaskDelay(MS(200));
        xSemaphoreGive(xSemaphore);
        printf("Task three released semaphore\n");
    }
    else
    {
        printf("Task three failed to take semaphore\n");
    }

    while (1)
    {
        vTaskDelay(MS(1));
    }
}

void preemptive_task_two(__unused void *params) 
{
    printf("Task two taking up computing resources\n");
    vTaskDelay(MS(1));
    
    while(1)
    {
      __nop();
    }
}

void preemptive_task_one(__unused void *params) 
{
    printf("Task one attempting to take semaphore\n");
    if (xSemaphoreTake(xSemaphore, (TickType_t) 2000) == pdTRUE) 
    {
        printf("Task one successfully took semaphore\n");
    }
    else
    {
        printf("Task one failed to take semaphore\n");
    }

    while (1)
    {
        vTaskDelay(MS(1));
    }

}


void supervisor_task(__unused void *params) 
{
    // Start task 3 first so that it claims the semaphore
    xTaskCreate(preemptive_task_three, "Preempt3Thread",
                PREEMPT_TASK_STACK_SIZE, NULL, PREEMPT3_TASK_PRIORITY, NULL);
    
    vTaskDelay(MS(100));

    // Let task 1 block after attempting to claim semaphore
    xTaskCreate(preemptive_task_one, "Preempt1Thread",
                PREEMPT_TASK_STACK_SIZE, NULL, PREEMPT1_TASK_PRIORITY, NULL);

    vTaskDelay(MS(20));

    // Take processing resources from task 3, inducing priority inversion
    xTaskCreate(preemptive_task_two, "Preempt2Thread",
               PREEMPT_TASK_STACK_SIZE, NULL, PREEMPT2_TASK_PRIORITY, NULL);

               
    // Yield to other tasks
    while(1)
    {
        vTaskDelay(MS(1));
    }
}

int main( void )
{
    stdio_init_all();
    sleep_ms(5000);

    // xSemaphore = xSemaphoreCreateBinary();
    xSemaphore = xSemaphoreCreateMutex();

    if (xSemaphore)
    {
        printf("Created semaphore\n");
        // xSemaphoreGive(xSemaphore);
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
