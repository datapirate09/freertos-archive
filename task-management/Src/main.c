#include <stdint.h>
#include <stdio.h>

#include "logger.h"
#include "FreeRTOS.h"
#include "task.h"

TaskHandle_t ledTaskHandle, heartBeatTaskHandle, buttonTaskHandle;

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask; (void)pcTaskName;
    for(;;);
}

void vApplicationMallocFailedHook(void)
{
    for(;;);
}

void ledTask(void * pvParameters) {
	RCC->AHB1ENR |= (1U << 0);
	GPIOA->MODER &= ~(3U << 10);
	GPIOA->MODER |=  (1U << 10);
	for(;;) {
		GPIOA->ODR ^= (1U << 5);
		vTaskDelay(500);
	}
}

void heartBeatTask(void *pvParameters) {
    for (;;) {
        TickType_t tick = xTaskGetTickCount();
        printf("[tick %lu alive]\r\n", (unsigned long)tick);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void buttonTask(void *pvParameters) {
    RCC->AHB1ENR |= (1U << 2);
    GPIOC->MODER &= ~(3U << 26);

    uint8_t cur_state = 0;
    uint8_t exe = 0;

    for (;;) {
        uint8_t button_state = (GPIOC->IDR >> 13) & 1U;
        if (!button_state && exe == 0) {
            cur_state ^= (1U << 0);
            exe = 1; // since every 20 ms 1 button press might sustain accoss many executions so usingn this

            if (cur_state & 1U) {
                vTaskSuspend(ledTaskHandle);
            } else {
                vTaskResume(ledTaskHandle);
            }
        }


        if (button_state) {
            exe = 0;
        }
        vTaskDelay(20);
    }
}

int main(void)
{
	logger_init(LOGGER_DROP_WHEN_FULL);
	xTaskCreate(&loggerTask, "loggerTask", 1000, NULL, 1, NULL);
	xTaskCreate(ledTask, "led_task", 1000, NULL, 1, &ledTaskHandle);
	xTaskCreate(heartBeatTask, "heartbeat_task", 1000, NULL, 1, &heartBeatTaskHandle);
	xTaskCreate(buttonTask, "button_task", 1000, NULL, 1, &buttonTaskHandle);
	vTaskStartScheduler();

	for(;;);
}
