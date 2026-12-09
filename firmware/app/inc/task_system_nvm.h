/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * task_system_nvm.h - Guarda los perfiles en la Flash interna.
 *
 * Se usa la última página de 1 KB (página 127, 0x0801FC00). Cada guardado agrega un
 * registro completo en el primer hueco libre, de a media palabra (16 bits) por tick,
 * sin borrar la página. Al arrancar se busca el último registro válido; si quedó algo
 * grabado después del primer hueco, se borra la página una vez y se vuelve a grabar
 * ese registro al principio. Así el borrado, que tarda unos 22 ms, no pasa con el
 * sistema andando (salvo que la página se llene).
 *
 * Cada registro tiene una palabra de validación y un CRC32 que se graba último: si se
 * corta la luz a mitad de la escritura, ese registro queda inválido y sigue valiendo
 * el anterior.
 */

#ifndef TASK_SYSTEM_NVM_H_
#define TASK_SYSTEM_NVM_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stdint.h>
#include <stdbool.h>
#include "profile.h"

/********************** macros ***********************************************/

#define NVM_PAGE_ADDR       (0x0801FC00ul)
#define NVM_PAGE_SIZE       (1024ul)
#define NVM_MAGIC_WORD      (0x54445345ul)      /* "TDSE" */

/********************** typedef **********************************************/

typedef struct system_nvm_dta {
  uint32_t           magic_word;
  uint32_t           active_profile_idx;
  user_profile_cfg_t profiles[USER_PROFILES_QTY];
  uint32_t           crc32;                     /* de todo lo anterior; se graba al final */
} system_nvm_dta_t;

typedef enum nvm_result {
  NVM_RESULT_NONE = 0,
  NVM_RESULT_OK,
  NVM_RESULT_ERROR
} nvm_result_t;

/* Events to excite Task System NVM: lo que se ve en la Flash en este tick */
typedef enum task_system_nvm_ev {
  EV_NVM_NONE = 0,
  EV_NVM_PAGE_FULL,     /* ya no quedan huecos en la página */
  EV_NVM_SLOT_USED,     /* el hueco está a medio escribir: se salta */
  EV_NVM_SLOT_FREE,     /* el hueco está libre (todo en 0xFFFF) */
  EV_NVM_VERIFY_OK,     /* lo grabado coincide con el registro */
  EV_NVM_VERIFY_ERROR   /* lo grabado no coincide */
} task_system_nvm_ev_t;

/* States of Task System NVM: un paso del guardado por tick */
typedef enum task_system_nvm_st {
  ST_NVM_IDLE = 0,
  ST_NVM_SEARCH,        /* busca un hueco libre (todo en 0xFFFF) */
  ST_NVM_UNLOCK,        /* HAL_FLASH_Unlock */
  ST_NVM_PROGRAM,       /* media palabra por tick */
  ST_NVM_LOCK,          /* HAL_FLASH_Lock */
  ST_NVM_VERIFY         /* relee y compara */
} task_system_nvm_st_t;

/* Cuántos registros entran en la página */
#define NVM_SLOT_SIZE       ((uint32_t)sizeof(system_nvm_dta_t))
#define NVM_SLOTS_QTY       (NVM_PAGE_SIZE / NVM_SLOT_SIZE)

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/

/* task_system_nvm_load()  va una vez al arrancar, antes del ejecutivo (puede tardar unos 25 ms). Si
 * encuentra un registro válido carga los perfiles y devuelve verdadero; si no, quedan los valores
 * iniciales. */
extern bool task_system_nvm_load(void);
/* task_system_nvm_is_dirty()  verdadero si los perfiles en RAM no coinciden con lo último guardado. */
extern bool task_system_nvm_is_dirty(void);
/* task_system_nvm_discard()  descarta los cambios y vuelve a lo último guardado. */
extern void task_system_nvm_discard(void);
/* task_system_nvm_request_save()  pide guardar. No bloquea: la escritura la hace
 * task_system_nvm_update() de a poco. */
extern void task_system_nvm_request_save(void);
/* task_system_nvm_busy()  verdadero mientras se está guardando. */
extern bool task_system_nvm_busy(void);
/* task_system_nvm_update()  un paso de la escritura. Va una vez por tick. */
extern void task_system_nvm_update(void);
/* task_system_nvm_take_result()  resultado del último guardado (OK o error), y lo borra. Devuelve
 * NVM_RESULT_NONE si todavía no terminó ninguno. */
extern nvm_result_t task_system_nvm_take_result(void);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_SYSTEM_NVM_H_ */

/********************** end of file ******************************************/
