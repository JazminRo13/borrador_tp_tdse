/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * display.c - LCD 16x2 (HD44780) con adaptador PCF8574 en I2C.
 *
 * La secuencia de inicio del HD44780 con el PCF8574 y los nombres de las funciones
 * (displayInit, displayCharPositionWrite, displayDataWrite) siguen el libro "A Beginner's
 * Guide to Designing Embedded System Applications on Arm Cortex-M Microcontrollers"
 * (Arm Education; Lutenberg, Gomez y Pernia), sección 6.2.3, y el display.c del TP3 de la
 * cátedra. Esta versión manda los datos por i2c_bus, sin esperas.
 *
 * Bits del PCF8574 (libro guía, sección 6.2.3):
 *   P7..P4 = D7..D4, P3 = luz de fondo, P2 = EN, P1 = RW, P0 = RS
 * Cada byte del LCD va en dos mitades de 4 bits, y cada mitad con EN en alto y después
 * en bajo: son 4 bytes por transferencia (unos 0,45 ms a 100 kHz).
 */

/********************** inclusions *******************************************/

#include "main.h"
#include "board.h"
#include "i2c_bus.h"
#include "display.h"

/********************** macros and definitions *******************************/

#define LCD_BIT_RS              (0x01u)
#define LCD_BIT_EN              (0x04u)
#define LCD_BIT_BL              (0x08u)

#define LCD_CMD_CLEAR           (0x01u)
#define LCD_CMD_ENTRY_MODE      (0x06u)     /* incrementa el cursor, sin desplazar */
#define LCD_CMD_DISPLAY_OFF     (0x08u)
#define LCD_CMD_DISPLAY_ON      (0x0Cu)     /* sin cursor ni parpadeo */
#define LCD_CMD_FUNCTION_4BIT   (0x28u)     /* 4 bits, 2 líneas, 5x8 */
#define LCD_CMD_SET_DDRAM       (0x80u)
#define LCD_ROW1_OFFSET         (0x40u)

#define LCD_INIT_TIMEOUT_MS     (10u)

/********************** internal data declaration ****************************/

extern I2C_HandleTypeDef hi2c1;

/********************** internal functions declaration ***********************/

static bool lcd_nibble_blocking(uint8_t nibble, bool rs);
static bool lcd_byte_blocking(uint8_t value, bool rs);
static bool lcd_byte_queue(uint8_t value, bool rs);

/********************** internal data definition *****************************/

/********************** external data declaration ****************************/

/********************** internal functions definition ************************/

/* Solo se usa dentro de displayInit() */
static bool lcd_nibble_blocking(uint8_t nibble, bool rs)
{
  uint8_t base;
  uint8_t frame[2];

  base = (uint8_t)(((nibble & 0x0Fu) << 4) | LCD_BIT_BL | (rs ? LCD_BIT_RS : 0u));
  frame[0] = (uint8_t)(base | LCD_BIT_EN);
  frame[1] = base;

  return (HAL_OK == HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(LCD_I2C_ADDR << 1), frame, 2,
                                            LCD_INIT_TIMEOUT_MS));
}

static bool lcd_byte_blocking(uint8_t value, bool rs)
{
  if (!lcd_nibble_blocking((uint8_t)(value >> 4), rs))
  {
    return false;
  }
  return lcd_nibble_blocking(value, rs);
}

static bool lcd_byte_queue(uint8_t value, bool rs)
{
  uint8_t base_hi;
  uint8_t base_lo;
  uint8_t frame[4];

  base_hi = (uint8_t)((value & 0xF0u) | LCD_BIT_BL | (rs ? LCD_BIT_RS : 0u));
  base_lo = (uint8_t)(((value & 0x0Fu) << 4) | LCD_BIT_BL | (rs ? LCD_BIT_RS : 0u));

  frame[0] = (uint8_t)(base_hi | LCD_BIT_EN);
  frame[1] = base_hi;
  frame[2] = (uint8_t)(base_lo | LCD_BIT_EN);
  frame[3] = base_lo;

  return i2c_bus_write(LCD_I2C_ADDR, frame, 4);
}

/********************** external functions definition ************************/

bool displayInit(void)
{
  HAL_Delay(50);                              /* espera a que el LCD termine de encender */

  /* Secuencia para pasar al modo de 4 bits */
  if (!lcd_nibble_blocking(0x03u, false)) { return false; }
  HAL_Delay(5);
  if (!lcd_nibble_blocking(0x03u, false)) { return false; }
  HAL_Delay(1);
  if (!lcd_nibble_blocking(0x03u, false)) { return false; }
  HAL_Delay(1);
  if (!lcd_nibble_blocking(0x02u, false)) { return false; }
  HAL_Delay(1);

  if (!lcd_byte_blocking(LCD_CMD_FUNCTION_4BIT, false)) { return false; }
  if (!lcd_byte_blocking(LCD_CMD_DISPLAY_OFF, false)) { return false; }
  if (!lcd_byte_blocking(LCD_CMD_CLEAR, false)) { return false; }
  HAL_Delay(2);                               /* el borrado tarda 1,52 ms */
  if (!lcd_byte_blocking(LCD_CMD_ENTRY_MODE, false)) { return false; }
  if (!lcd_byte_blocking(LCD_CMD_DISPLAY_ON, false)) { return false; }

  return true;
}

bool displayCharPositionWrite(uint8_t x, uint8_t y)
{
  uint8_t address;

  address = (uint8_t)(((0u == y) ? 0x00u : LCD_ROW1_OFFSET) + x);
  return lcd_byte_queue((uint8_t)(LCD_CMD_SET_DDRAM | address), false);
}

bool displayDataWrite(char data)
{
  return lcd_byte_queue((uint8_t)data, true);
}

/********************** end of file ******************************************/
