#include "bootloader.h"
#include "flash.h"
#include "jump_to_app.h"
#include "esp_ota.h"
#include "lcd.h"

void bootloader_run(void)
{
    esp_main();                                         // Download firmware into Fw_buf (errors are shown on LCD)
    if((Fw_length == 0U) || (Fw_length == 0xFFFFFFFFU))
    {
        return;                                         // Nothing downloaded, nothing to flash
    }

    flash_unlock();                                     // Flash registers are locked after reset
    flash_erase_sector(2);                              // Sector 2 starts at APP_ADDRESS (0x08008000)

    flash_write_buffer(APP_ADDRESS, Fw_buf, Fw_length);

    pod("WRITE DONE");

    flash_lock();                                       // Lock again, no accidental writes later

    pod("VERIFY START");
    if(verify_flash(APP_ADDRESS, Fw_buf, Fw_length))
    {
        pod("FLASH OK");
    }
    else
    {
        pod("FLASH ERROR");
        return;                                         // Never jump to a bad image
    }

    pod("JUMP");

    JumpToApplication();

    while(1);                                           // Never reached
}
