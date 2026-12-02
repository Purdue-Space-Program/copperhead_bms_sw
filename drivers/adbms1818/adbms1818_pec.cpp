#include "adbms1818_pec.hpp"

#include <array>

namespace adbms1818
{

namespace
{

constexpr uint16_t kPecSeed = 16;
constexpr uint16_t kPecPolynomial = 0x4599;
constexpr uint16_t kPecTopBit = 0x4000;
constexpr uint16_t kPecMask = 0x7FFF;
constexpr unsigned kBitsPerByte = 8;
constexpr unsigned kByteToTopShift = 7;

constexpr uint16_t computePec15(const uint8_t* data, size_t length)
{
	uint16_t remainder = kPecSeed;
	for (size_t position = 0; position < length; ++position)
	{
		remainder = static_cast<uint16_t>(remainder ^ (static_cast<uint16_t>(data[position]) << kByteToTopShift));
		for (unsigned bit = 0; bit < kBitsPerByte; ++bit)
		{
			const bool topSet = (remainder & kPecTopBit) != 0U;
			remainder = static_cast<uint16_t>((remainder << 1U) & kPecMask);
			if (topSet)
			{
				remainder = static_cast<uint16_t>(remainder ^ kPecPolynomial);
			}
		}
	}
	return static_cast<uint16_t>(remainder << 1U);
}

constexpr std::array<uint8_t, 2> kWrcfgaCommandBytes = {0x00, 0x01};
constexpr uint16_t kWrcfgaCommandPec = 0x3D6E;
static_assert(computePec15(kWrcfgaCommandBytes.data(), kWrcfgaCommandBytes.size()) == kWrcfgaCommandPec);

} // namespace

uint16_t pec15(const uint8_t* data, size_t length)
{
	return computePec15(data, length);
}

} // namespace adbms1818
