#ifndef __LCD_H__
#define __LCD_H__

#include "main.h"
#include "spi.h"

#ifdef __cplusplus
extern "C" {
#endif

/*-------------------------- Screen dimensions --------------------------*/
#define LCD_Width   240
#define LCD_Height  280

/*-------------------------- Display directions -------------------------*/
#define Direction_H       0
#define Direction_H_Flip  1
#define Direction_V       2
#define Direction_V_Flip  3

/*-------------------------- Number display mode ------------------------*/
#define Fill_Zero   0
#define Fill_Space  1

/*-------------------------- Colors (24-bit RGB888) ---------------------*/
#define LCD_WHITE       0xFFFFFF
#define LCD_BLACK       0x000000

#define LCD_BLUE        0x0000FF
#define LCD_GREEN       0x00FF00
#define LCD_RED         0xFF0000
#define LCD_CYAN        0x00FFFF
#define LCD_MAGENTA     0xFF00FF
#define LCD_YELLOW      0xFFFF00
#define LCD_GREY        0x2C2C2C

#define LIGHT_BLUE      0x8080FF
#define LIGHT_GREEN     0x80FF80
#define LIGHT_RED       0xFF8080
#define LIGHT_CYAN      0x80FFFF
#define LIGHT_MAGENTA   0xFF80FF
#define LIGHT_YELLOW    0xFFFF80
#define LIGHT_GREY      0xA3A3A3

#define DARK_BLUE       0x000080
#define DARK_GREEN      0x008000
#define DARK_RED        0x800000
#define DARK_CYAN       0x008080
#define DARK_MAGENTA    0x800080
#define DARK_YELLOW     0x808000
#define DARK_GREY       0x404040

/*-------------------------- Font structure -----------------------------*/
typedef struct _pFont
{
    const uint8_t    *pTable;
    uint16_t          Width;
    uint16_t          Height;
    uint16_t          Sizes;
    uint16_t          Table_Rows;
} pFONT;

/*-------------------------- Function prototypes ------------------------*/
void LCD_Init(void);
void LCD_Clear(void);
void LCD_ClearRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height);

void LCD_SetAddress(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void LCD_SetColor(uint32_t Color);
void LCD_SetBackColor(uint32_t Color);
void LCD_SetDirection(uint8_t direction);

void LCD_SetAsciiFont(pFONT *fonts);
void LCD_DisplayChar(uint16_t x, uint16_t y, uint8_t c);
void LCD_DisplayString(uint16_t x, uint16_t y, char *p);

void LCD_DrawPoint(uint16_t x, uint16_t y, uint32_t color);
void LCD_CopyBuffer(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t *DataBuff);

#ifdef __cplusplus
}
#endif

#endif /* __LCD_H__ */
