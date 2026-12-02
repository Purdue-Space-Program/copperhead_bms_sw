#include "task-command.hpp"

#include "watchdog.hpp"

#include "task.h"

void vTaskCommandRead([[maybe_unused]] void* params)
{
	for (;;)
	{
		watchdog::checkIn(watchdog::Task::Command);
		vTaskDelay(pdMS_TO_TICKS(watchdog::kCheckInPeriodMs));
	}
}
