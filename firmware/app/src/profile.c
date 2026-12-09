/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * profile.c - Perfiles de usuario: valores iniciales, límites y validación.
 */

/********************** inclusions *******************************************/

#include "profile.h"

/********************** macros and definitions *******************************/

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

static int16_t *profile_field(user_profile_cfg_t *profile, profile_param_t param);

/********************** internal data definition *****************************/

/* Mínimo, máximo y paso de cada parámetro en el menú */
static const profile_limits_t profile_limits[PARAM_COUNT] = {
  {30, 60, 1},      // PARAM_TEMP_MAX  (rango alto: alarma por calor)
  {0, 20, 1},       // PARAM_TEMP_MIN  (rango bajo: alarma por frío)
  {1, 4, 1},        // PARAM_TEMP_HYST (2 x 4 < 30 - 20: las dos alarmas nunca se pisan)
  {10, 90, 5},      // PARAM_GAS_MAX
  {5, 20, 5},       // PARAM_GAS_HYST
  {10, 120, 5},     // PARAM_IMMOBILITY_SEC
  {5, 60, 5}        // PARAM_PREALARM_SEC
};

/* Valores iniciales de los cuatro perfiles */
static const user_profile_cfg_t profile_default = {
  1, 40, 5, 2, 45, 5, 30, 15
};

static user_profile_cfg_t profile_list[USER_PROFILES_QTY];
static uint32_t profile_active_idx;

/********************** external data declaration ****************************/

/********************** internal functions definition ************************/

static int16_t *profile_field(user_profile_cfg_t *profile, profile_param_t param)
{
  switch (param)
  {
    case PARAM_TEMP_MAX:        return &profile->temp_max_c;
    case PARAM_TEMP_MIN:        return &profile->temp_min_c;
    case PARAM_TEMP_HYST:       return &profile->temp_hyst_c;
    case PARAM_GAS_MAX:         return &profile->gas_max_pct;
    case PARAM_GAS_HYST:        return &profile->gas_hyst_pct;
    case PARAM_IMMOBILITY_SEC:  return &profile->immobility_time_s;
    case PARAM_PREALARM_SEC:    return &profile->prealarm_time_s;
    default:                    return NULL;
  }
}

/********************** external functions definition ************************/

void profile_init(void)
{
  uint32_t i;

  for (i = 0; USER_PROFILES_QTY > i; i++)
  {
    profile_list[i] = profile_default;
    profile_list[i].profile_id = (uint16_t)(i + 1u);
  }
  profile_active_idx = 0;
}

bool profile_load(const user_profile_cfg_t *profiles, uint32_t active_idx)
{
  user_profile_cfg_t candidate[USER_PROFILES_QTY];
  uint32_t i;
  uint32_t p;
  int16_t value;

  if ((NULL == profiles) || (USER_PROFILES_QTY <= active_idx))
  {
    return false;
  }

  for (i = 0; USER_PROFILES_QTY > i; i++)
  {
    candidate[i] = profiles[i];
    for (p = 0; PARAM_COUNT > p; p++)
    {
      value = *profile_field(&candidate[i], (profile_param_t)p);
      if ((value < profile_limits[p].min) || (value > profile_limits[p].max))
      {
        return false;
      }
    }
    if ((candidate[i].temp_max_c - candidate[i].temp_min_c) <= (2 * candidate[i].temp_hyst_c))
    {
      return false;
    }
  }

  for (i = 0; USER_PROFILES_QTY > i; i++)
  {
    profile_list[i] = candidate[i];
    profile_list[i].profile_id = (uint16_t)(i + 1u);
  }
  profile_active_idx = active_idx;
  return true;
}

const user_profile_cfg_t *profile_get(uint32_t idx)
{
  if (USER_PROFILES_QTY <= idx)
  {
    return NULL;
  }
  return &profile_list[idx];
}

uint32_t profile_get_active(void)
{
  return profile_active_idx;
}

bool profile_set_active(uint32_t idx)
{
  if (USER_PROFILES_QTY <= idx)
  {
    return false;
  }
  profile_active_idx = idx;
  return true;
}

int16_t profile_get_param(uint32_t idx, profile_param_t param)
{
  int16_t *field;

  if (USER_PROFILES_QTY <= idx)
  {
    return 0;
  }
  field = profile_field(&profile_list[idx], param);
  if (NULL == field)
  {
    return 0;
  }
  return *field;
}

void profile_set_param(uint32_t idx, profile_param_t param, int16_t value)
{
  int16_t *field;

  if (USER_PROFILES_QTY <= idx)
  {
    return;
  }
  field = profile_field(&profile_list[idx], param);
  if (NULL != field)
  {
    *field = value;
  }
}

const profile_limits_t *profile_get_limits(profile_param_t param)
{
  if (PARAM_COUNT <= param)
  {
    return NULL;
  }
  return &profile_limits[param];
}

profile_status_t profile_validate(uint32_t idx, profile_param_t param, int16_t value)
{
  user_profile_cfg_t candidate;
  int16_t *field;

  if ((USER_PROFILES_QTY <= idx) || (PARAM_COUNT <= param))
  {
    return PROFILE_ERR_RANGE;
  }
  if ((value < profile_limits[param].min) || (value > profile_limits[param].max))
  {
    return PROFILE_ERR_RANGE;
  }

  // Entre el máximo y el mínimo tiene que entrar el doble de la histéresis
  candidate = profile_list[idx];
  field = profile_field(&candidate, param);
  *field = value;
  if ((candidate.temp_max_c - candidate.temp_min_c) <= (2 * candidate.temp_hyst_c))
  {
    return PROFILE_ERR_COMBO;
  }

  return PROFILE_OK;
}

/********************** end of file ******************************************/
