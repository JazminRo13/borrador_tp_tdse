/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * task_ble.h - Tarea que manda las tramas al HM-10 por la UART1, sin esperas.
 *
 * Sigue la idea del módulo ble_com del libro guía (capítulo 10): las demás tareas piden
 * tramas con put_event_task_ble() y esta tarea las manda de a una, por interrupción.
 * Además manda la telemetría ($STAT) cada 1 s y contesta el pedido de estado del celular.
 */

#ifndef TASK_BLE_H_
#define TASK_BLE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

/********************** macros ***********************************************/

/********************** typedef **********************************************/

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/

extern void task_ble_init(void *parameters);
extern void task_ble_update(void *parameters);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_BLE_H_ */

/********************** end of file ******************************************/
