#include "watchdog.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>

#include "FreeRTOS.h"
#include "task.h"

#include "fault.hpp"

namespace watchdog
{

namespace
{

IWDG_HandleTypeDef iwdgHandle{};

volatile uint32_t lastCheckInTick[static_cast<size_t>(Task::Count)] = {};

} // namespace

void start()
{
	__HAL_RCC_DBGMCU_CLK_ENABLE();
	__HAL_DBGMCU_FREEZE_IWDG();

	iwdgHandle.Instance = IWDG;
	iwdgHandle.Init.Prescaler = kIwdgPrescaler;
	iwdgHandle.Init.Reload = kIwdgReload;
	iwdgHandle.Init.Window = IWDG_WINDOW_DISABLE;
	if (HAL_IWDG_Init(&iwdgHandle) != HAL_OK)
	{
		fault::raise(fault::Reason::BringUpFailed, static_cast<uint32_t>(fault::BringUpStep::Iwdg));
	}
}

void kick()
{
	static_cast<void>(HAL_IWDG_Refresh(&iwdgHandle));
}

void checkIn(Task task)
{
	lastCheckInTick[static_cast<size_t>(task)] = xTaskGetTickCount();
}

void serviceIfAllAlive()
{
	const TickType_t now = xTaskGetTickCount();
	const bool allAlive = std::all_of(std::begin(lastCheckInTick), std::end(lastCheckInTick), [now](uint32_t tick) {
		return static_cast<uint32_t>(now - tick) <= pdMS_TO_TICKS(kCheckInDeadlineMs);
	});
	if (allAlive)
	{
		kick();
	}
}

} // namespace watchdog
