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
 * task_actuator.c - Maneja los LEDs y el buzzer con cuatro patrones: apagado, fijo, parpadeo
 * y doble pulso. Cada salida lleva su propio tiempo, sin esperas.
 */

/********************** inclusions *******************************************/

/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"

/* Application & Tasks includes */
#include "board.h"
#include "task_actuator.h"
#include "task_actuator_attribute.h"
#include "task_actuator_interface.h"

/********************** macros and definitions *******************************/

extern TIM_HandleTypeDef htim3;     /* definido por CubeMX: PWM del buzzer en PA6 */

/* Tiempos de los patrones en ms */
#define BLINK_ON_MS         (500ul)
#define BLINK_OFF_MS        (500ul)
#define DOUBLE_ON1_MS       (100ul)
#define DOUBLE_OFF1_MS      (100ul)
#define DOUBLE_ON2_MS       (100ul)
#define DOUBLE_OFF2_MS      (700ul)

#define BLINK_PHASES        (2u)
#define DOUBLE_PHASES       (4u)

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

static void task_actuator_write(const task_actuator_cfg_t *p_task_actuator_cfg, bool on);
static void task_actuator_start(const task_actuator_cfg_t *p_task_actuator_cfg, task_actuator_dta_t *p_task_actuator_dta,
                                task_actuator_st_t state);
static void task_actuator_next_phase(const task_actuator_cfg_t *p_task_actuator_cfg, task_actuator_dta_t *p_task_actuator_dta,
                                     const uint32_t *p_times, uint8_t phases);
static void task_actuator_statechart(uint32_t index);

/********************** internal data definition *****************************/

static const task_actuator_cfg_t task_actuator_cfg_list[ACTUATOR_ID_QTY] = {
  {ID_LED_GREEN, LED_GREEN_PORT, LED_GREEN_PIN, LED_ON,    LED_OFF},
  {ID_LED_RED,   LED_RED_PORT,   LED_RED_PIN,   LED_ON,    LED_OFF},
  {ID_BUZZER,    NULL,           0,             LED_ON,    LED_OFF}     // el buzzer usa el PWM de TIM3
};

static const uint32_t blink_times[BLINK_PHASES] = {BLINK_ON_MS, BLINK_OFF_MS};
static const uint32_t double_times[DOUBLE_PHASES] = {DOUBLE_ON1_MS, DOUBLE_OFF1_MS,
                                                     DOUBLE_ON2_MS, DOUBLE_OFF2_MS};

/********************** external data declaration ****************************/

task_actuator_dta_t task_actuator_dta_list[ACTUATOR_ID_QTY];

/********************** internal functions definition ************************/

static void task_actuator_write(const task_actuator_cfg_t *p_task_actuator_cfg, bool on)
{
  if (ID_BUZZER == p_task_actuator_cfg->identifier)
  {
    // Encender o apagar el buzzer con el PWM del timer
    if (on)
    {
      (void)HAL_TIM_PWM_Start(&htim3, BUZZER_CHANNEL);
    }
    else
    {
      (void)HAL_TIM_PWM_Stop(&htim3, BUZZER_CHANNEL);
    }
  }
  else if (on)
  {
    HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, p_task_actuator_cfg->level_on);
  }
  else
  {
    HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, p_task_actuator_cfg->level_off);
  }
}

/* Arranca un patrón: la salida empieza encendida, salvo en OFF */
static void task_actuator_start(const task_actuator_cfg_t *p_task_actuator_cfg, task_actuator_dta_t *p_task_actuator_dta,
                                task_actuator_st_t state)
{
  p_task_actuator_dta->state = state;
  p_task_actuator_dta->phase = 0;

  switch (state)
  {
    case ST_ACT_ON:
      task_actuator_write(p_task_actuator_cfg, true);
      break;

    case ST_ACT_BLINK:
      task_actuator_write(p_task_actuator_cfg, true);
      p_task_actuator_dta->tick = blink_times[0];
      break;

    case ST_ACT_DOUBLE:
      task_actuator_write(p_task_actuator_cfg, true);
      p_task_actuator_dta->tick = double_times[0];
      break;

    default:
      p_task_actuator_dta->state = ST_ACT_OFF;
      task_actuator_write(p_task_actuator_cfg, false);
      break;
  }
}

