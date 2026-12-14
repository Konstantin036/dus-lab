/**
 * @file    ad_converter.c
 * @brief   A/D konverzija preko ADC-a A, B i C mikrokontrolera F28379D.
 *
 * Mikrokontroler ima cetiri nezavisna ADC modula (A, B, C, D), od kojih kartica koristi tri.
 * Svaki modul ima 16 SOC-ova (start of conversion): SOC pamti koji pin se meri, koliko dugo se
 * odabira i sta pokrece merenje. Ovde svaki ulaz ima svoj SOC, merenje se pokrece softverski,
 * a kraj konverzije se ceka proverom flega ADCINT1.
 *
 * Konverzija ima dve faze: odabiranje (kondenzator ADC-a se puni na napon pina, 100 ns) i
 * kvantizaciju (napon se pretvara u 12-bitni broj). Ceo postupak traje oko 0.5 us.
 */
#include <stdbool.h>
#include "driverlib.h"
#include "device.h"
#include "discretization.h"
#include "ad_converter.h"

#define ADC_POWER_UP_US         1000U   /* cekanje posle ukljucenja ADC-a [us] */
#define SAMPLE_WINDOW_CYCLES    20U     /* 20 taktova procesora (5 ns) = 100 ns, min. 75 ns */
#define MAX_WAIT_CHECKS         100U    /* najvise provera flega ADCINT1, oko 5 us */
#define DROPPED_BITS            (AD_HARDWARE_BITS - AD_BITS)   /* odbaceni najnizi biti */

/** ADC modul mikrokontrolera. */
typedef enum
{
    ADC_A,
    ADC_B,
    ADC_C,
    ADC_COUNT
} AdcId;

/* adrese registara ADC modula (podesavanje) i registara sa rezultatima, redom A, B, C */
static const uint32_t adcBase[ADC_COUNT]    = { ADCA_BASE,       ADCB_BASE,       ADCC_BASE       };
static const uint32_t resultBase[ADC_COUNT] = { ADCARESULT_BASE, ADCBRESULT_BASE, ADCCRESULT_BASE };

/** Veza ulaza MCU-a sa ADC modulom, njegovim pinom i SOC-om. */
typedef struct
{
    AdcId          adc;     /* ADC modul: A, B ili C        */
    ADC_Channel    pin;     /* ulaz ADC modula (ADCINx)     */
    ADC_SOCNumber  soc;     /* SOC koji meri taj ulaz       */
} AdcChannel;

/* Ozicenje kartice (tabela u ad_converter.h). ADCIN14 i ADCIN15 su
   dostupni svim ADC-ovima, ovde ih meri ADC A. */
static const AdcChannel channelMap[MCU_AI_COUNT] =
{
    [MCU_AI1]  = { ADC_A, ADC_CH_ADCIN14, ADC_SOC_NUMBER0 },
    [MCU_AI4]  = { ADC_A, ADC_CH_ADCIN3,  ADC_SOC_NUMBER1 },
    [MCU_AI7]  = { ADC_A, ADC_CH_ADCIN2,  ADC_SOC_NUMBER2 },
    [MCU_AI8]  = { ADC_A, ADC_CH_ADCIN0,  ADC_SOC_NUMBER3 },
    [MCU_AI9]  = { ADC_A, ADC_CH_ADCIN15, ADC_SOC_NUMBER4 },
    [MCU_AI12] = { ADC_A, ADC_CH_ADCIN5,  ADC_SOC_NUMBER5 },
    [MCU_AI15] = { ADC_A, ADC_CH_ADCIN4,  ADC_SOC_NUMBER6 },
    [MCU_AI16] = { ADC_A, ADC_CH_ADCIN1,  ADC_SOC_NUMBER7 },

    [MCU_AI3]  = { ADC_B, ADC_CH_ADCIN3,  ADC_SOC_NUMBER0 },
    [MCU_AI6]  = { ADC_B, ADC_CH_ADCIN2,  ADC_SOC_NUMBER1 },
    [MCU_AI11] = { ADC_B, ADC_CH_ADCIN5,  ADC_SOC_NUMBER2 },
    [MCU_AI14] = { ADC_B, ADC_CH_ADCIN4,  ADC_SOC_NUMBER3 },

    [MCU_AI2]  = { ADC_C, ADC_CH_ADCIN3,  ADC_SOC_NUMBER0 },
    [MCU_AI5]  = { ADC_C, ADC_CH_ADCIN2,  ADC_SOC_NUMBER1 },
    [MCU_AI10] = { ADC_C, ADC_CH_ADCIN5,  ADC_SOC_NUMBER2 },
    [MCU_AI13] = { ADC_C, ADC_CH_ADCIN4,  ADC_SOC_NUMBER3 },
};

