/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * gas_sensor.c - MQ-2: lee la salida analógica AO con el ADC.
 */

/********************** inclusions *******************************************/

#include <stdbool.h>
#include "board.h"
#include "gas_sensor.h"

/********************** macros and definitions *******************************/

#define GAS_ADC_FULL_SCALE      (4095ul)    /* ADC de 12 bits */
#define GAS_WINDOW_MS           (100ul)     /* una ventana del ADC cada 100 ms */
#define GAS_WARMUP_WINDOWS      (GAS_WARMUP_MS / GAS_WINDOW_MS)
#define GAS_FAULT_WINDOWS       (3u)        /* ventanas malas seguidas para dar falla */
#define GAS_RECOVER_WINDOWS     (3u)        /* ventanas buenas seguidas para salir de la falla */

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

static bool gas_raw_is_invalid(uint16_t raw);
static void gas_update_status(void);

/********************** internal data definition *****************************/

static gas_sensor_dta_t gas_sensor_dta;

/********************** external data declaration ****************************/

/********************** internal functions definition ************************/

/* La lectura no vale si está por debajo de GAS_MIN_RAW */
static bool gas_raw_is_invalid(uint16_t raw)
{
  return (raw < GAS_MIN_RAW);
}

/* Alta con histéresis: pasa a HIGH al superar el máximo y vuelve a OK cuando baja del
 * máximo menos la histéresis */
static void gas_update_status(void)
{
  if (!gas_sensor_dta.limits_set)
  {
    gas_sensor_dta.status = GAS_OK;
    return;
  }
  if ((GAS_HIGH == gas_sensor_dta.status) &&
      ((int)gas_sensor_dta.percent > ((int)gas_sensor_dta.max_pct - (int)gas_sensor_dta.hyst_pct)))
  {
    return;
  }
  if (gas_sensor_dta.percent > gas_sensor_dta.max_pct)
  {
    gas_sensor_dta.status = GAS_HIGH;
  }
  else
  {
    gas_sensor_dta.status = GAS_OK;
  }
}

/********************** external functions definition ************************/

void gas_sensor_init(void)
{
  gas_sensor_dta.percent = 0;
  gas_sensor_dta.valid = false;
  gas_sensor_dta.warmup_left = GAS_WARMUP_WINDOWS;
  if (0ul < gas_sensor_dta.warmup_left)
  {
    gas_sensor_dta.status = GAS_WARMUP;
  }
  else
  {
    gas_sensor_dta.status = GAS_OK;
  }
  gas_sensor_dta.bad_count = 0;
  gas_sensor_dta.good_count = 0;
  gas_sensor_dta.limits_set = false;
  gas_sensor_dta.max_pct = 0;
  gas_sensor_dta.hyst_pct = 0;
}

uint16_t gas_sensor_warmup_seconds(void)
{
  return (uint16_t)(((gas_sensor_dta.warmup_left * GAS_WINDOW_MS) + 999ul) / 1000ul);
}

void gas_sensor_warmup_window(void)
{
  if (0ul < gas_sensor_dta.warmup_left)
  {
    gas_sensor_dta.warmup_left--;
    if ((0ul == gas_sensor_dta.warmup_left) && (GAS_WARMUP == gas_sensor_dta.status))
    {
      gas_sensor_dta.status = GAS_OK;      // Terminar el precalentamiento: desde ahora puede haber alarma
    }
  }
}

void gas_sensor_update(uint16_t raw_prom)
{
  // Contar esta ventana para el precalentamiento
  gas_sensor_warmup_window();

  // Marcar la ventana como mala si la lectura es casi cero (sensor desconectado)
  if (gas_raw_is_invalid(raw_prom))
  {
    gas_sensor_dta.good_count = 0;
    if (GAS_FAULT_WINDOWS > gas_sensor_dta.bad_count)
    {
      gas_sensor_dta.bad_count++;
    }
    if (GAS_FAULT_WINDOWS <= gas_sensor_dta.bad_count)
    {
      gas_sensor_dta.status = GAS_FAULT;
      gas_sensor_dta.valid = false;
    }
    return;
  }

  gas_sensor_dta.bad_count = 0;
  gas_sensor_dta.percent = (uint8_t)(((uint32_t)raw_prom * 100ul) / GAS_ADC_FULL_SCALE);

  if (GAS_FAULT == gas_sensor_dta.status)
  {
    // Esperar varias ventanas buenas seguidas para salir de la falla
    if (GAS_RECOVER_WINDOWS > gas_sensor_dta.good_count)
    {
      gas_sensor_dta.good_count++;
    }
    if (GAS_RECOVER_WINDOWS > gas_sensor_dta.good_count)
    {
      return;
    }
    if (0ul < gas_sensor_dta.warmup_left)
    {
      gas_sensor_dta.status = GAS_WARMUP;
    }
    else
    {
      gas_sensor_dta.status = GAS_OK;
    }
  }

  gas_sensor_dta.valid = true;

  if (0ul < gas_sensor_dta.warmup_left)
  {
    gas_sensor_dta.status = GAS_WARMUP;    // Medir y mostrar, pero sin alarma durante el precalentamiento
    return;
  }

  if (GAS_WARMUP == gas_sensor_dta.status)
  {
    gas_sensor_dta.status = GAS_OK;
  }
  gas_update_status();
}

uint8_t gas_sensor_get_percent(void)
{
  return gas_sensor_dta.percent;
}

bool gas_sensor_is_valid(void)
{
  return gas_sensor_dta.valid;
}

gas_status_t gas_sensor_get_status(void)
{
  return gas_sensor_dta.status;
}

void gas_sensor_set_limits(uint8_t max_pct, uint8_t hyst_pct)
{
  gas_sensor_dta.max_pct = max_pct;
  gas_sensor_dta.hyst_pct = hyst_pct;
  gas_sensor_dta.limits_set = true;
}

/********************** end of file ******************************************/
