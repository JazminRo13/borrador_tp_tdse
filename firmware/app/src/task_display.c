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
 * task_display.c - Guarda una copia de lo que tiene que mostrar el LCD y la manda de a un
 * carácter por tick (más el comando de cursor al cambiar de fila), para que ninguna vuelta del
 * ejecutivo se pase de 1 ms. Manda toda la pantalla cada vez que se escribe texto.
 */

/********************** inclusions *******************************************/

/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"

/* Application & Tasks includes */
#include "board.h"
#include "display.h"
#include "task_display.h"
#include "task_display_attribute.h"
#include "task_display_interface.h"

/********************** macros and definitions *******************************/

#define DSP_BLANK_CHAR          (' ')

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

static void task_display_statechart(void);

/********************** internal data definition *****************************/

static const char *p_task_display       = "Task Display (Display Statechart)";
static const char *p_task_display_      = "Non-Blocking Code";
static const char *p_task_display__     = "(Update by Time Code, period = 1mS)";

/********************** external data declaration ****************************/

task_display_dta_t task_display_dta;

/********************** internal functions definition ************************/

static void task_display_statechart(void)
{
  task_display_dta_t *p_task_display_dta;
  char character_to_write;

  /* Update Task Display Data Pointer */
  p_task_display_dta = &task_display_dta;

  switch (p_task_display_dta->state)
  {
    case ST_DSP_IDLE:
      if ((true == p_task_display_dta->flag) && (EV_DSP_UPDATE == p_task_display_dta->event))
      {
        p_task_display_dta->flag = false;
        p_task_display_dta->row = 0;
        p_task_display_dta->column = 0;

        (void)displayCharPositionWrite(0, 0);
        p_task_display_dta->state = ST_DSP_UPDATE;
      }
      break;

    case ST_DSP_UPDATE:
      // Mandar el carácter de la posición actual (un nulo se manda como espacio)
      character_to_write = p_task_display_dta->ddram[p_task_display_dta->row][p_task_display_dta->column];
      if ('\0' == character_to_write)
      {
        character_to_write = DSP_BLANK_CHAR;
      }
      (void)displayDataWrite(character_to_write);

      if (p_task_display_dta->column < (DSP_COLUMNS - 1u))
      {
        p_task_display_dta->column++;
      }
      else if (p_task_display_dta->row < (DSP_ROWS - 1u))
      {
        // Fin de la fila: pasar a la siguiente
        p_task_display_dta->column = 0;
        p_task_display_dta->row++;
        (void)displayCharPositionWrite(0, p_task_display_dta->row);
      }
      else
      {
        p_task_display_dta->state = ST_DSP_IDLE;
      }
      break;

    default:
      p_task_display_dta->state = ST_DSP_IDLE;
      p_task_display_dta->event = EV_DSP_IDLE;
      p_task_display_dta->flag = false;
      break;
  }
}

/********************** external functions definition ************************/

void task_display_init(void *parameters)
{
  task_display_dta_t *p_task_display_dta;
  task_display_st_t state;
  task_display_ev_t event;
  bool b_event;
  uint32_t row;
  uint32_t column;

  (void)parameters;

  /* Print out: Task Initialized */
  LOGGER_INFO(" ");
  LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_display_init), (unsigned long)HAL_GetTick());
  LOGGER_INFO("   %s is a %s", GET_NAME(task_display), p_task_display);
  LOGGER_INFO("   %s is a %s", GET_NAME(task_display), p_task_display_);
  LOGGER_INFO("   %s is a %s", GET_NAME(task_display), p_task_display__);

  /* Update Task Display Data Pointer */
  p_task_display_dta = &task_display_dta;

  /* Init & Print out: Task execution FSM */
  state = ST_DSP_IDLE;
  p_task_display_dta->state = state;

  event = EV_DSP_IDLE;
  p_task_display_dta->event = event;

  b_event = false;
  p_task_display_dta->flag = b_event;

  LOGGER_INFO(" ");
  LOGGER_INFO("   %s = %lu   %s = %lu   %s = %s",
              GET_NAME(state), (unsigned long)state,
              GET_NAME(event), (unsigned long)event,
              GET_NAME(b_event), (b_event ? "true" : "false"));

  /* Init & Print out: LCD Display */
  for (row = 0; DSP_ROWS > row; row++)
  {
    for (column = 0; DSP_COLUMNS > column; column++)
    {
      p_task_display_dta->ddram[row][column] = DSP_BLANK_CHAR;
    }
    p_task_display_dta->ddram[row][DSP_COLUMNS] = '\0';
  }
  p_task_display_dta->row = 0;
  p_task_display_dta->column = 0;

  // Iniciar el LCD (única parte que espera, una vez al arrancar)
  p_task_display_dta->lcd_ok = displayInit();
}

void task_display_update(void *parameters)
{
  task_display_dta_t *p_task_display_dta;

  (void)parameters;

  /* Update Task Display Data Pointer */
  p_task_display_dta = &task_display_dta;

  if (!p_task_display_dta->lcd_ok)
  {
    return;
  }

  /* Run Task Statechart */
  task_display_statechart();
}

/********************** end of file ******************************************/
