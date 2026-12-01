/**
 * @file    board.c
 * @brief   Pokretanje mikrokontrolera TMS320F28379D.
 */
#include "driverlib.h"
#include "device.h"
#include "board.h"

#if BOARD_CPU_FREQ_HZ != DEVICE_SYSCLK_FREQ
#error "BOARD_CPU_FREQ_HZ se ne slaze sa DEVICE_SYSCLK_FREQ iz device.h"
#endif

void Board_init(void)
{
    Device_init();                  /* watchdog, PLL, flash, takt periferija */
    Device_initGPIO();
    Interrupt_initModule();
    Interrupt_initVectorTable();
}

void Board_enableInterrupts(void)
{
    EINT;                           /* CPU prihvata prekide */
    ERTM;                           /* debager cita promenljive dok program radi */
}

void Board_delayMs(uint32_t milliseconds)
{
    DEVICE_DELAY_US(milliseconds * 1000UL);
}
