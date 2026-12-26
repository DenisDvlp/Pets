#include <stdio.h>
#include <pico/stdlib.h>
#include <FreeRTOS.h>
#include <task.h>

void vTaskCode(void *pvParameters)
{
    for (;;)
    {
        printf("Size ptr: %zu\n", sizeof(int *));
        printf("Size int: %zu\n", sizeof(int));
        printf("Size short: %zu\n", sizeof(short));
        printf("Size char: %zu\n", sizeof(char));
        printf("Size float: %zu\n", sizeof(float));
        printf("Size double: %zu\n", sizeof(double));
        printf("Size long: %zu\n", sizeof(long));
        printf("Size long long: %zu\n", sizeof(long long));
        printf("Size long double: %zu\n", sizeof(long double));
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

int main()
{
    stdio_init_all();

    xTaskCreate( vTaskCode,
        "NAME",
        1024,
        NULL,
        1,
        NULL );

    vTaskStartScheduler();
}
