#include "lcd.h"
#include "lcd_font24.h"
#include <string.h>

#define LCD_SPI hspi4

/* Backlight macros — pins defined in main.h */
#define LCD_BL_ON   HAL_GPIO_WritePin(LCD_BL_GPIO_Port, LCD_BL_Pin, GPIO_PIN_SET)
#define LCD_BL_OFF  HAL_GPIO_WritePin(LCD_BL_GPIO_Port, LCD_BL_Pin, GPIO_PIN_RESET)

/* DC pin macros */
#define LCD_DC_CMD  HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_RESET)
#define LCD_DC_DATA HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_SET)

/* LCD state */
struct {
    uint16_t Color;
    uint16_t BackColor;
    uint8_t  Direction;
    uint16_t Width;
    uint16_t Height;
    uint8_t  X_Offset;
    uint8_t  Y_Offset;
} LCD;

static pFONT *LCD_AsciiFonts;
static uint16_t LCD_Buff[1024];

/*==============================================================================
 * Low-level SPI helpers
 *============================================================================*/

static HAL_StatusTypeDef LCD_SPI_WaitFlag(SPI_HandleTypeDef *hspi, uint32_t Flag,
                                           FlagStatus Status, uint32_t Tickstart,
                                           uint32_t Timeout)
{
    while ((__HAL_SPI_GET_FLAG(hspi, Flag) ? SET : RESET) == Status) {
        if ((((HAL_GetTick() - Tickstart) >= Timeout) && (Timeout != HAL_MAX_DELAY))
            || (Timeout == 0U))
            return HAL_TIMEOUT;
    }
    return HAL_OK;
}

static void LCD_SPI_CloseTransfer(SPI_HandleTypeDef *hspi)
{
    uint32_t itflag = hspi->Instance->SR;
    __HAL_SPI_CLEAR_EOTFLAG(hspi);
    __HAL_SPI_CLEAR_TXTFFLAG(hspi);
    __HAL_SPI_DISABLE(hspi);
    __HAL_SPI_DISABLE_IT(hspi, (SPI_IT_EOT | SPI_IT_TXP | SPI_IT_RXP | SPI_IT_DXP |
                                 SPI_IT_UDR | SPI_IT_OVR | SPI_IT_FRE | SPI_IT_MODF));
    CLEAR_BIT(hspi->Instance->CFG1, SPI_CFG1_TXDMAEN | SPI_CFG1_RXDMAEN);
    if ((itflag & SPI_FLAG_UDR) != 0UL) {
        SET_BIT(hspi->ErrorCode, HAL_SPI_ERROR_UDR);
        __HAL_SPI_CLEAR_UDRFLAG(hspi);
    }
    if ((itflag & SPI_FLAG_MODF) != 0UL) {
        SET_BIT(hspi->ErrorCode, HAL_SPI_ERROR_MODF);
        __HAL_SPI_CLEAR_MODFFLAG(hspi);
    }
    if ((itflag & SPI_FLAG_FRE) != 0UL) {
        SET_BIT(hspi->ErrorCode, HAL_SPI_ERROR_FRE);
        __HAL_SPI_CLEAR_FREFLAG(hspi);
    }
    hspi->TxXferCount = 0UL;
    hspi->RxXferCount = 0UL;
}

