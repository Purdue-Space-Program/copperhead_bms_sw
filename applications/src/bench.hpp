#pragma once

#include <cstdint>

#include "FreeRTOS.h"
#include "task.h"

namespace bench
{

void start(TaskHandle_t telemTask);
void tick();
uint32_t micros();

} // namespace bench
