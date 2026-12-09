#include "stm32f4xx.h"

/* --- Shared State (written by an ISR, read by main) --- */
volatile uint32_t msTicks = 0;
volatile uint8_t button_flag = 0;
volatile uint8_t rx_char = 0;       // written only by the UART handler
volatile uint8_t rx_ready = 0;      // set by the handler, cleared by main

/* --- Local Application State --- */
static uint8_t show_millivolts = 0;

/* --- Interrupt Handlers --- */
void SysTick_Handler(void) { msTicks++; }

void EXTI0_IRQHandler(void) {
    static uint32_t last_press = 0U - 201U; // first press accepted at once
    if (EXTI->PR & (1U << 0)) {
        EXTI->PR = (1U << 0); // Clear pending bit FIRST
        if ((msTicks - last_press) > 200U) { // 200 ms non-blocking debounce
            last_press = msTicks;
            button_flag = 1;
        }
    }
}

void USART2_IRQHandler(void) {
    if (USART2->SR & ((1U << 5) | (1U << 3))) {   // RXNE, or ORE (overrun)
        rx_char = (uint8_t)USART2->DR;             // reading SR then DR clears both
        rx_ready = 1;
    }
}

/* --- Peripheral Initialization --- */
void leds_bar_init(void) {
    RCC->AHB1ENR |= (1U << 1); // Port B clock
    for (uint32_t pin = 12; pin < 16; pin++) {
        GPIOB->MODER &= ~(3U << (pin * 2));
        GPIOB->MODER |= (1U << (pin * 2)); // Outputs PB12..PB15
    }
}

void button_exti_init(void) {
    RCC->AHB1ENR |= (1U << 0); // Port A clock
    RCC->APB2ENR |= (1U << 14); // SYSCFG clock

    GPIOA->MODER &= ~(3U << (0 * 2)); // PA0 input
    GPIOA->PUPDR &= ~(3U << (0 * 2));
    GPIOA->PUPDR |= (1U << (0 * 2)); // Pull-up

    SYSCFG->EXTICR[0] &= ~(0xFU << 0); // 0000 = port A: route PA0 to EXTI0

    EXTI->FTSR |= (1U << 0);            // Falling edge
    EXTI->IMR |= (1U << 0);             // Unmask EXTI0

    NVIC_SetPriority(EXTI0_IRQn, 3);
    NVIC_EnableIRQ(EXTI0_IRQn);
}

void uart2_init(void) {
    RCC->AHB1ENR |= (1U << 0); // Port A
    RCC->APB1ENR |= (1U << 17); // USART2 on APB1

    GPIOA->MODER &= ~((3U << 4) | (3U << 6));
    GPIOA->MODER |= ((2U << 4) | (2U << 6));    // PA2, PA3 AF mode
    GPIOA->AFR[0] &= ~((0xFU << 8) | (0xFU << 12));
    GPIOA->AFR[0] |= ((7U << 8) | (7U << 12)); // AF7 for PA2, PA3

    USART2->BRR = (104U << 4) | 3U;             // 9600 baud, PCLK1 = 16 MHz
    USART2->CR1 = (1U << 3) | (1U << 2) | (1U << 5) | (1U << 13); // TE, RE, RXNEIE, UE

    NVIC_SetPriority(USART2_IRQn, 1);             // a character must be read within 1 ms
    NVIC_EnableIRQ(USART2_IRQn);
}

void uart_print(const char *s) {
    while (*s) {
        while (!(USART2->SR & (1U << 7))) { }
        USART2->DR = (uint8_t)*s++;
    }
}

void uart_print_uint(uint32_t val) {
    char buf[10]; int idx = 0;
    if (val == 0) { uart_print("0"); return; }
    while (val > 0) { buf[idx++] = '0' + (val % 10); val /= 10; }
    while (idx > 0) {
        while (!(USART2->SR & (1U << 7))) { }
        USART2->DR = (uint8_t)buf[--idx];
    }
}

void update_led_bar(uint16_t raw) {
    // Split the 4096 possible codes into 5 equal bands -> 0..4 LEDs.
    uint32_t count = (raw * 5U) / 4096U;
    uint32_t pattern = (count >= 4) ? 0x0F : ((1U << count) - 1U);
    // LEDs are on PB12..PB15: set bits 15:12, reset bits 31:28
    GPIOB->BSRR = ((pattern & 0x0F) << 12) | ((~pattern & 0x0F) << 28);
}

void set_mode(uint8_t millivolts) {
    show_millivolts = millivolts;
    uart_print(millivolts ? "EVENT MODE MV\r\n" : "EVENT MODE RAW\r\n");
}

int main(void) {
    __disable_irq();
    leds_bar_init();
    button_exti_init();
    uart2_init();
    SysTick_Config(SystemCoreClock / 1000U);
    __enable_irq();

    uart_print("\r\n[SYSTEM] Milestone 4. Commands: m = mV, r = raw\r\n");

    uint32_t last_sample_time = 0;
    uint16_t sample_count = 0;   // free-running stand-in for a sensor reading;
    // Milestone 5 replaces this with adc1_read()
    while (1) {
        // Task 1: SysTick-paced sampling, every 100 ms (10 Hz)
        if ((msTicks - last_sample_time) >= 100U) {
            last_sample_time += 100U;
            sample_count = (uint16_t)((sample_count + 137U) % 4096U); // wraps like a 12-bit ADC code
            uint16_t raw = sample_count;

            update_led_bar(raw);

            // One line per sample: "RAW=4095" or "MV=3300"
            if (show_millivolts) {
                uint32_t mv = ((uint32_t)raw * 3300U) / 4095U;
                uart_print("MV="); uart_print_uint(mv);
            } else {
                uart_print("RAW="); uart_print_uint(raw);
            }
            uart_print("\r\n");
        }

        // Task 2: button pressed?
        if (button_flag) {
            button_flag = 0; // Safe: the 200 ms debounce stops a new press arriving here
            set_mode(!show_millivolts);
        }

        // Task 3: a command from the PC, if one has arrived
        if (rx_ready) {
            rx_ready = 0;
            uint8_t cmd = rx_char;
            if (cmd == 'm') set_mode(1U);
            else if (cmd == 'r') set_mode(0U);
        }
    }
}
