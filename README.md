# 7.5" Touch, E-ink smart display
* DPTP System - 7.5" Touch, E-ink smart display
* title:		main program, Smart display
* autor:		DPTP System - Tóth Péter
* project:		STM32F + 7.5" E-Paper (GDEY075T7‑T01, UC8179) + GT911 touch
* pcb created:	...
* date:			2026-03-29.
* email:		don_peter[kukac]freemail[pont]hu
* device:		Special adapter and develop device
* platform:		STM32CubeMX 6.4, STM32CubeIDE 1.14.1, C Code
* mcu:		STM32F072CBT6, ARM Cortex-M0, 48 MHz, 16 KB SRAM, 128 KB Flash (124 KB firmware, 4 KB adatok)
* AI-assisted development: GitHub Copilot (Copilot SDK in VS Code)
* AI model:		GPT-6 Luna via Copilot Fusion (may vary by session; SDK release version not exposed)

# Figyelmeztetés
Az itt közölt adatok, kódok és fejlesztési utmutatók csak tájékoztató jellegűek, főként saját magamnak
szántam, felelősséget és garanciát értük nem vállalok.

# Előzmények
Korábban egy gázkazános rendszerhez készítettem egy E-Paper-es kijelzéssel megoldott információs kijelzést, amelyet itt, ezen a szálon tudtok 
visszanézni: https://github.com/DPTPSystem/Q3RF_SignalMonitoring
Pár képet azért itt is megosztok az előzményről, melyet végül egyébb okok miatt nem üzemeltem be, bár elkészült 99%-ban.

