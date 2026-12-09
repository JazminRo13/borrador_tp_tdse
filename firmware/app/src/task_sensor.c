/*
 * Copyright (c) 2026 Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * @author : Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>
 *
 * task_sensor.c - Lee todas las entradas y le avisa a task_system:
 * - pulsadores, con antirrebote: un evento por cada pulsación;
 * - joystick, con zona muerta: un evento por cada movimiento;
 * - LM35, MQ-2 y MPU-6500: guarda las lecturas en una sola estructura (sensor_data_t) y avisa
 *   con un evento, EV_SYS_SENSORS, que lleva el puntero. No interpreta las lecturas y no sabe
 *   en qué modo está el sistema: eso lo resuelve task_system.
 */

/********************** inclusions *******************************************/

/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"

/* Application & Tasks includes */
#include "board.h"
#include "adc_dma.h"
#include "i2c_bus.h"
#include "sensor_data.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_sensor.h"
#include "task_sensor_attribute.h"

/********************** macros and definitions *******************************/

/* Evento de cada sentido de cada eje del joystick. Si un eje quedó al revés al montarlo,
 * se cambian los eventos acá. */
#define JOY_X_POS_EVENT     EV_SYS_NEXT
#define JOY_X_NEG_EVENT     EV_SYS_PREV
#define JOY_Y_POS_EVENT     EV_SYS_UP
#define JOY_Y_NEG_EVENT     EV_SYS_DOWN

/* Registros del MPU-6500 y tamaño de la lectura: la aceleración x, y, z (6 bytes) */
#define MPU_REG_WHO_AM_I    (0x75u)
#define MPU_REG_PWR_MGMT_1  (0x6Bu)
#define MPU_REG_ACCEL_XOUT_H (0x3Bu)
#define MPU_FRAME_LEN       (6u)

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

static void task_sensor_button_statechart(uint32_t index);
static void task_sensor_joystick_update(void);
static void task_sensor_joystick_axis(task_sensor_joy_axis_t *p_task_sensor_joy_axis, uint16_t raw,
                                      task_system_ev_t ev_pos, task_system_ev_t ev_neg);
static void task_sensor_i2c_error(uint8_t dev_addr);
static void task_sensor_motion_mpu(void);
static bool task_sensor_mpu_write(uint8_t reg, uint8_t value);
static int16_t be16(const uint8_t *p_bytes);

/********************** internal data definition *****************************/

static const task_sensor_cfg_t task_sensor_cfg_list[] = {
  {ID_BTN_ENTER,  BTN_ENTER_PORT,  BTN_ENTER_PIN,  BTN_ENTER_PRESSED, BTN_DEBOUNCE_MS, EV_SYS_ENTER},
  {ID_BTN_ESC,    BTN_ESC_PORT,    BTN_ESC_PIN,    BTN_ESC_PRESSED, BTN_DEBOUNCE_MS, EV_SYS_ESCAPE},
  {ID_BTN_JOY_SW, BTN_JOY_SW_PORT, BTN_JOY_SW_PIN, BTN_JOY_SW_PRESSED, BTN_DEBOUNCE_MS, EV_SYS_ENTER}
};

#define SENSOR_CFG_QTY  (sizeof(task_sensor_cfg_list) / sizeof(task_sensor_cfg_t))

static task_sensor_joy_axis_t joy_x;
static task_sensor_joy_axis_t joy_y;
static uint32_t tick_joy;

static task_sensor_mpu_st_t mpu_state;
static uint32_t mpu_tick;               /* ms desde la última lectura, o que faltan para reintentar */
static uint8_t mpu_buf[MPU_FRAME_LEN];
static volatile bool mpu_done;          /* lo pone i2c_bus_update() al terminar la lectura */
static sensor_data_t sensor_data;       /* las lecturas que se le avisan a task_system */

/********************** external data declaration ****************************/

task_sensor_dta_t task_sensor_dta_list[SENSOR_CFG_QTY];

/********************** internal functions definition ************************/

