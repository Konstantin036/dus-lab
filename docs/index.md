---
title: Početna
hide:
  - navigation
---

# Digitalni upravljački sistemi

<p class="dus-subtitle">
Dokumentacija za laboratorijske vežbe. Fakultet tehničkih nauka, Univerzitet u Novom Sadu,
školska 2026/2027.
</p>

<div class="dus-panels" markdown>

<div class="dus-panel" markdown>
<p class="dus-panel-title">Pregled</p>

Šta program radi, od kojih se modula sastoji i šta se u njemu menja.

- [Projekat dus_regulator](t03/index.md)
- [Postavka i podržane verzije](#postavka)
</div>

<div class="dus-panel" markdown>
<p class="dus-panel-title">Uputstva</p>

Postupci korak po korak, za konkretan zadatak na vežbama.

- [Rad sa C-HIL postavkom](t03/rad-sa-postavkom.md)
- [Snimanje odziva](t03/rad-sa-postavkom.md#snimanje-odziva)
</div>

<div class="dus-panel" markdown>
<p class="dus-panel-title">Objašnjenja</p>

Kako program radi i zašto je napravljen baš tako.

- [Jedan korak upravljanja](t03/korak-upravljanja.md)
- [Otvorena i zatvorena sprega](t03/korak-upravljanja.md#otvorena-i-zatvorena-sprega)
- [Zaštita i redosled rada](t03/zastita.md)
</div>

<div class="dus-panel" markdown>
<p class="dus-panel-title">Referenca</p>

Svaka funkcija, struktura i makro: parametri, povratna vrednost, pozivi.

- [Glavni program](t03/referenca/main.md)
- [Regulator](t03/referenca/regulator.md)
- [A/D i D/A konverzija](t03/referenca/ad-converter.md)
</div>

</div>

## Postavka

Regulator se izvršava na mikrokontroleru **TMS320F28379D** (ploča LAUNCHXL-F28379D), a objekat
upravljanja, DC/DC pretvarač, simulira se u realnom vremenu na **Typhoon HIL404**. Takva
postavka zove se *controller-in-the-loop* (C-HIL): regulator je pravi program na pravom
mikrokontroleru, a pretvarač je model koji se ponaša kao pravi uređaj.

```mermaid
flowchart LR
    subgraph PC["Računar"]
        CCS["Code Composer Studio<br/>prevođenje, učitavanje, Expressions"]
        THCC["Typhoon HIL Control Center<br/>model pretvarača, HIL SCADA"]
    end
    subgraph MCU["LAUNCHXL-F28379D"]
        REG["program dus_regulator<br/>A/D, regulator, D/A"]
    end
    subgraph HIL["Typhoon HIL404"]
        PL["model pretvarača<br/>u realnom vremenu"]
    end
    CCS -- USB --> MCU
    THCC -- Ethernet --> HIL
    PL -- "AO1: izlazni napon / 25<br/>AO2: referenca / 25" --> REG
    REG -- "AI3: faktor ispune × 3.3<br/>(PWM + RC filtar)" --> PL
```

### Podržane verzije

| Komponenta | Verzija |
|---|---|
| Mikrokontroler | TMS320F28379D, ploča LAUNCHXL-F28379D |
| HIL simulator | Typhoon HIL404 |
| Typhoon HIL Control Center | 2026.4 |
| Code Composer Studio | 21.0.1 |
| C2000Ware | 26.01.00.00 |
| Prevodilac | TI C2000 25.11.1.LTS |

## Termini

| Termin | Tema | Materijal |
|:---:|---|---|
| 1 | C-HIL postavka, instalacija THCC, CCS i C2000Ware | uputstvo na Canvas-u |
| 2 | Model pretvarača, usrednjavanje, linearizacija, funkcija prenosa | uputstvo na Canvas-u |
| 3 | Digitalni ekvivalent, PID regulator, implementacija u jeziku C | uputstvo na Canvas-u, [projekat](t03/index.md) |
| 4 | Integralni wind-up i zaštita od njega | – |
| 5 | Ocenjivanje | – |

Teorija (modeli pretvarača, projektovanje regulatora, diskretizacija) nalazi se u uputstvima za
termine na [Canvas-u](https://canvas.ftn.uns.ac.rs). Ova dokumentacija opisuje kod.
