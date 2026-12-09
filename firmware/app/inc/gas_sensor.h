/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * gas_sensor.h - TDA del MQ-2: pasa la lectura del ADC a porcentaje de la escala
 * (raw x 100 / 4095) y la compara con el umbral del perfil activo.
 *
 * El MQ-2 necesita calentarse antes de medir bien, así que al arrancar hay un
 * tiempo de precalentamiento en el que no se generan alarmas.
 */

#ifndef GAS_SENSOR_H_
#define GAS_SENSOR_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stdint.h>
#include <stdbool.h>

/********************** macros ***********************************************/

/********************** typedef **********************************************/

typedef enum gas_status {
  GAS_WARMUP = 0,
  GAS_OK,
  GAS_HIGH,
  GAS_FAULT
} gas_status_t;

/* Datos del MQ-2: lectura, estado, contadores de ventanas y umbral del perfil */
typedef struct gas_sensor_dta {
  uint8_t       percent;        /* gas en porcentaje de la escala, de la última ventana válida */
  gas_status_t  status;         /* GAS_WARMUP, GAS_OK, GAS_HIGH o GAS_FAULT */
  bool          valid;          /* hay una lectura válida y no hay falla */
  uint32_t      warmup_left;    /* ventanas de 100 ms que faltan de precalentamiento */
  uint8_t       bad_count;      /* ventanas malas seguidas: con GAS_FAULT_WINDOWS se da la falla */
  uint8_t       good_count;     /* ventanas buenas seguidas desde la falla: con GAS_RECOVER_WINDOWS se sale */
  bool          limits_set;     /* ya se cargaron el umbral y la histéresis del perfil */
  uint8_t       max_pct;        /* umbral de la alarma de gas, en porcentaje */
  uint8_t       hyst_pct;       /* histéresis, en porcentaje */
} gas_sensor_dta_t;

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/

/* gas_sensor_init()  arranca en precalentamiento. */
extern void gas_sensor_init(void);
/* gas_sensor_update(raw_prom)  recibe el promedio de una ventana de 100 ms del ADC. Una lectura
 * casi en cero no vale (sensor desconectado); con 3 ventanas malas seguidas, el sensor falla. */
extern void gas_sensor_update(uint16_t raw_prom);
/* gas_sensor_warmup_window()  cuenta una ventana de precalentamiento sin mirar la lectura. Se usa
 * en SETUP, donde no se mide. */
extern void gas_sensor_warmup_window(void);
/* gas_sensor_is_valid()  verdadero si hay lectura y el sensor no falló. */
extern bool gas_sensor_is_valid(void);
/* gas_sensor_get_percent()  gas en porcentaje de la escala. */
extern uint8_t gas_sensor_get_percent(void);
/* gas_sensor_get_status()  GAS_WARMUP, GAS_OK, GAS_HIGH o GAS_FAULT. */
extern gas_status_t gas_sensor_get_status(void);
/* gas_sensor_warmup_seconds()  segundos que faltan de precalentamiento, redondeados para arriba
 * (para la cuenta regresiva del arranque). */
extern uint16_t gas_sensor_warmup_seconds(void);
/* gas_sensor_set_limits(max, hyst)  umbral e histéresis del perfil, en porcentaje. */
extern void gas_sensor_set_limits(uint8_t max_pct, uint8_t hyst_pct);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* GAS_SENSOR_H_ */

/********************** end of file ******************************************/
