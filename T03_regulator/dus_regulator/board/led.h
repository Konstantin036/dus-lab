/**
 * @file    led.h
 * @brief   Korisnicke LED diode: plava D10 (GPIO31) i crvena D9 (GPIO34).
 */
#ifndef LED_H
#define LED_H

typedef enum
{
    LED_BLUE,
    LED_RED
} Led;

/**
 * @brief  Podesava pinove LED dioda kao izlaze; diode su ugasene.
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
 * @brief  Menja stanje diode.
 * @param  led  dioda
 */
void Led_toggle(Led led);

#endif /* LED_H */
