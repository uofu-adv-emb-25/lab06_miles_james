#include <stdio.h>
#include <pico/stdlib.h>
#include <stdint.h>
#include <unity.h>
#include "unity_config.h"
#include <FreeRTOS.h>
#include "task.h"


#define SUPERVISOR_TASK_PRIORITY   ( tskIDLE_PRIORITY + 3UL )
#define TASK_MEDIUM_PRIORITY      ( tskIDLE_PRIORITY + 2UL )
#define TASK_LOW_PRIORITY      ( tskIDLE_PRIORITY + 1UL )
#define TASK_STACK_SIZE     (configMINIMAL_STACK_SIZE)

#define MS(ms) pdMS_TO_TICKS(ms)

void busy_busy(void)
{
    for (int i = 0; ; i++);
}

void busy_yield(void)
{
    for (int i = 0; ; i++) {
        taskYIELD();
    }
}

void setUp(void) {}

void tearDown(void) {}

void test_busy_busy_equal_priority()
{
    TaskHandle_t task1, task2;
    xTaskCreate(busy_busy, "BusyBusyThread1",
            TASK_STACK_SIZE, NULL, TASK_MEDIUM_PRIORITY, &task1);
    xTaskCreate(busy_busy, "BusyBusyThread2",
            TASK_STACK_SIZE, NULL, TASK_MEDIUM_PRIORITY, &task2);
            
    vTaskDelay(MS(100));
    
    uint64_t t1 = ulTaskGetRunTimeCounter(task1);
    uint64_t t2 = ulTaskGetRunTimeCounter(task2);

    printf("Task 1 ran for %lu \n", task1);
    printf("Task 2 ran for %lu \n", task2);

    vTaskDelete(task1);
    vTaskDelete(task2);

}


void test_supervisor_task(void)
{
    while(1)
    {
        printf("Start tests\n");
        UNITY_BEGIN();
        RUN_TEST(test_busy_busy_equal_priority);
        sleep_ms(5000);
        UNITY_END();
    }
}

int main (void)
{
    stdio_init_all();
    sleep_ms(5000); // Give time for TTY to attach.
    xTaskCreate(test_supervisor_task, "SupervisorThread",
                TASK_STACK_SIZE, NULL, SUPERVISOR_TASK_PRIORITY, NULL);
    vTaskStartScheduler();

}
