#include "logger.h"
#include "ring_buffer.h"
#include <stddef.h>
#include "FreeRTOS.h"
#include "task.h"

static struct usart_config logger_config = {
		.baud_rate = BAUD_RATE_115200,
		.word_size = USART_DATA_BITS_8,
		.stop_bits = USART_STOP_BITS_1,
};

static usart_instance_t logger_instance = USART_INSTANCE_2;
static USART_TypeDef* logger_handle;

static logger_action_t log_action;
static uint32_t log_dropped_count = 0;

void loggerTask(void *pvParameters)
{
    (void)pvParameters;
    for (;;) {
        usart_logger_transmit_data(logger_handle);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void logger_init(logger_action_t action) {
	log_action = action;
	usart_init(logger_instance);
	logger_handle = usart_get_handle(logger_instance);
	usart_set_config(&logger_config, logger_handle);
	buffer_init();
}

int _write(int file, char *ptr, int len) {
	if (logger_handle == NULL) {return len;}
	(void)file;
	write_data_status_t status = 1;
	status = write_data(ptr, (uint16_t)len);
	if (status != WRITE_SUCCESS) {
		log_dropped_count++;
		return len;
	}
    return len;
}

uint32_t get_dropped_messages(void) {
	return log_dropped_count;
}
