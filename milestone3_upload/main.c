#include "stm32f4xx.h"

void usart2_init(void) {
    RCC->AHB1ENR |= (1U << 0);
    RCC->APB1ENR |= (1U << 17);

    // PA2 (TX) and PA3 (RX): Alternate Function mode
    GPIOA->MODER &= ~((3U << 4) | (3U << 6));
    GPIOA->MODER |= ((2U << 4) | (2U << 6));

    // Route PA2 and PA3 to AF7 (USART2)
    GPIOA->AFR[0] &= ~((0xFU << 8) | (0xFU << 12));
    GPIOA->AFR[0] |= ((7U << 8) | (7U << 12));

    // Baud rate: 9600 at 16 MHz
    USART2->BRR = (104U << 4) | 3U;

    // Enable transmitter, receiver and USART2
    USART2->CR1 = (1U << 3) | (1U << 2) | (1U << 13);
}

void uart_write(uint8_t c) {
    while (!(USART2->SR & (1U << 7))) {}
    USART2->DR = (uint8_t)c;
}

void uart_print(const char* str) {
    while (*str) {
        uart_write(*str++);
    }
}

void uart_print_uint(uint32_t val) {
    char buf[12];
    int idx = 0;

    if (val == 0) {
        uart_write('0');
        return;
    }

    while (val > 0) {
        buf[idx++] = '0' + (val % 10);
        val /= 10;
    }

    while (idx > 0) {
        uart_write(buf[--idx]);
    }
}

void adc1_init(void) {
    RCC->AHB1ENR |= (1U << 0);
    RCC->APB2ENR |= (1U << 8);

    // PA1 in Analog Mode (11)
    GPIOA->MODER |= (3U << (1 * 2));

    // Sequence: 1 conversion, Channel 1
    ADC1->SQR1 &= ~(0xFU << 20);
    ADC1->SQR3 = 1U;

    // Sample time: 480 cycles on Channel 1
    ADC1->SMPR2 |= (7U << (1 * 3));

    // 12-bit resolution, single conversion
    ADC1->CR1 &= ~(3U << 24);
    ADC1->CR2 &= ~(1U << 1);

    // Power on ADC
    ADC1->CR2 |= (1U << 0);

    for (volatile int i = 0; i < 200; i++);
}

uint16_t adc1_read(void) {
    ADC1->CR2 |= (1U << 30);

    while (!(ADC1->SR & (1U << 1))) {}

    return (uint16_t)ADC1->DR;
}

int main(void) {
    usart2_init();
    adc1_init();

    uart_print("\r\n[SYSTEM] ADC1 & USART2 Telemetry Ready.\r\n");

    while (1) {
        uint16_t raw_code = adc1_read();

        // Convert raw ADC value to millivolts
        uint32_t mv = ((uint32_t)raw_code * 3300U) / 4095U;

        uart_print("Raw ADC: ");
        uart_print_uint(raw_code);
        uart_print(" | Voltage: ");
        uart_print_uint(mv);
        uart_print(" mV\r\n");

        // Pacing delay
        for (volatile int i = 0; i < 800000; i++);
    }
}