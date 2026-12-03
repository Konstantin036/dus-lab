/**
 * @file    led.h
 * @brief   Korisnicke LED diode: plava D10 (GPIO31) i crvena D9 (GPIO34).
 *
 * Diode pokazuju stanje programa bez debagera: plava trepce dok program radi, a crvena svetli
 * dok radi regulator (main.c).
 */
#ifndef LED_H
#define LED_H

/** Korisnicka LED dioda na ploci LaunchPad. */
typedef enum
{
    LED_BLUE,       /* plava, D10, GPIO31 */
    LED_RED         /* crvena, D9, GPIO34 */
} Led;

/**
 * @brief  Podesava pinove LED dioda kao izlaze, diode su ugasene.
 */
void Led_init(void);

/**
 * @brief  Pali diodu.
 * @param  led  dioda
 */
void Led_on(Led led);

/**
 * @brief  Gasi diodu.
 * @param  led  dioda
 */
void Led_off(Led led);

/**
 * @brief  Menja stanje diode: upaljena se gasi, ugasena se pali.
 * @param  led  dioda
 */
void Led_toggle(Led led);

#endif /* LED_H */
