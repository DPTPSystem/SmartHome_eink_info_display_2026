# Adattárolási memóriatérkép

Állapot: a 2026. december 25-i forráskód alapján. Ez nem a készülékekből kiolvasott mentés: az aktuális tartalom és a programozó tényleges törlési beállítása nincs ellenőrizve. A két STM32 külön eszköz, így ugyanaz a cím nem ugyanazt a fizikai memóriát jelenti.

## A firmware-frissítés legfontosabb kockázata

- **Teljes chiptörlés (mass erase) esetén az adott eszköz minden alább felsorolt Flash-adata elvész**, a lefoglalt adatlapok is. A linkerben való lefoglalás önmagában nem tiltja meg a programozónak a törlést.
- Csak a firmware által érintett lapokat törlő, a többi lapot kifejezetten megőrző programozásnál a lefoglalt adatlapok elvileg megmaradnak. Ez függ a programozótól, a beállítástól és a feltöltött fájl tartományaitól; az itteni VS Code-os ST-LINK beállítás nem rögzíti egyértelműen a törlés módját. **Megőrzést ezért nem szabad ellenőrzés nélkül biztosra venni.**
- A frissítés újraindítja a célkészüléket: a RAM elvész akkor is, ha a Flash-adatlapok megmaradnak. A még ki nem írt mérési adatok is elveszhetnek.
- Új firmware esetén a megmaradt Flash tartalmát az új programnak is ismernie kell; egy jövőbeli, inkompatibilis formátum miatt a fizikailag megmaradt adat nem feltétlenül használható. A fűtési tároló verziófüggő átállását lásd alább.

## Beltéri egység — STM32F072CBT6

Flash: `0x08000000–0x0801FFFF`, összesen 128 KiB. A linker 122 KiB-ot (`0x08000000–0x0801E7FF`) ad a programnak; a további három lap egyenként 2 KiB.

| Címtartomány | Tartalom | Megőrzés, jelentősége |
|---|---|---|
| `0x08000000–0x0801E7FF` | Beltéri firmware, konstansok, betűk/képi erőforrások | Firmware-feltöltéskor a program érintett részei cserélődnek. Nem felhasználói adatmentés. |
| `0x0801E800–0x0801EFFF` | Beltéri korrekció és fűtésoptimalizáló, verziózott és CRC-védett blob | Beltéri hőmérséklet-korrekció, célhőmérséklet, optimalizáló BE/KI, kézzel megadott hőszivattyú-beállítás, tanult statisztika, legfeljebb 48 órás napló, szint, utolsó értékelés és javaslat. A korrekció Debug és Release buildben, az optimalizáló csak Release-ben fut. |
| `0x0801F000–0x0801F7FF` | Statisztika egyik lapja | A másik lappal váltakozó pillanatkép/napló; nem független, kézzel készített biztonsági mentés. |
| `0x0801F800–0x0801FFFF` | Statisztika másik lapja | Ugyanannak a kétlapos rendszernek a része, nem külön kültéri adatforrás. |

A statisztikai lapok a beltéri AM2320, a külön időjárás-állomás és Release-ben a gépházi AM2320 napi hőmérséklet- és páratartalom-szélsőértékeit tárolják 31 napos gyűrűben. A 2-es formátum az 1-es korábbi rekordjait megőrizve, a másik lapra írással migrál; régi firmware-rel nem garantált az olvashatóság. A gépházi AM2320 régebbi, csak RAM-ban őrzött és elveszett adatai nem állíthatók vissza. A valós gyűjtés és mentés `LIVE` módban működik, ez a fordítási alapérték; a menüben beállított mód újraindításkor visszaáll. Óránkénti mentés miatt az utolsó mentés utáni változások elveszhetnek. A lapok elején a korábbi 7 napos formátumhoz fenntartott rész is található.

