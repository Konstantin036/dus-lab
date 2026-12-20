(termin-4)=
# Termin 4: postupak protiv nagomilavanja integralnog dejstva

U terminu 4 nastavlja se rad u projektu `dus_regulator` iz termina 3, sa istim HIL modelom i
istim parametrima regulatora. Funkcija {c:func}`Regulator_PID` ograničava faktor ispune na opseg
[`dMin`, `dMax`], a integralno dejstvo ne ograničava. Zadatak je da se na HIL simulatoru ispita da
li u zatvorenoj povratnoj sprezi dolazi do nagomilavanja integralnog dejstva i, ako dolazi, da se
ono otkloni dopunom funkcije {c:func}`Regulator_PID`. Pojam i zadatak su opisani u uputstvu za
termin 4 na Canvas-u.

## Redosled rada

1. Otvoriti projekat sa regulatorom iz termina 3 i model istog pretvarača, kako je opisano u
   [README fajlu foldera `T03_regulator`](https://github.com/Konstantin036/dus-lab/tree/main/T03_regulator).
2. Pokrenuti program, zatvoriti spregu upisom `loop.closed = 1` i snimiti odzive po postupku iz
   odeljka {ref}`Snimanje odziva <snimanje-odziva>`. U prozoru Expressions uz `loop.d` pratiti i
   integralno dejstvo `regulator.I`.
3. Dopuniti funkciju {c:func}`Regulator_PID`, ponoviti iste promene reference i opterećenja i
   uporediti odzive pre i posle izmene.

## Šta je potrebno izmeniti

| Šta | Gde |
|---|---|
| postupak protiv nagomilavanja integralnog dejstva | [`control/regulator.c`](../t03/referenca/regulator.md), {c:func}`Regulator_PID` |
| nov parametar ili nova promenljiva stanja, ako ih izabrana metoda koristi | [`control/regulator.h`](../t03/referenca/regulator.md), {c:struct}`RegulatorParams` ili {c:struct}`Regulator` |
| početna vrednost nove promenljive stanja | [`control/regulator.c`](../t03/referenca/regulator.md), {c:func}`Regulator_reset` |

Parametri `K`, `Ti`, `Td` i `N` ostaju isti kao u terminu 3, a faktor ispune i dalje mora da bude
ograničen na opseg [`dMin`, `dMax`]. Redosled računanja u jednom koraku opisan je na stranici
[Jedan korak upravljanja](../t03/korak-upravljanja.md). Funkciju {c:func}`Regulator_reset` poziva
{c:func}`Regulator_init` pri pokretanju programa, a zatim `controlStep()` u svakom koraku dok je
sprega otvorena ili pretvarač nije spreman. Projekat mora da se prevede bez grešaka i bez
upozorenja.
