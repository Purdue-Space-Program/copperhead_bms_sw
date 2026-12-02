#pragma once

#include <cstdint>

#include "stm32c0xx_hal.h"

namespace watchdog
{

enum class Task : uint8_t
{
	Fsm,
	Telem,
	Command,
	Count
};

constexpr uint32_t kIwdgPrescaler = IWDG_PRESCALER_32;
constexpr uint32_t kIwdgReload = 250U;
constexpr uint32_t kIwdgMinTimeoutMs = 225U;
constexpr uint32_t kCheckInPeriodMs = 50U;
constexpr uint32_t kCheckInDeadlineMs = 150U;
static_assert(kCheckInDeadlineMs < kIwdgMinTimeoutMs);

void start();
void kick();
void checkIn(Task task);
void serviceIfAllAlive();

} // namespace watchdog
