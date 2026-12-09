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
 * task_actuator_attribute.h - Eventos, estados e identificadores de las salidas.
 */

#ifndef TASK_ACTUATOR_ATTRIBUTE_H_
#define TASK_ACTUATOR_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stdint.h>
#include <stdbool.h>
#include "main.h"

/********************** macros ***********************************************/

/********************** typedef **********************************************/

/* Events to excite Task Actuator: el patrón que se le pide a una salida */
typedef enum task_actuator_ev {
  EV_ACT_OFF = 0,
  EV_ACT_ON,
  EV_ACT_BLINK,
  EV_ACT_DOUBLE
} task_actuator_ev_t;

/* States of Task Actuator: el patrón que tiene la salida */
typedef enum task_actuator_st {
  ST_ACT_OFF = 0,
  ST_ACT_ON,
  ST_ACT_BLINK,
  ST_ACT_DOUBLE
} task_actuator_st_t;

/* Identifier of Task Actuator */
typedef enum task_actuator_id {
  ID_LED_GREEN = 0,
  ID_LED_RED,
  ID_BUZZER,
  ACTUATOR_ID_QTY
} task_actuator_id_t;

typedef struct task_actuator_cfg {
  task_actuator_id_t   identifier;
  GPIO_TypeDef        *gpio_port;
  uint16_t             pin;
  GPIO_PinState        level_on;
  GPIO_PinState        level_off;
} task_actuator_cfg_t;

typedef struct task_actuator_dta {
  uint32_t             tick;      /* ms que faltan para el próximo cambio del patrón */
  task_actuator_st_t   state;
  task_actuator_ev_t   event;
  bool                 flag;
  uint8_t              phase;     /* paso del patrón: par = encendido, impar = apagado */
} task_actuator_dta_t;

/********************** external data declaration ****************************/

extern task_actuator_dta_t task_actuator_dta_list[];

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_ACTUATOR_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
