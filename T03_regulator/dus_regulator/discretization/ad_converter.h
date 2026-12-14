/**
 * @file    ad_converter.h
 * @brief   A/D konverzija napona sa analognih izlaza HIL-a.
 *
 * Ulaz MCU_AIx je preko Typhoon LaunchPad Interface kartice vezan na analogni izlaz HIL-a
 * AOx. Opseg je 0 .. 3.0 V, a HIL ogranicava svoje izlaze na isti opseg. Pin je oznaka ADC
 * ulaza, na primer ADCINC3 je ulaz 3 ADC modula C. ADCIN14 i ADCIN15 su dostupni svim
 * ADC-ovima, meri ih ADC A.
 *
 *   Ulaz      Pin       HIL        Ulaz      Pin       HIL
 *   MCU_AI1   ADCIN14   AO1        MCU_AI9   ADCIN15   AO9
 *   MCU_AI2   ADCINC3   AO2        MCU_AI10  ADCINC5   AO10
 *   MCU_AI3   ADCINB3   AO3        MCU_AI11  ADCINB5   AO11
 *   MCU_AI4   ADCINA3   AO4        MCU_AI12  ADCINA5   AO12
 *   MCU_AI5   ADCINC2   AO5        MCU_AI13  ADCINC4   AO13
 *   MCU_AI6   ADCINB2   AO6        MCU_AI14  ADCINB4   AO14
 *   MCU_AI7   ADCINA2   AO7        MCU_AI15  ADCINA4   AO15
 *   MCU_AI8   ADCINA0   AO8        MCU_AI16  ADCINA1   AO16
 *
 * Program koristi MCU_AI1 (izlazni napon) i MCU_AI2 (referenca). Merenje daje napon na pinu,
 * a ne napon pretvaraca. HIL model na AO1 i AO2 daje napon podeljen sa 25, pa se u main.c
 * rezultat mnozi sa VOLTS_PER_PIN_VOLT.
 *
 * Upotreba u main.c, u svakom koraku upravljanja:
 *
 *   float r = VOLTS_PER_PIN_VOLT * ADConverter_sample(MCU_AI2);
 *   float y = VOLTS_PER_PIN_VOLT * ADConverter_sample(MCU_AI1);
 *
 * Opseg pina od 3.0 V odgovara naponu pretvaraca od 75 V. Korak merenja je
 * AD_FULL_SCALE_V / 2^AD_BITS, za 12 bita 3.0 V / 4096, odnosno oko 0.73 mV na pinu i oko
 * 18 mV napona pretvaraca.
 */
#ifndef AD_CONVERTER_H
#define AD_CONVERTER_H

/** Analogni ulaz MCU-a, imenovan po izlazu HIL-a na koji je vezan. */
typedef enum
{
    MCU_AI1,  MCU_AI2,  MCU_AI3,  MCU_AI4,
    MCU_AI5,  MCU_AI6,  MCU_AI7,  MCU_AI8,
    MCU_AI9,  MCU_AI10, MCU_AI11, MCU_AI12,
    MCU_AI13, MCU_AI14, MCU_AI15, MCU_AI16,
    MCU_AI_COUNT
} McuAnalogInput;

/**
 * @brief  Priprema ulaz za merenje. Poziva se jednom, pre prvog merenja.
 *
 * Pri prvom ulazu na nekom ADC modulu ukljucuje taj modul i ceka 1 ms da se analogni deo
 * stabilizuje. Zatim ulazu dodeljuje SOC: zapamceno podesavanje koje kaze koji pin se meri i
 * koliko dugo se odabira.
 *
 * @param  input  analogni ulaz MCU-a
 */
void ADConverter_init(McuAnalogInput input);

/**
 * @brief  Meri napon na ulazu (traje oko 0.5 us).
 *
 * Pokrece jednu konverziju, ceka njen kraj i preracunava rezultat u volte. Ako je AD_BITS
 * manje od 12, najnizi biti se odbacuju, pa je korak merenja veci.
 *
 * @param  input  analogni ulaz MCU-a
 * @return napon [V], 0 .. 3.0, kvantovan na AD_BITS, 0 ako ulaz nije pripremljen
 */
float ADConverter_sample(McuAnalogInput input);

#endif /* AD_CONVERTER_H */
