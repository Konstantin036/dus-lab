/**
 * @file    led.c
 * @brief   Korisnicke LED diode. Dioda svetli kada je pin na 0.
 *
 * Diode su aktivne na niskom nivou: svetle kada pin vuce nivo na 0. Brojevi pinova
 * (DEVICE_GPIO_PIN_LED1, DEVICE_GPIO_PIN_LED2) su iz device.h.
 */
#include "driverlib.h"
#include "device.h"
#include "led.h"

/** Broj GPIO pina za diodu: plava je LED1 (GPIO31), crvena LED2 (GPIO34). */
static uint32_t pinOf(Led led)
{
    return (led == LED_BLUE) ? DEVICE_GPIO_PIN_LED1 : DEVICE_GPIO_PIN_LED2;
}

/** Podesava pin kao izlaz na 1, dioda je ugasena. */
static void initPin(uint32_t pin, uint32_t pinConfig)
{
    /* multiplekser pina: obican GPIO */
    GPIO_setPinConfig(pinConfig);
    /* standardni pin: push-pull izlaz */
    GPIO_setPadConfig(pin, GPIO_PIN_TYPE_STD);
    /* nivo 1 se upisuje pre nego sto pin postane izlaz, pa dioda ne bljesne */
    GPIO_writePin(pin, 1U);
    GPIO_setDirectionMode(pin, GPIO_DIR_MODE_OUT);
}

void Led_init(void)
{
    initPin(DEVICE_GPIO_PIN_LED1, DEVICE_GPIO_CFG_LED1);
    initPin(DEVICE_GPIO_PIN_LED2, DEVICE_GPIO_CFG_LED2);
}

void Led_on(Led led)
{
    GPIO_writePin(pinOf(led), 0U);
}

void Led_off(Led led)
{
    GPIO_writePin(pinOf(led), 1U);
}

void Led_toggle(Led led)
{
    GPIO_togglePin(pinOf(led));
}
