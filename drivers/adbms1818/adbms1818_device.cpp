#include "adbms1818_device.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

#include "adbms1818_freshness.hpp"
#include "adbms1818_ntc.hpp"

namespace adbms1818
{

namespace
{

constexpr size_t kTransferBytes = kCommandBytes + kFrameBytes;
using TransferBuffer = std::array<uint8_t, kTransferBytes>;
constexpr uint8_t kReadPadByte = 0xFF;

constexpr std::array<uint16_t, kGroupCount> kReadCodes = {kRdcva, kRdcvb, kRdcvc, kRdcvd, kRdcve, kRdcvf, kRdauxa, kRdauxb};

constexpr size_t kAuxRefValue = 2;

using GroupValueSet = std::array<GroupValues, kGroupCount>;

Status decodeGroup(const GroupFrame& frame, GroupValues& values)
{
	GroupData data{};
	const Status parsed = parseGroup(frame, data);
	if (parsed != Status::Ok)
	{
		return parsed;
	}
	return splitVoltages(data, values);
}

void invalidateTemperatures(Measurement& work)
{
	for (Temperature& temperature : work.ntc)
	{
		temperature.valid = false;
	}
}

Status abortFrom(Measurement& work, size_t firstGroup)
{
	for (size_t group = firstGroup; group < kGroupCount; ++group)
	{
		recordGroup(work, static_cast<Group>(group), Status::HalError);
	}
	invalidateTemperatures(work);
	return Status::HalError;
}

bool detectReset(const GroupFrame& cfgaFrame, CycleReport& report)
{
	GroupData cfga{};
	const Status status = parseGroup(cfgaFrame, cfga);
	if (status != Status::Ok)
	{
		report.cfgReadPecError = status == Status::PecMismatch;
		return true;
	}
	if ((cfga[kCfgr0] & kCfgaRefonBit) == 0U)
	{
		report.chipReset = true;
		return true;
	}
	return false;
}

void storeCells(Measurement& work, const GroupValueSet& values)
{
	for (size_t group = 0; group < kCellGroupCount; ++group)
	{
		if (work.status[group] != Status::Ok)
		{
			continue;
		}
		for (size_t value = 0; value < kValuesPerGroup; ++value)
		{
			work.cell100uV[(group * kValuesPerGroup) + value] = values[group][value];
		}
	}
}

void storeTemperatures(Measurement& work, const GroupValueSet& values)
{
	if (work.status[index(Group::AUXA)] != Status::Ok || work.status[index(Group::AUXB)] != Status::Ok)
	{
		invalidateTemperatures(work);
		return;
	}
	const uint16_t ref = values[index(Group::AUXB)][kAuxRefValue];
	work.ref2_100uV = ref;
	for (size_t ntc = 0; ntc < kNtcCount; ++ntc)
	{
		work.ntc[ntc] = ntcToTemperature(values[index(Group::AUXA)][ntc], ref);
	}
}

Status overallStatus(const Measurement& work)
{
	if (work.config != Status::Ok)
	{
		return work.config;
	}
	const auto* failed =
	    std::find_if(work.status.begin(), work.status.end(), [](Status status) { return status != Status::Ok; });
	return failed == work.status.end() ? Status::Ok : *failed;
}

} // namespace

Adbms1818Device::Adbms1818Device(Adbms1818Port& port) : port_(port)
{
}

void Adbms1818Device::wake()
{
	port_.chipSelectLow();
	port_.chipSelectHigh();
	port_.delayUs(kWakeDelayUs);
}

Status Adbms1818Device::sendCommand(uint16_t code)
{
	CommandFrame command{};
	encodeCommand(code, command);
	CommandFrame unused{};
	port_.chipSelectLow();
	const Status status = port_.transfer(command.data(), unused.data(), command.size());
	port_.chipSelectHigh();
	return status;
}

Status Adbms1818Device::writeGroup(uint16_t code, const GroupData& data)
{
	CommandFrame command{};
	encodeCommand(code, command);
	GroupFrame frame{};
	encodeGroup(data, frame);

	TransferBuffer txBuffer{};
	std::copy(command.begin(), command.end(), txBuffer.begin());
	std::copy(frame.begin(), frame.end(), txBuffer.begin() + kCommandBytes);
	TransferBuffer rxBuffer{};

	port_.chipSelectLow();
	const Status status = port_.transfer(txBuffer.data(), rxBuffer.data(), txBuffer.size());
	port_.chipSelectHigh();
	return status;
}

Status Adbms1818Device::readGroup(uint16_t code, GroupFrame& frame)
{
	CommandFrame command{};
	encodeCommand(code, command);

	TransferBuffer txBuffer{};
	txBuffer.fill(kReadPadByte);
	std::copy(command.begin(), command.end(), txBuffer.begin());
	TransferBuffer rxBuffer{};

	port_.chipSelectLow();
	const Status status = port_.transfer(txBuffer.data(), rxBuffer.data(), txBuffer.size());
	port_.chipSelectHigh();

	std::copy(rxBuffer.begin() + kCommandBytes, rxBuffer.end(), frame.begin());
	return status;
}

Status Adbms1818Device::writeConfig(uint32_t dccMask)
{
	ConfigShadow shadow{};
	buildConfig(dccMask, shadow);
	const Status status = writeGroup(kWrcfga, shadow.a);
	if (status != Status::Ok)
	{
		return status;
	}
	return writeGroup(kWrcfgb, shadow.b);
}

Status Adbms1818Device::readConfig(ConfigShadow& out)
{
	GroupFrame frame{};
	Status status = readGroup(kRdcfga, frame);
	if (status != Status::Ok)
	{
		return status;
	}
	status = parseGroup(frame, out.a);
	if (status != Status::Ok)
	{
		return status;
	}
	status = readGroup(kRdcfgb, frame);
	if (status != Status::Ok)
	{
		return status;
	}
	return parseGroup(frame, out.b);
}

Status Adbms1818Device::verifyConfig(uint32_t dccMask, ConfigReadBack& readBack)
{
	Status status = writeConfig(dccMask);
	if (status != Status::Ok)
	{
		return status;
	}
	ConfigShadow shadow{};
	status = readConfig(shadow);
	if (status != Status::Ok)
	{
		return status;
	}
	readBack.dccMask = extractDccMask(shadow);
	readBack.dten = extractDten(shadow);
	return readBack.dccMask == (dccMask & kDccMaskAll) ? Status::Ok : Status::ConfigMismatch;
}

Status Adbms1818Device::writeAndVerify(uint32_t dccMask, ConfigReadBack& readBack)
{
	wake();
	return verifyConfig(dccMask, readBack);
}

Status Adbms1818Device::readGroups(Measurement& work)
{
	GroupValueSet values{};
	for (size_t group = 0; group < kGroupCount; ++group)
	{
		GroupFrame frame{};
		if (readGroup(kReadCodes[group], frame) != Status::Ok)
		{
			return abortFrom(work, group);
		}
		recordGroup(work, static_cast<Group>(group), decodeGroup(frame, values[group]));
	}
	storeCells(work, values);
	storeTemperatures(work, values);
	return Status::Ok;
}

Status Adbms1818Device::runCycle(uint32_t dccMask, Measurement& work, CycleReport& report)
{
	report = CycleReport{};
	work.seq = static_cast<uint16_t>(work.seq + 1U);

	wake();
	GroupFrame cfgaFrame{};
	if (readGroup(kRdcfga, cfgaFrame) != Status::Ok)
	{
		work.config = Status::HalError;
		return abortFrom(work, 0);
	}
	const bool refUpNeeded = detectReset(cfgaFrame, report);

	work.config = verifyConfig(dccMask, report.config);
	if (work.config == Status::HalError || sendCommand(kClrcell) != Status::Ok || sendCommand(kClraux) != Status::Ok ||
	    sendCommand(adcvCode()) != Status::Ok)
	{
		return abortFrom(work, 0);
	}
	port_.sleepMs(refUpNeeded ? kAdcvWaitAfterResetMs : kAdcvWaitMs);
	work.tick = port_.nowTick();

	wake();
	if (sendCommand(adaxCode()) != Status::Ok)
	{
		return abortFrom(work, 0);
	}
	port_.sleepMs(kAdaxWaitMs);

	wake();
	if (readGroups(work) != Status::Ok)
	{
		return Status::HalError;
	}
	return overallStatus(work);
}

} // namespace adbms1818