/* Avanza un paso en el patrón: los pasos pares encienden y los impares apagan */
static void task_actuator_next_phase(const task_actuator_cfg_t *p_task_actuator_cfg, task_actuator_dta_t *p_task_actuator_dta,
                                     const uint32_t *p_times, uint8_t phases)
{
  p_task_actuator_dta->phase++;
  if (phases <= p_task_actuator_dta->phase)
  {
    p_task_actuator_dta->phase = 0;
  }

  if (0u == (p_task_actuator_dta->phase % 2u))
  {
    task_actuator_write(p_task_actuator_cfg, true);
  }
  else
  {
    task_actuator_write(p_task_actuator_cfg, false);
  }
  p_task_actuator_dta->tick = p_times[p_task_actuator_dta->phase];
}

static void task_actuator_statechart(uint32_t index)
{
  const task_actuator_cfg_t *p_task_actuator_cfg;
  task_actuator_dta_t *p_task_actuator_dta;

  // Update Task Actuator Configuration & Data Pointer
  p_task_actuator_cfg = &task_actuator_cfg_list[index];
  p_task_actuator_dta = &task_actuator_dta_list[index];

  // Cambiar de patrón si pidieron uno distinto del actual
  if (p_task_actuator_dta->flag)
  {
    p_task_actuator_dta->flag = false;

    switch (p_task_actuator_dta->state)
    {
      case ST_ACT_OFF:
        if (EV_ACT_ON == p_task_actuator_dta->event)
        {
          task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_ON);
        }
        else if (EV_ACT_BLINK == p_task_actuator_dta->event)
        {
          task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_BLINK);
        }
        else if (EV_ACT_DOUBLE == p_task_actuator_dta->event)
        {
          task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_DOUBLE);
        }
        break;

      case ST_ACT_ON:
        if (EV_ACT_OFF == p_task_actuator_dta->event)
        {
          task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_OFF);
        }
        else if (EV_ACT_BLINK == p_task_actuator_dta->event)
        {
          task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_BLINK);
        }
        else if (EV_ACT_DOUBLE == p_task_actuator_dta->event)
        {
          task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_DOUBLE);
        }
        break;

      case ST_ACT_BLINK:
        if (EV_ACT_OFF == p_task_actuator_dta->event)
        {
          task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_OFF);
        }
        else if (EV_ACT_ON == p_task_actuator_dta->event)
        {
          task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_ON);
        }
        else if (EV_ACT_DOUBLE == p_task_actuator_dta->event)
        {
          task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_DOUBLE);
        }
        break;

      case ST_ACT_DOUBLE:
        if (EV_ACT_OFF == p_task_actuator_dta->event)
        {
          task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_OFF);
        }
        else if (EV_ACT_ON == p_task_actuator_dta->event)
        {
          task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_ON);
        }
        else if (EV_ACT_BLINK == p_task_actuator_dta->event)
        {
          task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_BLINK);
        }
        break;

      default:
        task_actuator_start(p_task_actuator_cfg, p_task_actuator_dta, ST_ACT_OFF);
        break;
    }
  }

  // Avanzar el tiempo de los patrones que cambian solos
  switch (p_task_actuator_dta->state)
  {
    case ST_ACT_BLINK:
      if (0ul < p_task_actuator_dta->tick)
      {
        p_task_actuator_dta->tick--;
      }
      if (0ul == p_task_actuator_dta->tick)
      {
        task_actuator_next_phase(p_task_actuator_cfg, p_task_actuator_dta, blink_times, BLINK_PHASES);
      }
      break;

    case ST_ACT_DOUBLE:
      if (0ul < p_task_actuator_dta->tick)
      {
        p_task_actuator_dta->tick--;
      }
      if (0ul == p_task_actuator_dta->tick)
      {
        task_actuator_next_phase(p_task_actuator_cfg, p_task_actuator_dta, double_times, DOUBLE_PHASES);
      }
      break;

    default:
      break;
  }
}

/********************** external functions definition ************************/

void task_actuator_init(void *parameters)
{
  uint32_t index;

  (void)parameters;

  LOGGER_INFO(" ");
  LOGGER_INFO("  task_actuator_init is running - Tick [ms] = %lu", (unsigned long)HAL_GetTick());

  for (index = 0; ACTUATOR_ID_QTY > index; index++)
  {
    task_actuator_dta_list[index].tick = 0;
    task_actuator_dta_list[index].state = ST_ACT_OFF;
    task_actuator_dta_list[index].event = EV_ACT_OFF;
    task_actuator_dta_list[index].flag = false;
    task_actuator_dta_list[index].phase = 0;
    task_actuator_write(&task_actuator_cfg_list[index], false);
  }
}

void task_actuator_update(void *parameters)
{
  uint32_t index;

  (void)parameters;

  for (index = 0; ACTUATOR_ID_QTY > index; index++)
  {
    task_actuator_statechart(index);
  }
}

/********************** end of file ******************************************/
