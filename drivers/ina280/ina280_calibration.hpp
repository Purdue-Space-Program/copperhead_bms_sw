#pragma once

#include <cstdint>

namespace ina280
{

constexpr int64_t kGainVPerV = 20;
constexpr int64_t kShuntMicroOhm = 500;
constexpr uint16_t kOffsetCounts = 0U;
constexpr uint16_t kSaturationCounts = 4090U;
constexpr int64_t kAdcFullScale = 4095;
constexpr uint32_t kSamples = 8U;

} // namespace ina280
