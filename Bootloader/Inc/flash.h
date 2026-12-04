#ifndef FLASH_H
#define FLASH_H
#include <stdint.h>

/************************* FLASH REGISTERS *************************/

#define FLASH_KEYR (*(volatile uint32_t *)(0x40023C04))
#define FLASH_SR   (*(volatile uint32_t *)(0x40023C0C))
#define FLASH_CR   (*(volatile uint32_t *)(0x40023C10))
#define FLASH_KEY1     0x45670123U
#define FLASH_KEY2     0xCDEF89ABU

void flash_unlock(void);
void flash_lock(void);
void flash_erase_sector(uint8_t sector);
void flash_write_buffer(uint32_t addr,uint8_t *buf,uint32_t len);
uint8_t verify_flash(uint32_t address,const uint8_t *buf,uint32_t len);
#endif