A fűtési adatok nem minden mérés után kerülnek Flash-be: többek közt napi értékeléskor, beállításmódosításkor és igazolt szintváltáskor történik mentés. Áramkimaradáskor vagy frissítéskor az utolsó mentés óta tanult rész elveszhet. A mentés egyetlen lapon van, nem kétlapos biztonsági másolat.

A beltéri hőmérséklet-korrekció a beállítóoldalról visszalépve ugyanezen a lapon mentődik; a fűtési előzményeket és beállításokat megtartja, de a korábbi javaslatot érvényteleníti és új beállási időt indít. Az egyetlen lap törlése/írása alatti áramkimaradás a mentést elveszítheti.

Az 5-ös fűtési verzióra a 4-es blob betöltésekor a beállítások, az óranapló és a tanulás megmarad; a korábbi javaslat érvénytelenül. Az 1–3-as verzióból a beállítások megmaradnak, de a régi tanulás és javaslat törlődik. Az új formátumot a régi firmware nem feltétlenül tudja olvasni; frissítés előtt külön mentés ajánlott.

### Beltéri RAM és RTC

| Adat | Hol van? | Újraindítás/frissítés hatása |
|---|---|---|
| Utolsó gépházi csomag fogadási ideje | RAM | Elvész; induláskor `--:--`, a következő érvényes csomag állítja be. |
| Gépházi AM2320 napi min./max. és páratartalom | Beltéri statisztikai Flash, csak Release és `LIVE` gyűjtés | A legutóbbi órás mentésig megmarad; a korábban kizárólag RAM-ban tárolt adat nem állítható vissza. |
| Kültérről lekért DS1–DS4 napi átlagok beltéri másolata | RAM, csak Release | Elvész, de a kültérin megmaradt adatok és a mai folyó átlag rádión újra lekérhetők, ha mindkét új Release firmware, a kapcsolat és az óra működik. |
| Statisztika módja, LED, sötét/világos téma, beltéri DS-szenzorok száma | RAM | Alapértékre áll; pl. mód `LIVE`, LED be, szenzorszám 8. |
| Pillanatnyi mérések, rádiós állapotok, hibajelzések és még ki nem írt adatok | RAM | Elvesznek; működés közben újraépülnek. |
| Dátum és idő | RTC backup tartomány, nem a fenti adat-Flash | Reset/frissítés után megmaradhat, ha a backup tartomány tápja és órája megmarad és nem történik backup-domain reset. Tápvesztés, óraforrás-váltás vagy programozói beavatkozás esetén nem garantált; ellenőrizni kell. |

## Külső/gépházi egység — STM32F072CBT6

Flash: `0x08000000–0x0801FFFF`, 128 KiB. A linker 120 KiB-ot (`0x08000000–0x0801DFFF`) ad a programnak; az utolsó négy 2 KiB-os lap a történeté.

| Címtartomány | Tartalom | Megőrzés, jelentősége |
|---|---|---|
| `0x08000000–0x0801DFFF` | Kültéri firmware és konstansok | Firmware-feltöltéskor a program érintett részei cserélődnek. |
| `0x0801E000–0x0801E7FF` | Lezárt napi adatok, 0. lap | DS1–DS4 napi átlagok, dátum, érvényességi bitek és CRC; a következő lappal együtt kezelt terület. |
| `0x0801E800–0x0801EFFF` | Lezárt napi adatok, 1. lap | Átlapozáskor a legutóbbi 30 napot az új nappal együtt viszi tovább; a rádiós protokoll legfeljebb 31 napos ablakot kezel. |
| `0x0801F000–0x0801F7FF` | Folyó nap ellenőrzőpontjai, 2. lap | DS1–DS4 összegek, mintaszámok, dátum, óra, sorszám és CRC. |
| `0x0801F800–0x0801FFFF` | Folyó nap ellenőrzőpontjai, 3. lap | Az előzővel váltakozó, óraváltáskor használt tároló. |