/* Antirrebote de un pulsador: 4 estados y un solo evento cuando se confirma que se apretó */
static void task_sensor_button_statechart(uint32_t index)
{
  const task_sensor_cfg_t *p_task_sensor_cfg;
  task_sensor_dta_t *p_task_sensor_dta;

  // Update Task Sensor Configuration & Data Pointer
  p_task_sensor_cfg = &task_sensor_cfg_list[index];
  p_task_sensor_dta = &task_sensor_dta_list[index];

  if (p_task_sensor_cfg->pressed == HAL_GPIO_ReadPin(p_task_sensor_cfg->gpio_port, p_task_sensor_cfg->pin))
  {
    p_task_sensor_dta->event = EV_BTN_DOWN;
  }
  else
  {
    p_task_sensor_dta->event = EV_BTN_UP;
  }

  switch (p_task_sensor_dta->state)
  {
    case ST_BTN_UP:
      if (EV_BTN_DOWN == p_task_sensor_dta->event)
      {
        p_task_sensor_dta->tick = p_task_sensor_cfg->tick_max;
        p_task_sensor_dta->state = ST_BTN_FALLING;
      }
      break;

    case ST_BTN_FALLING:
      if (EV_BTN_UP == p_task_sensor_dta->event)
      {
        p_task_sensor_dta->state = ST_BTN_UP;
      }
      else if (0ul < p_task_sensor_dta->tick)
      {
        p_task_sensor_dta->tick--;
      }
      else
      {
        p_task_sensor_dta->state = ST_BTN_DOWN;
        put_event_task_system(p_task_sensor_cfg->signal_down);
      }
      break;

    case ST_BTN_DOWN:
      if (EV_BTN_UP == p_task_sensor_dta->event)
      {
        p_task_sensor_dta->tick = p_task_sensor_cfg->tick_max;
        p_task_sensor_dta->state = ST_BTN_RISING;
      }
      break;

    case ST_BTN_RISING:
      if (EV_BTN_DOWN == p_task_sensor_dta->event)
      {
        p_task_sensor_dta->state = ST_BTN_DOWN;
      }
      else if (0ul < p_task_sensor_dta->tick)
      {
        p_task_sensor_dta->tick--;
      }
      else
      {
        p_task_sensor_dta->state = ST_BTN_UP;
      }
      break;

    default:
      p_task_sensor_dta->tick = 0;
      p_task_sensor_dta->state = ST_BTN_UP;
      p_task_sensor_dta->event = EV_BTN_UP;
      break;
  }
}

/* Un evento cada vez que se mueve el eje. Si se lo deja inclinado no se repite: hay que volver al
 * centro para el próximo movimiento */
static void task_sensor_joystick_axis(task_sensor_joy_axis_t *p_task_sensor_joy_axis, uint16_t raw,
                                      task_system_ev_t ev_pos, task_system_ev_t ev_neg)
{
  if (JOY_HIGH_RAW < raw)
  {
    p_task_sensor_joy_axis->event = EV_JOY_POS;
  }
  else if (JOY_LOW_RAW > raw)
  {
    p_task_sensor_joy_axis->event = EV_JOY_NEG;
  }
  else
  {
    p_task_sensor_joy_axis->event = EV_JOY_CENTER;
  }

  switch (p_task_sensor_joy_axis->state)
  {
    case ST_JOY_CENTER:
      if (EV_JOY_POS == p_task_sensor_joy_axis->event)
      {
        p_task_sensor_joy_axis->state = ST_JOY_POS;
        put_event_task_system(ev_pos);
      }
      else if (EV_JOY_NEG == p_task_sensor_joy_axis->event)
      {
        p_task_sensor_joy_axis->state = ST_JOY_NEG;
        put_event_task_system(ev_neg);
      }
      break;

    case ST_JOY_POS:
      if (EV_JOY_CENTER == p_task_sensor_joy_axis->event)
      {
        p_task_sensor_joy_axis->state = ST_JOY_CENTER;
      }
      else if (EV_JOY_NEG == p_task_sensor_joy_axis->event)
      {
        p_task_sensor_joy_axis->state = ST_JOY_NEG;
        put_event_task_system(ev_neg);
      }
      break;

    case ST_JOY_NEG:
      if (EV_JOY_CENTER == p_task_sensor_joy_axis->event)
      {
        p_task_sensor_joy_axis->state = ST_JOY_CENTER;
      }
      else if (EV_JOY_POS == p_task_sensor_joy_axis->event)
      {
        p_task_sensor_joy_axis->state = ST_JOY_POS;
        put_event_task_system(ev_pos);
      }
      break;

    default:
      p_task_sensor_joy_axis->state = ST_JOY_CENTER;
      p_task_sensor_joy_axis->event = EV_JOY_CENTER;
      break;
  }
}

