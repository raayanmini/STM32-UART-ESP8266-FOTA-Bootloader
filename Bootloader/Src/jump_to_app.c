#include "jump_to_app.h"
#include "stm32f401xc.h"

void JumpToApplication(void)
{
    uint32_t MSP_Value;
    uint32_t ResetHandler;
    void (*fptr)(void);

    __disable_irq();                                    // No bootloader interrupt may fire after the switch

    MSP_Value = *(volatile uint32_t*)APP_ADDRESS;       // Vector table word 0 = initial stack pointer

    ResetHandler = *(volatile uint32_t*)(APP_ADDRESS + 4);   // Vector table word 1 = reset handler

    SCB->VTOR = APP_ADDRESS;                            // App interrupts must use the app vector table

    __set_MSP(MSP_Value);                               // App starts with its own stack
    fptr = (void(*)(void))ResetHandler;
    fptr();                                             // Never returns
}
