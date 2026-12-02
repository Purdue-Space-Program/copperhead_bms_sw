#pragma once

#include <cstddef>
#include <cstdint>

namespace fault
{

enum class Reason : uint8_t
{
	None,
	HardFault,
	Nmi,
	UnexpectedIrq,
	Assert,
	StackOverflow,
	PureVirtual,
	WrongCaller,
	BringUpFailed
};

enum class BringUpStep : uint8_t
{
	Clock = 1,
	Gpio,
	Spi,
	Adc,
	Iwdg,
	ClockMismatch,
	Timebase
};

enum class ResetCause : uint8_t
{
	Iwdg,
	Wwdg,
	Software,
	PowerOnOrBor,
	LowPower,
	OptionLoad,
	Pin,
	Unknown
};

struct FaultRegs
{
	uint32_t pc;
	uint32_t lr;
	uint32_t xpsr;
};

struct FaultRecord
{
	uint32_t magic;
	uint32_t reason;
	uint32_t detail;
	FaultRegs regs;
	uint32_t crc;
};

struct BootReport
{
	ResetCause cause;
	uint32_t rawFlags;
	bool hasFault;
	FaultRecord fault;
	bool optionBytesOk;
	uint32_t optrRead;
};

constexpr uint32_t kFaultMagic = 0xFA17C0DEU;

constexpr size_t kFrameLr = 5;
constexpr size_t kFramePc = 6;
constexpr size_t kFrameXpsr = 7;

[[noreturn]] void raise(Reason reason, uint32_t detail = 0, const FaultRegs& regs = {});

void captureBootReport();
void checkOptionBytes();
const BootReport& bootReport();

} // namespace fault