A történet gyűjtése és visszatöltése csak kültéri **Release** firmware-ben aktív, működő és érvényes RTC-t igényel. A napi rekordok a DS-szenzorok átlagai, **nem** a gépházi AM2320 hőmérséklet- vagy páratartalomnaplója. A folyó napi összegzés RAM-ban történik, és módosult adat esetén óraváltáskor kerül ellenőrzőpontba: újraindításkor az utolsó sikeres mentés óta gyűjtött minták elveszhetnek. Napváltáskor a lezárt napi átlag külön rekord lesz.

### Kültéri RAM és RTC

| Adat | Hol van? | Újraindítás/frissítés hatása |
|---|---|---|
| Kültéri mérési periódus és engedélyezett DS-szenzorok száma | RAM | Elvész, Release és Debug módban 1 perc és 4 szenzor lesz az alapérték. A beltérin elvégzett mentés rádiós beállítás, **nem tartós kültéri Flash-mentés**. |
| Pillanatnyi AM2320-/DS-mérések, rádiós küldés/nyugta állapota | RAM | Elvész, a következő mérésből és kommunikációból újraépül. |
| Folyó napi, utolsó checkpoint utáni minták | RAM | Elvesznek; csak az utolsó sikeres ellenőrzőpont állítható vissza. |
| Dátum és idő | RTC backup tartomány, LSE; Release-ben használva | A backup táp és órakör megmaradása esetén átvészelheti a resetet, de nem garantált. Érvénytelen óra esetén a beltéri a rádiós időegyeztetést kezdeményezheti. |

## Frissítés előtti biztonsági ellenőrzés

1. Azonosítsd, melyik fizikai egységet programozod, és ellenőrizd a kiválasztott ELF-fájlt és a törlési módot. A `Debug` és `Release` viselkedése különbözik.
2. Ha fontos az adat, **még törlés előtt** olvasd ki és mentsd külön fájlba a beltérin a `0x0801E800` kezdőcímű `0x1800` bájtot, illetve a kültérin a `0x0801E000` kezdőcímű `0x2000` bájtot. Ezek eszközönként külön mentések. Ellenőrizd a kiolvasott hosszakat és a mentőeszköz dokumentációját.
3. Teljes chiptörlést csak akkor válassz, ha a veszteség elfogadható, vagy van ellenőrzött mentés és ismert, kompatibilis helyreállítási eljárás. A bináris visszaírás is lapokat törölhet; ne írj vissza a másik egységből származó adatot vagy inkompatibilis formátumot.
4. Feltöltés után ellenőrizd az órát, a `LIVE` módot, a kültéri periódust/szenzorszámot, a fűtés beállításait és a grafikonokat. A rádiós történet visszatöltése nem azonnali, és a korábban csak RAM-ban létező, már elveszett gépházi AM2320-előzményt nem pótolja.

## Források

- [Beltéri linker](STM32F072/SmartHome_2026/STM32F072CBTX_FLASH.ld), [Flash-címek](STM32F072/SmartHome_2026/Core/Inc/flash.h), [statisztika tárolása](STM32F072/SmartHome_2026/Core/Src/statistics.c).
- [Fűtési tároló és verziókezelés](STM32F072/SmartHome_2026/Core/Inc/heating_optimizer.h), [beltéri integráció](STM32F072/SmartHome_2026/Core/Src/main.c), [előzménykliens](STM32F072/SmartHome_2026/Core/Inc/history_client.h).
- [Kültéri linker](STM32F072/SmartHome_Outdoor_2026/STM32F072CBTX_FLASH.ld), [Flash és RTC](STM32F072/SmartHome_Outdoor_2026/Core/Inc/outdoor_platform.h), [napi és órás mentés](STM32F072/SmartHome_Outdoor_2026/Core/Inc/outdoor_history.h), [kültéri beállítások](STM32F072/SmartHome_Outdoor_2026/Core/Src/main.c).
- [VS Code feltöltési konfiguráció](.vscode/launch.json).