static bool adcPowered[ADC_COUNT];         /* ADC modul je ukljucen          */
static bool channelReady[MCU_AI_COUNT];    /* ulaz je pripremljen za merenje */

/** Podesava i ukljucuje jedan ADC modul. */
static void powerUpAdc(uint32_t base)
{
    /* takt ADC-a: 200 MHz / 4 = 50 MHz, najveca ucestanost za ovaj ADC */
    ADC_setPrescaler(base, ADC_CLK_DIV_4_0);
    /* 12 bita, napon pina u odnosu na masu (VREFLO); ucitava i fabricke korekcije modula */
    ADC_setMode(base, ADC_RESOLUTION_12BIT, ADC_MODE_SINGLE_ENDED);
    /* fleg kraja konverzije se postavlja kad je rezultat upisan, a ne posle odabiranja */
    ADC_setInterruptPulseMode(base, ADC_PULSE_END_OF_CONV);
    /* fleg ADCINT1 je ukljucen: program ga cita, prekid procesora se ne koristi */
    ADC_enableInterrupt(base, ADC_INT_NUMBER1);
    /* ukljucuje napajanje analognog dela; pre prvog merenja ceka se ADC_POWER_UP_US */
    ADC_enableConverter(base);
}

void ADConverter_init(McuAnalogInput input)
{
    const AdcChannel *ch;

    if (input >= MCU_AI_COUNT)
    {
        return;
    }
    ch = &channelMap[input];

    if (!adcPowered[ch->adc])
    {
        powerUpAdc(adcBase[ch->adc]);
        DEVICE_DELAY_US(ADC_POWER_UP_US);
        adcPowered[ch->adc] = true;
    }

    /* SOC pamti pin i trajanje odabiranja, a merenje pokrece samo softver (ADC_forceSOC) */
    ADC_setupSOC(adcBase[ch->adc], ch->soc, ADC_TRIGGER_SW_ONLY, ch->pin, SAMPLE_WINDOW_CYCLES);
    channelReady[input] = true;
}

float ADConverter_sample(McuAnalogInput input)
{
    const AdcChannel *ch;
    uint32_t base;
    uint16_t checks = 0U;
    uint16_t code;

    if ((input >= MCU_AI_COUNT) || !channelReady[input])
    {
        return 0.0f;
    }
    ch   = &channelMap[input];
    base = adcBase[ch->adc];

    /* odabiranje */
    /* fleg ADCINT1 prati kraj konverzije bas ovog SOC-a */
    ADC_setInterruptSource(base, ADC_INT_NUMBER1, ch->soc);
    /* brise fleg prethodnog merenja */
    ADC_clearInterruptStatus(base, ADC_INT_NUMBER1);
    /* softverski pokrece konverziju: odabiranje pina, zatim kvantizacija */
    ADC_forceSOC(base, ch->soc);

    /* kvantizacija; ako fleg ne stigne u MAX_WAIT_CHECKS provera, nema greske, cita se
       prethodni rezultat */
    /* ADC_getInterruptStatus vraca true kada je fleg postavljen, odnosno rezultat upisan */
    while (!ADC_getInterruptStatus(base, ADC_INT_NUMBER1) && (checks < MAX_WAIT_CHECKS))
    {
        checks++;
    }

    /* cita 12-bitni rezultat SOC-a iz registara rezultata (0 .. 4095), pa odbacuje najnize bite */
    code = ADC_readResult(resultBase[ch->adc], ch->soc) >> DROPPED_BITS;
    return (float)code * AD_LSB_V;
}
