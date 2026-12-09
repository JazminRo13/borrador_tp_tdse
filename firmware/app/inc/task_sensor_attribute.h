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
 * task_sensor_attribute.h - Estados, eventos, identificadores y estructuras de los
 * pulsadores, el joystick y la lectura del MPU de task_sensor.
 */

#ifndef TASK_SENSOR_ATTRIBUTE_H_
#define TASK_SENSOR_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include "main.h"
#include "task_system_attribute.h"

/********************** macros ***********************************************/

/********************** typedef **********************************************/

/* Events to excite Task Sensor: nivel del pin del pulsador en este tick */
typedef enum task_sensor_ev {
  EV_BTN_UP = 0,        /* pulsador suelto */
  EV_BTN_DOWN           /* pulsador apretado */
} task_sensor_ev_t;

/* States of Task Sensor (button debounce) */
typedef enum task_sensor_st {
  ST_BTN_UP = 0,
  ST_BTN_FALLING,
  ST_BTN_DOWN,
  ST_BTN_RISING
} task_sensor_st_t;

/* Identifier of Task Sensor */
typedef enum task_sensor_id {
  ID_BTN_ENTER = 0,
  ID_BTN_ESC,
  ID_BTN_JOY_SW
} task_sensor_id_t;

typedef struct task_sensor_cfg {
  task_sensor_id_t   identifier;
  GPIO_TypeDef      *gpio_port;
  uint16_t           pin;
  GPIO_PinState      pressed;
  uint32_t           tick_max;          /* tiempo de antirrebote [ms] */
  task_system_ev_t   signal_down;       /* evento al confirmar el pulsado */
} task_sensor_cfg_t;

typedef struct task_sensor_dta {
  uint32_t           tick;
  task_sensor_st_t   state;
  task_sensor_ev_t   event;
} task_sensor_dta_t;

/* Joystick: estado y evento de cada eje */
typedef enum task_sensor_joy_st {
  ST_JOY_CENTER = 0,    /* en el centro: listo para el próximo movimiento */
  ST_JOY_POS,           /* inclinado hacia el lado positivo */
  ST_JOY_NEG            /* inclinado hacia el lado negativo */
} task_sensor_joy_st_t;

typedef enum task_sensor_joy_ev {
  EV_JOY_CENTER = 0,    /* la lectura está en la zona muerta */
  EV_JOY_POS,           /* la lectura pasó el límite alto */
  EV_JOY_NEG            /* la lectura pasó el límite bajo */
} task_sensor_joy_ev_t;

typedef struct task_sensor_joy_axis {
  task_sensor_joy_st_t  state;
  task_sensor_joy_ev_t  event;
} task_sensor_joy_axis_t;

/* MPU-6500: estados de la lectura por I2C */
typedef enum task_sensor_mpu_st {
  ST_MPU_INIT = 0,      /* pide WHO_AM_I */
  ST_MPU_WHOAMI,        /* espera la respuesta; si es un chip conocido lo configura */
  ST_MPU_RUN,           /* una lectura cada MPU_PERIOD_MS */
  ST_MPU_READ,          /* espera el fin de la lectura de 6 bytes */
  ST_MPU_RETRY          /* hubo un error: vuelve a probar a los MPU_RETRY_MS */
} task_sensor_mpu_st_t;

/* Eventos del MPU: si terminó la operación que se pidió al bus */
typedef enum task_sensor_mpu_ev {
  EV_MPU_WAIT = 0,      /* todavía no terminó */
  EV_MPU_DONE           /* terminó (lo pone i2c_bus_update() en mpu_done) */
} task_sensor_mpu_ev_t;

/********************** external data declaration ****************************/

extern task_sensor_dta_t task_sensor_dta_list[];

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_SENSOR_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
