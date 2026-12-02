#include "adbms1818_ntc.hpp"

#include <algorithm>

#include "adbms1818_ntc_table.hpp"

namespace adbms1818
{

namespace
{

constexpr uint32_t kRatioScale = 10000;

constexpr Temperature kInvalidTemperature = {0, false};

static_assert(std::is_sorted(kNtcTablePlaceholder.begin(), kNtcTablePlaceholder.end(),
                             [](const NtcPoint& left, const NtcPoint& right) {
	                             return left.ratioX10000 > right.ratioX10000;
                             }));

} // namespace

Temperature ntcToTemperature(uint16_t gpio100uV, uint16_t ref100uV)
{
	if (ref100uV == 0U)
	{
		return kInvalidTemperature;
	}

	const uint32_t ratio = (static_cast<uint32_t>(gpio100uV) * kRatioScale) / ref100uV;
	if (ratio > kNtcTablePlaceholder.front().ratioX10000 || ratio < kNtcTablePlaceholder.back().ratioX10000)
	{
		return kInvalidTemperature;
	}

	for (size_t point = 0; point + 1 < kNtcTablePlaceholder.size(); ++point)
	{
		const NtcPoint& upper = kNtcTablePlaceholder[point];
		const NtcPoint& lower = kNtcTablePlaceholder[point + 1];
		if (ratio <= upper.ratioX10000 && ratio >= lower.ratioX10000)
		{
			const int32_t span = static_cast<int32_t>(upper.ratioX10000) - static_cast<int32_t>(lower.ratioX10000);
			const int32_t offset = static_cast<int32_t>(upper.ratioX10000) - static_cast<int32_t>(ratio);
			const int32_t step = static_cast<int32_t>(lower.deciCelsius) - static_cast<int32_t>(upper.deciCelsius);
			const int32_t deciCelsius = upper.deciCelsius + ((step * offset) / span);
			return Temperature{static_cast<int16_t>(deciCelsius), true};
		}
	}

	return kInvalidTemperature;
}

} // namespace adbms1818
