#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace adbms1818
{

struct NtcPoint
{
	uint16_t ratioX10000;
	int16_t deciCelsius;
};

constexpr size_t kNtcTableSize = 21;

constexpr std::array<NtcPoint, kNtcTableSize> kNtcTablePlaceholder = {{
    {8857, -200}, {8563, -150}, {8223, -100}, {7840, -50}, {7416, 0},   {6960, 50},  {6480, 100},
    {5986, 150},  {5490, 200},  {5000, 250},  {4526, 300}, {4076, 350}, {3654, 400}, {3265, 450},
    {2908, 500},  {2586, 550},  {2296, 600},  {2038, 650}, {1808, 700}, {1605, 750}, {1425, 800},
}};

} // namespace adbms1818
