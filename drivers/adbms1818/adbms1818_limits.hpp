// PLACEHOLDER: replace with real redline values before use on a pack.
#pragma once

#include <cstdint>

namespace adbms1818
{

constexpr uint16_t kCellOvMilliVolt = 4200;
constexpr uint16_t kCellUvMilliVolt = 2500;
constexpr int16_t kOverTempDeciC = 600;

constexpr uint32_t kMaxMeasurementAgeMs = 2500;
constexpr uint16_t kMaxConsecutiveFailures = 3;
constexpr uint32_t kMeasureKeepAliveMs = 1000;
constexpr uint32_t kMaxLastGoodAgeMs = (kMaxConsecutiveFailures - 1U) * kMeasureKeepAliveMs + kMaxMeasurementAgeMs;

} // namespace adbms1818
