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
 * Modul ne zavisi od hardvera, pa se regulator menja bez izmena u ostatku programa. Svaka
 * varijanta regulatora je posebna funkcija oblika d = Regulator_xxx(&reg, r, y), a regulator
 * se bira jednim pozivom u controlStep() u main.c. Postupak za dodavanje nove varijante je u
 * komentaru na kraju regulator.h, a primer funkcije na kraju regulator.c.
 *
 * Na vezbi je potrebno napisati telo funkcije Regulator_PID u regulator.c. Dok se telo ne
 * napise, funkcija vraca d0, pa pretvarac i posle zatvaranja sprege radi kao u otvorenoj
 * sprezi.
 */
#ifndef REGULATOR_H
#define REGULATOR_H

/** Parametri regulatora. Zadaju se u main.c, a Regulator_init ih kopira u regulator. */
typedef struct
{
    float K;        /**< pojacanje [1/V]: greska od 1 V menja faktor ispune za K       */
    float Ti;       /**< integralno vreme [s], 0 iskljucuje integralno dejstvo          */
    float Td;       /**< diferencijalno vreme [s], 0 iskljucuje diferencijalno dejstvo  */
    float N;        /**< bez jedinice, vremenska konstanta filtra D dejstva je Td/N [s] */
    float T;        /**< perioda odabiranja [s], SAMPLE_PERIOD_S iz discretization.h    */
    float d0;       /**< faktor ispune u radnoj tacki, d = d0 u otvorenoj sprezi        */
    float dMin;     /**< najmanji faktor ispune                                         */
    float dMax;     /**< najveci faktor ispune, isti kao ogranicenje u HIL modelu       */
} RegulatorParams;

/** Regulator: parametri, koeficijenti jednacina i stanje izmedju dva koraka. */
typedef struct
{
    RegulatorParams par;    /**< parametri, kopija iz Regulator_init                            */

    float bi;       /**< koeficijent integralnog dejstva, K*T/Ti [1/V]                          */
    float cD;       /**< koeficijent diferencijalnog dejstva, bez jedinice,
                         (2*Td - N*T)/(2*Td + N*T)                                              */
    float dD;       /**< koeficijent diferencijalnog dejstva, 2*K*N*Td/(2*Td + N*T) [1/V]       */

    float P;        /**< proporcionalno dejstvo P(k), bez jedinice                              */
    float I;        /**< integralno dejstvo, bez jedinice, u koraku k sadrzi I(k), posle I(k+1) */
    float D;        /**< diferencijalno dejstvo, pre racunanja D(k-1), posle D(k), bez jedinice */
    float yOld;     /**< merenje iz prethodnog koraka, y(k-1) [V]                               */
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
 * @brief  Brise stanje: integralno i diferencijalno dejstvo u sledecem koraku pocinju od nule.
 *
 * Poziva se u svakom koraku dok je sprega otvorena ili pretvarac nije spreman. P, I i D se
 * brisu, a yOld dobija trenutno merenje. Integral zato ne raste dok je sprega otvorena, a
 * prvi korak zatvorene sprege ne daje impuls diferencijalnog dejstva. Proporcionalno dejstvo
 * u prvom koraku daje skok K*(r - y).
 *
 * @param  reg  regulator
 * @param  y    trenutno merenje izlaznog napona [V]
 */
void Regulator_reset(Regulator *reg, float y);

/**
 * @brief  Jedan korak PID regulatora: racuna d(k) i stanje za sledeci korak.
 *
 * Telo ove funkcije pise se na vezbi. U pocetnom kodu funkcija vraca samo d0, ogranicen na
 * [dMin, dMax], pa regulator ne reaguje na gresku.
 *
 * Jednacine se izvrsavaju redom kojim su navedene u opisu modula: P(k), D(k), d(k), I(k+1),
 * a na kraju se upisuje yOld = y. Diferencijalno dejstvo koristi D(k-1) i y(k-1), pa se
 * racuna pre izmene D i yOld. Faktor ispune koristi I(k), pa se integral azurira tek posle
 * racunanja d. Zasicenje se primenjuje samo na izlaz, a integral se ne ogranicava. Zastita od
 * integralnog zasicenja obradjuje se u terminu 4.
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
 *   2. u regulator.c, funkcija istog imena (primer je na kraju regulator.c);
 *   3. u main.c, u funkciji controlStep():
 *        d = Regulator_PI(&regulator, r, y);
 *
 * Funkcija koristi parametre reg->par, koeficijente bi, cD, dD i stanje
 * P, I, D, yOld, pa Regulator_init i Regulator_reset vaze i za nju.
 */

#endif /* REGULATOR_H */
