/**
 * @file    da_converter.c
 * @brief   D/A konverzija preko EPWM7 i EPWM8.
 *
 * Brojac EPWM modula broji 0 .. DA_LEVELS-1 taktom od 100 MHz. Izlaz je 1 od pocetka periode
 * do trenutka kada brojac dostigne COMPARE, pa je faktor ispune COMPARE / DA_LEVELS. Svaki
 * modul ima dva izlaza (A i B) sa zajednickim brojacem i posebnim COMPARE registrima.
 */
#include <stdbool.h>
#include "driverlib.h"
#include "device.h"
#include "discretization.h"
#include "da_converter.h"

#define MAX_CODE        (DA_LEVELS - 1UL)                       /* najveci COMPARE        */
#define MAX_VOLTS       ((float)MAX_CODE * DA_LSB_V)            /* najveci izlazni napon [V] */
#define CODES_PER_VOLT  ((float)DA_LEVELS / DA_FULL_SCALE_V)    /* prevodi napon u kod, [kod/V] */

/** EPWM modul mikrokontrolera. */
typedef enum
{
    PWM_EPWM8,
    PWM_EPWM7,
    PWM_MODULE_COUNT
} PwmModuleId;

static const uint32_t pwmBase[PWM_MODULE_COUNT] = { EPWM8_BASE, EPWM7_BASE };   /* registri EPWM */

/** Veza izlaza MCU-a sa EPWM modulom, COMPARE registrom i pinom. */
typedef struct
{
    PwmModuleId                module;      /* EPWM modul                       */
    EPWM_CounterCompareModule  compare;     /* COMPARE A za izlaz A, B za B     */
    uint32_t                   pinConfig;   /* funkcija pina: izlaz EPWM modula */
} PwmChannel;

/* Ozicenje kartice (tabela u da_converter.h). */
static const PwmChannel channelMap[MCU_AO_COUNT] =
{
    [MCU_AO3] = { PWM_EPWM8, EPWM_COUNTER_COMPARE_A, GPIO_159_EPWM8A },
    [MCU_AO4] = { PWM_EPWM8, EPWM_COUNTER_COMPARE_B, GPIO_160_EPWM8B },
    [MCU_AO5] = { PWM_EPWM7, EPWM_COUNTER_COMPARE_A, GPIO_157_EPWM7A },
    [MCU_AO6] = { PWM_EPWM7, EPWM_COUNTER_COMPARE_B, GPIO_158_EPWM7B },
};

static bool moduleReady[PWM_MODULE_COUNT];     /* EPWM modul je podesen         */
static bool channelReady[MCU_AO_COUNT];        /* izlaz je pripremljen za upis  */

/** Podesava EPWM modul kao D/A: brojanje navise, izlazi A i B na 0 V. */
static void initPwmModule(uint32_t base)
{
    /* vremenska baza: takt brojaca je takt modula (100 MHz), bez deljenja */
    EPWM_setClockPrescaler(base, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);
    /* brojac broji 0 .. MAX_CODE, pa perioda ima DA_LEVELS taktova */
    EPWM_setTimeBasePeriod(base, (uint16_t)MAX_CODE);
    EPWM_setTimeBaseCounter(base, 0U);
    EPWM_setTimeBaseCounterMode(base, EPWM_COUNTER_MODE_UP);
    /* modul ne prati sinhronizaciju sa drugim modulima */
    EPWM_disablePhaseShiftLoad(base);

    /* novi COMPARE vazi od sledece periode, da ne bi nastao skracen impuls */
    EPWM_setCounterCompareShadowLoadMode(base, EPWM_COUNTER_COMPARE_A, EPWM_COMP_LOAD_ON_CNTR_ZERO);
    EPWM_setCounterCompareShadowLoadMode(base, EPWM_COUNTER_COMPARE_B, EPWM_COMP_LOAD_ON_CNTR_ZERO);
    EPWM_setCounterCompareValue(base, EPWM_COUNTER_COMPARE_A, 0U);
    EPWM_setCounterCompareValue(base, EPWM_COUNTER_COMPARE_B, 0U);

    /* action qualifier: izlaz ide na 1 kada brojac krene od nule, a na 0 kada dostigne COMPARE */
    EPWM_setActionQualifierAction(base, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_HIGH,
                                  EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
    EPWM_setActionQualifierAction(base, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_LOW,
                                  EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
    EPWM_setActionQualifierAction(base, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_HIGH,
                                  EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
    EPWM_setActionQualifierAction(base, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_LOW,
                                  EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPB);

    /* PWM radi i dok je program zaustavljen u debageru */
    EPWM_setEmulationMode(base, EPWM_EMULATION_FREE_RUN);
}

/** Prevodi napon u COMPARE kod, zaokruzen na najblizi nivo i ogranicen na opseg od 0 do MAX_CODE. */
static uint16_t quantize(float volts)
{
    if (!(volts > 0.0f))            /* hvata i NaN */
    {
        return 0U;
    }
    if (volts >= MAX_VOLTS)
    {
        return (uint16_t)MAX_CODE;
    }
    return (uint16_t)(volts * CODES_PER_VOLT + 0.5f);
}

void DAConverter_init(McuAnalogOutput output)
{
    const PwmChannel *ch;

    if (output >= MCU_AO_COUNT)
    {
        return;
    }
    ch = &channelMap[output];

    if (!moduleReady[ch->module])
    {
        /* TBCLKSYNC zaustavlja brojace svih EPWM modula dok se modul podesava, pa brojac
           krece tek kada je cela perioda podesena */
        SysCtl_disablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
        initPwmModule(pwmBase[ch->module]);
        SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
        moduleReady[ch->module] = true;
    }

    /* pin se vezuje za PWM tek kada je izlaz vec na 0 V */
    GPIO_setPinConfig(ch->pinConfig);
    channelReady[output] = true;
}

float DAConverter_write(McuAnalogOutput output, float u_d)
{
    const PwmChannel *ch;
    uint16_t code;

    if ((output >= MCU_AO_COUNT) || !channelReady[output])
    {
        return 0.0f;
    }
    ch   = &channelMap[output];
    code = quantize(u_d);

    /* upis u senku COMPARE registra (pomocni registar iz kog modul uzima novu vrednost),
       preuzima ga kada brojac dodje do nule */
    EPWM_setCounterCompareValue(pwmBase[ch->module], ch->compare, code);
    return (float)code * DA_LSB_V;
}
