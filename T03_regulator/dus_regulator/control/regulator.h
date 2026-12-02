/**
 * @file    regulator.h
 * @brief   Diskretni PID regulator faktora ispune.
 *
 * Diferencne jednacine (uputstvo za termin 3):
 *
 *   P(k)   = K*(r(k) - y(k))
 *   D(k)   = cD*D(k-1) - dD*(y(k) - y(k-1))
 *   d(k)   = sat(d0 + P(k) + I(k) + D(k)),   sat na [dMin, dMax]
 *   I(k+1) = I(k) + bi*(r(k) - y(k))
 *
 *   bi = K*T/Ti,   cD = (2*Td - N*T)/(2*Td + N*T),   dD = 2*K*N*Td/(2*Td + N*T)
 *
 * Svaka varijanta regulatora je posebna funkcija oblika
 * d = Regulator_xxx(&reg, r, y), pa se regulator menja promenom jednog
 * poziva u main.c. Primer nove varijante je na kraju ovog fajla.
 */
#ifndef REGULATOR_H
#define REGULATOR_H

/** Parametri regulatora. */
typedef struct
{
    float K;        /* pojacanje [1/V]                    */
    float Ti;       /* integralno vreme [s]; 0 = bez I     */
    float Td;       /* diferencijalno vreme [s]; 0 = bez D */
    float N;        /* filtar D dejstva                    */
    float T;        /* perioda odabiranja [s]              */
    float d0;       /* faktor ispune u radnoj tacki        */
    float dMin;     /* najmanji faktor ispune              */
    float dMax;     /* najveci faktor ispune               */
} RegulatorParams;

/** Regulator: parametri, koeficijenti i stanje. */
typedef struct
{
    RegulatorParams par;    /* parametri (kopija)   */

    float bi;       /* K*T/Ti                     */
    float cD;       /* (2*Td - N*T)/(2*Td + N*T)  */
    float dD;       /* 2*K*N*Td/(2*Td + N*T)      */

    float P;        /* P(k)                       */
    float I;        /* I(k)                       */
    float D;        /* D(k)                       */
    float yOld;     /* y(k-1)                     */
} Regulator;

/**
 * @brief  Upisuje parametre, racuna koeficijente i brise stanje.
 * @param  reg  regulator
 * @param  par  parametri
 */
void Regulator_init(Regulator *reg, const RegulatorParams *par);

/**
 * @brief  Brise stanje; sledeci korak krece bez skoka upravljanja.
 *
 * Poziva se u svakom koraku dok je regulator iskljucen.
 *
 * @param  reg  regulator
 * @param  y    trenutno merenje
 */
void Regulator_reset(Regulator *reg, float y);

/**
 * @brief  Jedan korak PID regulatora. Poziva se jednom u svakoj periodi T.
 * @param  reg  regulator
 * @param  r    referenca [V]
 * @param  y    merenje [V]
 * @return faktor ispune d, ogranicen na [dMin, dMax]
 */
float Regulator_PID(Regulator *reg, float r, float y);

/*
 * Nova varijanta regulatora dodaje se na tri mesta:
 *
 *   1. ovde, deklaracija:
 *        float Regulator_PI(Regulator *reg, float r, float y);
 *   2. u regulator.c, funkcija istog imena (primer je na kraju fajla);
 *   3. u main.c, u funkciji controlStep():
 *        d = Regulator_PI(&regulator, r, y);
 *
 * Funkcija koristi parametre reg->par, koeficijente bi, cD, dD i stanje
 * P, I, D, yOld, pa Regulator_init i Regulator_reset vaze i za nju.
 */

#endif /* REGULATOR_H */
