#include "adbms1818.hpp"

#include "FreeRTOS.h"
#include "adbms1818_codec.hpp"
#include "adbms1818_device.hpp"
#include "adbms1818_stm32_port.hpp"
#include "board.hpp"
#include "fault.hpp"
#include "task.h"

namespace adbms1818
{

namespace
{

Measurement bootMeasurement()
{
	Measurement measurement{};
	resetFreshness(measurement);
	return measurement;
}

Health bootHealth()
{
	Health bootState{};
	bootState.inhibitReason = InhibitReason::Boot;
	return bootState;
}

Stm32Adbms1818Port port{board::spi1()};
Adbms1818Device device{port};
TaskHandle_t owner = nullptr;
InhibitReason inhibit = InhibitReason::Boot;
uint32_t commandedMask = 0U;
Measurement work = bootMeasurement();
Measurement snapshot = bootMeasurement();
Health health = bootHealth();
bool initialised = false;

void checkCaller()
{
	if (xTaskGetCurrentTaskHandle() != owner)
	{
		fault::raise(fault::Reason::WrongCaller);
	}
}

uint32_t effectiveMask()
{
	return inhibit == InhibitReason::None ? commandedMask : 0U;
}

void countStatus(Health& target, Status status)
{
	switch (status)
	{
	case Status::PecMismatch:
		++target.pecErrors;
		break;
	case Status::NoResponse:
		++target.noResponses;
		break;
	case Status::Stale:
		++target.staleReads;
		break;
	case Status::ConfigMismatch:
		++target.configMismatches;
		break;
	default:
		break;
	}
}

void recordConfig(Health& target, Status config, const ConfigReadBack& readBack, uint32_t now)
{
	countStatus(target, config);
	if (config == Status::Ok || config == Status::ConfigMismatch)
	{
		target.readBackMask = readBack.dccMask;
		target.lastGoodCommandTick = now;
	}
}

Status writeMask(uint32_t mask)
{
	ConfigReadBack readBack{};
	const Status status = device.writeAndVerify(mask, readBack);
	const uint32_t now = port.nowTick();
	taskENTER_CRITICAL();
	recordConfig(health, status, readBack, now);
	health.commandedMask = commandedMask;
	health.inhibitReason = inhibit;
	taskEXIT_CRITICAL();
	return status;
}

} // namespace

Status init()
{
	owner = xTaskGetCurrentTaskHandle();
	inhibit = InhibitReason::Boot;
	commandedMask = 0U;
	initialised = false;
	work = bootMeasurement();

	ConfigReadBack readBack{};
	device.wake();
	const Status status = device.writeAndVerify(0U, readBack);
	const uint32_t now = port.nowTick();

	taskENTER_CRITICAL();
	snapshot = work;
	health = bootHealth();
	recordConfig(health, status, readBack, now);
	health.inhibitSetTick = now;
	health.dtenHigh = status == Status::Ok && readBack.dten;
	taskEXIT_CRITICAL();

	if (status != Status::Ok)
	{
		return status;
	}
	if (!readBack.dten)
	{
		return Status::ConfigMismatch;
	}
	initialised = true;
	return Status::Ok;
}

Status measure(Measurement& out)
{
	checkCaller();
	if (!initialised)
	{
		return Status::NotInitialised;
	}

	CycleReport report{};
	const Status status = device.runCycle(effectiveMask(), work, report);
	const uint32_t now = port.nowTick();

	taskENTER_CRITICAL();
	recordConfig(health, work.config, report.config, now);
	for (const Status group : work.status)
	{
		countStatus(health, group);
	}
	health.chipResets += report.chipReset ? 1U : 0U;
	health.cfgReadPecErrors += report.cfgReadPecError ? 1U : 0U;
	snapshot = work;
	taskEXIT_CRITICAL();

	out = work;
	return status;
}

Status setBalanceMask(uint32_t mask)
{
	checkCaller();
	if (inhibit != InhibitReason::None)
	{
		return Status::Inhibited;
	}
	commandedMask = mask & kDccMaskAll;
	return writeMask(commandedMask);
}

Status inhibitBalancing(InhibitReason reason)
{
	checkCaller();
	inhibit = reason == InhibitReason::None ? InhibitReason::Other : reason;
	const uint32_t now = port.nowTick();
	taskENTER_CRITICAL();
	health.inhibitSetTick = now;
	taskEXIT_CRITICAL();
	return writeMask(0U);
}

Status clearInhibit()
{
	checkCaller();
	Measurement result{};
	const Status status = measure(result);
	if (status != Status::Ok)
	{
		return status;
	}
	taskENTER_CRITICAL();
	const bool dischargeOff = health.readBackMask == 0U;
	if (dischargeOff)
	{
		inhibit = InhibitReason::None;
		health.inhibitReason = inhibit;
	}
	taskEXIT_CRITICAL();
	return dischargeOff ? Status::Ok : Status::ConfigMismatch;
}

InhibitReason inhibitReason()
{
	taskENTER_CRITICAL();
	const InhibitReason reason = inhibit;
	taskEXIT_CRITICAL();
	return reason;
}

void lastMeasurement(Measurement& out)
{
	taskENTER_CRITICAL();
	out = snapshot;
	taskEXIT_CRITICAL();
}

void lastHealth(Health& out)
{
	taskENTER_CRITICAL();
	out = health;
	taskEXIT_CRITICAL();
}

} // namespace adbms1818
