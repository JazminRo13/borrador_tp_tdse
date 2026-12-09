/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * motion_sensor.h - TDA del acelerómetro del MPU-6500: decide si el operario se mueve, está quieto
 * o si el sensor falló.
 *
 * No habla con el sensor: task_sensor lo lee por I2C y le pasa cada muestra (ax, ay y az).
 */

#ifndef MOTION_SENSOR_H_
#define MOTION_SENSOR_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stdint.h>

/********************** macros ***********************************************/

#define MOTION_SAMPLE_VALUES    (3u)    /* ax, ay, az */

/********************** typedef **********************************************/

typedef enum motion_status {
  MOT_MOVING = 0,
  MOT_STILL,
  MOT_FAULT
} motion_status_t;

/* Datos del MPU-6500: estado, muestra anterior y contadores */
typedef struct motion_sensor_dta {
  motion_status_t  status;        /* MOT_MOVING, MOT_STILL o MOT_FAULT */
  int16_t          last_sample[MOTION_SAMPLE_VALUES];   /* muestra anterior (ax, ay, az) */
  bool             have_last;     /* hay una muestra anterior con la cual comparar */
  uint32_t         still_count;   /* muestras seguidas sin variación (con MOTION_HOLD_SAMPLES: quieto) */
  uint32_t         good_count;    /* muestras buenas seguidas desde la falla (MOTION_RECOVER_SAMPLES: sale) */
  bool             in_fault;      /* el sensor está en falla (error del bus) */
} motion_sensor_dta_t;

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/

/* motion_sensor_init()  arranca en movimiento, sin falla. */
extern void motion_sensor_init(void);
/* motion_sensor_calibrate()  olvida la muestra anterior. La primera muestra que llegue después solo
 * queda como referencia. Se usa al volver a medir (por ejemplo, al salir del SETUP) para que el
 * rato sin medir no cuente como movimiento. */
extern void motion_sensor_calibrate(void);
/* motion_sensor_update(sample)  recibe una muestra: ax, ay y az en cuentas. Si la suma de lo que
 * cambió cada eje respecto de la muestra anterior supera el umbral, hay movimiento; si no lo supera
 * durante MOTION_HOLD_SAMPLES muestras seguidas, está quieto. */
extern void motion_sensor_update(const int16_t *sample);
/* motion_sensor_report_error()  avisa un error del bus I2C: el sensor pasa a falla. */
extern void motion_sensor_report_error(void);
/* motion_sensor_get_status()  devuelve MOT_MOVING, MOT_STILL o MOT_FAULT. */
extern motion_status_t motion_sensor_get_status(void);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* MOTION_SENSOR_H_ */

/********************** end of file ******************************************/
