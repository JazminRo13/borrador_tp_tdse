/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * task_system_nvm.c - Lectura y escritura de los perfiles en la Flash interna.
 *
 * Borrar una página del F103 tarda unos 22 ms y mientras tanto la CPU no puede leer
 * instrucciones de la Flash, así que no se borra con el sistema andando. Cada guardado
 * agrega un registro completo en el primer hueco libre, de a media palabra por tick:
 *
 *   SEARCH -> UNLOCK -> PROGRAM (media palabra por tick) -> LOCK -> VERIFY
 *
 * Cada tick hace una sola operación corta (grabar media palabra tarda entre 50 y 70 us),
 * así la tarea nunca se acerca a 1 ms. Si algo falla, se limpian las banderas de la Flash,
 * se la bloquea y se descarta ese hueco. Solo se borra al arrancar o si la página se llena
 * durante el Setup; en ese caso el programa se frena unos 25 ms.
 */

/********************** inclusions *******************************************/

#include <string.h>
#include "main.h"
#include "board.h"
#include "logger.h"
#include "profile.h"
#include "task_system_nvm.h"

/********************** macros and definitions *******************************/

#define NVM_CRC_POLY        (0xEDB88320ul)
#define NVM_HW_PER_SLOT     ((uint32_t)(sizeof(system_nvm_dta_t) / sizeof(uint16_t)))
#define NVM_ERASED_HW       (0xFFFFu)

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

static uint32_t nvm_crc32(const uint8_t *data, uint32_t length);
static uint32_t nvm_record_crc(const system_nvm_dta_t *record);
static void nvm_snapshot(system_nvm_dta_t *record);
static bool nvm_record_valid(const system_nvm_dta_t *record);
static uintptr_t nvm_slot_addr(uint32_t slot);
static bool nvm_slot_is_erased(uint32_t slot);
static uint32_t nvm_next_free(void);
static void nvm_clear_flags(void);
static bool nvm_program_hw(uintptr_t addr, uint16_t value);
static bool nvm_erase_page_blocking(void);
static bool nvm_write_blocking(uint32_t slot, const system_nvm_dta_t *record);
static void nvm_finish(nvm_result_t result);
static void nvm_fail(void);
static task_system_nvm_ev_t nvm_get_event(void);

/********************** internal data definition *****************************/

static system_nvm_dta_t nvm_buffer;     /* registro que se está grabando */
static system_nvm_dta_t nvm_saved;      /* lo último que hay en la Flash (o los valores iniciales) */
static task_system_nvm_st_t nvm_state;
static uint32_t nvm_slot;               /* hueco que se está usando o el próximo libre */
static uint32_t nvm_hw_idx;             /* media palabra que toca grabar */
static bool nvm_resave;                 /* pidieron guardar de nuevo mientras se guardaba */
static nvm_result_t nvm_result;

/********************** external data declaration ****************************/

/********************** internal functions definition ************************/

static uint32_t nvm_crc32(const uint8_t *data, uint32_t length)
{
  uint32_t crc = 0xFFFFFFFFul;
  uint32_t i;
  uint32_t bit;

  for (i = 0; length > i; i++)
  {
    crc ^= data[i];
    for (bit = 0; 8u > bit; bit++)
    {
      if (0ul != (crc & 1ul))
      {
        crc = (crc >> 1) ^ NVM_CRC_POLY;
      }
      else
      {
        crc = crc >> 1;
      }
    }
  }
  return ~crc;
}

static uint32_t nvm_record_crc(const system_nvm_dta_t *record)
{
  return nvm_crc32((const uint8_t *)record, (uint32_t)(sizeof(system_nvm_dta_t) - sizeof(uint32_t)));
}

/* Arma en record el registro con el estado actual de los perfiles */
static void nvm_snapshot(system_nvm_dta_t *record)
{
  uint32_t i;

  record->magic_word = NVM_MAGIC_WORD;
  record->active_profile_idx = profile_get_active();
  for (i = 0; USER_PROFILES_QTY > i; i++)
  {
    record->profiles[i] = *profile_get(i);
  }
  record->crc32 = nvm_record_crc(record);
}

static bool nvm_record_valid(const system_nvm_dta_t *record)
{
  return (NVM_MAGIC_WORD == record->magic_word) && (nvm_record_crc(record) == record->crc32);
}

static uintptr_t nvm_slot_addr(uint32_t slot)
{
  return (uintptr_t)NVM_PAGE_ADDR + ((uintptr_t)slot * NVM_SLOT_SIZE);
}

/* Un hueco está libre si todo vale 0xFFFF */
static bool nvm_slot_is_erased(uint32_t slot)
{
  const volatile uint16_t *p = (const volatile uint16_t *)nvm_slot_addr(slot);
  uint32_t i;

  for (i = 0; NVM_HW_PER_SLOT > i; i++)
  {
    if (NVM_ERASED_HW != p[i])
    {
      return false;
    }
  }
  return true;
}

