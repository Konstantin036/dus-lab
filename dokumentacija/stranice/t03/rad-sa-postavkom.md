# Rad sa C-HIL okruženjem

Ova stranica opisuje redosled rada sa HIL simulatorom i mikrokontrolerom, od pokretanja modela
do snimanja odziva. Zašto je redosled baš takav kakav je, šta su i šta rade zaštite koje se
spominju, detaljnije je objašnjeno na stranici [Zaštita i redosled rada](zastita.md).

## Panel u HIL SCADA

| Element | Namena |
|---|---|
| **PWM Enable** | komanda za rad pretvarača (start i stop) |
| **RESET** | potvrda i brisanje zapamćene greške |
| lampica **MCU radi** | program na mikrokontroleru šalje signal „program radi“ |
| lampica **Prenapon** | prenaponska zaštita je isključila pretvarač |
| **Reference Voltage** | referenca, zadati izlazni napon u voltima, najveća vrednost je ispod praga prenaponske zaštite |
| **Input voltage [p.u.]** | ulazni napon pretvarača, u odnosu na nominalni (1 = nominalni napon) |
| prekidač **Load** | opterećenje R ili R/2 |
| `Vout`, `r`, `d`, `IL` | izlazni napon, referenca, faktor ispune koji model koristi, struja kalema |

## Redosled

1. U HIL SCADA otvoriti panel pretvarača, učitati model i pokrenuti simulaciju. Na početku
   referenca treba da bude jednaka naponu radne tačke, a **PWM Enable** isključen.
2. U `main.c` upisati `d0`, `K`, `Ti`, `Td` i `N`, prevesti projekat i pokrenuti ga
   (**Run → Debug**, zatim u Debug modu kliknuti na **Continue/Resume**). Plava LED dioda bi
   trebalo da trepće, a lampica **MCU radi** na SCADA panelu u okviru THCC-a bi trebalo da
   svetli zeleno.
3. Uključiti **PWM Enable**. Nakon toga, napon mekim startom za 50 ms raste do radne tačke.
4. U prozor **Expressions** dodati `loop` i `regulator`, proveriti `regulator.bi`,
   `regulator.cD` i `regulator.dD` i da li je `loop.ready = 1`.
5. U otvorenoj sprezi (`loop.closed = 0`) uporediti `loop.y` sa naponom radne tačke.
6. Upisati `loop.closed = 1`. Crveni LED bi trebalo da svetli ukoliko regulator radi. Odziv
   na promenu reference i opterećenja snima se u HIL SCADA-i koristeći Capture blok.

Posle izmene koda postupak se nastavlja od koraka 2. PWM Enable može da ostane uključen: dok
je procesor zaustavljen u debageru, signal „program radi“ ne stiže, pa model sam isključuje
pretvarač, a uključuje ga ponovo kada program krene.

```mermaid
stateDiagram-v2
    direction LR
    state "Otvorena sprega" as OtvorenaSprega
    state "Zatvorena sprega" as ZatvorenaSprega
    [*] --> OtvorenaSprega: Run → Debug, Resume
    OtvorenaSprega --> ZatvorenaSprega: loop.closed = 1
    ZatvorenaSprega --> OtvorenaSprega: loop.closed = 0
    note right of ZatvorenaSprega
        regulator radi samo
        dok je pretvarač spreman
        (loop.ready = 1)
    end note
```

(posle-greske)=
## Posle greške

Zaštita bi trebalo da isključi pretvarač, lampica **Prenapon** na SCADA panelu treba da svetli,
a vrednost promenljive `loop.ready` pada sa 1 na 0.
Regulator tada miruje u početnom stanju, pa ne treba ništa menjati u programu.

1. Otkloniti uzrok: ako je greška nastala posle skoka reference, vratiti referencu na
   manju vrednost.
2. Pritisnuti **RESET**. Lampica **Prenapon** bi trebalo da se ugasi.
3. Isključiti i ponovo uključiti **PWM Enable**. Pretvarač kreće mekim startom, a regulator
   nastavlja od `d0`.

Ako je greška posledica loših parametara regulatora, pre ponovnog pokretanja upisati
`loop.closed = 0`.

(snimanje-odziva)=
## Snimanje odziva

U HIL SCADA-i se u prozoru **Capture** snimaju `Vout` i `Modulation Signal` (faktor ispune koji
model zaista koristi, posle RC filtra). Za skok reference dovoljno je snimati oko 50 ms sa
učestanošću odabiranja od bar 20 kHz (dozvoljeno je proizvoljno podešavati parametre Capture
bloka). Referenca se menja u SCADA panelu, a opterećenje prekidačem **Load**.

Na snimljenom grafiku se vidi talasnost izlaznog napona na učestanosti prekidanja. Sada je
moguće komentarisati karakteristike odziva sistema.

## Rešavanje problema

| Pojava | Uzrok | Rešenje |
|---|---|---|
| U otvorenoj sprezi `loop.y` je malo manji od napona radne tačke (kod spuštača iz primera 23.2 V umesto 24 V). | `d0` je izračunat iz usrednjenog modela, u kome je jedini gubitak otpornost kalema. HIL model ima i pad napona na prekidaču i diodi. | Nije potrebno ništa menjati: integralno dejstvo uklanja razliku posle zatvaranja sprege. |
| U zatvorenoj sprezi ostaje greška do oko 0.1 V (na postavci u laboratoriji od 70 do 130 mV, zavisno od pretvarača). | Regulator izjednačava referencu i izlaz onako kako ih vidi A/D konvertor. Ofset analognih kola od 1 mV na pinu postaje 25 mV na izlazu pretvarača, jedan korak A/D konvertora je 3 V / 4096 × 25 ≈ 18 mV. | Nije potrebno ništa menjati: greška ne potiče od regulatora i ne može se ukloniti parametrima. |
| CCS posle **Run → Debug** prikazuje „HALTED“, lampica **MCU radi** ne svetli, a promena reference nema efekta. | Debager je učitao program i zaustavio procesor na početku `main()`. Dok procesor stoji, signal „program radi“ ne stiže, pa model ne dozvoljava rad pretvarača. | Pritisnuti **Resume**. |
| Izlazni napon ne prati referencu, a menja se sa ulaznim naponom. | Sprega je otvorena (`loop.closed = 0`, tako program počinje): faktor ispune je stalno `d0`, pa je izlazni napon srazmeran ulaznom. | Upisati `loop.closed = 1`. U zatvorenoj sprezi regulator menja `d` tako da izlaz ostane na referenci i pri promeni ulaznog napona. |
| PWM Enable je uključen, a napon je nula. | Lampica **MCU radi** ne svetli: program nije pokrenut ili je zaustavljen u debageru. Ili svetli **Prenapon**. | Pokrenuti program (**Resume**), odnosno postupak iz odeljka {ref}`Posle greške <posle-greske>`. |
| `loop.closed = 1`, a crvena LED dioda ne svetli. | Pretvarač nije spreman (`loop.ready = 0`): PWM ne radi ili meki start nije završen. | Uključiti PWM Enable, regulator kreće sam čim pretvarač bude spreman. |
