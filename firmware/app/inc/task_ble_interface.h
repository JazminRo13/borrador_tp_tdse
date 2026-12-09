/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * task_ble_interface.h - Cola de tramas de task_ble.
 */

#ifndef TASK_BLE_INTERFACE_H_
#define TASK_BLE_INTERFACE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include "task_ble_attribute.h"

/********************** macros ***********************************************/

/********************** typedef **********************************************/

/********************** external data declaration ****************************/

/* Tramas perdidas por cola llena */

/********************** external functions declaration ***********************/

/* init_queue_task_ble()  deja la cola vacía. */
extern void init_queue_task_ble(void);
/* put_event_task_ble(ev, data)  arma la trama en ASCII, terminada en \r\n, con los datos que trae
 * el pedido (task_ble_data_t), y la encola. No consulta ningún otro módulo. data.arg es la fuente
 * de la falla (EV_BLE_FALL) o los segundos de la prealarma (EV_BLE_PREA). Si la cola está llena, la
 * trama se pierde. */
extern void put_event_task_ble(task_ble_ev_t event, const task_ble_data_t *data);
/* any_frame_task_ble()  verdadero si hay tramas esperando. */
extern bool any_frame_task_ble(void);
/* get_frame_task_ble(dst)  copia la trama más vieja en dst (con \0 al final), la saca de la cola y
 * devuelve su largo. */
extern uint32_t get_frame_task_ble(char *dst);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_BLE_INTERFACE_H_ */

/********************** end of file ******************************************/
