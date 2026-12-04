#include "bootloader.h"
#include "lcd.h"

int main(void)
{
		lcd_start();
		bootloader_run();
}