static void task_sensor_joystick_update(void)
{

  task_sensor_joystick_axis(&joy_x, adc_dma_get_avg(ADC_CH_JOY_X), JOY_X_POS_EVENT, JOY_X_NEG_EVENT);
  task_sensor_joystick_axis(&joy_y, adc_dma_get_avg(ADC_CH_JOY_Y), JOY_Y_POS_EVENT, JOY_Y_NEG_EVENT);
}

/* Cada 100 ms el ADC entrega una ventana de 10 lecturas por canal. Se guardan los promedios en
 * sensor_data y se le avisa a task_system, que decide si los usa según el modo */
static void task_sensor_adc_update(void)
{
  if (!adc_dma_window_ready())
  {
    return;
  }
  adc_dma_window_clear();

  sensor_data.temp_raw = adc_dma_get_avg(ADC_CH_TEMP);
  sensor_data.gas_raw = adc_dma_get_avg(ADC_CH_GAS);
  sensor_data.adc_count++;
  put_data_task_system(&sensor_data);
}

/* Atiende una falla del dispositivo con la dirección dev_addr.
 * - Si es el MPU-6500: cuenta el error, le avisa a task_system y vuelve a probar en 1 s.
 * - Si es otro (el LCD): no hace nada.
 * La llaman el bus I2C, cuando una transferencia falla, y la máquina del MPU, cuando el WHO_AM_I
 * no es el esperado o la cola del bus está llena. */
static void task_sensor_i2c_error(uint8_t dev_addr)
{
  if (MPU_I2C_ADDR == dev_addr)
  {
    sensor_data.mpu_error_count++;
    put_data_task_system(&sensor_data);
    mpu_done = false;
    mpu_state = ST_MPU_RETRY;
    mpu_tick = MPU_RETRY_MS;
  }
}

/* Une dos bytes en un valor de 16 bits con signo; el byte alto viene primero (así los manda el MPU-6500) */
static int16_t be16(const uint8_t *p_bytes)
{
  return (int16_t)((p_bytes[0] << 8) | p_bytes[1]);
}

static bool task_sensor_mpu_write(uint8_t reg, uint8_t value)
{
  uint8_t data[2];

  data[0] = reg;
  data[1] = value;
  return i2c_bus_write(MPU_I2C_ADDR, data, 2);
}

/* MPU-6500: pregunta el WHO_AM_I, lo despierta y lee la aceleración (6 bytes) cada 50 ms, sin esperas.
 * Cada muestra se guarda en sensor_data y se avisa a task_system */
