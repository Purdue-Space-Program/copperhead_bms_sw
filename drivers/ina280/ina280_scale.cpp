#include "ina280_scale.hpp"

#include "ina280_calibration.hpp"

namespace ina280
{

namespace
{

constexpr int64_t kMilliAmpsPerMilliVoltPerMicroOhm = 1'000'000;

constexpr int32_t scale(uint16_t counts, uint16_t vddaMilliVolt)
{
	if (counts <= kOffsetCounts)
	{
		return 0;
	}
	const int64_t numerator =
	    static_cast<int64_t>(counts - kOffsetCounts) * vddaMilliVolt * kMilliAmpsPerMilliVoltPerMicroOhm;
	const int64_t denominator = kAdcFullScale * kGainVPerV * kShuntMicroOhm;
	return static_cast<int32_t>(numerator / denominator);
}

constexpr uint16_t kCheckVddaMilliVolt = 3276U;
constexpr int32_t kCheckFullScaleMilliAmps = 327'600;
static_assert(scale(static_cast<uint16_t>(kAdcFullScale), kCheckVddaMilliVolt) == kCheckFullScaleMilliAmps);
static_assert(scale(kOffsetCounts, kCheckVddaMilliVolt) == 0);

} // namespace

int32_t countsToMilliAmps(uint16_t counts, uint16_t vddaMilliVolt)
{
	return scale(counts, vddaMilliVolt);
}

bool isSaturated(uint16_t counts)
{
	return counts >= kSaturationCounts;
}

} // namespace ina280
