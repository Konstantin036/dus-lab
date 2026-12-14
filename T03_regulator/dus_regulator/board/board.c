/**
 * @file    board.c
 * @brief   Pokretanje mikrokontrolera TMS320F28379D.
 *
 * Funkcije Device_* su iz device.c (C2000Ware, prilagodjen ploci LaunchPad), a Interrupt_* iz
 * biblioteke driverlib.
 */
#include "driverlib.h"
#include "device.h"
#include "board.h"

#if BOARD_CPU_FREQ_HZ != DEVICE_SYSCLK_FREQ
#error "BOARD_CPU_FREQ_HZ se ne slaze sa DEVICE_SYSCLK_FREQ iz device.h"
#endif

void Board_init(void)
{
    /* Device_init: iskljucuje watchdog, kopira u RAM funkcije koje ne smeju da rade iz flash
       memorije, podesava cekanja flash memorije, PLL na 200 MHz i takt sporih
       periferija (LSPCLK) na 50 MHz i ukljucuje takt svim periferijama (posle reseta
       periferije ne odgovaraju na upis) */
    Device_init();
    /* otkljucava GPIO registre, zakljucane posle reseta radi zastite od slucajnog upisa */
    Device_initGPIO();
    /* kontroler prekida (PIE): brise sve dozvole i zahteve, prekidi ostaju zabranjeni */
    Interrupt_initModule();
    /* tabela prekida: svaki prekid dobija podrazumevanu rutinu, dok modul ne upise svoju */
    Interrupt_initVectorTable();
}

void Board_enableInterrupts(void)
{
    EINT;                           /* brise bit INTM: CPU prihvata prekide */
    ERTM;                           /* brise bit DBGM: debager cita promenljive dok program radi */
}

void Board_delayMs(uint32_t milliseconds)
{
    /* DEVICE_DELAY_US preracunava mikrosekunde u broj ciklusa procesora i poziva SysCtl_delay,
       petlju koja traje zadati broj ciklusa */
    DEVICE_DELAY_US(milliseconds * 1000UL);
}
