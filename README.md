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
* mcu:		STM32F072CBT6, ARM Cortex-M0, 48 MHz, 16 KB SRAM, 128 KB Flash (122 KiB firmware, 6 KiB adatok)
* AI-assisted development: GitHub Copilot (Copilot SDK in VS Code)
* AI model:		GPT-6 Luna via Copilot Fusion (may vary by session; SDK release version not exposed)

# Figyelmeztetés
Az itt közölt adatok, kódok és fejlesztési utmutatók csak tájékoztató jellegűek, főként saját magamnak
szántam, felelősséget és garanciát értük nem vállalok.

# A kész projekt
Egy kis szösszenet a kész projekt kapcsán, csak hogy kedvet csináljon a végig böngészéshez.. :D

![A kész projekt beépítve](https://github.com/DPTPSystem/SmartHome_eink_info_display_2026/blob/master/IMG/k2.jpg "Cél elérve")

![A kész projekt beépítve](https://github.com/DPTPSystem/SmartHome_eink_info_display_2026/blob/master/IMG/k3.jpg "Cél elérve")

![A kész projekt beépítve](https://github.com/DPTPSystem/SmartHome_eink_info_display_2026/blob/master/IMG/k4.jpg "Cél elérve")

![A kész projekt beépítve](https://github.com/DPTPSystem/SmartHome_eink_info_display_2026/blob/master/IMG/k1.jpg "Cél elérve")

# Előzmények
Korábban egy gázkazános rendszerhez készítettem egy E-Paper-es kijelzéssel megoldott információs kijelzést, amelyet itt, ezen a szálon tudtok 
visszanézni: https://github.com/DPTPSystem/Q3RF_SignalMonitoring
Pár képet azért itt is megosztok az előzményről, melyet végül egyébb okok miatt nem üzemeltem be, bár elkészült 99%-ban.

![Padlófátés és hőfok/páratartalom figyelő](https://github.com/DPTPSystem/Q3RF_SignalMonitoring/blob/master/images/p2.jpg "Padlófátés és hőfok/páratartalom figyelő")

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

- **Hardver:** STM32F072CBT6, 16 KB SRAM, 128 KB Flash; a linker-script 122 KiB-ot engedélyez a firmware-nek, az utolsó három 2 KiB-os lap adatoknak van fenntartva.
- **Periféria és érintés:** a CubeMX-ben az I2C1 (PB6/PB7) és az SPI2 (PB10/PB14/PB15) konfigurálva van. A GT911 külön drivere I2C-n, 20 ms-os lekérdezéssel olvassa az érintéseket. Az első lap jobb alsó óragombja megnyitja az óra/dátum beállító lapot; annak alsó gombja menti a változtatásokat és visszatér. A nagy `HH:MM` és numerikus `YYYY-MM-DD` mezők fölötti/alatti érintések növelik/csökkentik a megfelelő óra-, perc-, év-, hónap- vagy napértéket. A változások csak visszatéréskor kerülnek az RTC-be. A második lap egyszínű háttérrel készül, külön teljes képernyős bitmap nélkül. Az INT (PA12) resetkor címet választ, utána felhúzás nélküli bemenet; EXTI-t jelenleg nem használ. Az nRF24L01 SPI2-n induláskor inicializálódik, és a CONFIG/RF_CH regiszterek visszaolvasásával ellenőrzi a kommunikációt.
- **Kijelző:** a UC8179 driver szöveget és 1 bites bitmapet rajzol. A képkocka 100 bájtos sorbufferrel készül, teljes framebuffer nélkül.
- **Háttér, frissítés és RTC:** az első lap 800×480-as, 1 bites háttérképe Flash-ben van; a változó mezők fix szélességgel, részleges frissítéssel frissíthetők. Az RTC 32,768 kHz-es LSE kvarcról jár; az óra `HH:MM` formában percenként, a dátum napváltáskor frissül. Az első LSI→LSE átállás megőrzi a korábbi RTC-naptárat. A CubeMX által generált induláskori dátum- és időbeállítás ki lett kapcsolva, hogy ne írja felül az RTC értékeit. A polaritást és a részleges frissítést a projektgazda hardveren ellenőrizte.
- **Mért idők:** a korábbi tesztben első indulás kb. **3,93 s**, részleges frissítés kb. **520 ms**.
- **Memória:** az egyetlen háttérkép 48 000 B; az aktuális firmware-méretek a statisztikai üzemmódok leírása után találhatók.
- **Hátravan:** a beállító oldal hardveres próbája, a szenzorok és drivereik integrálása, valamint a további oldalak.

## Szenzorok megjelenítése

Az AM2320 belső hőmérsékletét és páratartalmát induláskor és percenként olvassa a program. Az nRF-en beérkezett legutóbbi külső hőmérséklet, páratartalom és akkufeszültség a következő percfrissítéskor jelenik meg. Az SPI2 órajele 6 MHz, az nRF24L01 10 MHz-es SPI-határértéke alatt. A csomag 0–1. bájtja a páratartalom tizedei, 2–3. bájtja az előjeles abszolút értékű hőmérséklet tizedei, a 6. bájt a feszültség egész része, a 7–8. bájt a századrésze; a több bájtos értékek nagyobb helyiértékű bájtja van elöl. A 4–5. bájtok ellenőrzése még nincs megvalósítva.

Az általános beállítások `BELSO HOM. >` oldalán a beltéri AM2320 hőmérsékletéhez −10,0 és +10,0 °C között, 0,1 °C-os lépésekben adható korrekció. A `<` gombbal visszalépve a rendszer menti és azonnal alkalmazza a változást; a korábbi fűtési és statisztikai adatok megmaradnak, az addigi javaslat törlődik, és új beállási idő indul. A kijelzés, a LIVE beltéri statisztika és a fűtési javaslat is a korrigált hőmérsékletet használja. A változtatás napján a napi szélsőértékek különböző korrekcióval mért adatokat is tartalmazhatnak.

A korrekció Debug és Release buildben is a fűtési adatokkal közös Flash-lapon marad meg újraindítás után. Az oldal egyetlen példányt tárol: írás közbeni áramkimaradás a mentést elveszítheti; írási vagy sérült mentési hiba esetén LED-es hibajelzés lép működésbe. A korábbi, 1-es és 2-es verziójú mentésekből a korrekció 0,0 °C-ként indul. A régebbi firmware a később mentett új formátumot nem feltétlenül tudja használni.

A kezdőlapi óra érintésére nagy óra jelenik meg középen, a dátum alul. Az óra percenként, a dátum napváltáskor frissül; a képernyő újbóli érintése visszavisz a kezdőlapra.

Az nRF-adatcsomag fogadását és a kijelző frissítését a projektgazda hardveren sikeresen ellenőrizte.

A kezdőlap jobb alsó sarkában az első érintőgomb az óra/dátum beállítását, a második az általános beállításokat nyitja meg. A részletes statisztika a kezdőlapi diagram teljes `(399,6)–(793,233)` területének érintésével nyitható meg. A megjelenítési és érintési koordináták az `app_ui.c` elején lévő elnevezett konstansokban módosíthatók.

### Géphelyiségi egység

A `SmartHome_Outdoor_2026` külön firmware az AM2320 hőmérsékletét és páratartalmát, legfeljebb hat DS18B20 mérését és egyelőre rögzített 3,6 V tápfeszültséget küld. A beltéri beállítások `KULTERI` lapján a periódus 1–60 percre, a folyamatosan az 1. bemenettől számolt szenzorok száma 0–6-ra állítható; ez csak mindkét egység **Release** firmware-ével érhető el. Újraindításkor a kültéri alapértéke 1 perc és 4 szenzor, ez a mérés és az adatküldés periódusa. A lap lekérdezést, visszaigazolást és válaszhiányt jelez; a kétpaneles rádiós próba még hátravan. Debug buildben szintén 1 perc/4 szenzor az alap, de a beállítóoldal nem érhető el.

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

Release-ben a gépházi AM2320 napi szélsőértékei is itt tárolódnak, külön a beltéri és a külön időjárás-állomás adataitól. Az 1-es statisztikaformátum a másik lapra, a meglévő adatokkal együtt migrálódik a 2-esre. A korábban csak RAM-ban létezett és már elveszett gépházi értékek nem állíthatók vissza. A régebbi firmware nem feltétlenül olvassa az új formátumot.

Ismeretlen foglalt terület, Flash-hiba vagy napra visszafelé állított RTC esetén a statisztika leáll és `STAT ERROR` jelenik meg; a többi funkció tovább fut. Az RTC-t a legutóbb tárolt napra vagy későbbre kell állítani. A `FlashErase` és a teljes Flash-törlést végző firmware-programozás a mentett adatokat is törölheti.

### Diagram és üzemmód

A kezdőlapon a felső diagram a hőmérsékletet, az alsó a páratartalmat mutatja. A 31 naptári nap balról jobbra halad; a folytonos oszlop a külső, a pontozott a belső napi minimum–maximum tartomány. A hiányzó adat helye üres; a hőmérséklet skálája az adatokhoz igazodik, a páratartalomé 0–100%. A diagram soronként készül, külön képpuffer nélkül.

A diagram érintése a részletes statisztikai oldalra vezet. Az oldal nagyobb diagramokat, sűrűbb skálázást és minden naphoz dátumjelölést mutat; a bal felső óra tovább frissül. A jobb alsó `<` gombbal lehet visszatérni. OFF módban a lap jelzi, hogy a statisztika ki van kapcsolva.

A `GEPHAZ+BELSO` nézet a gépházi AM2320 és a beltéri szenzor értékeit mutatja; a `KULSO+BELSO` nézet külső görbéjéhez külön időjárás-állomás szükséges. A `HOCSERELO` és `KOMBINALT` nézetben a négy DS napi átlaga látszik. Az új beltéri és kültéri Release firmware-rel a mai nap folyó átlaga is lekérhető, legfeljebb ötperces frissítéssel; a korábbi lezárt napokat a rendszer rádión tölti vissza.

[Kezdőlapi diagram előnézete](./IMG/statistika.png) · [Részletes oldal előnézete](./IMG/statistika_nagy.png)

A beállítóoldalon a sorok érintésével váltható a statisztika, a normál állapotjelző LED, a megjelenés és a DS18B20-szenzorok száma. A világos/sötét téma a teljes kijelzőt, a háttérképet és a diagramokat is invertálja. A LED kikapcsolása a normál villogásra vonatkozik; súlyos hiba esetén a hibajelzés megmarad. Az oldalról a jobb alsó `<` gombbal lehet visszalépni.

A statisztika üzemmódjai:

- `STATISTICS_OFF`: nincs diagram, gyűjtés vagy statisztikai Flash-hozzáférés.
- `STATISTICS_DEMO`: a `Core\Inc\statistics_demo.h` 31 napi mintaadata látszik `TESZT` jelöléssel. A gyűjtés és a statisztikai Flash-olvasás/írás ki van kapcsolva.
![Demos statisztikai](https://github.com/DPTPSystem/SmartHome_eink_info_display_2026/blob/master/IMG/stat.jpg "Demos statisztikai diagramm")
- `STATISTICS_LIVE` **(alapértelmezett)**: a valódi mérések gyűjtése, mentése és megjelenítése aktív. Az új szélsőértékek és a napváltás frissítik a diagramot.

A statisztika, a LED, a téma és a beltéri DS-szenzorszám beállítása csak RAM-ban marad: újraindításkor a LED bekapcsolt, a téma világos, a statisztika pedig a `Core\Inc\statistics_config.h` fájl `STATISTICS_MODE` fordítási alapértékére áll vissza. A beltéri hőmérséklet korrekciója viszont tartósan mentett. Mindhárom statisztikai mód kódja a firmware része; váltásukhoz nem kell újrafordítani. Külön Flash-kapcsoló nincs: a statisztikai Flash-hozzáférés csak LIVE módban engedélyezett. LIVE módból kilépéskor nincs külön mentés, ezért az órás mentés óta gyűjtött adatok áramtalanításkor elveszhetnek. A DEMO mód futás közben nem törli a korábbi adatokat, de a firmware feltöltőprogramjában külön ügyelni kell arra, hogy ne teljes Flash-törlést válasszunk.

Az ARM GCC és a Python `unicorn` csomag telepítése után a tárolás és a diagram tesztelhető: `python tests\run_statistics_test.py --toolchain <ARM-GCC-bin>` és `python tests\run_statistics_graph_test.py --toolchain <ARM-GCC-bin>`. A futásidejű statisztikai, LED- és szenzorlekérdezési logikához az első parancs `--runtime` kapcsolója használható. A grafikus tesztnél a `--mode live`, `--mode demo` vagy `--mode off` az indulási UI-üzemmódot választja; `--detail-preview <fájlnév.png>` a részletes oldal helyi előnézetét menti.

A DS18B20-driver emulátoros tesztje: `python tests\run_ds18b20_test.py --toolchain <ARM-GCC-bin>`, illetve `--optimization 2` kapcsolóval optimalizált fordításban. A szimulált időzítés nem helyettesíti a fizikai mérést.

A firmware helyszűke miatt Debug módban a statisztikai tároló is méretoptimalizálva fordul. Az óraoldalt, korrekciót és Flash-mentést fizikai hardveren is ellenőrizni kell.

### Adaptív fűtésoptimalizálás (Release)

A beltéri egység a gépházi csomagokból (DS1–DS4) és a korrigált beltéri hőmérsékletből órás naplót, DS4-szintbecslést és defrost-állapotot épít, és naponta egyszer (7:00-kor) egész fokos előremenő-hőfok javaslatot (25–45 °C) számol. A hőszivattyút nem vezérli. A javaslat a főoldal alsó részén jelenik meg (`Core\Inc\heating_optimizer.h`); a cél (alapérték 23,0 °C), a BE/KI és a tanult adat törlése a BEÁLLÍTÁSOK → `FUTES >` oldalon állítható. A tanult adat a Flash 0x0801E800 lapján él, CRC-vel. Kültéri levegőhőmérsékletet nem használ. Teszt: `python tests\run_statistics_test.py --heating --toolchain <ARM-GCC-bin>`.

A DS1 a ház felé menő szekunder előremenő, DS2 a hőcserélő primer belépője a hőszivattyú/buffer felől, DS3 a házból jövő szekunder visszatérő, DS4 a hőcserélő primer kilépője; a szenzorok a lemezes hőcserélő csonkjainál vannak. A főoldali `PR.KILEPO` a DS4 alapján becsült primer kilépő vízhőmérsékleti szint, nem a hőszivattyú tényleges beállítása. A `BELSO CEL` a kívánt beltéri hőmérséklet; az `ADATSZINT` az érvényes órákból meghatározott tanulási fokozat.

A `FUTES >` oldalon a `HOSZIV. BEALL.` mezőbe a hőszivattyún ténylegesen beállított előremenőt kell beírni (25–45 °C, alapérték 35 °C), és kézi változtatáskor itt is át kell állítani. A javaslat ebből indul ki; a meglévő tanulás folytonossága érdekében a mért szint és a tanulás továbbra is DS4-alapú. A beállítás módosítása után legalább 36 stabil, érvényes óra szükséges az új javaslathoz. A 4-es fűtési mentés az 5-ösre váltáskor megőrzi a beállításokat, óranaplót és tanulást; a korábbi feltételezésekkel készült javaslat törlődik, az új kiértékelés a szokásos napi időpontban történik. Az 1–3-as mentési verziók betöltésekor a korábbi tanulás és a régi javaslat törlődnek; a beállítások megmaradnak (a hiányzók alapértéket kapnak). Az 5-ös formátumot régebbi firmware nem feltétlenül olvassa.

#### Kísérleti leolvasásfelismerés

Az algoritmus a primer különbséget (`DP = DS2 − DS4`), a szekunder különbséget (`DS = DS1 − DS3`), és az oldalak átlagát (`MP = (DS2 + DS4)/2`, `MS = (DS1 + DS3)/2`) követi az időben. Három stabil kezdőminta után – negatív primer különbség esetén is – az alapértékhez képest legalább 1,0 °C-os DP-csökkenést vagy pozitívból negatívba történő előjelváltást, legalább 1,0 °C-os MP-csökkenést, legalább 0,2 °C/perc pillanatnyi MP-esést és a szekunder oldal lassabb reakcióját keresi; két egymást követő megfelelő minta jelzi a leolvasást. A DS2 24 °C alatti értéke nem tiltja a leolvasás vizsgálatát, de az ilyen mintát a normál fűtési tanulás kizárja. Visszaálláshoz három megfelelő minta szükséges; tartósan eltérő állapot 45 perc után újra bizonytalanná válik. A kijelzőn `NORMAL`, `LEOLVADAS GYANU`, `LEOLVADAS IGAZOLT`, `VISSZAALLAS` vagy `NINCS ELEG ADAT` látható; az „igazolt” is csak az algoritmus következtetése, nem közvetlen hőszivattyú-jelzés.

Normál hőleadásnál a DS2 − DS4 primer különbség jellemzően pozitív: a megadott 33,3 és 31,3 °C-os mérésekből +2,0 °C adódik. A napi hőcserélő-ellenőrzés a meleg oldalon DS2 − DS1-et, a hideg oldalon DS4 − DS3-at vizsgál. Negatív primer különbségnél a napi kiértékelés továbbra sem ad javaslatot.

**A küszöbök kísérletiek, valós mérési sorral és hardveren még nem igazoltak; rövid vagy eltérő lefolyású ciklusok kimaradhatnak, téves jelzés is lehetséges.** Három percnél hosszabb mintakiesésnél, érvénytelen DS esetén vagy stabil kezdeti alap nélkül nincs megbízható állapot és az optimalizáló nem ad javaslatot. A 3 percnél ritkábbra állított kültéri periódus ezért nem használható a felismeréshez és a normál tanuláshoz. A rádiós újraküldéseket egyetlen váltakozó sorszámbit szűri: csomagvesztés vagy adóújraindítás után új mérés is kimaradhat, és a kiesés felismerése akár késhet.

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

A dokumentált, AI-val támogatott fejlesztési szakaszban az új alkalmazáskód első megírásának becslése **AI: 70–90%, ember: 10–30%**. Ez tájékoztató jellegű, nagy bizonytalanságú becslés, nem mért arány; nem foglalja magában a korábban elkészült, generált vagy külső könyvtárkódot.

Az ember határozta meg az igényeket, a hardveres környezetet és a döntéseket, valamint végezte a rendelkezésre álló fizikai próbákat és értékelte azok eredményét. Az AI a megvalósításban, hibakeresésben, dokumentálásban és automatizált tesztelésben működött közre. A fenti kódbecslés nem tükrözi a teljes projektmunkára fordított időt vagy az egyes hozzájárulások jelentőségét.

## Fejelsztői megjegyzés.
Hagytam teljesen Önnálóan megoldani és elkészíteni bizonyos kódokat, melyek bonyolultsága néha tényleg fejtörést okozott volna, de minden esetben kis unszolásra, de sikeres kódot írt vagy készített akár nulláról is az AI. Két konklúzió azért van az AI-os együtműködéssel kapcsolatban. 
1. sok esetben teljesen feleslegesen túl nagy kontextust néz át vagy tölt be olvas el igazán apró változtatás érdekében is, amely aztán igen magas költségként jelenik meg a végén. A gyorsasága a feladat bonyolultságával arányosan nő. Sok esetben azt vettem észre, ha túl kevés a hely az MCU-ban meg oldja a feladatot, de iszonyat sok ideig tart, esetenként egy sikeres módosítás akár 28 percet is igénybe vett.
2. nyilván semmi sincs ingyen, próbálkoztam kezdőként nem egyből fizetős módellekkel is, de gyorsan rájöttem, hogy az ingyenes modellekkel nagyon nehéz dolgozni. Nem megfelelő kód írás, kicsi kontextus ablak, állandó idő vagy használati limitek, gyenge vagy gyermeki értelmezés. A jobb és gyorsabb modellek ára viszont húzos, előfizetéseim nagy részét nagyon gyorsan lehasználtam, kisebb feladatok elvégzésére. 

Ez a projekt 12$-ba került nekem, amely persze teljesen megérte, hiszen sokat tanultam belőle, de összeségében viszonylag drága, mert 10$/hónapos előfizetésért 15$-nyi csomagot kaptam, amelyet komyabb/intenzivebb használattal 3-4 nap alatt elégettem. És hol van még a következő hónap.. :D
Mindenesetre azt tudom mondani, hogy az előfizetés megéri főleg, ha nem csak hobbiként használod mint most én, mert hobbinak akár drága is lehet.. 