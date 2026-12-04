#include <stm32f4xx.h>
#include "uart.h"

void UART6_Init(void)
{
    RCC->AHB1ENR |= (1U << 2);
    RCC->APB2ENR |= (1U << 5);

    GPIOC->MODER &= ~((3U << 12) | (3U << 14));
    GPIOC->MODER |=  ((2U << 12) | (2U << 14));

    GPIOC->PUPDR &= ~((3U << 12) | (3U << 14));
    GPIOC->PUPDR |=  ((1U << 12) | (1U << 14));         // Pull-up on RX, no noise when idle

    GPIOC->AFR[0] &= ~((0xFU << 24) | (0xFU << 28));
    GPIOC->AFR[0] |=  ((8U << 24) | (8U << 28));        // AF8 = USART6

    USART6->CR1 = 0;
    USART6->CR2 = 0;
    USART6->CR3 = 0;

    USART6->BRR = 0x008B;                               // 115200 @ 16 MHz (mantissa 8, fraction 11)

    USART6->CR1 = (1U << 13) |
                  (1U << 3)  |
                  (1U << 2);
}
static void UART6_SendChar(unsigned char data)
{
    while (!(USART6->SR & (1U << 7)));

    USART6->DR = data;
}

void UART6_SendString(const char *str)
{
    while (*str)
    {
        UART6_SendChar((unsigned char)*str++);
    }

    while (!(USART6->SR & (1U << 6)));                  // Wait until last byte is shifted out
}

