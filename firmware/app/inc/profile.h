/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * profile.h - TDA de los perfiles de usuario: los 4 perfiles con sus parámetros y
 * cuál está activo. No usa la HAL, así que se puede probar en la PC.
 *
 * Todos los campos de user_profile_cfg_t son de 16 bits: así la estructura no tiene
 * relleno y se puede grabar en la Flash de a media palabra.
 */

#ifndef PROFILE_H_
#define PROFILE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/********************** macros ***********************************************/

#define USER_PROFILES_QTY   (4u)

/********************** typedef **********************************************/

/* Parámetros que se editan en el menú, en el orden en que aparecen */
typedef enum profile_param {
  PARAM_TEMP_MAX = 0,
  PARAM_TEMP_MIN,
  PARAM_TEMP_HYST,
  PARAM_GAS_MAX,
  PARAM_GAS_HYST,
  PARAM_IMMOBILITY_SEC,
  PARAM_PREALARM_SEC,
  PARAM_COUNT
} profile_param_t;

typedef struct user_profile_cfg {
  uint16_t profile_id;          /* 1 a 4 */
  int16_t  temp_max_c;          /* umbral máximo de temperatura [C] */
  int16_t  temp_min_c;          /* umbral mínimo de temperatura [C] */
  int16_t  temp_hyst_c;         /* histéresis de temperatura [C] */
  int16_t  gas_max_pct;         /* umbral máximo de gas [% de la escala del ADC] */
  int16_t  gas_hyst_pct;        /* histéresis de gas [%] */
  int16_t  immobility_time_s;   /* tiempo de inmovilidad [s] */
  int16_t  prealarm_time_s;     /* tiempo de prealarma [s] */
} user_profile_cfg_t;

typedef struct profile_limits {
  int16_t min;
  int16_t max;
  int16_t step;
} profile_limits_t;

typedef enum profile_status {
  PROFILE_OK = 0,
  PROFILE_ERR_RANGE,            /* fuera del rango del parámetro */
  PROFILE_ERR_COMBO             /* máximo menos mínimo no supera el doble de la histéresis */
} profile_status_t;

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/

/* profile_init()  carga los valores iniciales y deja activo el perfil 1. */
extern void profile_init(void);
/* profile_load(profiles, active)  carga los perfiles leídos de la Flash. Devuelve falso si algún
 * valor no tiene sentido. */
extern bool profile_load(const user_profile_cfg_t *profiles, uint32_t active_idx);
/* profile_get(idx)  perfil idx (0 a 3). */
extern const user_profile_cfg_t *profile_get(uint32_t idx);
/* profile_get_active()  perfil activo. */
extern uint32_t profile_get_active(void);
/* profile_set_active(idx)  cambia el perfil activo. */
extern bool profile_set_active(uint32_t idx);
/* profile_get_param(idx, param)  lee un parámetro de un perfil. */
extern int16_t profile_get_param(uint32_t idx, profile_param_t param);
/* profile_set_param(idx, param, value)  cambia un parámetro de un perfil. */
extern void profile_set_param(uint32_t idx, profile_param_t param, int16_t value);
/* profile_get_limits(param)  mínimo, máximo y paso del parámetro en el menú. */
extern const profile_limits_t *profile_get_limits(profile_param_t param);
/* profile_validate(idx, param, value)  revisa que el valor esté en rango y que no rompa la relación
 * entre máximo, mínimo e histéresis. */
extern profile_status_t profile_validate(uint32_t idx, profile_param_t param, int16_t value);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* PROFILE_H_ */

/********************** end of file ******************************************/
