/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * temp_sensor.c - LM35.
 *
 * Sigue el ejemplo 3.5 del libro guía (pp. 89 a 93 y 106 a 110): el LM35 entrega 10 mV/°C,
 * así que Temperatura [°C] = Lectura analógica x 3,3 V / 0,01 V/°C, y el ruido se baja
 * promediando 10 lecturas. Acá el promedio de 10 lecturas lo da adc_dma cada 100 ms.
 *
 * Con 10 mV/°C los milivoltios valen lo mismo que las décimas de grado (265 mV son 26,5 °C),
 * así que raw * 3300 / 4095 ya da décimas de grado.
 */

/********************** inclusions *******************************************/

#include "board.h"
#include "temp_sensor.h"

/********************** macros and definitions *******************************/

#define TEMP_ADC_FULL_SCALE     (4095)      /* ADC de 12 bits */
#define TEMP_FAULT_WINDOWS      (3u)        /* ventanas malas seguidas para dar falla */
#define TEMP_RECOVER_WINDOWS    (3u)        /* ventanas buenas seguidas para salir de la falla */

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

static void temp_update_status(int16_t temp_x10);

/********************** internal data definition *****************************/

static temp_sensor_dta_t temp_sensor_dta;

/********************** external data declaration ****************************/

/********************** internal functions definition ************************/

/* Alta y baja con histéresis: pasa a HIGH al superar el máximo y vuelve a OK cuando baja del
 * máximo menos la histéresis. Con el mínimo y LOW es lo mismo, al revés */
static void temp_update_status(int16_t temp_x10)
{
  if (!temp_sensor_dta.limits_set)
  {
    temp_sensor_dta.status = TEMP_OK;
    return;
  }

  if ((TEMP_HIGH == temp_sensor_dta.status) &&
      (temp_x10 > (int16_t)(temp_sensor_dta.max_x10 - temp_sensor_dta.hyst_x10)))
  {
    return;
  }
  if ((TEMP_LOW == temp_sensor_dta.status) &&
      (temp_x10 < (int16_t)(temp_sensor_dta.min_x10 + temp_sensor_dta.hyst_x10)))
  {
    return;
  }

  if (temp_x10 > temp_sensor_dta.max_x10)
  {
    temp_sensor_dta.status = TEMP_HIGH;
  }
  else if (temp_x10 < temp_sensor_dta.min_x10)
  {
    temp_sensor_dta.status = TEMP_LOW;
  }
  else
  {
    temp_sensor_dta.status = TEMP_OK;
  }
}

/********************** external functions definition ************************/

void temp_sensor_init(void)
{
  temp_sensor_dta.celsius_x10 = 0;
  temp_sensor_dta.status = TEMP_OK;
  temp_sensor_dta.valid = false;
  temp_sensor_dta.has_reference = false;
  temp_sensor_dta.bad_count = 0;
  temp_sensor_dta.good_count = 0;
  temp_sensor_dta.limits_set = false;
  temp_sensor_dta.min_x10 = 0;
  temp_sensor_dta.max_x10 = 0;
  temp_sensor_dta.hyst_x10 = 0;
}

void temp_sensor_update(uint16_t raw_prom)
{
  int32_t temp_x10;
  int32_t jump;
  bool invalid = false;

  // Convertir a décimas de grado: mV = raw * 3300 / 4095, y con 10 mV/°C las décimas valen mV
  temp_x10 = (((int32_t)raw_prom * (int32_t)LM35_VREF_MV) + (TEMP_ADC_FULL_SCALE / 2)) / TEMP_ADC_FULL_SCALE;

  // Descartar la lectura fuera del rango del LM35 (2 a 150 °C), por ejemplo sensor desconectado
  if ((temp_x10 < LM35_MIN_X10) || (temp_x10 > LM35_MAX_X10))
  {
    invalid = true;
  }
  else if (temp_sensor_dta.has_reference)
  {
    // Descartar los saltos grandes: al desconectar el LM35 la tensión pasa por valores intermedios
    jump = temp_x10 - temp_sensor_dta.celsius_x10;
    if (0 > jump)
    {
      jump = -jump;
    }
    if (LM35_MAX_JUMP_X10 < jump)
    {
      invalid = true;
    }
  }

  if (invalid)
  {
    temp_sensor_dta.good_count = 0;
    if (TEMP_FAULT_WINDOWS > temp_sensor_dta.bad_count)
    {
      temp_sensor_dta.bad_count++;
    }
    if (TEMP_FAULT_WINDOWS <= temp_sensor_dta.bad_count)
    {
      temp_sensor_dta.status = TEMP_FAULT;
      temp_sensor_dta.valid = false;
      temp_sensor_dta.has_reference = false;
    }
    return;
  }

  temp_sensor_dta.bad_count = 0;
  temp_sensor_dta.celsius_x10 = (int16_t)temp_x10;

  if (TEMP_FAULT == temp_sensor_dta.status)
  {
    // Esperar varias ventanas buenas seguidas para salir de la falla
    if (TEMP_RECOVER_WINDOWS > temp_sensor_dta.good_count)
    {
      temp_sensor_dta.good_count++;
    }
    if (TEMP_RECOVER_WINDOWS > temp_sensor_dta.good_count)
    {
      return;
    }
    temp_sensor_dta.status = TEMP_OK;
  }

  temp_sensor_dta.valid = true;
  temp_sensor_dta.has_reference = true;
  temp_update_status(temp_sensor_dta.celsius_x10);
}

int16_t temp_sensor_get_celsius_x10(void)
{
  return temp_sensor_dta.celsius_x10;
}

void temp_sensor_forget_reference(void)
{
  temp_sensor_dta.has_reference = false;
}

bool temp_sensor_is_valid(void)
{
  return temp_sensor_dta.valid;
}

temp_status_t temp_sensor_get_status(void)
{
  return temp_sensor_dta.status;
}

void temp_sensor_set_limits(int16_t min_x10, int16_t max_x10, int16_t hyst_x10)
{
  temp_sensor_dta.min_x10 = min_x10;
  temp_sensor_dta.max_x10 = max_x10;
  temp_sensor_dta.hyst_x10 = hyst_x10;
  temp_sensor_dta.limits_set = true;
}

/********************** end of file ******************************************/
