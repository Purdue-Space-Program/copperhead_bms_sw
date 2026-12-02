#pragma once

#include <cstdint>

#include "adbms1818_freshness.hpp"
#include "adbms1818_types.hpp"

namespace adbms1818
{

Status init();
Status measure(Measurement& out);
Status setBalanceMask(uint32_t mask);
Status inhibitBalancing(InhibitReason reason);
Status clearInhibit();

InhibitReason inhibitReason();
void lastMeasurement(Measurement& out);
void lastHealth(Health& out);

} // namespace adbms1818