static void task_sensor_motion_mpu(void)
{
  task_sensor_mpu_ev_t event;

  // Calcular el evento: si terminó la operación pedida al bus
  if (mpu_done)
  {
    event = EV_MPU_DONE;
  }
  else
  {
    event = EV_MPU_WAIT;
  }

  switch (mpu_state)
  {
    case ST_MPU_INIT:
      if (i2c_bus_mem_read(MPU_I2C_ADDR, MPU_REG_WHO_AM_I, mpu_buf, 1, &mpu_done))
      {
        mpu_state = ST_MPU_WHOAMI;
      }
      break;

    case ST_MPU_WHOAMI:
      if (EV_MPU_DONE == event)
      {
        mpu_done = false;
        if (MPU_WHO_AM_I != mpu_buf[0])
        {
          task_sensor_i2c_error(MPU_I2C_ADDR);
        }
        // Despertar el chip (el resto queda como sale de fábrica, +-2 g)
        else if (task_sensor_mpu_write(MPU_REG_PWR_MGMT_1, 0x01u))
        {
          mpu_state = ST_MPU_RUN;
          mpu_tick = 0;
        }
        else
        {
          task_sensor_i2c_error(MPU_I2C_ADDR);      // Cola del bus llena: reintentar más tarde
        }
      }
      break;

    case ST_MPU_RUN:
      mpu_tick++;
      if ((MPU_PERIOD_MS <= mpu_tick) &&
          i2c_bus_mem_read(MPU_I2C_ADDR, MPU_REG_ACCEL_XOUT_H, mpu_buf, MPU_FRAME_LEN, &mpu_done))
      {
        mpu_tick = 0;
        mpu_state = ST_MPU_READ;
      }
      break;

    case ST_MPU_READ:
      if (EV_MPU_DONE == event)
      {
        mpu_done = false;
        // Armar la aceleración x, y, z
        sensor_data.mpu[0] = be16(&mpu_buf[0]);
        sensor_data.mpu[1] = be16(&mpu_buf[2]);
        sensor_data.mpu[2] = be16(&mpu_buf[4]);
        sensor_data.mpu_count++;
        put_data_task_system(&sensor_data);
        mpu_state = ST_MPU_RUN;
      }
      break;

    case ST_MPU_RETRY:
      if (0ul < mpu_tick)
      {
        mpu_tick--;
      }
      else
      {
        mpu_state = ST_MPU_INIT;
      }
      break;

    default:
      mpu_state = ST_MPU_INIT;
      break;
  }
}

/********************** external functions definition ************************/

void task_sensor_init(void *parameters)
{
  uint32_t index;

  (void)parameters;

  LOGGER_INFO(" ");
  LOGGER_INFO("  task_sensor_init is running - Tick [ms] = %lu", (unsigned long)HAL_GetTick());

  for (index = 0; SENSOR_CFG_QTY > index; index++)
  {
    task_sensor_dta_list[index].tick = 0;
    task_sensor_dta_list[index].state = ST_BTN_UP;
    task_sensor_dta_list[index].event = EV_BTN_UP;
  }

  joy_x.state = ST_JOY_CENTER;
  joy_x.event = EV_JOY_CENTER;
  joy_y.state = ST_JOY_CENTER;
  joy_y.event = EV_JOY_CENTER;
  tick_joy = 0;

  i2c_bus_init();
  i2c_bus_set_error_callback(task_sensor_i2c_error);

  adc_dma_init();
  adc_dma_start();

  // Empezar las lecturas en cero
  sensor_data.event = EV_SYS_SENSORS;
  sensor_data.adc_count = 0;
  sensor_data.temp_raw = 0;
  sensor_data.gas_raw = 0;
  sensor_data.mpu_count = 0;
  sensor_data.mpu_error_count = 0;
  for (index = 0; SENSOR_MPU_VALUES > index; index++)
  {
    sensor_data.mpu[index] = 0;
  }

  mpu_state = ST_MPU_INIT;
  mpu_tick = 0;
  mpu_done = false;
}

void task_sensor_update(void *parameters)
{
  uint32_t index;

  (void)parameters;

  // Atender el bus I2C primero
  i2c_bus_update();

  for (index = 0; SENSOR_CFG_QTY > index; index++)
  {
    // Run Task Statechart
    task_sensor_button_statechart(index);
  }

  tick_joy++;
  if (JOY_SAMPLE_MS <= tick_joy)
  {
    tick_joy = 0;
    task_sensor_joystick_update();
  }

  task_sensor_adc_update();
  task_sensor_motion_mpu();
}

/********************** end of file ******************************************/
