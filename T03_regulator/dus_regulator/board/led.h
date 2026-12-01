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

void Led_init(void);
void Led_on(Led led);
void Led_off(Led led);
void Led_toggle(Led led);

#endif /* LED_H */
