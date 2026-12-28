#include <stdio.h>
#include <pico/stdlib.h>
#include <FreeRTOS.h>
#include <task.h>

#include "Display.hpp"

void task1(void *pvParameters)
{
    while(true)
    {
        printf("Task 1\n");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void task2(void *pvParameters)
{
    while(true)
    {
        printf("Task 2\n");
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

TaskHandle_t task1Handle;
TaskHandle_t task2Handle;

int main()
{
    stdio_init_all();

    Display d;
    d.init();

    xTaskCreate(task1,
        "Task 1",
        1024,
        NULL,
        0,
        &task1Handle);

    xTaskCreate(task2,
        "Task 2",
        1024,
        NULL,
        0,
        &task2Handle);

    vTaskStartScheduler();
}
