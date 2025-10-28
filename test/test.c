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

void busy_busy(__unused void *params)
{
    for (volatile int i = 0; ; i++)
    {
        // busy work
    }
}

void busy_yield(__unused void *params)
{
    for (volatile int i = 0; ; i++) {
        taskYIELD();
    }
}

void run_test(TaskFunction_t t_func1, TaskFunction_t t_func2, uint64_t *t1, uint64_t *t2, BaseType_t t_priority1, BaseType_t t_priority2)
{
    xTaskGetTickCount();
    portGET_RUN_TIME_COUNTER_VALUE();

    TaskHandle_t task1, task2;
    xTaskCreate(t_func1, "Thread1",
            TASK_STACK_SIZE, NULL, t_priority1, &task1);
    xTaskCreate(t_func2, "Thread2",
            TASK_STACK_SIZE, NULL, t_priority2, &task2);

    vTaskDelay(MS(100));

    TaskStatus_t s1, s2;
    vTaskGetInfo(task1, &s1, pdTRUE, eInvalid);
    vTaskGetInfo(task2, &s2, pdTRUE, eInvalid);

    *t1 = s1.ulRunTimeCounter;
    *t2 = s2.ulRunTimeCounter;

    printf("Task 1 ran for %llu us\n", *t1);
    printf("Task 2 ran for %llu us\n", *t2);

    vTaskDelete(task1);
    vTaskDelete(task2);

}

void setUp(void) {}

void tearDown(void) {}

void test_busy_busy_equal_priority()
{

    uint64_t t1 = 0;
    uint64_t t2 = 0;
    run_test(busy_busy, busy_busy, &t1, &t2, TASK_LOW_PRIORITY, TASK_LOW_PRIORITY);
    double rt_ratio = (double)t1 / (double)t2;
    printf("Runtime ratio: %lf\n", rt_ratio);

    // Runtimes should be about equal
    TEST_ASSERT_TRUE(rt_ratio < 1.1);
}

void test_yield_yield_equal_priority()
{
    
    uint64_t t1 = 0;
    uint64_t t2 = 0;
    run_test(busy_yield, busy_yield, &t1, &t2, TASK_LOW_PRIORITY, TASK_LOW_PRIORITY);
    double rt_ratio = (double)t1 / (double)t2;
    printf("Runtime ratio: %lf\n", rt_ratio);

    // Runtimes should be about equal
    TEST_ASSERT_TRUE(rt_ratio < 1.1);
}

void test_busy_yield_equal_priority()
{
    
    uint64_t t1 = 0;
    uint64_t t2 = 0;
    run_test(busy_busy, busy_yield, &t1, &t2, TASK_LOW_PRIORITY, TASK_LOW_PRIORITY);
    double rt_ratio = (double)t1 / (double)t2;
    printf("Runtime ratio: %lf\n", rt_ratio);

    // Runtime of t1 should be much higher than t2
    TEST_ASSERT_TRUE(rt_ratio > 100);
}

void test_busy_busy_high_priority_first()
{
    
    uint64_t t1 = 0;
    uint64_t t2 = 0;
    run_test(busy_busy, busy_busy, &t1, &t2, TASK_MEDIUM_PRIORITY, TASK_LOW_PRIORITY);

    // t2 gets no runtime
    TEST_ASSERT_TRUE(t2 == 0);
}

void test_busy_busy_low_priority_first()
{
    
    uint64_t t1 = 0;
    uint64_t t2 = 0;
    run_test(busy_busy, busy_busy, &t1, &t2, TASK_LOW_PRIORITY, TASK_MEDIUM_PRIORITY);

    // t1 gets no runtime
    TEST_ASSERT_TRUE(t1 == 0);
}

void test_yield_yield_high_priority_first()
{
    
    uint64_t t1 = 0;
    uint64_t t2 = 0;
    run_test(busy_yield, busy_yield, &t1, &t2, TASK_MEDIUM_PRIORITY, TASK_LOW_PRIORITY);

    // t2 gets no runtime
    TEST_ASSERT_TRUE(t2 == 0);
}

void test_yield_yield_low_priority_first()
{
    
    uint64_t t1 = 0;
    uint64_t t2 = 0;
    run_test(busy_yield, busy_yield, &t1, &t2, TASK_LOW_PRIORITY, TASK_MEDIUM_PRIORITY);

    // t1 gets no runtime
    TEST_ASSERT_TRUE(t1 == 0);
}


void test_supervisor_task(__unused void *params)
{
    while(1)
    {
        printf("Start tests\n");
        UNITY_BEGIN();
        RUN_TEST(test_busy_busy_equal_priority);
        RUN_TEST(test_yield_yield_equal_priority);
        RUN_TEST(test_busy_yield_equal_priority);
        RUN_TEST(test_busy_busy_high_priority_first);
        RUN_TEST(test_busy_busy_low_priority_first);
        RUN_TEST(test_yield_yield_high_priority_first);
        RUN_TEST(test_yield_yield_low_priority_first);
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