![CC1101](https://github.com/DPTPSystem/Q3RF_SignalMonitoring/blob/master/images/p2.jpg "Padlófátés és hőfok/páratartalom figyelő")

És a kész projekt kijelzése:

![DPTP System](https://github.com/DPTPSystem/Q3RF_SignalMonitoring/blob/master/images/dptpsystem_epaper_0.jpg "DPTP System")

![DPTP System](https://github.com/DPTPSystem/Q3RF_SignalMonitoring/blob/master/images/dptpsystem_epaper_1.jpg "DPTP System")

# Az eszköz működése
Működése egyszerű lesz, külső és belső szenzorokból beérkező jeleket feldolgozza és azt számunkra is érthető módon közli velünk. Mivel érintő képernyőnk lesz, 
így könnyedén a képernyőt adott területen megéríntve egyes információkat, adatokat részleteiben is megjeleníthet. Főbb infórmációk, amelyeket látni szeretnénk
valós időben:
1. Külső hőmérséklet és páratartalom
2. Belső, akár helyiségenkénti hőmérséklet és napali páratartalom
3. Padlófűtés köreinek folyamatos hőmérséklet figyelése
4. Pontos dátum és idő kijlezése
5. Adatok elemzése és grafikus megjelenítése (7 napos külömbségek, de napi külömbségek grafikus megjelenítése is)
6. ...stb

# Célkitűzés
Fűtés és egyébb szenzorok adatainak megfigyelése és jel-feldolgozása, majd egy külön kijelzőn jelezni, hogy a fűtés rendszer aktív avagy sem.
További célkitúzés lehet, egy optimálisabb vezérlés kialakítása, amely a lakás több helyiségének átlaghömérsékletének alapján 
vezérlné a fűtésrendszert, figyelembe véve a külső hőmérsékleteket és a helyiségekben mért páratartalmat.
![A cél](https://github.com/DPTPSystem/SmartHome_eink_info_display_2026/blob/master/IMG/cel.jpg "Cél már majdnem elérve")

# Tanulás
Nem titkolt célom a saját szorakoztatásom mellett a megváltozott világ (2026.12.02) AI technológiák egyre erősebb előre törésével való versenyben maradás és tanulás, hogy ember és AI közössen hogy egészítheti ki egymást anélkül, hogy egyiket vagy másikat ellehetetlenítse. Fontos a tanulás a fejlődés nem csak az AI kapcsolatában, de számunkra is, hogy versenyképesek és napi aktualitásban is segíthessük a következő generációt a megfelelő és gyors fejlődésben. Ezen projekt aktív AI közreműködéssel készül.

# Fejlesztési állapot

*Utolsó frissítés: 2026-12-10*

- **Hardver:** STM32F072CBT6, 16 KB SRAM, 128 KB Flash; a linker-script 124 KB-ot engedélyez a firmware-nek, az utolsó két 2 KB-os lap adatoknak van fenntartva.
- **Periféria és érintés:** a CubeMX-ben az I2C1 (PB6/PB7) és az SPI2 (PB10/PB14/PB15) konfigurálva van. A GT911 külön drivere I2C-n, 20 ms-os lekérdezéssel olvassa az érintéseket. Az első lap jobb alsó óragombja megnyitja az óra/dátum beállító lapot; annak alsó gombja menti a változtatásokat és visszatér. A nagy `HH:MM` és numerikus `YYYY-MM-DD` mezők fölötti/alatti érintések növelik/csökkentik a megfelelő óra-, perc-, év-, hónap- vagy napértéket. A változások csak visszatéréskor kerülnek az RTC-be. A második lap egyszínű háttérrel készül, külön teljes képernyős bitmap nélkül. Az INT (PA12) resetkor címet választ, utána felhúzás nélküli bemenet; EXTI-t jelenleg nem használ. Az nRF24L01 SPI2-n induláskor inicializálódik, és a CONFIG/RF_CH regiszterek visszaolvasásával ellenőrzi a kommunikációt.
- **Kijelző:** a UC8179 driver szöveget és 1 bites bitmapet rajzol. A képkocka 100 bájtos sorbufferrel készül, teljes framebuffer nélkül.
- **Háttér, frissítés és RTC:** az első lap 800×480-as, 1 bites háttérképe Flash-ben van; a változó mezők fix szélességgel, részleges frissítéssel frissíthetők. Az RTC 32,768 kHz-es LSE kvarcról jár; az óra `HH:MM` formában percenként, a dátum napváltáskor frissül. Az első LSI→LSE átállás megőrzi a korábbi RTC-naptárat. A CubeMX által generált induláskori dátum- és időbeállítás ki lett kapcsolva, hogy ne írja felül az RTC értékeit. A polaritást és a részleges frissítést a projektgazda hardveren ellenőrizte.
- **Mért idők:** a korábbi tesztben első indulás kb. **3,93 s**, részleges frissítés kb. **520 ms**.
- **Memória:** az egyetlen háttérkép 48 000 B; a DEMO Debug build 107 412 B Flash-t (107 380 B text + 32 B data) és 5 712 B BSS-t használ. A firmware 124 KiB-os keretében 19 564 B marad.
- **Hátravan:** a beállító oldal hardveres próbája, a szenzorok és drivereik integrálása, valamint a további oldalak.

## Szenzorok megjelenítése

Az AM2320 belső hőmérsékletét és páratartalmát induláskor és percenként olvassa a program. Az nRF-en beérkezett legutóbbi külső hőmérséklet, páratartalom és akkufeszültség a következő percfrissítéskor jelenik meg. Az SPI2 órajele 6 MHz, az nRF24L01 10 MHz-es SPI-határértéke alatt. A csomag 0–1. bájtja a páratartalom tizedei, 2–3. bájtja az előjeles abszolút értékű hőmérséklet tizedei, a 6. bájt a feszültség egész része, a 7–8. bájt a századrésze; a több bájtos értékek nagyobb helyiértékű bájtja van elöl. A 4–5. bájtok ellenőrzése még nincs megvalósítva.

Az nRF-adatcsomag fogadását és a kijelző frissítését a projektgazda hardveren sikeresen ellenőrizte.

A kezdőlap jobb alsó sarkában az első érintőgomb az óra/dátum beállítását, a második az általános beállításokat nyitja meg. A részletes statisztika a kezdőlapi diagram teljes `(399,6)–(793,233)` területének érintésével nyitható meg. A megjelenítési és érintési koordináták az `app_ui.c` elején lévő elnevezett konstansokban módosíthatók.

### Géphelyiségi egység

A `SmartHome_Outdoor_2026` külön firmware az AM2320 hőmérsékletét és páratartalmát, legfeljebb hat DS18B20 mérését és egyelőre rögzített 3,6 V tápfeszültséget küld. A készülő beállítási funkció csak mindkét egység **Release** firmware-ével érhető el: a beltéri beállítások `KULTERI` lapján a periódus 1–60 percre, a folyamatosan az 1. bemenettől számolt szenzorok száma 0–6-ra állítható. Újraindításkor a kültéri alapértéke 15 perc és 4 szenzor. A lap lekérdezést, visszaigazolást és válaszhiányt jelez; az új beállítások kétpaneles rádiós próbája még hátravan. Debug buildben a korábbi 1 perc/4 szenzor működés marad és a beállítóoldal nem érhető el.

A kültéri havi hőcserélő-statisztika, az előzmények rádiós átvitele és az új választható diagramok még nem készültek el. A fűtési javaslat külön későbbi tervezés tárgya.

Az AM2320 I2C1-en (PB6/PB7), a DS18B20-1–6 külön bemeneteken (PB12, PB13, PB3, PB4, PB5, PB8) csatlakozik. A konverzió párhuzamos, az eredmények CRC-ellenőrzöttek; hiányzó vagy hibás szenzor értéke érvénytelenként kerül a csomagba. Parazita tápellátás nem támogatott. A kültéri LED kimenete magas szintű, ha rádióhiba, nyugtára váró csomag vagy sikertelen érzékelőolvasás van.

A beltérin az AM2320 a gépházi hőmérséklet/páratartalom mezőben, a fix feszültség a gépházi akkumulátormezőben jelenik meg. Az 1–4. DS18B20 sorrendje bal felső, jobb felső, bal alsó, jobb alsó; középen a két felső abszolút különbsége látható. Hibás vagy hiányzó mérésnél `--` jelenik meg. Az 5–6. érzékelő adata átmegy a csomagban, de még nincs kijelzőmezőhöz kötve. A külön kilencedik padlószenzor mezője továbbra is `--`. A legutóbbi vétel értékei kapcsolatvesztéskor nem járnak le automatikusan.

Mindkét egység azonos címet, 1-es rádiócsatornát, 250 kbit/s sebességet és 16 bájtos csomagot használ, hardveres auto-ACK nélkül. A gépházi üzenet `0xD3` azonosítóját a beltéri megkülönbözteti a korábbi időjárás-állomás formátumától, ezért a gépházi adat nem kerül a külső időjárás mezőibe vagy statisztikájába. A gépházi csomag 1. bájtjában hat szenzorérvényességi bit, AM2320-érvényesség és egy váltakozó sorszámbit van; a 2–3. bájt előjeles AM2320-hőmérséklet, a 4–5. páratartalom, mindkettő tizedes egységben, nagyobb helyiértékű bájttal elöl. A 6–14. bájt hat, egyenként 11 bites, `hőmérséklet × 10 + 550` kódolású értéket tartalmaz kis helyiértékű bittel kezdve, a 15. bájt a feszültség tizede. A beltéri `1, 0xD3, sorszámbit` nyugtája után a kültéri a következő mérésig leáll; nyugta nélkül 600 ms-onként ismétel. Rádióhibánál 5 másodpercenként újrainicializál. A beltéri a korábbi időjárás-csomagot is felismeri; egyidejű több adó ütközésmentes kezelése még nincs kidolgozva.

A projektgazda visszajelzése szerint a két eszköz közötti gépházi adás-vétel és az adatok kijelzése sikeresen működik.

Az óra és a gépházi szivattyúértékek külön részleges kijelzőablakban frissülnek, így nem törlik a statisztikai diagramot.

A főoldal `12:34` formában mutatja az utolsó érvényes gépházi csomag helyi RTC szerinti vételi idejét. Induláskor `--:--` látható; sikertelen RTC-leolvasás nem írja felül az előző időt, és `RTC ERROR` jelzést ad.

A kezdőlap bal oldali hibamezője az összes aktív perifériahibát egymás alatt, hiba nélkül a `NINCS HIBA` feliratot mutatja. A többi lapon a hibamező nem látható; az állapotváltozások a kezdőlapra visszatérve jelennek meg. Ötnél több hibánál kisebb betűméretet használ. Az nRF és a GT911 hibája nem állítja le a főprogramot: az inicializálásuk 5 másodpercenként ismétlődik. Az adás-, vétel- és érintésolvasási hibák a következő sikeres megfelelő műveletkor törlődnek. Az AM2320 és az engedélyezett DS18B20 érzékelők állapota a következő méréskor frissül. Az RTC, a kijelző vagy a vezérlő alapvető perifériáinak hibájánál továbbra is a LED-es hibajelzés lép működésbe.

A beállítóoldalon a `DS18B20` sor érintése a szenzorok számát 0 és 8 között lépteti; 8 után 0 következik. Az alapérték 8, és a többi beállításhoz hasonlóan újraindításkor visszaáll. A bekötés sorrendje kötött: a program mindig az 1. bemenettől kezdi és a beállított számú, egymást követő szenzort olvassa. Nullánál nincs lekérdezés és DS18B20-hiba; a kihagyott szenzorok helyén `--` látható.

A kiválasztott beltéri DS18B20-bemenetek induláskor és percenként lekérdezést kapnak, a szenzorszám módosítása után pedig új mérés indul. A szenzorok párhuzamosan végeznek hőmérséklet-konverziót; a 800 ms-os várakozás közben a főciklus tovább fut. Nem válaszoló szenzornál `--` látható, hibajelzés nélkül; válaszoló szenzor hibás adata esetén `DS18B20 ERROR` jelenik meg.

A DS18B20 bekötését, tápellátását és az egyvezetékes busz időzítését fizikai eszközön ellenőrizni kell. Az 1. bemenet PB12, a 2. PB13; a kezdőlapon az értékek balról az első két mezőbe, `(37,444)` és `(120,444)` pozícióba kerülnek. A driver a SysTick számlálóját használja a késleltetéshez; az olvasási mintavétel és a reset alatt rövid időre tiltja a megszakításokat. Parazita tápellátáshoz szükséges erős felhúzás nincs megvalósítva.

## Flash-adattárolás

Az utolsó két lap címe `0x0801F000–0x0801FFFF`. A program a legutóbbi 31 naptári nap belső és külső hőmérsékletének és páratartalmának napi minimumát és maximumát gyűjti. Csak érvényes méréseket vesz figyelembe; a hőmérsékletet előjeles egész °C-ra, a páratartalmat egész százalékra kerekíti. A rekordok teljes dátumot és külön érvényességi jelzőket tartalmaznak. A 31 napnál régebbi bejegyzések helyére új adatok kerülnek.

Az aktuális nap állapota óránként folytatólagos naplóba kerül. Napváltáskor a program a másik lapra írja az új állapotot, és csak teljes írás után tekinti érvényesnek. Újraindításkor az ellenőrzőösszeggel védett utolsó érvényes állapot áll helyre; az utolsó órában még nem mentett mérések elveszhetnek. A régi, első 70 bájtos heti adatterület változatlanul megőrződik, de hiányzó hónap és év miatt nem keveredik automatikusan az új statisztikába.

Ismeretlen foglalt terület, Flash-hiba vagy napra visszafelé állított RTC esetén a statisztika leáll és `STAT ERROR` jelenik meg; a többi funkció tovább fut. Az RTC-t a legutóbb tárolt napra vagy későbbre kell állítani. A `FlashErase` és a teljes Flash-törlést végző firmware-programozás a mentett adatokat is törölheti.

### Diagram és üzemmód

A kezdőlapon a felső diagram a hőmérsékletet, az alsó a páratartalmat mutatja. A 31 naptári nap balról jobbra halad; a folytonos oszlop a külső, a pontozott a belső napi minimum–maximum tartomány. A hiányzó adat helye üres; a hőmérséklet skálája az adatokhoz igazodik, a páratartalomé 0–100%. A diagram soronként készül, külön képpuffer nélkül.

A diagram érintése a részletes statisztikai oldalra vezet. Az oldal nagyobb diagramokat, sűrűbb skálázást és minden naphoz dátumjelölést mutat; a bal felső óra tovább frissül. A jobb alsó `<` gombbal lehet visszatérni. OFF módban a lap jelzi, hogy a statisztika ki van kapcsolva.

[Kezdőlapi diagram előnézete](./IMG/statistika.png) · [Részletes oldal előnézete](./IMG/statistika_nagy.png)

A beállítóoldalon a sorok érintésével váltható a statisztika, a normál állapotjelző LED, a megjelenés és a DS18B20-szenzorok száma. A világos/sötét téma a teljes kijelzőt, a háttérképet és a diagramokat is invertálja. A LED kikapcsolása a normál villogásra vonatkozik; súlyos hiba esetén a hibajelzés megmarad. Az oldalról a jobb alsó `<` gombbal lehet visszalépni.

A statisztika üzemmódjai:

- `STATISTICS_OFF`: nincs diagram, gyűjtés vagy statisztikai Flash-hozzáférés.
- `STATISTICS_DEMO` **(alapértelmezett)**: a `Core\Inc\statistics_demo.h` 31 napi mintaadata látszik `TESZT` jelöléssel. A gyűjtés és a statisztikai Flash-olvasás/írás ki van kapcsolva.
![Demos statisztikai](https://github.com/DPTPSystem/SmartHome_eink_info_display_2026/blob/master/IMG/stat.jpg "Demos statisztikai diagramm")
- `STATISTICS_LIVE`: a valódi mérések gyűjtése, mentése és megjelenítése aktív. Az új szélsőértékek és a napváltás frissítik a diagramot.

A beállítások csak RAM-ban maradnak: újraindításkor a LED bekapcsolt, a téma világos, a statisztika pedig a `Core\Inc\statistics_config.h` fájl `STATISTICS_MODE` fordítási alapértékére áll vissza. Mindhárom statisztikai mód kódja a firmware része; váltásukhoz nem kell újrafordítani. Külön Flash-kapcsoló nincs: a statisztikai Flash-hozzáférés csak LIVE módban engedélyezett. LIVE módból kilépéskor nincs külön mentés, ezért az órás mentés óta gyűjtött adatok áramtalanításkor elveszhetnek. A DEMO mód futás közben nem törli a korábbi adatokat, de a firmware feltöltőprogramjában külön ügyelni kell arra, hogy ne teljes Flash-törlést válasszunk.

Az ARM GCC és a Python `unicorn` csomag telepítése után a tárolás és a diagram tesztelhető: `python tests\run_statistics_test.py --toolchain <ARM-GCC-bin>` és `python tests\run_statistics_graph_test.py --toolchain <ARM-GCC-bin>`. A futásidejű statisztikai, LED- és szenzorlekérdezési logikához az első parancs `--runtime` kapcsolója használható. A grafikus tesztnél a `--mode live`, `--mode demo` vagy `--mode off` az indulási UI-üzemmódot választja; `--detail-preview <fájlnév.png>` a részletes oldal helyi előnézetét menti.

A DS18B20-driver emulátoros tesztje: `python tests\run_ds18b20_test.py --toolchain <ARM-GCC-bin>`, illetve `--optimization 2` kapcsolóval optimalizált fordításban. A szimulált időzítés nem helyettesíti a fizikai mérést.

A Debug build mérete 119 032 B text, 36 B data és 6 960 B BSS. A módváltás, a LED elektromos kikapcsolása, a sötét téma és a LIVE Flash-mentés új működését fizikai hardveren is ellenőrizni kell.

### Adaptív fűtésoptimalizálás (Release)

A beltéri egység a gépházi csomagokból (DS1–DS4) és a beltéri hőmérsékletből órás naplót, DS2-szintbecslést és defrost-állapotot épít, és naponta egyszer (7:00-kor) egész fokos előremenő-hőfok javaslatot (25–45 °C) számol. A hőszivattyút nem vezérli. A javaslat a főoldal alsó részén jelenik meg (`Core\Inc\heating_optimizer.h`, hardverfüggetlen), a cél hőfok és a BE/KI kapcsoló, valamint a tanult adat törlése a BEÁLLÍTÁSOK → `FUTES >` oldalon állítható. A tanult adat a Flash 0x0801E800 lapján él (napi mentés és beállításváltáskor, CRC-vel). Korlátok: a DS2-szint mért adatokból becsült, a küszöbök konzervatív alapértékek és hardveren hangolandók, a defrost 15 perces mintavételnél kimaradhat, kültéri hőmérséklet nincs bevonva. Teszt: `python tests\run_statistics_test.py --heating --toolchain <ARM-GCC-bin>`.

A főoldali `ELORE BECS` a DS2 alapján becsült előremenő vízhőmérsékleti szint, nem a pillanatnyi beltéri hőmérséklet vagy a hőszivattyú tényleges beállítása. A `BELSO CEL` a kívánt beltéri hőmérséklet; az `ADATSZINT` az érvényes órák számából meghatározott tanulási fokozat.

A `FUTES >` oldalon a `HOSZIV. BEALL.` mezőbe a hőszivattyún ténylegesen beállított előremenőt kell beírni (25–45 °C, alapérték 35 °C), és minden kézi változtatáskor itt is át kell állítani. A főoldali `HOSZIV. JAVASLAT` ebből az értékből indul ki; a DS2 továbbra is a mért szintet és a tanulást szolgáltatja. A beállítás módosítása után az új javaslatig legalább 36 stabil, érvényes óra szükséges. A régi mentés tanulási adatai megmaradnak, de az előző, más alapú javaslat törlődik, és 35 °C-os alapértékkel új beállási idő indul. A tanult adat külön törlése a beállított hőmérsékletet megtartja.

A részleges frissítések okozta szellemkép csökkentésére a beltéri kijelző az utolsó sikeres teljes frissítéstől számított egy óra után az aktuális oldalt teljesen újrarajzolja. Az oldalak közötti váltáskor végzett teljes frissítés újraindítja ezt az időzítést; az óra átállítása nem befolyásolja. A hatékonyságot és az esetleges villanást fizikai kijelzőn kell ellenőrizni.

## Fordítás és hibakeresés VS Code-ban

A projekt gyökérmappáját nyisd meg a VS Code-ban. A **Run and Debug** panelen választható a `Beltéri: Build + Debug (ST-LINK)` vagy a `Kültéri: Build + Debug (ST-LINK)`, illetve a megfelelő `Release feltöltés (ST-LINK)`; az `F5` a választott projektet fordítja és tölti fel. A debugger a `main` függvénynél megáll; újabb `F5`-tel folytatható a futás. A Release optimalizálás miatt a léptetés és változók megjelenítése korlátozott lehet. A `Ctrl+Shift+B` alapértelmezésben a beltéri Debug projektet fordítja; a többi buildfeladat a **Tasks: Run Build Task** menüből választható.

A két konfiguráció a megfelelő firmware-t választja ki, de jelenleg nem köti külön ST-LINK sorozatszámhoz a célt. Egyszerre csak a programozni kívánt egység ST-LINK-je legyen csatlakoztatva, és feltöltés előtt ellenőrizd a fizikai összeköttetést. Két egyidejűleg csatlakoztatott ST-LINK-hez külön sorozatszám-hozzárendelés szükséges. A konfigurációk a CubeIDE Makefile-jait használják; más CubeIDE-telepítési útvonal esetén a `.vscode/tasks.json` eszközútvonalait módosítani kell.

Új forrásfájl hozzáadása után előbb a CubeIDE-ben is fordítsd le a projektet a szükséges Debug, illetve Release konfigurációban, hogy újragenerálódjanak a VS Code által használt buildfájlok.

## Háttérkép konvertálása

Az `IMG\bg800x480.bmp` lecserélése után indítsd a `tools\bg800x480_converter\convert_bg800x480.bat` fájlt. Python 3-mal, külső csomagok nélkül újragenerálja a firmware `bg800x480_1bit.h` fájlját; a BMP mérete legyen pontosan 800×480.

## Fejlesztési napló

A döntések és megvalósítások időrendi kivonata a [Fejlesztési naplóban](./FEJLESZTESI_NAPLO.md) olvasható.

## AI- és emberi közreműködés

Az emberi döntések és hardveres ellenőrzések, valamint az AI-közreműködés arányát a projekt későbbi szakaszában rögzítjük.