/* Bulk fill: transmit a single 16-bit value repeatedly (for clear/fill) */
static HAL_StatusTypeDef LCD_SPI_Fill(SPI_HandleTypeDef *hspi, uint16_t pData,
                                       uint32_t Size)
{
    uint32_t tickstart = HAL_GetTick();
    uint32_t Timeout = 1000;
    uint32_t data_32 = ((uint32_t)pData << 16) | pData;
    uint32_t count = Size;
    HAL_StatusTypeDef err = HAL_OK;

    if (Size == 0UL) return HAL_ERROR;

    __HAL_LOCK(hspi);
    hspi->State       = HAL_SPI_STATE_BUSY_TX;
    hspi->ErrorCode   = HAL_SPI_ERROR_NONE;
    hspi->pRxBuffPtr  = NULL;
    hspi->RxXferSize  = 0UL;
    hspi->RxXferCount = 0UL;
    hspi->TxISR       = NULL;
    hspi->RxISR       = NULL;

    MODIFY_REG(hspi->Instance->CR2, SPI_CR2_TSIZE, 0);
    __HAL_SPI_ENABLE(hspi);

    if (hspi->Init.Mode == SPI_MODE_MASTER)
        SET_BIT(hspi->Instance->CR1, SPI_CR1_CSTART);

    while (count > 0UL) {
        if (__HAL_SPI_GET_FLAG(hspi, SPI_FLAG_TXP)) {
            if ((count > 1UL) && (hspi->Init.FifoThreshold > SPI_FIFO_THRESHOLD_01DATA)) {
                *((__IO uint32_t *)&hspi->Instance->TXDR) = data_32;
                count -= 2UL;
            } else {
                *((__IO uint16_t *)&hspi->Instance->TXDR) = pData;
                count--;
            }
        } else {
            if ((((HAL_GetTick() - tickstart) >= Timeout) && (Timeout != HAL_MAX_DELAY))
                || (Timeout == 0U)) {
                LCD_SPI_CloseTransfer(hspi);
                __HAL_UNLOCK(hspi);
                SET_BIT(hspi->ErrorCode, HAL_SPI_ERROR_TIMEOUT);
                hspi->State = HAL_SPI_STATE_READY;
                return HAL_ERROR;
            }
        }
    }

    if (LCD_SPI_WaitFlag(hspi, SPI_SR_TXC, RESET, tickstart, Timeout) != HAL_OK)
        SET_BIT(hspi->ErrorCode, HAL_SPI_ERROR_FLAG);

    SET_BIT(hspi->Instance->CR1, SPI_CR1_CSUSP);
    if (LCD_SPI_WaitFlag(hspi, SPI_FLAG_SUSP, RESET, tickstart, Timeout) != HAL_OK)
        SET_BIT(hspi->ErrorCode, HAL_SPI_ERROR_FLAG);

    LCD_SPI_CloseTransfer(hspi);
    SET_BIT(hspi->Instance->IFCR, SPI_IFCR_SUSPC);
    __HAL_UNLOCK(hspi);
    hspi->State = HAL_SPI_STATE_READY;

    return (hspi->ErrorCode != HAL_SPI_ERROR_NONE) ? HAL_ERROR : err;
}

/* Bulk buffer transmit for pixel data arrays */
static HAL_StatusTypeDef LCD_SPI_FillBuffer(SPI_HandleTypeDef *hspi,
                                             uint16_t *pData, uint32_t Size)
{
    uint32_t tickstart = HAL_GetTick();
    uint32_t Timeout = 1000;
    uint32_t count = Size;
    HAL_StatusTypeDef err = HAL_OK;

    if (Size == 0UL) return HAL_ERROR;

    __HAL_LOCK(hspi);
    hspi->State       = HAL_SPI_STATE_BUSY_TX;
    hspi->ErrorCode   = HAL_SPI_ERROR_NONE;
    hspi->pRxBuffPtr  = NULL;
    hspi->RxXferSize  = 0UL;
    hspi->RxXferCount = 0UL;
    hspi->TxISR       = NULL;
    hspi->RxISR       = NULL;

    MODIFY_REG(hspi->Instance->CR2, SPI_CR2_TSIZE, 0);
    __HAL_SPI_ENABLE(hspi);

    if (hspi->Init.Mode == SPI_MODE_MASTER)
        SET_BIT(hspi->Instance->CR1, SPI_CR1_CSTART);

    while (count > 0UL) {
        if (__HAL_SPI_GET_FLAG(hspi, SPI_FLAG_TXP)) {
            if ((count > 1UL) && (hspi->Init.FifoThreshold > SPI_FIFO_THRESHOLD_01DATA)) {
                *((__IO uint32_t *)&hspi->Instance->TXDR) = *((uint32_t *)pData);
                pData += 2;
                count -= 2;
            } else {
                *((__IO uint16_t *)&hspi->Instance->TXDR) = *pData;
                pData += 1;
                count--;
            }
        } else {
            if ((((HAL_GetTick() - tickstart) >= Timeout) && (Timeout != HAL_MAX_DELAY))
                || (Timeout == 0U)) {
                LCD_SPI_CloseTransfer(hspi);
                __HAL_UNLOCK(hspi);
                SET_BIT(hspi->ErrorCode, HAL_SPI_ERROR_TIMEOUT);
                hspi->State = HAL_SPI_STATE_READY;
                return HAL_ERROR;
            }
        }
    }

    if (LCD_SPI_WaitFlag(hspi, SPI_SR_TXC, RESET, tickstart, Timeout) != HAL_OK)
        SET_BIT(hspi->ErrorCode, HAL_SPI_ERROR_FLAG);

    SET_BIT(hspi->Instance->CR1, SPI_CR1_CSUSP);
    if (LCD_SPI_WaitFlag(hspi, SPI_FLAG_SUSP, RESET, tickstart, Timeout) != HAL_OK)
        SET_BIT(hspi->ErrorCode, HAL_SPI_ERROR_FLAG);

    LCD_SPI_CloseTransfer(hspi);
    SET_BIT(hspi->Instance->IFCR, SPI_IFCR_SUSPC);
    __HAL_UNLOCK(hspi);
    hspi->State = HAL_SPI_STATE_READY;

    return (hspi->ErrorCode != HAL_SPI_ERROR_NONE) ? HAL_ERROR : err;
}

