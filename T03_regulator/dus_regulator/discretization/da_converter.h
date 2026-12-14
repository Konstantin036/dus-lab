/**
 * @file    da_converter.h
 * @brief   D/A konverzija na analogne ulaze HIL-a (PWM + RC filtar).
 *
 * Analogni ulazi HIL-a vezani su na PWM pinove mikrokontrolera, pa se napon pravi od PWM
 * signala. Faktor ispune je COMPARE / 2^DA_BITS (broj upisan u registar EPWM modula), a RC
 * filtar (1 kOhm, 100 nF, granicna ucestanost oko 1.6 kHz) ga usrednjava u napon
 * COMPARE / 2^DA_BITS * 3.3 V. Opseg je 0 .. 3.3 V, najveci napon je
 * 3.3 V * (2^DA_BITS - 1) / 2^DA_BITS.
 *
 *   Izlaz     PWM      Pin                 HIL
 *   MCU_AO3   EPWM8A   GPIO159 (J4.32)     AI3
 *   MCU_AO4   EPWM8B   GPIO160 (J4.31)     AI4
 *   MCU_AO5   EPWM7A   GPIO157 (J8.72)     AI5
 *   MCU_AO6   EPWM7B   GPIO158 (J8.71)     AI6
 *
 * Ucestanost PWM-a je 100 MHz / 2^DA_BITS (za 10 bita oko 98 kHz), gde je 100 MHz takt
 * EPWM modula, upola manji od takta procesora. Ta ucestanost PWM-a je mnogo iznad granicne
 * ucestanosti filtra, pa talasnost na izlazu filtra ostaje mala. Filtar unosi i kasnjenje
 * reda vremenske konstante RC = 0.1 ms.
 *
 * Regulator racuna faktor ispune d od 0 do 1, a DAConverter_write prima napon na pinu. Zato
 * se u main.c salje DUTY_PIN_VOLTS * d, a HIL model na ulazu AI3 racuna d = AI3 / 3.3.
 *
 * Upotreba u main.c, u svakom koraku upravljanja:
 *
 *   DAConverter_write(MCU_AO3, DUTY_PIN_VOLTS * d);
 *
 * Korak napona je 3.3 V / 2^DA_BITS, za 10 bita 3.3 V / 1024, odnosno oko 3.2 mV na pinu i
 * korak faktora ispune oko 0.001. Povratnu vrednost funkcije DAConverter_write program u main.c
 * ne koristi.
 */
#ifndef DA_CONVERTER_H
#define DA_CONVERTER_H

/** Analogni izlaz MCU-a, imenovan po ulazu HIL-a na koji je vezan. */
typedef enum
{
    MCU_AO3,
    MCU_AO4,
    MCU_AO5,
    MCU_AO6,
    MCU_AO_COUNT
} McuAnalogOutput;

/**
 * @brief  Priprema izlaz, napon krece od 0 V. Poziva se jednom.
 *
 * Pri prvom izlazu na nekom EPWM modulu podesava modul, a zatim vezuje pin za izlaz modula.
 *
 * @param  output  analogni izlaz MCU-a
 */
void DAConverter_init(McuAnalogOutput output);

/**
 * @brief  Postavlja napon na izlaz, napon ostaje do sledeceg poziva.
 *
 * Napon se zaokruzuje na najblizi od 2^DA_BITS nivoa i upisuje kao faktor ispune PWM-a. Novi
 * faktor ispune vazi od pocetka sledece periode PWM-a.
 *
 * @param  output  analogni izlaz MCU-a
 * @param  u_d     zeljeni napon [V], van opsega se ogranicava
 * @return napon koji se stvarno postavi [V]
 */
float DAConverter_write(McuAnalogOutput output, float u_d);

#endif /* DA_CONVERTER_H */
