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
 * app.c - Ejecutivo cíclico. En cada tick de 1 ms corre las tareas en orden y mide cuánto
 * tarda cada una (NOE, LET, BCET y WCET) con el contador DWT.
 *
 * Tareas: sensor, system, display, actuator y ble.
 */

/********************** inclusions *******************************************/

/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "app_it.h"
#include "task_sensor.h"
#include "task_system.h"
#include "task_display.h"
#include "task_actuator.h"
#include "task_ble.h"

/********************** macros and definitions *******************************/

#define TASK_X_NOE_INI     (0ul)
#define TASK_X_LET_INI     (0ul)
#define TASK_X_BCET_INI    (1000ul)
#define TASK_X_WCET_INI    (0ul)

typedef struct {
  void (*task_init)(void *);      // Pointer to task (must be a
                                  // 'void (void *)' function)
  void (*task_update)(void *);    // Pointer to task (must be a
                                  // 'void (void *)' function)
  void *parameters;               // Pointer to parameters
} task_cfg_t;

typedef struct {
  uint32_t NOE;                   // Number of execution (numeral)
  uint32_t LET;                   // Last execution time (microseconds)
  uint32_t BCET;                  // Best-case execution time (microseconds)
  uint32_t WCET;                  // Worst-case execution time (microseconds)
} task_dta_t;

/********************** internal data declaration ****************************/

static const task_cfg_t task_cfg_list[] = {
  {task_sensor_init,  task_sensor_update,  NULL},
  {task_system_init,  task_system_update,  NULL},
  {task_display_init, task_display_update, NULL},
  {task_actuator_init, task_actuator_update, NULL},
  {task_ble_init,      task_ble_update,      NULL}
};

#define TASK_QTY    (sizeof(task_cfg_list) / sizeof(task_cfg_t))

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/

/********************** external data declaration ****************************/

uint32_t g_app_cnt;
uint32_t g_app_runtime_us;
task_dta_t task_dta_list[TASK_QTY];

/********************** external functions definition ************************/

void app_init(void)
{
  uint32_t index;

  /* Print out: Application Initialized */
  LOGGER_INFO("%s is running - Tick [ms] = %lu", GET_NAME(app_init), (unsigned long)HAL_GetTick());

  /* Init & Print out: Application execution counter */
  g_app_cnt = ZERO;

  /* Init Cycle Counter */
  cycle_counter_init();

#if (1 == APP_SLEEP_ENABLE)
  HAL_DBGMCU_EnableDBGSleepMode();    /* para poder seguir depurando con la CPU dormida */
#endif

  /* Go through the task arrays */
  for (index = 0; TASK_QTY > index; index++)
  {
    /* Run task_x_init */
    (*task_cfg_list[index].task_init)(task_cfg_list[index].parameters);

    /* Init variables */
    task_dta_list[index].NOE = TASK_X_NOE_INI;
    task_dta_list[index].LET = TASK_X_LET_INI;
    task_dta_list[index].BCET = TASK_X_BCET_INI;
    task_dta_list[index].WCET = TASK_X_WCET_INI;
  }

  /* Application Interrupts Init */
  app_it_init();
}

void app_update(void)
{
  uint32_t index;
  bool b_time_update_required = false;

  /* Protect shared resource */
  __disable_irq();                    /* disable interrupts */
  if (ZERO < g_app_tick_cnt)
  {
    /* Update Tick Counter */
    g_app_tick_cnt--;
    b_time_update_required = true;
  }
  __enable_irq();                     /* enable interrupts */

  /* Check if it is time to run tasks */
  while (b_time_update_required)
  {
    /* Update App Counter */
    g_app_cnt++;
    g_app_runtime_us = 0;

    /* Go through the task arrays */
    for (index = 0; TASK_QTY > index; index++)
    {
      cycle_counter_reset();

      /* Run task_x_update */
      (*task_cfg_list[index].task_update)(task_cfg_list[index].parameters);

      /* Update variables */
      task_dta_list[index].NOE++;
      task_dta_list[index].LET = cycle_counter_get_time_us();

      if (task_dta_list[index].BCET > task_dta_list[index].LET)
      {
        task_dta_list[index].BCET = task_dta_list[index].LET;
      }
      if (task_dta_list[index].WCET < task_dta_list[index].LET)
      {
        task_dta_list[index].WCET = task_dta_list[index].LET;
      }

      g_app_runtime_us += task_dta_list[index].LET;
    }

    /* Protect shared resource */
    __disable_irq();                  /* disable interrupts */
    if (ZERO < g_app_tick_cnt)
    {
      /* Update Tick Counter */
      g_app_tick_cnt--;
      b_time_update_required = true;
    }
    else
    {
      b_time_update_required = false;
    }
    __enable_irq();                   /* enable interrupts */
  }

#if (1 == APP_SLEEP_ENABLE)
  /* Duerme la CPU hasta la próxima interrupción (SysTick, DMA, I2C) */
  HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);
#endif
}

/********************** end of file ******************************************/
