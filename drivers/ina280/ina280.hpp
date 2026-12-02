#pragma once

#include "ina280_types.hpp"

namespace ina280
{

Status init();
Status read(CurrentReading& out);
void lastReading(CurrentReading& out);

} // namespace ina280
