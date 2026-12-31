#include "ST7735_Cdriver.h"
#include <stdint.h>

typedef enum
{
	RGB444 = 0x03U,
	RGB565 = 0x05U,
	RGB666 = 0x06U,
} ST7735_PIXEL_FMT_t;

typedef enum
{
	SFTWR_RST      = 0x01U,
	RD_DISP_ID     = 0x04U,
	RD_DISP_STATUS = 0x09U,
	RD_PWR_MODE    = 0x0AU,
	RD_MADCTL      = 0x0BU,
	RD_PIXEL_FMT   = 0x0CU,
	RD_IMG_MODE    = 0x0DU,
	RD_SIG_MODE    = 0x0EU,
	RD_DIAGNOSTIC  = 0x0FU,
	SLP_IN_BST_OFF = 0x10U,
	SLP_OUT_BST_ON = 0x11U,
	PARTIAL_MD_ON  = 0x12U,
	PARTIAL_MD_OFF = 0x13U,
	NML_INVSN_ON   = 0x20U,
	NML_INVSN_OFF  = 0x21U,
	GAM_SELECT     = 0x26U,
	DISP_OFF       = 0x28U,
	DISP_ON        = 0x29U,
	COL_ADDR_RANGE = 0x2AU,
	ROW_ADDR_RANGE = 0x2BU,
	GRAM_WRT       = 0x2CU,
	RGB_SET        = 0x2DU,
	GRAM_RD        = 0x2EU,
	SET_PARTIAL    = 0x30U, // then send start ptr, then end ptr
	SET_SCRL_AREA  = 0x33U,
	TEAR_EFFCT_OFF = 0x34U,
	SET_TEAR_EFFCT = 0x35U,
	MEM_DATA_CTRL  = 0x36U,
	SCRL_START_PTR = 0x37U,
	IDLE_MD_OFF    = 0x38U,
	IDLE_MD_ON     = 0x39U,
	INTF_PIXEL_FMT = 0x3AU,
	RD_ID1         = 0xDAU,
	RD_ID2         = 0xDBU,
	RD_ID3         = 0xDCU,
} ST7735_SYS_CMDS_t;

typedef enum
{
	FRM_CTL_NM_MD = 0xB1U,
	FRM_CTL_IDLE  = 0xB2U,
	FRM_CTL_PTL   = 0xB3U,
	INV_CTRL      = 0xB4U,
	PWR_CTRL1     = 0xC0U,
	PWR_CTRL2     = 0xC1U,
	PWR_CTRL3     = 0xC2U,
	PWR_CTRL4     = 0xC3U,
	PWR_CTRL5     = 0xC4U,
	VCOM_CTRL     = 0xC5U,
	VCOM_OFFSET   = 0xC7U,
	WRT_LCM_INID2 = 0xD1U,
	WRT_PJT_INID3 = 0xD2U,
	NVM_CTRL1     = 0xD9U,
	NVM_CTRL2     = 0xDEU,
	NVM_CTRL3     = 0xDFU,
	GAM_ADD_PLRT  = 0xE0U,
	GAM_SUB_PLRT  = 0xE1U,
	GATE_CLK      = 0xFCU,
} ST7735_PANEL_CMDS_t;

typedef enum
{
	COL_INV_NM   = 0x01U,
	COL_INV_IDLE = 0x02U,
	COL_INV_PTL  = 0x04U,
	COL_INV_ALL  = 0x07U,
	DOT_INV_ALL  = 0x00U,
} ST7735_INVERSION_t;

uint8_t st7735_icmds[] = {
	SFTWR_RST,
	SLP_OUT_BST_ON,

	// Configure frame rate
	// * normal mode
	// * 60 Hz
	FRM_CTL_NM_MD,
	0x01U,
	0x2CU,
	0x2DU,
	// * idle mode
	// * 60 Hz
	FRM_CTL_IDLE,
	0x01U,
	0x2CU,
	0x2DU,
	// * partial mode
	// * 60 Hz
	FRM_CTL_PTL,
	0x01U,
	0x2CU,
	0x2DU,
	0x01U,
	0x2CU,
	0x2DU,

	// Configure inversion
	INV_CTRL,
	COL_INV_ALL,

	// Configure power
	// * set GVDD
	PWR_CTRL1,
	0xA2U, // VADD = 5, GVDD = 4.6
	0x02U, // GVCL = -4.6
	0x84U, // Auto mode
	// * set VGH/VGL
	PWR_CTRL2,
	0xC5U, // VGH25 = 2.4
	       // VGH = 2 * AVDD + VGH25 - 0.5
	       // VGL = -10
	// * normal mode
	PWR_CTRL3,
	0x0AU, // AP = Medium Low (Amount of Current in Operational Amplifier)
	       // SAP = Small (Amount of Current in Operational Amplifier)
	0x00U, // DCA = BCLK/1 | BCLK/1 | BCLK/1 | BCLK/3 | BCLK/1
	// * idle mode
	PWR_CTRL4,
	0x8AU, // AP = Medium Low
	       // SAP = Small
	0x2AU, // DCB = BCLK/2 | BCLK/2 | BCLK/2 | BCLK/4 | BCLK/2
	// * partial mode
	PWR_CTRL5,
	0x8AU, // AP = Medium Low
	       // SAP = Small
	0xEEU, // DCB = BCLK/2 | BCLK/4 | BCLK/2 | BCLK/4 | BCLK/4
	// * set VCOM
	VCOM_CTRL,
	0x0EU, // VCOM = -0.775

	// Memory data access
	MEM_DATA_CTRL,
	0x80U, // MY = 1, MX = 0, MV = 0, ML = 0
	       // RGB = 0(RGB mode), MH = 0

	// Gamma colibration
	GAM_ADD_PLRT,
	0x0FU,
	0x1AU,
	0x0FU,
	0x18U,
	0x2FU,
	0x28U,
	0x20U,
	0x22U,
	0x1FU,
	0x1BU,
	0x23U,
	0x37U,
	0x00U,
	0x07U,
	0x02U,
	0x10U,

	GAM_SELECT,
	0x0FU,
	0x1BU,
	0x0FU,
	0x17U,
	0x33U,
	0x2CU,
	0x29U,
	0x2EU,
	0x30U,
	0x30U,
	0x39U,
	0x3FU,
	0x00U,
	0x07U,
	0x03U,
	0x10U,

	// Set X_start & X_end
	COL_ADDR_RANGE,
	0x00U, // X_start = 0
	0x00U,
	0x00U, // X_end = 127
	0x7FU,

	// Set Y_start & Y_end
	ROW_ADDR_RANGE,
	0x00U, // Y_start = 0
	0x00U,
	0x00U, // Y_end = 63
	0x3FU,

	// Frame format
	INTF_PIXEL_FMT,
	RGB565,

	// Display on
	DISP_ON,
};
