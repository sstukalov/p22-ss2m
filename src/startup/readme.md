# Startup code проекта ss2m  (ПУ ss2m_ctrl)

## Настройки

### Clocking
XTAL  18.432 MHz

**Актуальная конфигурация**
MSEL     0x000C
NSEL     0x0001
CCLKSEL  0x0004
FCCLK -> 73.728 MHz
PCLCK = FCCLK / 4 = 18.432 MHz



### Stack
Stack_Size  EQU  0x00000800

### Heap
Heap_Size  EQU  0x00000000