/**
 * @file    heartbeat.c
 * @brief   Signal "program radi" ka HIL-u: GPIO1 -> HIL DI2.
 *
 * GPIO1 je na interfejs ploci vezan samo za digitalni ulaz HIL-a (DI2), pa je izlaz u ovom
 * smeru bezbedan. Pin se ne koristi ni za sta drugo.
 */
#include "driverlib.h"
#include "device.h"
#include "heartbeat.h"

#define HEARTBEAT_PIN       1U              /* broj GPIO pina                           */
#define HEARTBEAT_PIN_CFG   GPIO_1_GPIO1    /* funkcija pina: obican GPIO (pin_map.h)   */

static uint32_t stepsPerHalfPeriod = 1U;    /* koraka izmedju dve promene pina */
static uint32_t stepCount;                  /* koraka od poslednje promene     */

void Heartbeat_init(float samplePeriodSeconds)
{
    /* +0.5f zaokruzuje, za T > HEARTBEAT_HALF_PERIOD_S pin se menja u svakom koraku */
    uint32_t steps = (uint32_t)(HEARTBEAT_HALF_PERIOD_S / samplePeriodSeconds + 0.5f);

    stepsPerHalfPeriod = (steps == 0U) ? 1U : steps;
    stepCount = 0U;

    /* multiplekser pina: pin je obican GPIO, a ne izlaz neke periferije */
    GPIO_setPinConfig(HEARTBEAT_PIN_CFG);
    /* standardni pin: push-pull izlaz, bez pull-up otpornika */
    GPIO_setPadConfig(HEARTBEAT_PIN, GPIO_PIN_TYPE_STD);
    /* nivo 0 se upisuje pre nego sto pin postane izlaz, pa nema kratkog impulsa */
    GPIO_writePin(HEARTBEAT_PIN, 0U);
    GPIO_setDirectionMode(HEARTBEAT_PIN, GPIO_DIR_MODE_OUT);
}

void Heartbeat_tick(void)
{
    stepCount++;
    if (stepCount >= stepsPerHalfPeriod)
    {
        stepCount = 0U;
        GPIO_togglePin(HEARTBEAT_PIN);      /* menja stanje pina: 0 -> 1 ili 1 -> 0 */
    }
}
