#include "adbms1818_codec.hpp"

#include <algorithm>

#include "adbms1818_limits.hpp"
#include "adbms1818_pec.hpp"

namespace adbms1818
{

namespace
{

constexpr unsigned kByteShift = 8;
constexpr uint16_t kByteMask = 0xFF;
constexpr uint16_t kCommandHighMask = 0x07;
constexpr uint8_t kNoResponseByte = 0xFF;
constexpr uint16_t kStaleValue = 0xFFFF;

constexpr uint32_t kThresholdScale = 10;
constexpr uint32_t kThresholdStep = 16;
constexpr uint16_t kVuvLowMask = 0xFF;
constexpr uint16_t kNibbleMask = 0x0F;
constexpr unsigned kNibbleShift = 4;

constexpr unsigned kDcc9Shift = 8;
constexpr unsigned kDcc13Shift = 12;
constexpr unsigned kDcc17Shift = 16;
constexpr unsigned kDcc18Shift = 17;
constexpr uint32_t kSingleBit = 1;

constexpr uint16_t makeAdcvCode()
{
	return static_cast<uint16_t>(kAdcvBase | (kMd7kHz << kMdShift) | (kDcpOff << kDcpShift) | kChAll);
}

constexpr uint16_t makeAdaxCode()
{
	return static_cast<uint16_t>(kAdaxBase | (kMd7kHz << kMdShift) | kChgAll);
}

constexpr uint16_t makeVuvCode(uint16_t milliVolt)
{
	return static_cast<uint16_t>(((milliVolt * kThresholdScale) / kThresholdStep) - 1U);
}

constexpr uint16_t makeVovCode(uint16_t milliVolt)
{
	return static_cast<uint16_t>((milliVolt * kThresholdScale) / kThresholdStep);
}

constexpr ConfigShadow makeConfig(uint32_t dccMask)
{
	const uint32_t mask = dccMask & kDccMaskAll;
	const uint16_t vuv = makeVuvCode(kCellUvMilliVolt);
	const uint16_t vov = makeVovCode(kCellOvMilliVolt);

	ConfigShadow shadow{};
	shadow.a[kCfgr0] = static_cast<uint8_t>(kCfgaGpio1To5Bits | kCfgaRefonBit);
	shadow.a[kCfgr1] = static_cast<uint8_t>(vuv & kVuvLowMask);
	shadow.a[kCfgr2] = static_cast<uint8_t>(((vuv >> kByteShift) & kNibbleMask) | ((vov & kNibbleMask) << kNibbleShift));
	shadow.a[kCfgr3] = static_cast<uint8_t>(vov >> kNibbleShift);
	shadow.a[kCfgr4] = static_cast<uint8_t>(mask & kByteMask);
	shadow.a[kCfgr5] = static_cast<uint8_t>(((mask >> kDcc9Shift) & kNibbleMask) | (kDcto << kCfgaDctoShift));

	shadow.b[kCfgr0] = static_cast<uint8_t>(kCfgbGpio6To9Bits | (((mask >> kDcc13Shift) & kNibbleMask) << kCfgbDcc13Shift));
	uint8_t cfgbr1 = 0;
	if (((mask >> kDcc17Shift) & kSingleBit) != 0U)
	{
		cfgbr1 = static_cast<uint8_t>(cfgbr1 | kCfgbDcc17Bit);
	}
	if (((mask >> kDcc18Shift) & kSingleBit) != 0U)
	{
		cfgbr1 = static_cast<uint8_t>(cfgbr1 | kCfgbDcc18Bit);
	}
	shadow.b[kCfgr1] = cfgbr1;
	return shadow;
}

constexpr uint32_t dccMaskOf(const ConfigShadow& shadow)
{
	uint32_t mask = shadow.a[kCfgr4];
	mask |= static_cast<uint32_t>(shadow.a[kCfgr5] & kNibbleMask) << kDcc9Shift;
	mask |= static_cast<uint32_t>((shadow.b[kCfgr0] >> kCfgbDcc13Shift) & kNibbleMask) << kDcc13Shift;
	if ((shadow.b[kCfgr1] & kCfgbDcc17Bit) != 0U)
	{
		mask |= kSingleBit << kDcc17Shift;
	}
	if ((shadow.b[kCfgr1] & kCfgbDcc18Bit) != 0U)
	{
		mask |= kSingleBit << kDcc18Shift;
	}
	return mask;
}

constexpr uint16_t kExpectedAdcvCode = 0x360;
constexpr uint8_t kExpectedCfgar0 = 0xFC;
constexpr uint32_t kDcc13Mask = kSingleBit << kDcc13Shift;
constexpr uint32_t kDcc18Mask = kSingleBit << kDcc18Shift;
constexpr uint8_t kExpectedCfgbr0WithDcc13 = 0x1F;

static_assert(makeAdcvCode() == kExpectedAdcvCode);
static_assert(makeConfig(0).a[kCfgr0] == kExpectedCfgar0);
static_assert(makeConfig(kDcc13Mask).b[kCfgr0] == kExpectedCfgbr0WithDcc13);
static_assert(makeConfig(kDcc18Mask).b[kCfgr1] == kCfgbDcc18Bit);
static_assert(dccMaskOf(makeConfig(kDccMaskAll)) == kDccMaskAll);
static_assert((makeConfig(kDccMaskAll).b[kCfgr1] & (kCfgbDtmenBit | kCfgbMuteBit)) == 0U);
static_assert((makeConfig(kDccMaskAll).a[kCfgr0] & kCfgaAdcoptBit) == 0U);

} // namespace

void encodeCommand(uint16_t code, CommandFrame& out)
{
	out[0] = static_cast<uint8_t>((code >> kByteShift) & kCommandHighMask);
	out[1] = static_cast<uint8_t>(code & kByteMask);
	const uint16_t pec = pec15(out.data(), 2);
	out[2] = static_cast<uint8_t>(pec >> kByteShift);
	out[3] = static_cast<uint8_t>(pec & kByteMask);
}

void encodeGroup(const GroupData& data, GroupFrame& out)
{
	std::copy(data.begin(), data.end(), out.begin());
	const uint16_t pec = pec15(data.data(), data.size());
	out[kGroupBytes] = static_cast<uint8_t>(pec >> kByteShift);
	out[kGroupBytes + 1] = static_cast<uint8_t>(pec & kByteMask);
}

uint16_t adcvCode()
{
	return makeAdcvCode();
}

uint16_t adaxCode()
{
	return makeAdaxCode();
}

void buildConfig(uint32_t dccMask, ConfigShadow& out)
{
	out = makeConfig(dccMask);
}

uint32_t extractDccMask(const ConfigShadow& shadow)
{
	return dccMaskOf(shadow);
}

bool extractDten(const ConfigShadow& shadow)
{
	return (shadow.a[kCfgr0] & kCfgaDtenBit) != 0U;
}

uint16_t vuvCode(uint16_t milliVolt)
{
	return makeVuvCode(milliVolt);
}

uint16_t vovCode(uint16_t milliVolt)
{
	return makeVovCode(milliVolt);
}

Status parseGroup(const GroupFrame& frame, GroupData& data)
{
	if (std::all_of(frame.begin(), frame.end(), [](uint8_t byte) { return byte == kNoResponseByte; }))
	{
		return Status::NoResponse;
	}

	const auto received = static_cast<uint16_t>((frame[kGroupBytes] << kByteShift) | frame[kGroupBytes + 1]);
	if (pec15(frame.data(), kGroupBytes) != received)
	{
		return Status::PecMismatch;
	}

	std::copy_n(frame.begin(), kGroupBytes, data.begin());
	return Status::Ok;
}

Status splitVoltages(const GroupData& data, GroupValues& out)
{
	for (size_t value = 0; value < kValuesPerGroup; ++value)
	{
		const size_t low = value * 2;
		out[value] = static_cast<uint16_t>(data[low] | (data[low + 1] << kByteShift));
	}
	if (std::any_of(out.begin(), out.end(), [](uint16_t value) { return value == kStaleValue; }))
	{
		return Status::Stale;
	}
	return Status::Ok;
}

} // namespace adbms1818
