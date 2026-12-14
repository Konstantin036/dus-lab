/**
 * @file    board.h
 * @brief   Pokretanje mikrokontrolera TMS320F28379D na ploci LAUNCHXL-F28379D.
 *
 * Posle reseta mikrokontroler radi sa internim oscilatorom, watchdog je ukljucen, a periferije
 * nemaju takt. Board_init dovodi procesor u radno stanje: takt 200 MHz, ukljucene periferije,
 * pripremljen kontroler prekida. Ostali moduli podesavaju samo svoje periferije.
 *
 * Upotreba u main.c: Board_init se poziva pre svih ostalih modula, a Board_enableInterrupts tek
 * kada su svi moduli podeseni i upravljacka petlja pokrenuta. Do tada prekid tajmera ne moze da
 * pokrene korak upravljanja. Board_delayMs odredjuje ritam pozadinske petlje, koja svakih
 * 500 ms osvezava LED diode.
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

#define BOARD_CPU_FREQ_HZ   200000000UL     /* takt procesora [Hz]: kristal 10 MHz, PLL */

/**
 * @brief  Dovodi mikrokontroler u radno stanje. Poziva se prva u main().
 *
 * Iskljucuje watchdog, podesava takt procesora na 200 MHz, ukljucuje takt svim periferijama,
 * otkljucava GPIO pinove i postavlja kontroler prekida u pocetno stanje. Prekidi ostaju
 * zabranjeni dok se ne pozove Board_enableInterrupts().
 */
void Board_init(void);

/**
 * @brief  Dozvoljava prekide. Poziva se kada su svi moduli podeseni.
 *
 * Od ovog trenutka tajmer poziva korak upravljanja. Debager moze da cita promenljive dok
 * program radi, bez zaustavljanja procesora.
 */
void Board_enableInterrupts(void);

/**
 * @brief  Aktivno cekanje: procesor broji cikluse i ne radi nista drugo.
 *
 * Koristi se samo u pozadinskoj petlji. Prekid tajmera i dalje prekida cekanje, pa korak
 * upravljanja nije ugrozen. U prekidu se ne koristi, jer bi zadrzao sledeci korak.
 *
 * @param  milliseconds  trajanje [ms]
 */
void Board_delayMs(uint32_t milliseconds);

#endif /* BOARD_H */
