#include <stdint.h>
#include <stdio.h>

#include "logger.h"
#include "FreeRTOS.h"
#include "task.h"

typedef enum {
	STOP_LED = 1
} notification_event_t;

TaskHandle_t ledTaskHandle, buttonTaskHandle;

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
	uint32_t notification_val = 0;
	RCC->AHB1ENR |= (1U << 0);
	GPIOA->MODER &= ~(3U << 10);
	GPIOA->MODER |=  (1U << 10);
	for(;;) {
		if (xTaskNotifyWait(0, 0xFFFFFFFF, &notification_val, 250) == pdTRUE) {
			if (notification_val == STOP_LED) {
				printf("LED task deleted successfully \r\n");
				vTaskDelete(NULL);
			}
		}
		else {
			GPIOA->ODR ^= (1U << 5);
		}
	}
}


void buttonTask(void *pvParameters) {
    RCC->AHB1ENR |= (1U << 2);
    GPIOC->MODER &= ~(3U << 26);
    uint8_t cur = 0;

    for (;;) {
        uint8_t button_state = (GPIOC->IDR >> 13) & 1U;
        if (!button_state && cur == 0) {
        	printf("Button press detected. Notification sent. \r\n");
        	xTaskNotify(ledTaskHandle, STOP_LED, eSetValueWithOverwrite);
        	cur = 1;
        }
        if (button_state) cur = 0;

        vTaskDelay(10);
    }
}

int main(void)
{
	logger_init(LOGGER_DROP_WHEN_FULL);
	xTaskCreate(&loggerTask, "loggerTask", 1000, NULL, 1, NULL);
	xTaskCreate(ledTask, "led_task", 1000, NULL, 1, &ledTaskHandle);
	xTaskCreate(buttonTask, "button_task", 1000, NULL, 1, &buttonTaskHandle);
	printf("Tasks created successfully \r\n");
	vTaskStartScheduler();

	for(;;);
}
