#pragma once

#include <array>
#include <cstdint>

#include "adbms1818_registers.hpp"
#include "adbms1818_types.hpp"

namespace adbms1818
{

constexpr uint32_t kDccMaskAll = (1UL << kCellCount) - 1U;

struct ConfigShadow
{
	GroupData a;
	GroupData b;
};

using GroupValues = std::array<uint16_t, kValuesPerGroup>;

void encodeCommand(uint16_t code, CommandFrame& out);
void encodeGroup(const GroupData& data, GroupFrame& out);

uint16_t adcvCode();
uint16_t adaxCode();

void buildConfig(uint32_t dccMask, ConfigShadow& out);
uint32_t extractDccMask(const ConfigShadow& shadow);
bool extractDten(const ConfigShadow& shadow);

uint16_t vuvCode(uint16_t milliVolt);
uint16_t vovCode(uint16_t milliVolt);

Status parseGroup(const GroupFrame& frame, GroupData& data);
Status splitVoltages(const GroupData& data, GroupValues& out);

} // namespace adbms1818
