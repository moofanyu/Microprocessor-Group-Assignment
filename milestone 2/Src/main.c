
#include "stm32f4xx.h"

void USART2_init(void)
{
    RCC->AHB1ENR |= (1U << 0);
    RCC->APB1ENR |= (1U << 17);

    GPIOA->MODER &= ~((3U << 4) | (3U << 6));
    GPIOA->MODER |= ((2U << 4) | (2U << 6));

    GPIOA->AFR[0] &= ~((0xFU << 8) | (0xFU << 12));
    GPIOA->AFR[0] |= ((7U << 8) | (7U << 12));

    USART2->BRR = (104U << 4) | 3U;

    USART2->CR1 = (1U << 3) | (1U << 2);
    USART2->CR1 |= (1U << 13);
}

void uart_write(uint8_t c)
{
    while (!(USART2->SR & (1U << 7))) {}
    USART2->DR = (uint8_t)c;
}

void uart_print(const char *str)
{
    while (*str) uart_write(*str++);
}

int main(void)
{
    USART2_init();

    GPIOA->MODER &= ~(3U << 0);
    GPIOA->PUPDR &= ~(3U << 0);
    GPIOA->PUPDR |= (1U << 0);

    uart_print("\r\n[SYSTEM] Milestone 2 USART2 Telemetry Ready.\r\n");

    uint32_t prev_state = 1;

    while (1)
    {
        uint32_t current_state =
            (GPIOA->IDR & (1U << 0)) ? 1 : 0;

        if (prev_state == 1 && current_state == 0)
        {
            uart_print("EVENT: Button Pressed!\r\n");

            for (volatile int i = 0; i < 100000; i++);
        }

        prev_state = current_state;
    }
}
