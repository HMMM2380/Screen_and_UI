#ifndef __STATE_CODE_H__
#define __STATE_CODE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

enum control_flag
{
	DO_NOTHONG  = 0,
	GPIO_TOGGLE = 1,
	UART_TX     = 2,
	UART_RX     = 3,
};

#define STATE_HAS_NO_RETURN

#define STATE_NORMAL             0
#define STATE_ARG_FAULT          -1
#define STATE_TIMEOUT            -2
#define STATE_SOFT_ERROR         -3
#define STATE_PRPHRL_CLOCK_FAULT -4
#define STATE_CMMNCT_FAULT       -5

#define STATE_NOT_NORMAL(x) (x)

#define CMM_I2C1_DMATXF_CODE   (0x01U << 0)
#define CMM_I2C2_DMATXF_CODE   (0x01U << 1)
#define CMM_I2C1_DMARXF_CODE   (0x01U << 2)
#define CMM_I2C2_DMARXF_CODE   (0x01U << 3)
#define CMM_USART1_DMATXF_CODE (0x01U << 4)
#define CMM_USART2_DMATXF_CODE (0x01U << 5)
#define CMM_USART1_DMARXF_CODE (0x01U << 6)
#define CMM_USART2_DMARXF_CODE (0x01U << 7)
#define CMM_SPI1_DMATXF_CODE   (0x01U << 8)
#define CMM_SPI2_DMATXF_CODE   (0x01U << 9)
#define CMM_SPI1_DMARXF_CODE   (0x01U << 10)
#define CMM_SPI2_DMARXF_CODE   (0x01U << 11)

extern volatile uint32_t cmm_status;

#define CMM_ITR_CMD(code, func)                                               \
	do {                                                                  \
		if (cmm_status & (code)) {                                    \
			CLEAR_BITS (cmm_status, (code));                      \
			func;                                                 \
			return;                                               \
		}                                                             \
	} while (0)

#define CHECK_ARG(args_fault, ret_val)                                        \
	if (args_fault) {                                                     \
		return ret_val;                                               \
	}

#define WAIT_TIMEOUT(counter)                                                 \
	if (!--(counter))                                                     \
		return STATE_TIMEOUT;

#define WAIT_FOR(state, counter)                                              \
	while (state)                                                         \
		if (!--(counter))

#ifdef __cplusplus
}
#endif

#endif