/*==============================================================================
 * Fundamental LCD primitives
 *============================================================================*/

static void LCD_WriteCommand(uint8_t cmd)
{
    LCD_DC_CMD;
    HAL_SPI_Transmit(&LCD_SPI, &cmd, 1, 1000);
}

static void LCD_WriteData_8bit(uint8_t data)
{
    LCD_DC_DATA;
    HAL_SPI_Transmit(&LCD_SPI, &data, 1, 1000);
}

static void LCD_WriteData_16bit(uint16_t data)
{
    uint8_t buf[2];
    LCD_DC_DATA;
    buf[0] = data >> 8;
    buf[1] = data;
    HAL_SPI_Transmit(&LCD_SPI, buf, 2, 1000);
}

static void LCD_WriteBuff(uint16_t *DataBuff, uint16_t DataSize)
{
    LCD_DC_DATA;
    LCD_SPI.Init.DataSize = SPI_DATASIZE_16BIT;
    HAL_SPI_Init(&LCD_SPI);
    HAL_SPI_Transmit(&LCD_SPI, (uint8_t *)DataBuff, DataSize, 1000);
    LCD_SPI.Init.DataSize = SPI_DATASIZE_8BIT;
    HAL_SPI_Init(&LCD_SPI);
}

/*==============================================================================
 * Configuration
 *============================================================================*/

void LCD_SetAddress(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    LCD_WriteCommand(0x2A);  /* CASET */
    LCD_WriteData_16bit(x1 + LCD.X_Offset);
    LCD_WriteData_16bit(x2 + LCD.X_Offset);

    LCD_WriteCommand(0x2B);  /* RASET */
    LCD_WriteData_16bit(y1 + LCD.Y_Offset);
    LCD_WriteData_16bit(y2 + LCD.Y_Offset);

    LCD_WriteCommand(0x2C);  /* RAMWR */
}

void LCD_SetColor(uint32_t Color)
{
    uint16_t r = (uint16_t)((Color & 0x00F80000) >> 8);
    uint16_t g = (uint16_t)((Color & 0x0000FC00) >> 5);
    uint16_t b = (uint16_t)((Color & 0x000000F8) >> 3);
    LCD.Color = r | g | b;
}

void LCD_SetBackColor(uint32_t Color)
{
    uint16_t r = (uint16_t)((Color & 0x00F80000) >> 8);
    uint16_t g = (uint16_t)((Color & 0x0000FC00) >> 5);
    uint16_t b = (uint16_t)((Color & 0x000000F8) >> 3);
    LCD.BackColor = r | g | b;
}

