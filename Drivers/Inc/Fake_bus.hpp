#ifndef FAKE_BUS_HPP
#define FAKE_BUS_HPP

#include "State_code.h"
#include "sim_screen.h"

struct FakeBus
{

	explicit constexpr FakeBus () noexcept {}

	static inline int
	Read (uint8_t *buffer, uint16_t data_length)
	{
		return STATE_NORMAL;
	}

	static inline int
	DMARead (uint8_t *buffer, uint16_t data_length)
	{
		return STATE_NORMAL;
	}

	static inline int
	Write (const uint8_t *data, uint16_t data_length)
	{
		return STATE_NORMAL;
	}

	static inline int
	DMAWrite (const uint8_t *data, uint16_t data_length)
	{
		if (data_length > 1 && data[0] == 0x40)
			Sim_present (data + 1);
		else
			Sim_present (data);
		return STATE_NORMAL;
	}
};

#endif // !FAKE_BUS_HPP
