#include "flash.h"

void flash_unlock(void)
{
    if(FLASH_CR & (1U << 31))                 // Check LOCK bit
    {
        FLASH_KEYR = FLASH_KEY1;                    // Write first unlock key
        FLASH_KEYR = FLASH_KEY2;                    // Write second unlock key

        while(FLASH_CR & (1U << 31));         // Wait until unlocked
    }
}

void flash_lock(void)
{
    FLASH_CR |= (1U << 31);                   // Set LOCK bit
}

void flash_erase_sector(uint8_t sector)
{
    if(sector > 7)                            // Validate sector number
    {
        return;
    }
    while(FLASH_SR & (1U << 16));             // Wait while busy
		
    FLASH_CR |= (1U << 1);                    // Enable sector erase
		
    FLASH_CR &= ~(0xFU << 3);                 // Clear sector selection bits
    FLASH_CR |= ((sector & 0x0F) << 3);       // Select sector
		
    FLASH_CR |= (1U << 16);                   // Start erase
    while(FLASH_SR & (1U << 16));             // Wait for erase complete
    FLASH_CR &= ~(1U << 1);                   // Disable sector erase
    FLASH_CR &= ~(0xFU << 3);                 // Clear sector selection
}
static void flash_write_word(uint32_t address, uint32_t data)
{
    *(volatile uint32_t *)address = data;     // Program one word (PG already set by caller)
    while(FLASH_SR & (1U << 16));             // Wait for programming complete
}

void flash_write_buffer(uint32_t addr, uint8_t *buf, uint32_t len)
{
    uint32_t i;
    uint32_t data;

    while(FLASH_SR & (1U << 16));             // Wait while busy
    FLASH_CR &= ~(3U << 8);                   // Clear PSIZE bits
    FLASH_CR |=  (2U << 8);                   // Select 32-bit programming
    FLASH_CR |= (1U << 0);                    // Enable programming, stays set for the whole buffer

    // 1. Write full 4-byte words
    for(i = 0; i + 4 <= len; i += 4)
    {
        data  = (uint32_t)buf[i];
        data |= (uint32_t)buf[i + 1] << 8;
        data |= (uint32_t)buf[i + 2] << 16;
        data |= (uint32_t)buf[i + 3] << 24;

        flash_write_word(addr, data);
        addr += 4;
    }

    // 2. Handle remaining bytes (0 - 3 bytes)
    if(i < len)
    {
        uint32_t shift = 0;
        data = 0xFFFFFFFFU;   // default erased state padding

        while(i < len)
        {
            data &= ~(0xFFU << shift);
            data |= ((uint32_t)buf[i] << shift);

            shift += 8;
            i++;
        }

        flash_write_word(addr, data);
    }

    FLASH_CR &= ~(1U << 0);                   // Disable programming
}

uint8_t verify_flash(uint32_t address, const uint8_t *buf, uint32_t len)
{
    uint32_t i;

    for(i = 0; i < len; i++)
    {
        if(*(volatile uint8_t *)(address + i) != buf[i])
        {
            return 0;
        }
    }
    return 1;
}
