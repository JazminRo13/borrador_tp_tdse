/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * motion_sensor.c - MPU-6500: decide si hay movimiento mirando cuánto cambia la aceleración de una
 * muestra a la siguiente (la suma de la variación de los tres ejes), y detecta si el sensor falla.
 * No usa la HAL, así que se prueba en la PC con muestras inventadas.
 */

/********************** inclusions *******************************************/

#include <stdbool.h>
#include "board.h"
#include "motion_sensor.h"

/********************** macros and definitions *******************************/

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

static int32_t variation(int16_t now, int16_t before);
static bool sample_moved(const int16_t *sample);
static void sample_save(const int16_t *sample);

/********************** internal data definition *****************************/

static motion_sensor_dta_t motion_sensor_dta;

/********************** external data declaration ****************************/

/********************** internal functions definition ************************/

static int32_t variation(int16_t now, int16_t before)
{
  int32_t delta = (int32_t)now - (int32_t)before;

  if (0 > delta)
  {
    delta = -delta;
  }
  return delta;
}

/* Verdadero si la suma de lo que cambió cada eje supera el umbral */
static bool sample_moved(const int16_t *sample)
{
  uint32_t i;
  int32_t total = 0;

  for (i = 0; MOTION_SAMPLE_VALUES > i; i++)
  {
    total = total + variation(sample[i], motion_sensor_dta.last_sample[i]);
  }
  return (MOTION_ACCEL_THR < total);
}

static void sample_save(const int16_t *sample)
{
  uint32_t i;

  for (i = 0; MOTION_SAMPLE_VALUES > i; i++)
  {
    motion_sensor_dta.last_sample[i] = sample[i];
  }
  motion_sensor_dta.have_last = true;
}

/********************** external functions definition ************************/

void motion_sensor_init(void)
{
  uint32_t i;

  for (i = 0; MOTION_SAMPLE_VALUES > i; i++)
  {
    motion_sensor_dta.last_sample[i] = 0;
  }
  motion_sensor_dta.status = MOT_MOVING;       // Empezar en movimiento: sin muestras no hay inmovilidad
  motion_sensor_dta.have_last = false;
  motion_sensor_dta.still_count = 0;
  motion_sensor_dta.good_count = 0;
  motion_sensor_dta.in_fault = false;
}

void motion_sensor_calibrate(void)
{
  motion_sensor_dta.have_last = false;
  motion_sensor_dta.still_count = 0;
  if (!motion_sensor_dta.in_fault)
  {
    motion_sensor_dta.status = MOT_MOVING;
  }
}

void motion_sensor_report_error(void)
{
  motion_sensor_dta.in_fault = true;
  motion_sensor_dta.good_count = 0;
  motion_sensor_dta.status = MOT_FAULT;
}

void motion_sensor_update(const int16_t *sample)
{
  if (!motion_sensor_dta.have_last)
  {
    sample_save(sample);            // Guardar la primera muestra como referencia
    return;
  }

  if (motion_sensor_dta.in_fault)
  {
    // Esperar varias muestras buenas seguidas para salir de la falla
    motion_sensor_dta.good_count++;
    if (MOTION_RECOVER_SAMPLES > motion_sensor_dta.good_count)
    {
      sample_save(sample);
      return;
    }
    motion_sensor_dta.in_fault = false;
    motion_sensor_dta.still_count = 0;
    motion_sensor_dta.status = MOT_MOVING;
  }

  if (sample_moved(sample))
  {
    motion_sensor_dta.still_count = 0;
    motion_sensor_dta.status = MOT_MOVING;
  }
  else
  {
    if (MOTION_HOLD_SAMPLES > motion_sensor_dta.still_count)
    {
      motion_sensor_dta.still_count++;
    }
    if (MOTION_HOLD_SAMPLES <= motion_sensor_dta.still_count)
    {
      motion_sensor_dta.status = MOT_STILL;
    }
  }
  sample_save(sample);
}

motion_status_t motion_sensor_get_status(void)
{
  return motion_sensor_dta.status;
}

/********************** end of file ******************************************/
