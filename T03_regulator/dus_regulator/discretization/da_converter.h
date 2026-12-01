/**
 * @file    da_converter.h
 * @brief   D/A konverzija na analogne ulaze HIL-a (PWM + RC filtar).
 *
 * Faktor ispune PWM signala je kod / 2^DA_BITS, a RC filtar na LaunchPad-u
 * (1 kOhm, 100 nF, granicna ucestanost oko 1.6 kHz) ga usrednjava u napon.
 * Opseg je 0 .. 3.3 V.
 *
 *   Izlaz     PWM      Pin                 HIL
 *   MCU_AO3   EPWM8A   GPIO159 (J4.32)     AI3
 *   MCU_AO4   EPWM8B   GPIO160 (J4.31)     AI4
 *   MCU_AO5   EPWM7A   GPIO157 (J8.72)     AI5
 *   MCU_AO6   EPWM7B   GPIO158 (J8.71)     AI6
 */
#ifndef DA_CONVERTER_H
#define DA_CONVERTER_H

typedef enum
{
    MCU_AO3,
    MCU_AO4,
    MCU_AO5,
    MCU_AO6,
    MCU_AO_COUNT
} McuAnalogOutput;

/**
 * @brief  Priprema izlaz; napon krece od 0 V. Poziva se jednom.
 * @param  output  analogni izlaz MCU-a
 */
void DAConverter_init(McuAnalogOutput output);

/**
 * @brief  Postavlja napon na izlaz; napon ostaje do sledeceg poziva.
 * @param  output  analogni izlaz MCU-a
 * @param  u_d     zeljeni napon [V]; van opsega se ogranicava
 * @return napon koji se stvarno postavi [V]
 */
float DAConverter_write(McuAnalogOutput output, float u_d);

#endif /* DA_CONVERTER_H */