/* Primer hueco después del último que tenga algo grabado (válido o a medio escribir) */
static uint32_t nvm_next_free(void)
{
  uint32_t slot;

  for (slot = NVM_SLOTS_QTY; 0u < slot; slot--)
  {
    if (!nvm_slot_is_erased(slot - 1u))
    {
      return slot;
    }
  }
  return 0u;
}

static void nvm_clear_flags(void)
{
  __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_WRPERR | FLASH_FLAG_PGERR);
}

/* Graba media palabra solo si el lugar está borrado (0xFFFF) */
static bool nvm_program_hw(uintptr_t addr, uint16_t value)
{
  if (NVM_ERASED_HW != *(const volatile uint16_t *)addr)
  {
    return false;
  }
  return (HAL_OK == HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, (uint32_t)addr, value));
}

/* Borra la página (unos 22 ms, bloquea el programa). Solo al arrancar o con la página llena */
static bool nvm_erase_page_blocking(void)
{
  FLASH_EraseInitTypeDef erase;
  uint32_t page_error = 0;
  bool ok;

  ok = (HAL_OK == HAL_FLASH_Unlock());
  if (ok)
  {
    erase.TypeErase = FLASH_TYPEERASE_PAGES;
    erase.Banks = FLASH_BANK_1;
    erase.PageAddress = (uint32_t)NVM_PAGE_ADDR;
    erase.NbPages = 1;
    ok = (HAL_OK == HAL_FLASHEx_Erase(&erase, &page_error));
  }
  if (!ok)
  {
    nvm_clear_flags();
  }
  (void)HAL_FLASH_Lock();
  return ok;
}

/* Graba el registro completo en un solo tramo (unos 3 ms). Solo al arrancar o con la página llena */
static bool nvm_write_blocking(uint32_t slot, const system_nvm_dta_t *record)
{
  const uint16_t *source = (const uint16_t *)record;
  uintptr_t base = nvm_slot_addr(slot);
  uint32_t i;
  bool ok;

  ok = (HAL_OK == HAL_FLASH_Unlock());
  for (i = 0; ok && (NVM_HW_PER_SLOT > i); i++)
  {
    ok = nvm_program_hw(base + ((uintptr_t)i * sizeof(uint16_t)), source[i]);
  }
  if (!ok)
  {
    nvm_clear_flags();
  }
  (void)HAL_FLASH_Lock();

  return ok && (0 == memcmp((const void *)base, record, sizeof(system_nvm_dta_t)));
}

static void nvm_finish(nvm_result_t result)
{
  nvm_state = ST_NVM_IDLE;
  nvm_resave = false;
  nvm_result = result;
}

/* Si falla cualquier paso: limpia las banderas, bloquea la Flash y descarta el hueco */
static void nvm_fail(void)
{
  nvm_clear_flags();
  (void)HAL_FLASH_Lock();
  nvm_slot = nvm_next_free();
  nvm_finish(NVM_RESULT_ERROR);
}

/* Evento del paso actual: solo se miran la búsqueda del hueco y la verificación */
static task_system_nvm_ev_t nvm_get_event(void)
{
  task_system_nvm_ev_t event = EV_NVM_NONE;

  switch (nvm_state)
  {
    case ST_NVM_SEARCH:
      if (NVM_SLOTS_QTY <= nvm_slot)
      {
        event = EV_NVM_PAGE_FULL;
      }
      else if (!nvm_slot_is_erased(nvm_slot))
      {
        event = EV_NVM_SLOT_USED;
      }
      else
      {
        event = EV_NVM_SLOT_FREE;
      }
      break;

    case ST_NVM_VERIFY:
      if (0 == memcmp((const void *)nvm_slot_addr(nvm_slot), &nvm_buffer, sizeof(system_nvm_dta_t)))
      {
        event = EV_NVM_VERIFY_OK;
      }
      else
      {
        event = EV_NVM_VERIFY_ERROR;
      }
      break;

    default:
      break;
  }
  return event;
}

/********************** external functions definition ************************/

