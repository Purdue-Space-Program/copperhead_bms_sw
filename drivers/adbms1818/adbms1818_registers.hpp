#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace adbms1818
{

constexpr uint16_t kWrcfga = 0x001;
constexpr uint16_t kWrcfgb = 0x024;
constexpr uint16_t kRdcfga = 0x002;
constexpr uint16_t kRdcfgb = 0x026;
constexpr uint16_t kRdcva = 0x004;
constexpr uint16_t kRdcvb = 0x006;
constexpr uint16_t kRdcvc = 0x008;
constexpr uint16_t kRdcvd = 0x00A;
constexpr uint16_t kRdcve = 0x009;
constexpr uint16_t kRdcvf = 0x00B;
constexpr uint16_t kRdauxa = 0x00C;
constexpr uint16_t kRdauxb = 0x00E;
constexpr uint16_t kClrcell = 0x711;
constexpr uint16_t kClraux = 0x712;
constexpr uint16_t kAdcvBase = 0x260;
constexpr uint16_t kAdaxBase = 0x460;

constexpr uint16_t kMd7kHz = 0b10;
constexpr uint16_t kDcpOff = 0;
constexpr uint16_t kChAll = 0;
constexpr uint16_t kChgAll = 0;
constexpr unsigned kMdShift = 7;
constexpr unsigned kDcpShift = 4;

constexpr size_t kGroupBytes = 6;
constexpr size_t kPecBytes = 2;
constexpr size_t kCommandBytes = 4;
constexpr size_t kFrameBytes = kGroupBytes + kPecBytes;

using CommandFrame = std::array<uint8_t, kCommandBytes>;
using GroupData = std::array<uint8_t, kGroupBytes>;
using GroupFrame = std::array<uint8_t, kFrameBytes>;

constexpr size_t kCfgr0 = 0;
constexpr size_t kCfgr1 = 1;
constexpr size_t kCfgr2 = 2;
constexpr size_t kCfgr3 = 3;
constexpr size_t kCfgr4 = 4;
constexpr size_t kCfgr5 = 5;

constexpr uint8_t kCfgaAdcoptBit = 1U << 0U;
constexpr uint8_t kCfgaDtenBit = 1U << 1U;
constexpr uint8_t kCfgaRefonBit = 1U << 2U;
constexpr uint8_t kCfgaGpio1To5Bits = 0xF8U;
constexpr unsigned kCfgaDctoShift = 4;
constexpr uint8_t kCfgbGpio6To9Bits = 0x0FU;
constexpr unsigned kCfgbDcc13Shift = 4;
constexpr uint8_t kCfgbDcc17Bit = 1U << 0U;
constexpr uint8_t kCfgbDcc18Bit = 1U << 1U;
constexpr uint8_t kCfgbDtmenBit = 1U << 3U;
constexpr uint8_t kCfgbMuteBit = 1U << 7U;

constexpr uint8_t kDcto = 0;

constexpr uint32_t kWakeDelayUs = 500;

constexpr uint32_t kAdcvMaxUs = 2488;
constexpr uint32_t kAdaxMaxUs = 3900;
constexpr uint32_t kTrefupMaxUs = 4400;
constexpr uint32_t kTidleMinUs = 4300;

constexpr uint32_t kUsPerMs = 1000;
constexpr uint32_t kAdcvWaitMs = 3;
constexpr uint32_t kAdcvWaitAfterResetMs = 7;
constexpr uint32_t kAdaxWaitMs = 4;
static_assert(kAdcvWaitMs * kUsPerMs >= kAdcvMaxUs);
static_assert(kAdcvWaitAfterResetMs * kUsPerMs >= kAdcvMaxUs + kTrefupMaxUs);
static_assert(kAdaxWaitMs * kUsPerMs >= kAdaxMaxUs);

} // namespace adbms1818
