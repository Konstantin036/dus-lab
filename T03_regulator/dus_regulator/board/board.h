/**
 * @file    board.h
 * @brief   Pokretanje mikrokontrolera TMS320F28379D na ploci LAUNCHXL-F28379D.
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

#define BOARD_CPU_FREQ_HZ   200000000UL     /* kristal 10 MHz, PLL -> 200 MHz */

/**
 * @brief  Watchdog, takt, flash, GPIO i kontroler prekida. Poziva se prva u main().
 */
void Board_init(void);

/**
 * @brief  Dozvoljava prekide. Poziva se kada su svi moduli podeseni.
 */
void Board_enableInterrupts(void);

/**
 * @brief  Aktivno cekanje; samo za pozadinu, nikad u prekidu.
 * @param  milliseconds  trajanje [ms]
 */
void Board_delayMs(uint32_t milliseconds);

#endif /* BOARD_H */
