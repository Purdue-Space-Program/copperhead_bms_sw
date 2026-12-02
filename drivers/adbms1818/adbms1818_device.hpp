#pragma once

#include <cstdint>

#include "adbms1818_codec.hpp"
#include "adbms1818_port.hpp"
#include "adbms1818_registers.hpp"
#include "adbms1818_types.hpp"

namespace adbms1818
{

struct ConfigReadBack
{
	uint32_t dccMask;
	bool dten;
};

struct CycleReport
{
	ConfigReadBack config;
	bool chipReset;
	bool cfgReadPecError;
};

class Adbms1818Device
{
  public:
	explicit Adbms1818Device(Adbms1818Port& port);

	void wake();
	Status writeConfig(uint32_t dccMask);
	Status readConfig(ConfigShadow& out);
	Status writeAndVerify(uint32_t dccMask, ConfigReadBack& readBack);
	Status runCycle(uint32_t dccMask, Measurement& work, CycleReport& report);

  private:
	Status sendCommand(uint16_t code);
	Status writeGroup(uint16_t code, const GroupData& data);
	Status readGroup(uint16_t code, GroupFrame& frame);
	Status verifyConfig(uint32_t dccMask, ConfigReadBack& readBack);
	Status readGroups(Measurement& work);

	Adbms1818Port& port_;
};

} // namespace adbms1818