bool task_system_nvm_load(void)
{
  system_nvm_dta_t record;
  int32_t slot;
  int32_t last_used = -1;
  int32_t last_valid = -1;
  bool found = false;

  nvm_state = ST_NVM_IDLE;
  nvm_resave = false;
  nvm_result = NVM_RESULT_NONE;
  nvm_hw_idx = 0;

  // Buscar de atrás para adelante: vale el último registro válido
  for (slot = (int32_t)NVM_SLOTS_QTY - 1; (0 <= slot) && !found; slot--)
  {
    if (nvm_slot_is_erased((uint32_t)slot))
    {
      continue;
    }
    if (0 > last_used)
    {
      last_used = slot;
    }
    memcpy(&record, (const void *)nvm_slot_addr((uint32_t)slot), sizeof(record));
    if (nvm_record_valid(&record) && profile_load(record.profiles, record.active_profile_idx))
    {
      found = true;
      last_valid = slot;
      nvm_saved = record;
    }
  }

  if (!found)
  {
    profile_init();
    nvm_snapshot(&nvm_saved);
  }

  // Si hay algo más que el registro del hueco 0, borrar la página y grabar ese registro al principio
  if ((0 <= last_used) && !((0 == last_used) && (0 == last_valid)))
  {
    if (nvm_erase_page_blocking())
    {
      if (found && !nvm_write_blocking(0u, &nvm_saved))
      {
        LOGGER_INFO("Flash: error al regrabar el registro tras la compactacion");
      }
    }
    else
    {
      LOGGER_INFO("Flash: error al borrar la pagina");
    }
  }

  nvm_slot = nvm_next_free();
  return found;
}

bool task_system_nvm_is_dirty(void)
{
  uint32_t i;

  // Comparar la RAM con lo último guardado, sin armar el registro ni calcular el CRC
  if (profile_get_active() != nvm_saved.active_profile_idx)
  {
    return true;
  }
  for (i = 0; USER_PROFILES_QTY > i; i++)
  {
    if (0 != memcmp(profile_get(i), &nvm_saved.profiles[i], sizeof(user_profile_cfg_t)))
    {
      return true;
    }
  }
  return false;
}

void task_system_nvm_discard(void)
{
  if (!profile_load(nvm_saved.profiles, nvm_saved.active_profile_idx))
  {
    profile_init();
  }
}

void task_system_nvm_request_save(void)
{
  if (ST_NVM_IDLE != nvm_state)
  {
    nvm_resave = true;          // Guardar de nuevo cuando termine este
    return;
  }

  nvm_snapshot(&nvm_buffer);
  nvm_hw_idx = 0;
  nvm_result = NVM_RESULT_NONE;
  nvm_state = ST_NVM_SEARCH;
}

bool task_system_nvm_busy(void)
{
  return (ST_NVM_IDLE != nvm_state);
}

void task_system_nvm_update(void)
{
  uintptr_t addr;
  task_system_nvm_ev_t event = nvm_get_event();

  switch (nvm_state)
  {
    case ST_NVM_SEARCH:
      if (EV_NVM_PAGE_FULL == event)
      {
        // Página llena: borrar y grabar (frena unos 25 ms, solo en SETUP)
        if (nvm_erase_page_blocking() && nvm_write_blocking(0u, &nvm_buffer))
        {
          nvm_saved = nvm_buffer;
          nvm_slot = 1u;
          nvm_finish(NVM_RESULT_OK);
        }
        else
        {
          nvm_fail();
        }
      }
      else if (EV_NVM_SLOT_USED == event)
      {
        nvm_slot++;             // Saltar el hueco a medio escribir (uno por tick)
      }
      else
      {
        nvm_state = ST_NVM_UNLOCK;
      }
      break;

    case ST_NVM_UNLOCK:
      if (HAL_OK == HAL_FLASH_Unlock())
      {
        nvm_state = ST_NVM_PROGRAM;
      }
      else
      {
        nvm_fail();
      }
      break;

    case ST_NVM_PROGRAM:
      addr = nvm_slot_addr(nvm_slot) + ((uintptr_t)nvm_hw_idx * sizeof(uint16_t));
      if (nvm_program_hw(addr, ((const uint16_t *)&nvm_buffer)[nvm_hw_idx]))
      {
        nvm_hw_idx++;
        if (NVM_HW_PER_SLOT <= nvm_hw_idx)
        {
          nvm_state = ST_NVM_LOCK;
        }
      }
      else
      {
        nvm_fail();
      }
      break;

    case ST_NVM_LOCK:
      (void)HAL_FLASH_Lock();
      nvm_state = ST_NVM_VERIFY;
      break;

    case ST_NVM_VERIFY:
      if (EV_NVM_VERIFY_OK == event)
      {
        nvm_saved = nvm_buffer;
        nvm_slot++;
        if (nvm_resave)
        {
          // Grabar lo más nuevo si pidieron guardar mientras se guardaba
          nvm_resave = false;
          nvm_snapshot(&nvm_buffer);
          nvm_hw_idx = 0;
          nvm_state = ST_NVM_SEARCH;
        }
        else
        {
          nvm_finish(NVM_RESULT_OK);
        }
      }
      else
      {
        nvm_fail();
      }
      break;

    case ST_NVM_IDLE:
    default:
      break;
  }
}

nvm_result_t task_system_nvm_take_result(void)
{
  nvm_result_t result = nvm_result;

  nvm_result = NVM_RESULT_NONE;
  return result;
}

/********************** end of file ******************************************/
