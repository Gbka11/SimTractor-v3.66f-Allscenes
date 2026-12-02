# allscenes.asi - cala mapa widoczna naraz (SimTractor 3.5, V3.66f)

*English: [README.md](README.md)*

Oryginalna gra dzieli mape na sceny (x_2 ... x_13) i rysuje tylko te, w ktorej jestes, wiec odlegle farmy, budynki i teren znikaja (ciemne "przepasci" na horyzoncie). `allscenes.asi` dopisuje renderowane obiekty wszystkich pozostalych scen mapy do biezacej, dzieki czemu cala mapa jest widoczna naraz.

## Wymagania
* SimTractor 3.5 w wersji **V3.66f** (32-bit).
* Loader ASI do SimTractor V3.66f (osobne pobranie: https://github.com/Gbka11/ASI-loader-for-SimTractor-V3.66f).

## Instalacja
Wrzuc `allscenes.asi` (i opcjonalnie `allscenes.ini`) do folderu `mods` obok `SimTractor.exe`. Odinstalowanie: usun pliki.

## Uzywanie
Dziala automatycznie. **Ctrl+Alt+A** wlacza i wylacza mod (skrot mozna zmienic; `Toggle=0` usuwa skrot). Log: `mods\allscenes.log`.
Gdy przejedziesz przez brame lub drzwi i gra zmieni scene, mod chwile czeka (`DelayMs`) i dopisuje obiekty ponownie.

## Ustawienia (`allscenes.ini`)
Bez komentarzy w liniach z wartosciami; komentarze tylko w osobnych liniach zaczynajacych sie od `;`.
* `Enabled`, `AutoStart` - mod wlaczony / aktywny od startu.
* `InjectWhat` - 1 = tylko obiekty renderowane (zalecane); 2 = wszystkie obiekty razem ze skryptami (ryzykowne, eksperymentalne).
* `DelayMs` - czas oczekiwania po zmianie sceny.
* `FarPlane` - zasieg rysowania kamery w metrach (0 = bez zmian). Zwieksz, jesli odlegly teren jest ucinany.
* `[Keys]` - kod klawisza wirtualnego (dziesietnie) i wymagania Ctrl/Alt. Unikaj F1-F12: gra ich uzywa.

## Uwagi
* Rysowanie calej mapy kosztuje wydajnosc. Jesli spadnie liczba klatek, wylacz mod skrotem albo ustaw `AutoStart=0`.
* Dopisywana jest tylko widoczna geometria; logika gry innych scen nie jest uruchamiana (przy `InjectWhat=1`).
* Mod tylko czyta klawiature; niczego nie symuluje. Czesc interfejsu silnika jest wywnioskowana i sprawdzana w trakcie dzialania; przy powtarzajacych sie bledach mod sam sie wylacza (zobacz `allscenes.log`).
* Dziala razem z `freecam.asi` i `skyfix.asi` (osobne mody).

## Kompilacja ze zrodel
W *x86 Native Tools Command Prompt for VS*: `build.bat` albo

    cl /nologo /LD /O2 /MT /EHa allscenes.cpp /Fe:allscenes.asi user32.lib

## Historia zmian
* **1.1.0** - pierwsze wydanie publiczne: kod i dokumentacja po angielsku.

## Autor / wsparcie
Sponge (Gbka). Licencja MIT. Napiwki mile widziane, ale nigdy wymagane: https://ko-fi.com/gbka1
