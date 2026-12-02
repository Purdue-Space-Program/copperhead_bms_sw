#pragma once

#include <cstdint>

#include "adbms1818_types.hpp"

namespace adbms1818
{

Temperature ntcToTemperature(uint16_t gpio100uV, uint16_t ref100uV);

} // namespace adbms1818
