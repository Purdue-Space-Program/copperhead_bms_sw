#include "fault.hpp"

#include <cstddef>
#include <cstdint>

#include "board.hpp"
#include "platform_c.h"
#include "stm32c0xx_hal.h"

#include "FreeRTOS.h"
#include "task.h"

#include "etl/crc32.h"

extern "C" uint32_t _end[];

namespace fault
{

namespace
{

constexpr uint32_t kStackPaintWord = 0xA5A5A5A5U;
constexpr uint32_t kMspPaintMarginBytes = 64U;

constexpr uint32_t kResetFlagsMask = RCC_CSR2_OBLRSTF | RCC_CSR2_PINRSTF | RCC_CSR2_PWRRSTF | RCC_CSR2_SFTRSTF |
                                     RCC_CSR2_IWDGRSTF | RCC_CSR2_WWDGRSTF | RCC_CSR2_LPWRRSTF;

constexpr uint32_t kOptrCheckMask = FLASH_OPTR_BOR_EN_Msk | FLASH_OPTR_BORR_LEV_Msk | FLASH_OPTR_BORF_LEV_Msk |
                                    FLASH_OPTR_IWDG_SW_Msk | FLASH_OPTR_IWDG_STOP_Msk | FLASH_OPTR_IWDG_STDBY_Msk |
                                    FLASH_OPTR_NRST_MODE_Msk | FLASH_OPTR_nBOOT_SEL_Msk | FLASH_OPTR_nBOOT0_Msk |
                                    FLASH_OPTR_nBOOT1_Msk;

constexpr uint32_t kExpectedOptr = FLASH_OPTR_BOR_EN | OB_BOR_LEVEL_RISING_3 | OB_BOR_LEVEL_FALLING_3 |
                                   FLASH_OPTR_IWDG_SW_Msk | FLASH_OPTR_IWDG_STOP_Msk | FLASH_OPTR_IWDG_STDBY_Msk |
                                   OB_RESET_MODE_INPUT_OUTPUT | FLASH_OPTR_nBOOT_SEL_Msk | FLASH_OPTR_nBOOT0_Msk |
                                   FLASH_OPTR_nBOOT1_Msk;

static_assert((kExpectedOptr & ~kOptrCheckMask) == 0U);

__attribute__((section(".noinit"))) FaultRecord noinitRecord;

BootReport report{};

uint32_t recordCrc(const FaultRecord& record)
{
	const auto* bytes = reinterpret_cast<const uint8_t*>(&record);
	return etl::crc32_t4(bytes, bytes + offsetof(FaultRecord, crc)).value();
}

ResetCause decodeCause(uint32_t flags)
{
	if ((flags & RCC_CSR2_IWDGRSTF) != 0U)
	{
		return ResetCause::Iwdg;
	}
	if ((flags & RCC_CSR2_WWDGRSTF) != 0U)
	{
		return ResetCause::Wwdg;
	}
	if ((flags & RCC_CSR2_SFTRSTF) != 0U)
	{
		return ResetCause::Software;
	}
	if ((flags & RCC_CSR2_PWRRSTF) != 0U)
	{
		return ResetCause::PowerOnOrBor;
	}
	if ((flags & RCC_CSR2_LPWRRSTF) != 0U)
	{
		return ResetCause::LowPower;
	}
	if ((flags & RCC_CSR2_OBLRSTF) != 0U)
	{
		return ResetCause::OptionLoad;
	}
	if (flags == RCC_CSR2_PINRSTF)
	{
		return ResetCause::Pin;
	}
	return ResetCause::Unknown;
}

void paintMspStack()
{
	const uintptr_t limit = __get_MSP() - kMspPaintMarginBytes;
	for (uint32_t* word = _end; reinterpret_cast<uintptr_t>(word) < limit; ++word)
	{
		*word = kStackPaintWord;
	}
}

} // namespace

void raise(Reason reason, uint32_t detail, const FaultRegs& regs)
{
	__disable_irq();
	GPIOA->BRR = board::kSwitchPins;

	noinitRecord.magic = kFaultMagic;
	noinitRecord.reason = static_cast<uint32_t>(reason);
	noinitRecord.detail = detail;
	noinitRecord.regs = regs;
	noinitRecord.crc = recordCrc(noinitRecord);

	__DSB();
	NVIC_SystemReset();
}

void captureBootReport()
{
	const uint32_t flags = RCC->CSR2 & kResetFlagsMask;
	SET_BIT(RCC->CSR2, RCC_CSR2_RMVF);

	report.rawFlags = flags;
	report.cause = decodeCause(flags);

	if (noinitRecord.magic == kFaultMagic && noinitRecord.crc == recordCrc(noinitRecord))
	{
		report.hasFault = true;
		report.fault = noinitRecord;
	}
	noinitRecord = FaultRecord{};

	paintMspStack();
}

void checkOptionBytes()
{
	const uint32_t optr = FLASH->OPTR;
	report.optrRead = optr;
	report.optionBytesOk = (optr & kOptrCheckMask) == kExpectedOptr;
}

const BootReport& bootReport()
{
	return report;
}

} // namespace fault

extern "C" void fault_assert(uint32_t line)
{
	fault::raise(fault::Reason::Assert, line);
}

extern "C" void fault_unexpectedIrq(void)
{
	fault::raise(fault::Reason::UnexpectedIrq, __get_IPSR());
}

extern "C" void fault_nmi(void)
{
	fault::raise(fault::Reason::Nmi);
}

extern "C" void fault_hardFault(const uint32_t* frame)
{
	fault::raise(fault::Reason::HardFault, 0,
	             fault::FaultRegs{frame[fault::kFramePc], frame[fault::kFrameLr], frame[fault::kFrameXpsr]});
}

extern "C" void vApplicationStackOverflowHook([[maybe_unused]] TaskHandle_t task, [[maybe_unused]] char* taskName)
{
	fault::raise(fault::Reason::StackOverflow);
}

extern "C" void __cxa_pure_virtual()
{
	fault::raise(fault::Reason::PureVirtual);
}
