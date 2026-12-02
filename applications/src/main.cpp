#include "board.hpp"
#include "fault.hpp"
#include "watchdog.hpp"
// freeRTOS includes
#include "FreeRTOS.h"
#include "portmacro.h"
#include "projdefs.h"
#include "task.h"
// task includes
#include "constants.hpp"
#include "task-fsm.hpp"

#define BOARD_ID 0 // valid ids: 0-3

static StackType_t fsmStack[kFsmStackWords];
static StaticTask_t fsmTcb;

int main(void)
{
	fault::captureBootReport();

	if (HAL_Init() != HAL_OK)
	{
		fault::raise(fault::Reason::BringUpFailed, static_cast<uint32_t>(fault::BringUpStep::Timebase));
	}

	watchdog::start();

	board::clockInit();
	watchdog::kick();
	board::gpioInit();
	watchdog::kick();
	board::spi1Init();
	watchdog::kick();
	board::adc1Init();
	watchdog::kick();

	fault::checkOptionBytes();

	xTaskCreateStatic(vTaskFSM, "FSM Manager", kFsmStackWords, nullptr, vTaskFSMPriority, fsmStack, &fsmTcb);

	vTaskStartScheduler(); // starts scheduler

	// busy loop, don't put anything in here
	for (;;)
	{
	}
}
