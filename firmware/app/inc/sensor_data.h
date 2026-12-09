/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * sensor_data.h - Estructura con las lecturas de todos los sensores.
 *
 * task_sensor es el único que la escribe. Cuando hay lecturas nuevas le avisa a task_system con
 * un solo evento, EV_SYS_SENSORS, que lleva un puntero a esta estructura (put_data_task_system()).
 * task_system la lee, compara los contadores con los que ya procesó y, según el modo en que esté,
 * les pasa los valores a los módulos temp_sensor, gas_sensor y motion_sensor.
 *
 * event            EV_SYS_SENSORS: el evento con el que se avisa.
 * adc_count        ventanas del ADC publicadas. Cambia cada 100 ms.
 * temp_raw, gas_raw
 *                  valores del ADC de la última ventana (promedio de 10 lecturas).
 * mpu_count        muestras del MPU-6500 publicadas. Cambia cada 50 ms.
 * mpu              ax, ay, az de la última muestra, en cuentas.
 * mpu_error_count  errores del MPU-6500 publicados (el bus no contestó o el chip no es conocido).
 */

#ifndef SENSOR_DATA_H_
#define SENSOR_DATA_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stdint.h>
#include "task_system_attribute.h"

/********************** macros ***********************************************/

#define SENSOR_MPU_VALUES   (3u)

/********************** typedef **********************************************/

typedef struct sensor_data {
  task_system_ev_t  event;
  uint32_t          adc_count;
  uint16_t          temp_raw;
  uint16_t          gas_raw;
  uint32_t          mpu_count;			 		//Cuántas muestras se publicaron. Sube 1 cada 50 ms
  int16_t           mpu[SENSOR_MPU_VALUES];   	//última muestra del acelerómetro: ax, ay, az
  uint32_t          mpu_error_count;			//Cuántos errores del MPU se publicaron
} sensor_data_t;

/********************** External data declaration ****************************/

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* SENSOR_DATA_H_ */

/********************** end of file ******************************************/
