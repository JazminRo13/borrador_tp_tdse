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
 * task_system_attribute.h - Modos, eventos y estados de task_system.
 */

#ifndef TASK_SYSTEM_ATTRIBUTE_H_
#define TASK_SYSTEM_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stdint.h>
#include <stdbool.h>

/********************** macros ***********************************************/

/********************** typedef **********************************************/

/* Modes to excite Task System */
typedef enum task_system_mode {
  NORMAL = 0,
  SETUP,
  FALLA,
  INICIO,               /* arranque: espera que se caliente el MQ-2 */
  SYSTEM_MODE_QTY
} task_system_mode_t;

/* Events to excite the mode machine: lo que dicen los sensores en este tick */
typedef enum task_system_mode_ev {
  EV_MODE_NONE = 0,
  EV_MODE_WARMUP_DONE,  /* terminó el precalentamiento del MQ-2 */
  EV_MODE_FAULT,        /* algún sensor (LM35, MQ-2 o MPU) está en falla */
  EV_MODE_RECOVER       /* ningún sensor está en falla */
} task_system_mode_ev_t;

/* Events to excite Task System */
typedef enum task_system_ev {
  EV_SYS_IDLE = 0,
  EV_SYS_ENTER,
  EV_SYS_ESCAPE,
  EV_SYS_NEXT,
  EV_SYS_PREV,
  EV_SYS_UP,
  EV_SYS_DOWN,
  EV_SYS_SENSORS,       /* hay lecturas nuevas en la estructura sensor_data_t */
  EV_SYS_BLE_STATUS     /* el teléfono pidió el estado con la letra 'b' */
} task_system_ev_t;

/* States of Task System (includes the Setup menu states) */
typedef enum task_system_st {
  ST_SYS_RUN = 0,       /* modo NORMAL */
  ST_MENU1,             /* modo SETUP: grilla de 4 usuarios (2 x 2) */
  ST_MENU2,             /* lista del usuario: 7 parámetros y activar perfil */
  ST_MENU3,             /* editar el valor */
  ST_SAVE_ASK,          /* modo SETUP: pregunta "Guardar cambios?" antes de salir */
  ST_SYS_FAULT          /* modo FALLA */
} task_system_st_t;

typedef struct task_system_dta {
  uint32_t           tick;
  task_system_st_t   state;
  task_system_ev_t   event;
  bool               flag;
} task_system_dta_t;

/* Lo que se está editando en el menú */
typedef struct system_setup_dta {
  uint8_t   profile_idx;      /* usuario elegido en la grilla (el que se edita) */
  uint8_t   param_idx;        /* opción de la lista: 0 a 6 son parámetros, 7 es activar el perfil */
  int16_t   temp_val;         /* valor que se está editando */
} system_setup_dta_t;

/********************** external data declaration ****************************/

extern task_system_dta_t task_system_dta_list[];
extern system_setup_dta_t menu_data;
/* Inmovilidad del operario, dentro del modo NORMAL */
typedef enum task_system_mov_st {
  ST_MOV_MOVING = 0,    /* hay movimiento */
  ST_MOV_STILL,         /* quieto: cuenta el tiempo de inmovilidad del perfil */
  ST_MOV_PREALARM,      /* prealarma: cuenta el tiempo de prealarma; solo la corta el botón Cancelar */
  ST_MOV_EMERGENCY      /* emergencia: termina solo con Cancelar */
} task_system_mov_st_t;

/* Events to excite the immobility machine: lo que dice el MPU en este tick */
typedef enum task_system_mov_ev {
  EV_MOV_MOVING = 0,    /* el MPU detecta movimiento */
  EV_MOV_STILL,         /* el MPU detecta quietud */
  EV_MOV_FAULT          /* el MPU está en falla */
} task_system_mov_ev_t;

extern volatile task_system_mode_t g_task_system_mode;
extern volatile task_system_mov_st_t g_task_system_mov;

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_SYSTEM_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
