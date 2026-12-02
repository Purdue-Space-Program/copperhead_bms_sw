#include "adbms1818_freshness.hpp"

#include "adbms1818_codec.hpp"
#include "adbms1818_limits.hpp"

namespace adbms1818
{

Status classifyGroup(const GroupFrame& frame)
{
	GroupData data{};
	const Status parsed = parseGroup(frame, data);
	if (parsed != Status::Ok)
	{
		return parsed;
	}
	GroupValues values{};
	return splitVoltages(data, values);
}

void resetFreshness(Measurement& measurement)
{
	measurement = Measurement{};
	measurement.status.fill(Status::NotInitialised);
	measurement.config = Status::NotInitialised;
	measurement.lastGoodSeq.fill(static_cast<uint16_t>(measurement.seq - kMaxConsecutiveFailures));
}

void recordGroup(Measurement& measurement, Group group, Status status)
{
	measurement.status[index(group)] = status;
	if (status == Status::Ok)
	{
		measurement.lastGoodSeq[index(group)] = measurement.seq;
		return;
	}
	if (failuresInARow(measurement, group) > kMaxConsecutiveFailures)
	{
		measurement.lastGoodSeq[index(group)] = static_cast<uint16_t>(measurement.seq - kMaxConsecutiveFailures);
	}
}

uint16_t failuresInARow(const Measurement& measurement, Group group)
{
	return static_cast<uint16_t>(measurement.seq - measurement.lastGoodSeq[index(group)]);
}

uint32_t ageMs(const Measurement& measurement, uint32_t now)
{
	return now - measurement.tick;
}

bool isFresh(const Measurement& measurement, Group group, uint32_t now, uint32_t maxAgeMs)
{
	return measurement.status[index(group)] == Status::Ok && measurement.lastGoodSeq[index(group)] == measurement.seq &&
	       ageMs(measurement, now) <= maxAgeMs;
}

bool isFaulted(const Measurement& measurement, Group group, uint32_t now)
{
	return failuresInARow(measurement, group) >= kMaxConsecutiveFailures || ageMs(measurement, now) > kMaxMeasurementAgeMs;
}

} // namespace adbms1818
