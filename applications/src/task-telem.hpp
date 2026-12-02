#pragma once

#include "FreeRTOS.h"
#include "queue.h"

struct telemPacket
{
	double busCurrent;
	double busVoltage;
	double cellVoltage[18];
};

void vTaskTelemSender(void* params);
