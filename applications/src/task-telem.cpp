// must be first
#include "stm32c0xx_hal.h"
#include "stm32c0xx_hal_uart.h"

#include "FreeRTOS.h"
#include "queue.h"

#include "task-telem.hpp"
#include "watchdog.hpp"

void vTaskTelemSender(void* params)
{
	auto* queue = static_cast<QueueHandle_t>(params);
	telemPacket pkt{};

	for (;;)
	{
		watchdog::checkIn(watchdog::Task::Telem);
		xQueueReceive(queue, &pkt, pdMS_TO_TICKS(watchdog::kCheckInPeriodMs));
	}
}
