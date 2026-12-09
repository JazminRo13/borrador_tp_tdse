/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * task_ble_attribute.h - Tipos de task_ble: tramas, fuentes de falla y estados.
 */

#ifndef TASK_BLE_ATTRIBUTE_H_
#define TASK_BLE_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stdint.h>
#include <stdbool.h>

/********************** macros ***********************************************/

/********************** typedef **********************************************/

/* Events to excite Task BLE: la trama que se pide mandar */
typedef enum task_ble_ev {
  EV_BLE_STAT = 0,      /* telemetría: $STAT,P1,T:26.5C,G:12,MOV:OK,ST:NORM */
  EV_BLE_ALRM_TEMP,     /* alarma de temperatura alta: $ALRM,P1,TYPE:TEMP,T:42.0C,ST:CRIT */
  EV_BLE_ALRM_TEMP_LOW,     /* alarma de temperatura baja: $ALRM,P1,TYPE:TEMP_LOW,T:3.0C,ST:CRIT */
  EV_BLE_ALRM_GAS,      /* alarma de gas: $ALRM,P1,TYPE:GAS,G:55,ST:CRIT */
  EV_BLE_ALRM_MOV,      /* emergencia de inmovilidad: $ALRM,P1,TYPE:MOV,ST:CRIT */
  EV_BLE_PREA,          /* prealarma de inmovilidad: $PREA,P1,TYPE:MOV,T:15 */
  EV_BLE_CANC,          /* se canceló la prealarma o la emergencia: $CANC,P1,TYPE:MOV */
  EV_BLE_FALL           /* falla de una fuente: $FALL,P1,SRC:TEMP */
} task_ble_ev_t;

/* Fuente de una falla (argumento de EV_BLE_FALL) */
typedef enum task_ble_src {
  BLE_SRC_TEMP = 0,
  BLE_SRC_GAS,
  BLE_SRC_MPU
} task_ble_src_t;

/* Estado de la inmovilidad que se informa en la telemetría */
typedef enum task_ble_mov {
  BLE_MOV_OK = 0,
  BLE_MOV_PREALARM,
  BLE_MOV_EMERGENCY
} task_ble_mov_t;

/* Datos que acompañan a cada pedido de trama. task_system los toma de los sensores y del perfil, y
 * task_ble solo los escribe en la trama: no consulta ningún módulo. */
typedef struct task_ble_data {
  uint8_t         profile;        /* perfil activo, de 1 a 4 */
  bool            temp_valid;     /* hay una temperatura válida */
  int16_t         temp_x10;       /* temperatura en décimas de grado */
  bool            gas_valid;      /* hay una lectura de gas válida */
  uint8_t         gas_pct;        /* gas en porcentaje */
  task_ble_mov_t  mov;            /* estado de la inmovilidad */
  bool            alarm;          /* hay una alarma o una prealarma activa */
  uint16_t        arg;            /* fuente de la falla (EV_BLE_FALL) o segundos de la prealarma (EV_BLE_PREA) */
} task_ble_data_t;

/* Events to excite the transmitter of Task BLE: qué pasa con el envío en este tick */
typedef enum task_ble_tx_ev {
  EV_BLE_TX_NONE = 0,   /* nada nuevo */
  EV_BLE_TX_FRAME,      /* hay una trama esperando en la cola */
  EV_BLE_TX_DONE        /* la UART terminó de mandar la trama */
} task_ble_tx_ev_t;

/* States of Task BLE */
typedef enum task_ble_st {
  ST_BLE_IDLE = 0,      /* sin envío en curso */
  ST_BLE_SENDING        /* mandando una trama: espera que termine */
} task_ble_st_t;

typedef struct task_ble_dta {
  uint32_t        tick;       /* IDLE: ms hasta la próxima trama. SENDING: ms hasta cancelar el envío */
  task_ble_st_t   state;
  task_ble_tx_ev_t  event;
} task_ble_dta_t;

/********************** external data declaration ****************************/

extern task_ble_dta_t task_ble_dta;

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_BLE_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
