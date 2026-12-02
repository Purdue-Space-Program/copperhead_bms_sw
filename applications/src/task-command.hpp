#pragma once

#include "FreeRTOS.h"
#include "queue.h"

// each command is a commanded transition (orange arrows) on the state diagram
enum command
{
	GOTO_ARMED,
	GOTO_RUNNING, // ARM -> DISCHARGE
	GOTO_CHARGING,
	GOTO_SHUTDOWN
};

// what goes on the command queue
struct commandPacket
{
	command cmd;
};

void vTaskCommandRead(void* params);

void sendToCommandListener(command);
