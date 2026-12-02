#include "board.hpp"

#include "fault.hpp"

namespace board
{

namespace
{

SPI_HandleTypeDef spiHandle{};
ADC_HandleTypeDef adcHandle{};

[[noreturn]] void bringUpFailed(fault::BringUpStep step)
{
	fault::raise(fault::Reason::BringUpFailed, static_cast<uint32_t>(step));
}

void check(HAL_StatusTypeDef status, fault::BringUpStep step)
{
	if (status != HAL_OK)
	{
		bringUpFailed(step);
	}
}

} // namespace

void clockInit()
{
	__HAL_FLASH_SET_LATENCY(FLASH_LATENCY_1);
	while (__HAL_FLASH_GET_LATENCY() != FLASH_LATENCY_1)
	{
	}

	RCC_OscInitTypeDef osc{};
	osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	osc.HSIState = RCC_HSI_ON;
	osc.HSIDiv = RCC_HSI_DIV1;
	osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	check(HAL_RCC_OscConfig(&osc), fault::BringUpStep::Clock);

	RCC_ClkInitTypeDef clk{};
	clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1;
	clk.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
	clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
	clk.APB1CLKDivider = RCC_APB1_DIV1;
	check(HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_1), fault::BringUpStep::Clock);

	if (HAL_RCC_GetSysClockFreq() != kSysClkHz)
	{
		bringUpFailed(fault::BringUpStep::ClockMismatch);
	}
}

void gpioInit()
{
	__HAL_RCC_GPIOA_CLK_ENABLE();

	HAL_GPIO_WritePin(GPIOA, kSwitchPins, GPIO_PIN_RESET);
	GPIO_InitTypeDef pin{};
	pin.Pin = kSwitchPins;
	pin.Mode = GPIO_MODE_OUTPUT_PP;
	pin.Pull = GPIO_NOPULL;
	pin.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOA, &pin);

	HAL_GPIO_WritePin(GPIOA, kChipSelectPin, GPIO_PIN_SET);
	pin = GPIO_InitTypeDef{};
	pin.Pin = kChipSelectPin;
	pin.Mode = GPIO_MODE_OUTPUT_PP;
	pin.Pull = GPIO_NOPULL;
	pin.Speed = GPIO_SPEED_FREQ_MEDIUM;
	HAL_GPIO_Init(GPIOA, &pin);

	pin = GPIO_InitTypeDef{};
	pin.Pin = kSpiSckPin;
	pin.Mode = GPIO_MODE_AF_PP;
	pin.Pull = GPIO_PULLUP;
	pin.Speed = GPIO_SPEED_FREQ_MEDIUM;
	pin.Alternate = GPIO_AF0_SPI1;
	HAL_GPIO_Init(GPIOA, &pin);

	pin.Pin = kSpiDataPins;
	pin.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(GPIOA, &pin);

	pin = GPIO_InitTypeDef{};
	pin.Pin = kAdcCurrentPin;
	pin.Mode = GPIO_MODE_ANALOG;
	pin.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(GPIOA, &pin);
}

void spi1Init()
{
	__HAL_RCC_SPI1_CLK_ENABLE();

	spiHandle.Instance = SPI1;
	spiHandle.Init.Mode = SPI_MODE_MASTER;
	spiHandle.Init.Direction = SPI_DIRECTION_2LINES;
	spiHandle.Init.DataSize = SPI_DATASIZE_8BIT;
	spiHandle.Init.CLKPolarity = SPI_POLARITY_HIGH;
	spiHandle.Init.CLKPhase = SPI_PHASE_2EDGE;
	spiHandle.Init.NSS = SPI_NSS_SOFT;
	spiHandle.Init.BaudRatePrescaler = kSpiBaudRatePrescaler;
	spiHandle.Init.FirstBit = SPI_FIRSTBIT_MSB;
	spiHandle.Init.TIMode = SPI_TIMODE_DISABLE;
	spiHandle.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
	spiHandle.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;
	check(HAL_SPI_Init(&spiHandle), fault::BringUpStep::Spi);
}

void adc1Init()
{
	__HAL_RCC_ADC_CLK_ENABLE();

	adcHandle.Instance = ADC1;
	adcHandle.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
	adcHandle.Init.Resolution = ADC_RESOLUTION_12B;
	adcHandle.Init.DataAlign = ADC_DATAALIGN_RIGHT;
	adcHandle.Init.ScanConvMode = ADC_SCAN_DISABLE;
	adcHandle.Init.NbrOfConversion = 1;
	adcHandle.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
	adcHandle.Init.LowPowerAutoWait = DISABLE;
	adcHandle.Init.LowPowerAutoPowerOff = DISABLE;
	adcHandle.Init.ContinuousConvMode = DISABLE;
	adcHandle.Init.DiscontinuousConvMode = DISABLE;
	adcHandle.Init.ExternalTrigConv = ADC_SOFTWARE_START;
	adcHandle.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
	adcHandle.Init.DMAContinuousRequests = DISABLE;
	adcHandle.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
	adcHandle.Init.SamplingTimeCommon1 = ADC_SAMPLETIME_160CYCLES_5;
	adcHandle.Init.SamplingTimeCommon2 = ADC_SAMPLETIME_160CYCLES_5;
	adcHandle.Init.OversamplingMode = DISABLE;
	adcHandle.Init.TriggerFrequencyMode = ADC_TRIGGER_FREQ_HIGH;
	check(HAL_ADC_Init(&adcHandle), fault::BringUpStep::Adc);
	check(HAL_ADCEx_Calibration_Start(&adcHandle), fault::BringUpStep::Adc);
}

SPI_HandleTypeDef& spi1()
{
	return spiHandle;
}

ADC_HandleTypeDef& adc1()
{
	return adcHandle;
}

} // namespace board
