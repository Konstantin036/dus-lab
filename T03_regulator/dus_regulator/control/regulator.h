/**
 * @file    regulator.h
 * @brief   Diskretni PID regulator faktora ispune.
 *
 * Regulator racuna faktor ispune d iz reference r i izmerenog izlaznog napona y. Parametri
 * K, Ti, Td i N projektuju se na kontinualnom modelu, a iz njih i periode odabiranja T
 * racunaju se koeficijenti diferencnih jednacina (uputstvo za termin 3):
 *
 *   P(k)   = K*(r(k) - y(k))
 *   D(k)   = cD*D(k-1) - dD*(y(k) - y(k-1))
 *   d(k)   = sat(d0 + P(k) + I(k) + D(k)),   sat na [dMin, dMax]
 *   I(k+1) = I(k) + bi*(r(k) - y(k))
 *
 *   bi = K*T/Ti,   cD = (2*Td - N*T)/(2*Td + N*T),   dD = 2*K*N*Td/(2*Td + N*T)
 *
 * Integralno dejstvo diskretizovano je diferenciranjem unapred, a diferencijalno dejstvo sa
 * filtrom Tustinovom aproksimacijom. Diferencijalno dejstvo deluje samo na y, pa skok
 * reference ne daje impuls u upravljanju. Regulator racuna odstupanje od radne tacke, a d0
 * se dodaje pre zasicenja.
 *
 * Modul ne zavisi od hardvera: ne zna odakle dolaze r i y ni gde ide d. Zato se regulator
 * menja bez izmena u ostatku programa.
 *
 * Svaka varijanta regulatora je posebna funkcija oblika d = Regulator_xxx(&reg, r, y), pa se
 * regulator bira jednim pozivom u main.c. Primer nove varijante je na kraju ovog fajla.
 */
#ifndef REGULATOR_H
#define REGULATOR_H

/** Parametri regulatora. Zadaju se u main.c, a Regulator_init ih kopira u regulator. */
typedef struct
{
    float K;        /**< pojacanje [1/V]: greska od 1 V menja faktor ispune za K       */
    float Ti;       /**< integralno vreme [s], 0 iskljucuje integralno dejstvo          */
    float Td;       /**< diferencijalno vreme [s], 0 iskljucuje diferencijalno dejstvo  */
    float N;        /**< filtar diferencijalnog dejstva, vremenska konstanta je Td/N    */
    float T;        /**< perioda odabiranja [s], SAMPLE_PERIOD_S iz discretization.h    */
    float d0;       /**< faktor ispune u radnoj tacki, d = d0 u otvorenoj sprezi        */
    float dMin;     /**< najmanji faktor ispune                                         */
    float dMax;     /**< najveci faktor ispune, isti kao ogranicenje u HIL modelu       */
} RegulatorParams;

/** Regulator: parametri, koeficijenti jednacina i stanje izmedju dva koraka. */
typedef struct
{
    RegulatorParams par;    /**< parametri, kopija iz Regulator_init                   */

    float bi;       /**< koeficijent integralnog dejstva, K*T/Ti [1/V]                 */
    float cD;       /**< koeficijent diferencijalnog dejstva, (2*Td - N*T)/(2*Td + N*T) */
    float dD;       /**< koeficijent diferencijalnog dejstva, 2*K*N*Td/(2*Td + N*T) [1/V] */

    float P;        /**< proporcionalno dejstvo P(k)                                    */
    float I;        /**< integralno dejstvo, u koraku k sadrzi I(k), posle njega I(k+1)  */
    float D;        /**< diferencijalno dejstvo, pre racunanja D(k-1), posle D(k)        */
    float yOld;     /**< merenje iz prethodnog koraka, y(k-1) [V]                        */
} Regulator;

/**
 * @brief  Upisuje parametre, racuna koeficijente bi, cD i dD i brise stanje.
 *
 * Koeficijenti se racunaju samo ovde, jednom pre pokretanja petlje, pa korak regulatora
 * sadrzi samo mnozenja i sabiranja. Ti = 0 daje bi = 0, a Td = 0 daje cD = dD = 0, pa ista
 * funkcija Regulator_PID radi i kao P ili PI regulator.
 *
 * @param  reg  regulator koji se priprema
 * @param  par  parametri, kopiraju se u reg->par
 */
void Regulator_init(Regulator *reg, const RegulatorParams *par);

/**
 * @brief  Brise stanje, sledeci korak pocinje od d0, bez skoka upravljanja.
 *
 * Poziva se u svakom koraku dok je sprega otvorena ili pretvarac nije spreman. I i D se
 * brisu, a yOld dobija trenutno merenje. Zato integralno dejstvo ne sabira gresku dok d ne
 * deluje na izlaz, a razlika y - yOld u prvom koraku zatvorene sprege ne daje impuls
 * diferencijalnog dejstva.
 *
 * @param  reg  regulator
 * @param  y    trenutno merenje izlaznog napona [V]
 */
void Regulator_reset(Regulator *reg, float y);

/**
 * @brief  Jedan korak PID regulatora: racuna d(k) i stanje za sledeci korak.
 *
 * Jednacine se izvrsavaju redom kojim su navedene u opisu modula. Diferencijalno dejstvo
 * koristi D(k-1) i y(k-1), pa se racuna pre izmene D i yOld. Faktor ispune koristi I(k), pa
 * se integral azurira tek posle racunanja d. Zasicenje se primenjuje samo na izlaz, integral
 * se ne ogranicava, a zastita od integralnog zasicenja obradjuje se u terminu 4.
 *
 * Poziva se jednom u svakoj periodi T, iz controlStep() u main.c.
 *
 * @param  reg  regulator
 * @param  r    referenca [V]
 * @param  y    merenje izlaznog napona [V]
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
