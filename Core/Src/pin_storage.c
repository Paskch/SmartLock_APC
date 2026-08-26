/*
 * pin_storage.c — Memorizzazione permanente del PIN nella Flash interna.
 *
 * Viene utilizzata l'ultima pagina Flash da 2 KiB, riservata nel linker
 * riducendo la regione FLASH da 256 KiB a 254 KiB.
 */

#include "pin_storage.h"
#include "app_config.h"
#include "main.h"

#define PIN_STORAGE_MAGIC       0x50494E31U  /* "PIN1" */
#define PIN_STORAGE_CHECK_XOR   0xA55A3CC3U

typedef struct
{
    uint32_t magic;
    uint32_t packed_pin;
    uint32_t checksum;
    uint32_t reserved;
} PinStorageRecord;

static uint32_t pack_pin(const uint8_t pin[4])
{
    return ((uint32_t)pin[0])       |
           ((uint32_t)pin[1] << 8)  |
           ((uint32_t)pin[2] << 16) |
           ((uint32_t)pin[3] << 24);
}

static void unpack_pin(uint32_t packed_pin, uint8_t pin[4])
{
    pin[0] = (uint8_t)(packed_pin & 0xFFU);
    pin[1] = (uint8_t)((packed_pin >> 8) & 0xFFU);
    pin[2] = (uint8_t)((packed_pin >> 16) & 0xFFU);
    pin[3] = (uint8_t)((packed_pin >> 24) & 0xFFU);
}

static uint8_t pin_digits_are_valid(const uint8_t pin[4])
{
    uint8_t i;

    for (i = 0; i < 4U; i++)
    {
        if (pin[i] > 9U)
        {
            return 0U;
        }
    }

    return 1U;
}

uint8_t PinStorage_Load(uint8_t pin[4])
{
#if APP_PIN_STORAGE_USE_FLASH
    const PinStorageRecord *record =
        (const PinStorageRecord *)APP_PIN_FLASH_PAGE_ADDRESS;
    uint8_t loaded_pin[4];
    uint32_t expected_checksum;

    expected_checksum =
        record->magic ^ record->packed_pin ^ PIN_STORAGE_CHECK_XOR;

    if ((record->magic != PIN_STORAGE_MAGIC) ||
        (record->checksum != expected_checksum))
    {
        return 0U;
    }

    unpack_pin(record->packed_pin, loaded_pin);

    if (!pin_digits_are_valid(loaded_pin))
    {
        return 0U;
    }

    pin[0] = loaded_pin[0];
    pin[1] = loaded_pin[1];
    pin[2] = loaded_pin[2];
    pin[3] = loaded_pin[3];

    return 1U;
#else
    (void)pin;
    return 0U;
#endif
}

uint8_t PinStorage_Save(const uint8_t pin[4])
{
#if APP_PIN_STORAGE_USE_FLASH
    FLASH_EraseInitTypeDef erase = {0};
    PinStorageRecord record;
    uint32_t page_error = 0U;
    uint32_t address;
    const uint32_t *words;
    uint8_t i;
    HAL_StatusTypeDef status;

    if (!pin_digits_are_valid(pin))
    {
        return 0U;
    }

    record.magic = PIN_STORAGE_MAGIC;
    record.packed_pin = pack_pin(pin);
    record.checksum =
        record.magic ^ record.packed_pin ^ PIN_STORAGE_CHECK_XOR;
    record.reserved = 0xFFFFFFFFU;

    status = HAL_FLASH_Unlock();
    if (status != HAL_OK)
    {
        return 0U;
    }

    __HAL_FLASH_CLEAR_FLAG(
        FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPERR
    );

    erase.TypeErase = FLASH_TYPEERASE_PAGES;
    erase.PageAddress = APP_PIN_FLASH_PAGE_ADDRESS;
    erase.NbPages = 1U;

    status = HAL_FLASHEx_Erase(&erase, &page_error);

    if (status == HAL_OK)
    {
        words = (const uint32_t *)&record;
        address = APP_PIN_FLASH_PAGE_ADDRESS;

        for (i = 0U; i < 4U; i++)
        {
            status = HAL_FLASH_Program(
                FLASH_TYPEPROGRAM_WORD,
                address,
                words[i]
            );

            if (status != HAL_OK)
            {
                break;
            }

            address += 4U;
        }
    }

    HAL_FLASH_Lock();

    if (status != HAL_OK)
    {
        return 0U;
    }

    /* Verifica finale rileggendo il contenuto appena scritto. */
    {
        uint8_t verify_pin[4];

        if (!PinStorage_Load(verify_pin))
        {
            return 0U;
        }

        for (i = 0U; i < 4U; i++)
        {
            if (verify_pin[i] != pin[i])
            {
                return 0U;
            }
        }
    }

    return 1U;
#else
    (void)pin;
    return 1U;
#endif
}