void LCD_SetDirection(uint8_t direction)
{
    LCD.Direction = direction;
    if (direction == Direction_V) {
        LCD_WriteCommand(0x36);
        LCD_WriteData_8bit(0x00);
        LCD.X_Offset = 0;
        LCD.Y_Offset = 20;
        LCD.Width    = LCD_Width;
        LCD.Height   = LCD_Height;
    } else if (direction == Direction_H) {
        LCD_WriteCommand(0x36);
        LCD_WriteData_8bit(0x70);
        LCD.X_Offset = 20;
        LCD.Y_Offset = 0;
        LCD.Width    = LCD_Height;
        LCD.Height   = LCD_Width;
    } else if (direction == Direction_V_Flip) {
        LCD_WriteCommand(0x36);
        LCD_WriteData_8bit(0xC0);
        LCD.X_Offset = 0;
        LCD.Y_Offset = 20;
        LCD.Width    = LCD_Width;
        LCD.Height   = LCD_Height;
    } else if (direction == Direction_H_Flip) {
        LCD_WriteCommand(0x36);
        LCD_WriteData_8bit(0xA0);
        LCD.X_Offset = 20;
        LCD.Y_Offset = 0;
        LCD.Width    = LCD_Height;
        LCD.Height   = LCD_Width;
    }
}

void LCD_SetAsciiFont(pFONT *fonts)
{
    LCD_AsciiFonts = fonts;
}

/*==============================================================================
 * Drawing
 *============================================================================*/

void LCD_Clear(void)
{
    LCD_SetAddress(0, 0, LCD.Width - 1, LCD.Height - 1);
    LCD_DC_DATA;
    LCD_SPI.Init.DataSize = SPI_DATASIZE_16BIT;
    HAL_SPI_Init(&LCD_SPI);
    LCD_SPI_Fill(&LCD_SPI, LCD.BackColor, LCD.Width * LCD.Height);
    LCD_SPI.Init.DataSize = SPI_DATASIZE_8BIT;
    HAL_SPI_Init(&LCD_SPI);
}

void LCD_ClearRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    LCD_SetAddress(x, y, x + width - 1, y + height - 1);
    LCD_DC_DATA;
    LCD_SPI.Init.DataSize = SPI_DATASIZE_16BIT;
    HAL_SPI_Init(&LCD_SPI);
    LCD_SPI_Fill(&LCD_SPI, LCD.BackColor, width * height);
    LCD_SPI.Init.DataSize = SPI_DATASIZE_8BIT;
    HAL_SPI_Init(&LCD_SPI);
}

void LCD_DrawPoint(uint16_t x, uint16_t y, uint32_t color)
{
    LCD_SetAddress(x, y, x, y);
    LCD_WriteData_16bit(color);
}

void LCD_CopyBuffer(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                    uint16_t *DataBuff)
{
    LCD_SetAddress(x, y, x + width - 1, y + height - 1);
    LCD_DC_DATA;
    LCD_SPI.Init.DataSize = SPI_DATASIZE_16BIT;
    HAL_SPI_Init(&LCD_SPI);
    LCD_SPI_FillBuffer(&LCD_SPI, DataBuff, width * height);
    LCD_SPI.Init.DataSize = SPI_DATASIZE_8BIT;
    HAL_SPI_Init(&LCD_SPI);
}

/*==============================================================================
 * Character rendering (ASCII only)
 *============================================================================*/

void LCD_DisplayChar(uint16_t x, uint16_t y, uint8_t c)
{
    uint16_t i = 0, counter, w = 0;
    uint8_t  disChar;
    uint16_t index;

    c = c - 32;  /* ASCII offset */

    for (index = 0; index < LCD_AsciiFonts->Sizes; index++) {
        disChar = LCD_AsciiFonts->pTable[c * LCD_AsciiFonts->Sizes + index];
        for (counter = 0; counter < 8; counter++) {
            LCD_Buff[i] = (disChar & 0x01) ? LCD.Color : LCD.BackColor;
            disChar >>= 1;
            i++;
            w++;
            if (w == LCD_AsciiFonts->Width) {
                w = 0;
                break;
            }
        }
    }
    LCD_SetAddress(x, y, x + LCD_AsciiFonts->Width - 1,
                   y + LCD_AsciiFonts->Height - 1);
    LCD_WriteBuff(LCD_Buff, LCD_AsciiFonts->Width * LCD_AsciiFonts->Height);
}

void LCD_DisplayString(uint16_t x, uint16_t y, char *p)
{
    while ((x < LCD.Width) && (*p != 0)) {
        LCD_DisplayChar(x, y, *p);
        x += LCD_AsciiFonts->Width;
        p++;
    }
}

