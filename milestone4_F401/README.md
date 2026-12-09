# Milestone 4 – Non-Blocking Scheduling & Interrupt-Driven Input

Microcontroller: STM32F401CCU6

## Implemented Features
- SysTick 1 ms interrupt
- Non-blocking 100 ms sampling
- Four-LED bar graph (PB12–PB15)
- KEY button EXTI interrupt
- USART2 receive interrupt
- RAW/MV mode switching
- UART communication at 9600 baud

## Verification
- Hardware and software tested successfully
- SysTick, SYSCFG, EXTI and USART2 registers verified
- 220-ohm LED resistors used instead of 330-ohm resistors
