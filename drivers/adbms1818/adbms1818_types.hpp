#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace adbms1818
{

constexpr size_t kCellCount = 18;
constexpr size_t kNtcCount = 3;
constexpr size_t kCellGroupCount = 6;
constexpr size_t kGroupCount = 8;
constexpr size_t kValuesPerGroup = 3;

enum class Status : uint8_t
{
	Ok,
	PecMismatch,
	NoResponse,
	Stale,
	ConfigMismatch,
	Inhibited,
	NotInitialised,
	HalError
};

enum class InhibitReason : uint32_t
{
	None,
	Boot,
	Overvoltage,
	Undervoltage,
	Overtemperature,
	Overcurrent,
	CommLost,
	Other
};

enum class Group : uint8_t
{
	CVA,
	CVB,
	CVC,
	CVD,
	CVE,
	CVF,
	AUXA,
	AUXB
};

constexpr size_t index(Group group)
{
	return static_cast<size_t>(group);
}

struct Temperature
{
	int16_t deciCelsius;
	bool valid;
};

struct Measurement
{
	std::array<uint16_t, kCellCount> cell100uV;
	std::array<Temperature, kNtcCount> ntc;
	uint16_t ref2_100uV;
	std::array<Status, kGroupCount> status;
	std::array<uint16_t, kGroupCount> lastGoodSeq;
	Status config;
	uint16_t seq;
	uint32_t tick;
};

constexpr size_t kMaxMeasurementBytes = 100;
static_assert(sizeof(Measurement) <= kMaxMeasurementBytes);

struct Health
{
	uint32_t pecErrors;
	uint32_t noResponses;
	uint32_t staleReads;
	uint32_t configMismatches;
	uint32_t chipResets;
	uint32_t cfgReadPecErrors;
	uint32_t lastGoodCommandTick;
	uint32_t commandedMask;
	uint32_t readBackMask;
	InhibitReason inhibitReason;
	uint32_t inhibitSetTick;
	bool dtenHigh;
};

} // namespace adbms1818
