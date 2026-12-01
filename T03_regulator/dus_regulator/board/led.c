/**
 * @file    led.c
 * @brief   Korisnicke LED diode. Dioda svetli kada je pin na 0.
 */
#include "driverlib.h"
#include "device.h"
#include "led.h"

static uint32_t pinOf(Led led)
{
    return (led == LED_BLUE) ? DEVICE_GPIO_PIN_LED1 : DEVICE_GPIO_PIN_LED2;
}

static void initPin(uint32_t pin, uint32_t pinConfig)
{
    GPIO_setPinConfig(pinConfig);
    GPIO_setPadConfig(pin, GPIO_PIN_TYPE_STD);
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