/*==============================================================================
 * ST7789V2 Initialization
 *============================================================================*/

void LCD_Init(void)
{
    /* SPI4 hardware already initialized by CubeMX (MX_SPI4_Init) */

    HAL_Delay(10);  /* wait for LCD power-on reset */

    /* MADCTL: top-to-bottom, left-to-right, RGB order */
    LCD_WriteCommand(0x36);
    LCD_WriteData_8bit(0x00);

    /* COLMOD: 16-bit/pixel (RGB565) */
    LCD_WriteCommand(0x3A);
    LCD_WriteData_8bit(0x05);

    /* Porch control */
    LCD_WriteCommand(0xB2);
    LCD_WriteData_8bit(0x0C);
    LCD_WriteData_8bit(0x0C);
    LCD_WriteData_8bit(0x00);
    LCD_WriteData_8bit(0x33);
    LCD_WriteData_8bit(0x33);

    /* Gate control: VGH=13.26V, VGL=-10.43V */
    LCD_WriteCommand(0xB7);
    LCD_WriteData_8bit(0x35);

    /* VCOMS: VCOM=1.35V */
    LCD_WriteCommand(0xBB);
    LCD_WriteData_8bit(0x19);

    /* LCM control */
    LCD_WriteCommand(0xC0);
    LCD_WriteData_8bit(0x2C);

    /* VDV/VRH power */
    LCD_WriteCommand(0xC2);
    LCD_WriteData_8bit(0x01);

    /* VRH voltage */
    LCD_WriteCommand(0xC3);
    LCD_WriteData_8bit(0x12);

    /* VDV voltage */
    LCD_WriteCommand(0xC4);
    LCD_WriteData_8bit(0x20);

    /* Frame rate: 60fps */
    LCD_WriteCommand(0xC6);
    LCD_WriteData_8bit(0x0F);

    /* Power control */
    LCD_WriteCommand(0xD0);
    LCD_WriteData_8bit(0xA4);
    LCD_WriteData_8bit(0xA1);

    /* Positive gamma correction (14 bytes) */
    LCD_WriteCommand(0xE0);
    LCD_WriteData_8bit(0xD0); LCD_WriteData_8bit(0x04);
    LCD_WriteData_8bit(0x0D); LCD_WriteData_8bit(0x11);
    LCD_WriteData_8bit(0x13); LCD_WriteData_8bit(0x2B);
    LCD_WriteData_8bit(0x3F); LCD_WriteData_8bit(0x54);
    LCD_WriteData_8bit(0x4C); LCD_WriteData_8bit(0x18);
    LCD_WriteData_8bit(0x0D); LCD_WriteData_8bit(0x0B);
    LCD_WriteData_8bit(0x1F); LCD_WriteData_8bit(0x23);

    /* Negative gamma correction (14 bytes) */
    LCD_WriteCommand(0xE1);
    LCD_WriteData_8bit(0xD0); LCD_WriteData_8bit(0x04);
    LCD_WriteData_8bit(0x0C); LCD_WriteData_8bit(0x11);
    LCD_WriteData_8bit(0x13); LCD_WriteData_8bit(0x2C);
    LCD_WriteData_8bit(0x3F); LCD_WriteData_8bit(0x44);
    LCD_WriteData_8bit(0x51); LCD_WriteData_8bit(0x2F);
    LCD_WriteData_8bit(0x1F); LCD_WriteData_8bit(0x1F);
    LCD_WriteData_8bit(0x20); LCD_WriteData_8bit(0x23);

    /* Display inversion ON (required for IPS panel) */
    LCD_WriteCommand(0x21);

    /* Sleep OUT */
    LCD_WriteCommand(0x11);
    HAL_Delay(120);

    /* Display ON */
    LCD_WriteCommand(0x29);

    /* Set default state */
    LCD_SetDirection(Direction_V);
    LCD_SetBackColor(LCD_BLACK);
    LCD_SetColor(LCD_WHITE);
    LCD_Clear();
    LCD_SetAsciiFont((pFONT *)&ASCII_Font24);
    LCD_BL_ON;
}
