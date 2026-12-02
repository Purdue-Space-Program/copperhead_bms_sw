// rtos and std headers
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include <optional>

// our custom headers
#include "bench.hpp"
#include "constants.hpp"
#include "driver-bus.hpp"
#include "task-command.hpp"
#include "task-fsm.hpp" //this is where states are defined
#include "task-telem.hpp"
#include "watchdog.hpp"

static StackType_t telemStack[kTelemStackWords];
static StaticTask_t telemTcb;
static StackType_t commandStack[kCommandStackWords];
static StaticTask_t commandTcb;

static uint8_t redlineVoltageStorage[REDLINE_QUEUE_SIZE * sizeof(double)];
static StaticQueue_t redlineVoltageQueueBuffer;
static uint8_t redlineCurrentStorage[REDLINE_QUEUE_SIZE * sizeof(double)];
static StaticQueue_t redlineCurrentQueueBuffer;
static uint8_t telemStorage[TELEM_QUEUE_SIZE * sizeof(telemPacket)];
static StaticQueue_t telemQueueBuffer;
static uint8_t commandStorage[COMMAND_QUEUE_SIZE * sizeof(commandPacket)];
static StaticQueue_t commandQueueBuffer;

// the routines we run in each state
void faultRoutine(void);
void safeRoutine(void);
void armRoutine(void);
void chargeRoutine(void);
void dischargeRoutine(void);

// functions to help determine the next state
std::optional<commandPacket> dequeueCommand(QueueHandle_t commandQueue);
bool redlineCheck(QueueHandle_t voltageQueue, QueueHandle_t currentQueue);

// the fsm task
void vTaskFSM(void* parameters)
{
	static state currentState = SAFE; // init to safe
	[[maybe_unused]] static state nextState;

	QueueHandle_t redlineVoltageQueue =
	    xQueueCreateStatic(REDLINE_QUEUE_SIZE, sizeof(double), redlineVoltageStorage, &redlineVoltageQueueBuffer);
	QueueHandle_t redlineCurrentQueue =
	    xQueueCreateStatic(REDLINE_QUEUE_SIZE, sizeof(double), redlineCurrentStorage, &redlineCurrentQueueBuffer);

	QueueHandle_t telemQueue = xQueueCreateStatic(TELEM_QUEUE_SIZE, sizeof(telemPacket), telemStorage, &telemQueueBuffer);
	QueueHandle_t commandQueue =
	    xQueueCreateStatic(COMMAND_QUEUE_SIZE, sizeof(commandPacket), commandStorage, &commandQueueBuffer);

	// create and schedule helper tasks
	TaskHandle_t telemTask = xTaskCreateStatic(vTaskTelemSender, "this guy sends telemetry", kTelemStackWords, telemQueue,
	                                           vTaskTelemSenderPriority, telemStack, &telemTcb);

	xTaskCreateStatic(vTaskCommandRead, "Command Listener", kCommandStackWords, commandQueue, vTaskCommandListenerPriority,
	                  commandStack, &commandTcb);

	bench::start(telemTask);

	for (;;) // FOR... EVER!
	{

		// output based on state
		switch (currentState)
		{
		case (FAULT): {
			faultRoutine();
			break;
		}

		case (SAFE): {
			safeRoutine();
			break;
		}

		case (ARM): {
			armRoutine();
			break;
		}

		case (CHARGE): {
			chargeRoutine();
			break;
		}

		case (DISCHARGE): {
			dischargeRoutine();
			break;
		}

		default: {
			// oh no
			nextState = FAULT;
		}
		}

		// === compute next state ===
		if (redlineCheck(redlineVoltageQueue, redlineCurrentQueue))
		{
			nextState = FAULT;
		}

		static_cast<void>(dequeueCommand(commandQueue));

		bench::tick();

		watchdog::checkIn(watchdog::Task::Fsm);
		watchdog::serviceIfAllAlive();
	}
}

void faultRoutine(void)
{
	disconnectFromBus();
}

void safeRoutine(void)
{
	disconnectFromBus();
}

void armRoutine(void)
{
	disconnectFromBus();
}

void chargeRoutine(void)
{
	connectToBus();
}

void dischargeRoutine(void)
{
	connectToBus();
}

std::optional<commandPacket> dequeueCommand(QueueHandle_t commandQueue)
{
	commandPacket newCommand;
	if (xQueueReceive(commandQueue, &newCommand, pdMS_TO_TICKS(kCommandWaitMs)) != pdPASS)
	{
		return std::nullopt;
	}
	return std::optional<commandPacket>{newCommand};
}

bool redlineCheck(QueueHandle_t voltageQueue, QueueHandle_t currentQueue)
{
	// feels like there might be a better way to do this?
	double voltAvgBuff;
	double currentAvgBuff;

	double voltAvg = 0.0;
	double currentAvg = 0.0;

	for (int i = 0; i < REDLINE_QUEUE_SIZE; i++)
	{
		xQueuePeek(voltageQueue, &voltAvgBuff, 0);
		xQueuePeek(currentQueue, &currentAvgBuff, 0);

		voltAvg += voltAvgBuff;
		currentAvg += currentAvgBuff;
	}

	voltAvg /= REDLINE_QUEUE_SIZE;
	currentAvg /= REDLINE_QUEUE_SIZE;

	// returns true if either redline has been hit
	return (voltAvg > REDLINE_VOLTAGE_LIMIT || currentAvg > REDLINE_CURRENT_LIMIT);
}
