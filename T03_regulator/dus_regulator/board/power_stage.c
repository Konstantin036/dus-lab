/**
 * @file    power_stage.c
 * @brief   Signal "pretvarac spreman" iz HIL-a: HIL DO1 -> GPIO61.
 *
 * GPIO61 je na interfejs ploci vezan za digitalni izlaz HIL-a (DO1), pa se koristi samo kao
 * ulaz. Kada bi bio podesen kao izlaz, dva izlaza bi bila spojena i jedan bi mogao da strada.
 */
#include "driverlib.h"
#include "device.h"
#include "power_stage.h"

#define POWER_STAGE_PIN       61U               /* broj GPIO pina                         */
#define POWER_STAGE_PIN_CFG   GPIO_61_GPIO61    /* funkcija pina: obican GPIO (pin_map.h) */

void PowerStage_init(void)
{
    /* multiplekser pina: pin je obican GPIO, a ne ulaz neke periferije */
    GPIO_setPinConfig(POWER_STAGE_PIN_CFG);
    /* standardni pin: ulaz bez pull-up otpornika, nivo odredjuje HIL */
    GPIO_setPadConfig(POWER_STAGE_PIN, GPIO_PIN_TYPE_STD);
    GPIO_setDirectionMode(POWER_STAGE_PIN, GPIO_DIR_MODE_IN);
    /* filtar: ulaz se odabira na svaka 2 takta procesora (10 ns), a nova vrednost se prihvata
       tek kada je ista u 6 uzastopnih odabiraka. Perioda vazi za ceo blok GPIO56..GPIO63. */
    GPIO_setQualificationPeriod(POWER_STAGE_PIN, 2U);
    GPIO_setQualificationMode(POWER_STAGE_PIN, GPIO_QUAL_6SAMPLE);
}

bool PowerStage_isReady(void)
{
    /* cita trenutni nivo pina posle filtra: 1 = pretvarac spreman */
    return GPIO_readPin(POWER_STAGE_PIN) != 0U;
}
