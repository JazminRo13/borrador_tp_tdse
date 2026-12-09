/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * display.h - Manejo del LCD 16x2 (HD44780) a través del adaptador I2C PCF8574.
 *
 * La secuencia de inicio y los nombres de las funciones (displayInit,
 * displayCharPositionWrite, displayDataWrite) siguen el libro "A Beginner's Guide to
 * Designing Embedded System Applications on Arm Cortex-M Microcontrollers" (Arm
 * Education; Lutenberg, Gomez y Pernia), sección 6.2.3, y el display.c del TP3 de la
 * cátedra. Esta versión manda los datos por i2c_bus, sin esperas.
 */

#ifndef DISPLAY_H_
#define DISPLAY_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stdint.h>
#include <stdbool.h>

/********************** macros ***********************************************/

/********************** typedef **********************************************/

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/

/* displayInit()  inicia el LCD en modo de 4 bits. Es bloqueante y solo se usa al arrancar. Devuelve
 * falso si el LCD no contesta. */
extern bool displayInit(void);
/* displayCharPositionWrite(x, y)  mueve el cursor: x es la columna (0 a 15), y la fila (0 o 1).
 * Solo encola la transferencia: si la cola está llena devuelve falso y hay que volver a intentar en
 * el próximo tick. */
extern bool displayCharPositionWrite(uint8_t x, uint8_t y);
/* displayDataWrite(data)  escribe un carácter donde está el cursor. Solo encola la transferencia:
 * si la cola está llena devuelve falso y hay que volver a intentar en el próximo tick. */
extern bool displayDataWrite(char data);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_H_ */

/********************** end of file ******************************************/
