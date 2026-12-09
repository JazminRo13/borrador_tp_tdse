/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * temp_sensor.h - TDA del LM35: pasa la lectura del ADC a temperatura y la compara
 * con los umbrales del perfil activo.
 *
 * El LM35 entrega 10 mV/°C. La temperatura se guarda en décimas de grado para no usar float.
 */

#ifndef TEMP_SENSOR_H_
#define TEMP_SENSOR_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stdint.h>
#include <stdbool.h>

/********************** macros ***********************************************/

/********************** typedef **********************************************/

typedef enum temp_status {
  TEMP_OK = 0,
  TEMP_HIGH,
  TEMP_LOW,
  TEMP_FAULT
} temp_status_t;

/* Datos del LM35: lectura, estado, contadores de ventanas y umbrales del perfil */
typedef struct temp_sensor_dta {
  int16_t         celsius_x10;    /* última temperatura válida, en décimas de grado */
  temp_status_t   status;         /* TEMP_OK, TEMP_HIGH, TEMP_LOW o TEMP_FAULT */
  bool            valid;          /* hay una lectura válida y no hay falla */
  bool            has_reference;  /* hay una lectura anterior para medir el salto */
  uint8_t         bad_count;      /* ventanas malas seguidas: con TEMP_FAULT_WINDOWS se da la falla */
  uint8_t         good_count;     /* ventanas buenas seguidas desde la falla: con TEMP_RECOVER_WINDOWS se sale */
  bool            limits_set;     /* ya se cargaron los umbrales del perfil */
  int16_t         min_x10;        /* umbral de temperatura baja, en décimas de grado */
  int16_t         max_x10;        /* umbral de temperatura alta, en décimas de grado */
  int16_t         hyst_x10;       /* histéresis, en décimas de grado */
} temp_sensor_dta_t;

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/

/* temp_sensor_init()  arranca sin lectura válida. */
extern void temp_sensor_init(void);

/* temp_sensor_update(raw_prom)  recibe el promedio de una ventana de 100 ms del ADC. Fuera del
 * rango del LM35 (2 a 150 °C) la lectura no vale; con 3 ventanas malas seguidas, el sensor falla. */
extern void temp_sensor_update(uint16_t raw_prom);

/* temp_sensor_get_celsius_x10()  temperatura en décimas de °C. */
extern int16_t temp_sensor_get_celsius_x10(void);

/* temp_sensor_is_valid()  verdadero si hay lectura y el sensor no falló. */
extern bool temp_sensor_is_valid(void);

/* temp_sensor_forget_reference()  olvida la lectura anterior que usa el filtro de saltos. Se llama
 * mientras no se mide (INICIO y SETUP). */
extern void temp_sensor_forget_reference(void);

/* temp_sensor_get_status()  TEMP_OK, TEMP_HIGH, TEMP_LOW o TEMP_FAULT. */
extern temp_status_t temp_sensor_get_status(void);

/* temp_sensor_set_limits(min, max, hyst)  umbrales e histéresis del perfil, en décimas de °C. */
extern void temp_sensor_set_limits(int16_t min_x10, int16_t max_x10, int16_t hyst_x10);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TEMP_SENSOR_H_ */

/********************** end of file ******************************************/
