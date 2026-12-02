#pragma once

#include <cstdint>

#include "adbms1818_registers.hpp"
#include "adbms1818_types.hpp"

namespace adbms1818
{

Status classifyGroup(const GroupFrame& frame);

void resetFreshness(Measurement& measurement);
void recordGroup(Measurement& measurement, Group group, Status status);

uint16_t failuresInARow(const Measurement& measurement, Group group);
uint32_t ageMs(const Measurement& measurement, uint32_t now);
bool isFresh(const Measurement& measurement, Group group, uint32_t now, uint32_t maxAgeMs);
bool isFaulted(const Measurement& measurement, Group group, uint32_t now);

} // namespace adbms1818
