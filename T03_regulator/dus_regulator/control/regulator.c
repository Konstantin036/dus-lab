/**
 * @file    regulator.c
 * @brief   Diskretni PID regulator faktora ispune.
 *
 * Jednacine, parametri i redosled racunanja opisani su u regulator.h.
 */
#include "regulator.h"

/** Ogranicava x na opseg [lo, hi], koristi se za zasicenje faktora ispune. */
static float sat(float x, float lo, float hi)
{
    if (x > hi)
    {
        return hi;
    }
    if (x < lo)
    {
        return lo;
    }
    return x;
}

void Regulator_init(Regulator *reg, const RegulatorParams *par)
{
    float K = par->K;
    float T = par->T;

    reg->par = *par;

    reg->bi = (par->Ti > 0.0f) ? K * T / par->Ti : 0.0f;

    if (par->Td > 0.0f)
    {
        reg->cD = (2.0f * par->Td - par->N * T) / (2.0f * par->Td + par->N * T);
        reg->dD = 2.0f * K * par->N * par->Td / (2.0f * par->Td + par->N * T);
    }
    else
    {
        reg->cD = 0.0f;
        reg->dD = 0.0f;
    }

    Regulator_reset(reg, 0.0f);
}

void Regulator_reset(Regulator *reg, float y)
{
    reg->P    = 0.0f;
    reg->I    = 0.0f;
    reg->D    = 0.0f;
    reg->yOld = y;
}

float Regulator_PID(Regulator *reg, float r, float y)
{
    float d;

    /* Ovde se pisu jednacine regulatora iz regulator.h, redom:
       P, D, d = sat(...), I za sledeci korak, yOld = y.
       Dok funkcija vraca d0, pretvarac radi u otvorenoj sprezi. */
    d = sat(reg->par.d0, reg->par.dMin, reg->par.dMax);

    return d;
}

/* Primer nove varijante (deklaracija ide u regulator.h):

float Regulator_PI(Regulator *reg, float r, float y)
{
    float e = r - y;
    float d;

    jednacine regulatora

    return d;
}
*/
