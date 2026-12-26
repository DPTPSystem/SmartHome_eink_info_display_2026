# Fejlesztési napló

Ez az oldal a projekt fejlesztéséről folytatott beszélgetés és a kapcsolódó megvalósítások időrendi kivonata. Az aktuális állapot és a projekt általános adatai a [README.md](./README.md) fájlban találhatók.

## Kiindulási cél

1. A kijelző alapműködése elkészült; a grafika és a képek megjelenítése lett a következő fejlesztési lépés.
2. A folytatáshoz a `master` ágból létrejött a `feature/epd-background-images` ág.
3. A háttérkép adja az oldalak grafikai keretét; a különböző oldalak később külön hátteret kaphatnak.

## Memóriakorlátok

4. A célhardver STM32F072CBT6, 128 KB fizikai Flash-sel és 16 KB SRAM-mal. A projekt linker-scriptje jelenleg 64 KB-ra korlátozza az alkalmazást.
5. A 800×480-as, tömörítetlen, 1 bites kép 48 000 bájt. Ez a firmware méretével együtt a jelenlegi 64 KB-os linkerkeretbe nem fér bele. Két háttérkép a 128 KB-os fizikai Flash-ben is kevés tartalékot hagyna.
6. A korlátok és a lehetséges megoldások — tömörítés, kevesebb háttérkép vagy nagyobb memóriájú MCU — a README-ben rögzítve lettek.
7. A teljes képernyős SRAM-framebuffer nem használható, mert egyetlen 48 KB-os képkocka is nagyobb a rendelkezésre álló SRAM-nál. A képadatok soronként, 100 bájtos sorbufferrel kerülnek feldolgozásra.

## Háttér és részleges frissítés

8. A működési elv szerint az oldal háttere egyszer töltődik be teljes frissítéssel. Ezután a változó mezők a saját koordinátájukra rajzolódnak; oldalváltáskor másik háttér töltődik be.
9. A változó adatok frissítéséhez csak az érintett képernyőterületet kell újrarajzolni és frissíteni, mivel az e-paper teljes frissítése lassú.
10. Elkészült a soronként csomagolt, MSB-first, 1 bites bitmap API (`1` = fekete, `0` = fehér), valamint a Flash-ben tárolható oldalháttér betöltése.
11. A részleges frissítés a háttérből és az aktuális dinamikus elemekből építi újra az érintett téglalapot. Az X-koordinátákat byte-határra igazítja; a frissítési ablakban megőrzendő többi változó elemet is újra sorba kell állítani.
12. Fix szélességű szöveg- és numerikus mezők készültek. Ezek a mező teljes területét újrarajzolják, így a rövidebb új érték nem hagyja meg a korábbi karakterek maradványait.
13. A háttérbitmap hardveres tesztjéhez külön egyszínű háttérbetöltő is készült, amely nem foglal 48 KB Flash-t.

## Hardveres teszt és korrekciók

14. A tesztképernyő 5 másodpercenként változtatja a szám- és szövegértékeket, majd `RefreshPartial` hívással frissít. A projektgazda megerősítette, hogy a részleges frissítés működik.
15. Az első hardveres próbán a teljes és részleges kép fekete háttérrel, fehér szöveggel jelent meg. A renderer belső `1` = fekete képkódolása és a panel RAM-polaritása közötti eltérést a teljes és részleges adatküldés közös pontján kellett korrigálni.
16. A javított firmware ST-Linkkel fel lett programozva, visszaellenőrzése és újraindítása sikeres volt. A projektgazda ezután a fehér háttér/fekete szöveg helyes megjelenését igazolta.
17. A képernyőn megjelenő első teljes indulás időtartama az EPD inicializálásának kezdetétől az első teljes kirajzolás végéig értendő. A részleges időmező a `RefreshPartial` hívást és a BUSY-jel lefutását méri; az eredmény a következő részleges frissítéskor jelenik meg.
18. Az aktuális hardveres mérési eredmény: első indulás körülbelül **3,93 s**, részleges frissítés körülbelül **520 ms**.
![Parciális frissítés](https://github.com/DPTPSystem/SmartHome_eink_info_display_2026/blob/master/IMG/partional_refresh.jpg "Parciális frissítés")

## Jelenlegi állapot és nyitott feladatok

- A háttérkép előtti firmware tesztbuild mérete 27 316 B text, 20 B data és 3 084 B BSS. Az új képpel a build 71 704 B text, 20 B data és 3 772 B BSS.
- A teljes és részleges frissítés polaritását, valamint az időmezők megjelenését a projektgazda ellenőrizte.
- A tényleges, Flash-ben tárolt háttérbitmap vizuális hardvertesztje még hátravan.
- A többoldalas UI, a GT911 érintéskezelés és az okosotthon-adatok feldolgozása még nincs implementálva.

## Első oldal háttérképe és mezői — 2026-12-04

19. A feltöltött `IMG/bg800x480.bmp` 800×480-as, fekete-fehér palettájú kép; 48 000 bájtos, MSB-first 1 bites C-tömb készült belőle a UC8179 driver formátumához.
![Alap háttér](https://github.com/DPTPSystem/SmartHome_eink_info_display_2026/blob/master/IMG/alap_hatter.jpg "Háttér")
20. Az első oldal a háttérképet és a mezőket egy teljes frissítéssel rajzolja ki. A háttér bitmapre mutató oldalháttér-regisztráció lehetővé teszi, hogy a későbbi részleges frissítés az eredeti képből építse újra az érintett területet.
21. A `main.c` a megadott idő-, dátum-, hőmérséklet-, páratartalom- és szabad szövegkoordinátákon tesztértékeket rajzol. Ezek még nem RTC- vagy szenzoradatok. A kilenc alsó hőmérsékletmező 34 pixeles, a fő mérési mezők 60 pixeles keretet kapnak.
22. A GT911 még nincs bekötve; a két megadott gombterület TODO-kommentként szerepel a `main.c`-ben.
23. A projekt MCU-célja és linker Flash-mérete a tényleges STM32F072CBTx, 128 KB fizikai Flash méretéhez igazodott. Az új képpel a build 71 724 B Flash-t használ; egy második teljes háttér további 48 000 B-ot igényelne, kb. 11 KiB tartalékot hagyva.

## Periféria-előkészítés és érintés — 2026-12-06

24. A folytatáshoz létrejött a `feature/touch-sensing` fejlesztési ág.
25. A CubeMX-ben engedélyezve lett az I2C1 a GT911 számára (PB6=SCL, PB7=SDA), valamint az SPI2 az nRF24L01 számára (PB10=SCK, PB14=MISO, PB15=MOSI). Az nRF24L01 CE/CSN/IRQ és a nyolc DS18B20 GPIO-lábkiosztása is bekerült.
26. A GT911 INT lába PA12-re került, bemenetként belső felhúzással; a reset PA15-re került kimenetként. Az EXTI/NVIC és a GT911 illesztőprogram/érintéskezelés még nincs implementálva.
27. Az RTC CubeMX által generált induláskori dátum- és időírása kikapcsolásra került, hogy az induló firmware ne állítsa vissza az RTC-t a generált alapértékekre.
28. A Debug build sikeres: 78 496 B text, 20 B data, 3 996 B BSS. Fordítási hiba nem volt; figyelmeztetés maradt a nem használt `sTime`/`sDate` változókra és a linker RWX load szegmensére.

## GT911 első érintéspróba — 2026-12-06

29. Elkészült a külön `gt911.h`/`gt911.c` driver. Resetkor az INT vonalat ideiglenesen címet választó szintre állítja, majd felhúzás nélküli bemenetként hagyja; induláskor megkeresi a GT911-et a két lehetséges I2C-címen.
30. A főprogram 20 ms-onként I2C-n lekérdezi az új érintési keretet, és a két rögzített területet kezeli: 1. gomb (762,401)-(787,426), 2. gomb (762,442)-(787,467). A megérintett gomb lesz az aktív választás.
31. A teljes első oldalon megjelenik a `LAST`/`ACTIVE` állapotmező; gombváltáskor csak ennek a mezőnek a területe frissül részlegesen. Az EXTI/NVIC megszakítás nem része ennek a polling-alapú első próbának.
32. A CubeIDE Debug build sikeres: 83 620 B text, 20 B data, 4 020 B BSS. A friss fordítás az RTC-ből megmaradt `sTime`/`sDate` figyelmeztetéseket, a linker pedig az RWX load szegmens figyelmeztetését adta. A fizikai panelen történő koordináta- és gombteszt még hátravan.

## Teljes képernyős érintéspróba — 2026-12-06

33. A pozícióhibák kizárására az ideiglenes tesztmódban minden GT911 érintési pont az 1-es tesztgombot aktiválja. A `LAST`/`ACTIVE` mező lenyomáskor és felengedéskor is részlegesen frissül; a két eredeti gombterület ellenőrzése későbbi lépés.
34. A hardveres próbánál az érintés csak akkor működött, amikor az STM32 és az adapter közötti INT vezeték le volt választva. A PA12 belső felhúzását ezért reset után kikapcsoltuk, miközben az INT reset alatti címválasztó szintje megmaradt; a módosítás hardveres ellenőrzése még hátravan.

## Kétgombos GT911 teszt — 2026-12-06

35. A teljes képernyős próbát felváltotta a két koordinátaalapú gombterület: (762,401)-(787,426) és (762,442)-(787,467). A `LAST`/`ACTIVE` mező az utolsó és az aktuálisan lenyomott gombot jelzi.
36. A felhasználó hardveres tesztje megerősítette, hogy mindkét gomb érintésérzékelése megfelelően működik az INT-vonal kezelésének módosítása után.
37. A végleges Debug build sikeres: 83 708 B text, 20 B data és 4 020 B BSS. A korábbi `sTime`/`sDate` fordítási figyelmeztetések és az RWX linkerfigyelmeztetés továbbra is megjelennek.

## Óra- és dátumbeállító lap — 2026-12-07

38. Elkészült a második lap a háttérgrafika megkettőzése nélkül: az EPD-driver új beállító függvénye egyszínű lap-hátteret használ, a meglévő 48 000 B-os bitmap változatlanul csak egyszer szerepel a Flash-ben.
39. Az első lap felső jobb oldali érintőgombja nyitja meg a beállítást; a második lap alsó jobb oldali gombja menti a módosított értékeket az RTC-be, majd visszatér az első lapra.
40. A második lapon nagy `HH:MM` és numerikus `YYYY-MM-DD` jelenik meg. A mezők fölötti/alatti érintés növeli/csökkenti az órát, percet, évet, hónapot vagy napot; a dátum részei külön állíthatók. A naptárváltás, a szökőévek és a hét napja is kezelve van.
41. Az értékek a beállító lapon RAM-ban maradnak; csak visszalépéskor íródnak az RTC-be. A nem módosított mezők tovább követik a járó RTC-t.
42. A Debug build sikeres: 86 936 B text, 20 B data és 4 052 B BSS. Megmaradtak a korábbi `sTime`/`sDate` és RWX linkerfigyelmeztetések. A beállító oldal fizikai érintési és RTC-mentési próbája még hátravan.

## nRF24L01 induláskori inicializálás — 2026-12-08

43. Az nRF24L01 driver SPI2-n csatlakozott az alkalmazás indulási útvonalához. Az inicializáló függvény a konfiguráció után legalább 1,5 ms-ot vár, majd a CONFIG és RF_CH regiszterek visszaolvasásával ellenőrzi a SPI-kommunikációt; sikertelenség esetén a főprogram hibakezelőjére lép.
44. A CSN kimenet induló szintje magasra került. Az adatküldés/-vétel és a hardveres rádióteszt még hátravan.
45. A Debug build sikeres: 89 644 B text, 28 B data és 4 052 B BSS. A már meglévő `sTime`/`sDate` és RWX linkerfigyelmeztetések továbbra is megjelennek.

## Felületi logika külön modulban — 2026-12-08

46. A kijelző és az oldalak állapota, a rajzolás, az óra/dátum mezők frissítése és az érintésből eredő felületi műveletek az `app_ui.c` modulba kerültek. A `main.c` az eszközök inicializálását és a UI periodikus hívásait végzi.
47. A Debug build sikeres: 89 944 B text, 28 B data és 4 052 B BSS. A korábbi `sTime`/`sDate` és RWX linkerfigyelmeztetések megmaradtak.
48. Az `Error_Handler` most a LED-et három rövid villanással jelzi, majd szünetet tart és ismétel. Az IRQ-tiltás eltávolítása lehetővé teszi, hogy a SysTick tovább növelje a HAL tickjét, így a `HAL_Delay()` nem akad meg. A Debug build sikeres: 90 128 B text, 28 B data és 4 052 B BSS.

## nRF-adatok fogadása — 2026-12-09

49. A projektgazda hardveren ellenőrizte: az nRF-adatcsomag fogadása működik, és a frissítés megjelenik a kijelzőn.

## Háttér, mezők és hibajelzés — 2026-12-10

50. Javítva lett a háttérképet konvertáló Python-szkript indulási hibája; az új háttérképből újragenerálódott a firmware bitmapje. A felületi mezők és érintési területek koordinátái elnevezett definíciókba kerültek.
51. A gépészeti hőmérséklet, páratartalom és akkumulátorfeszültség külön adatforrásra vár; addig `--` jelenik meg. Az első gomb az óra beállítását nyitja, a másodiknak még nincs funkciója.
52. A bal oldali hibamező az összes aktív perifériahibát egymás alatt mutatja; hibamentes állapotban `NINCS HIBA` látható. Ötnél több aktív hiba esetén kisebb betűméretet használ. Az állapotváltozások frissítik a listát, a megszűnt hibák eltűnnek.
53. Az nRF és a GT911 sikertelen inicializálása nem állítja le a főprogramot, hanem 5 másodpercenként újrapróbálkozik. Az adás-, vétel-, érintésolvasási és szenzorhibák állapota a következő megfelelő művelet eredménye alapján frissül.
54. A Debug build sikeres: 100 580 B text, 32 B data és 4 944 B BSS. Az emulátoros teszt ellenőrizte a hibalistát, a betűméretváltást és a részleges frissítést. A projektgazda megerősítette, hogy a hibajelzés hardveren működik.

## Utolsó Flash-lap és heti adatok — 2026-12-10

55. Az STM32F072CB utolsó, 2 KB-os Flash-lapja a `0x0801F800–0x0801FFFF` címtartomány. A linker a firmware-t 126 KB-ra korlátozza, így a lap nem foglalható el programkóddal.
56. A heti adatok változatlan elrendezésben, naponként 10 bájton tárolhatók. Javítva lett a beltéri értékek felső bájtjának visszaolvasása; az írás és törlés a HAL hibáit visszaadja. Írás előtt törölt terület szükséges; a törlés az egész adatlapot érinti. Az automatikus mentés még nincs bekötve.
57. A Debug build sikeres: 100 484 B text, 32 B data és 4 944 B BSS. Emulátoros próbán sikerült a hét nap adatainak visszaolvasása és a hibás műveletek jelzése; a linker elutasította az adatlapra túlnyúló próbaprogramot. Fizikai Flash-írási teszt nem történt.

## 31 napos statisztika — 2026-12-10

58. Az eredetileg `feature/7-day-statistics` néven létrehozott ágban a tervezett heti tárolás 31 naptári napra bővült; az ág új neve `feature/31-day-statistics`. A belső és külső érvényes mérésekből napi minimum és maximum készül; a hőmérséklet előjeles egész °C, a páratartalom egész százalék.
59. Az órás napló és a napváltáskori állapot két váltott, 2 KB-os Flash-lapon tárolódik. Az új lap csak teljes írás és ellenőrzőösszeg után válik érvényessé. Induláskor az utolsó érvényes mentés áll helyre; a régi heti adatok első 70 bájtja megmarad. Ismeretlen foglalt terület vagy mentési hiba `STAT ERROR` jelzést ad.
60. A Debug build sikeres: 106 644 B text, 32 B data és 6 216 B BSS. ARM-emulátoros teszt ellenőrizte a napi értékeket, a 31 napos ablakot, az órás mentés és a lapváltás megszakításait. A fizikai Flash-írás és áramszünetes próba még hátravan; a statisztika kijelzése későbbi feladat.

## 31 napos diagram és biztonságos tesztmód — 2026-12-10

61. A kezdőlap statisztikai keretében két soronként rajzolt minimum–maximum diagram készült: felül a hőmérséklet, alul a páratartalom; a folytonos oszlop a külső, a pontozott a belső adatot jelzi. A dátumok időrendben, a hiányzó napok üresen jelennek meg.
62. A `statistics_config.h` egyetlen üzemmódkapcsolója OFF, DEMO és LIVE állapotot enged. A DEMO az alapértelmezett: a külön `statistics_demo.h` 31 napi tesztadata jelenik meg, statisztikai Flash-hozzáférés nélkül. A LIVE gyűjti és menti a valódi adatokat; az OFF mindkettőt kikapcsolja.
63. Mindhárom változat ARM GCC-vel lefordult; az OFF és DEMO binárisban nem szerepel statisztikai mentési útvonal. A DEMO Debug build 105 024 B text, 32 B data és 5 328 B BSS. A korábbi RTC- és linkerfigyelmeztetések megmaradtak.
64. ARM-emulátoron sikeres a tárolási és diagramteszt: 31 oszloppár, negatív hőmérséklet, hiányzó adatok, évváltás, szökőnap, teljes és részleges frissítés, valamint a diagram kerete. Fizikai kijelző- és Flash-próba nem történt.

## Részletes statisztikai oldal — 2026-12-10

65. A projektgazda a kezdőlapi DEMO diagramot hardveren kipróbálta, eddig hibaüzenet nélkül; a többi üzemmód éles próbája még hátravan.
66. A második kezdőlapi gomb részletes, nagyobb léptékű hőmérséklet- és páratartalom-diagramot nyit, napi dátumjelöléssel. A bal felső óra frissül, a jobb alsó `<` visszavezet a kezdőlapra. A rajzolás változatlanul sorbufferrel történik; OFF módban a lap tájékoztat a kikapcsolt statisztikáról.
67. A DEMO Debug build sikeres: 107 380 B text, 32 B data és 5 712 B BSS. ARM-emulátoron mindhárom UI-üzemmód, az óramező és diagram elkülönített részleges frissítése, a lapváltás és az adattárolás tesztje sikerült. A projektgazda visszajelzése szerint a részletes oldal jól működik.
68. A módosított kezdőlapi háttérképből újragenerálódott a firmware bitmapje; a két statisztikai előnézeti kép is a projektbe került. Az új háttérváltozat fizikai tesztje még hátravan.

## Futásidejű beállítások — 2026-12-10

69. A kezdőlapi diagram teljes kerete nyitja a részletes statisztikát; a második gomb általános beállítóoldalra vezet. A statisztika OFF/DEMO/LIVE módja, a normál LED-villogás és a teljes képernyő világos/sötét megjelenése érintéssel váltható. A beállítások újraindításig érvényesek; a súlyos hibajelzés a LED kikapcsolása után is aktív.
70. A `STATISTICS_MODE` az indulási alapértéket adja, a három üzemmód kódja a firmware-ben marad. Statisztikai Flash-hozzáférés csak LIVE módban történik; külön kapcsoló és módváltáskori rendkívüli mentés nincs.
71. A Debug build sikeres: 116 636 B text, 36 B data és 6 952 B BSS. Az ARM-emulátoros tesztek sikeresek mindhárom indulási móddal, a teljes és részleges képkockák invertálásával, a statisztikai tárolással és a futásidejű Flash-kapuzás/LED-konfiguráció vizsgálatával. A korábbi RTC- és RWX linkerfigyelmeztetések megmaradtak. A módváltások, a sötét kijelzés, a LED elektromos kikapcsolása és a LIVE Flash-írás fizikai tesztje hátravan.

## Órabeállítás hibamező nélkül — 2026-12-10

72. Az óra- és dátumbeállító oldalon a hibamező nem jelenik meg és nem frissül. A hibaállapotok továbbra is változhatnak, és a kezdőlapra visszatérve láthatók. ARM-emulátoron mindhárom indulási móddal sikeres a képernyő és a hibaváltozások tesztje; a Debug build 116 572 B text, 36 B data és 6 952 B BSS.

## DS18B20-lekérdezés — 2026-12-11

73. A nyolc DS18B20-bemenet induláskor és percenként lekérdezést kap. A szenzorok párhuzamos konverziója alatt a főciklus nem várakozik; a nem válaszoló szenzor helyén `--` jelenik meg hibajelzés nélkül. A válaszoló szenzor hibás adata továbbra is hibajelzést ad.
74. A Debug build 118 404 B text, 36 B data és 6 960 B BSS. ARM-emulátoros teszt ellenőrizte a négy jelenlévő és négy hiányzó szenzort, a nyolc bemenetet, a konverziós várakozást, a leolvasási hibát és a szenzor eltűnését. A bekötés és a meglévő szoftveres egyvezetékes időzítés fizikai ellenőrzése hátravan.

## Állítható DS18B20-szenzorszám — 2026-12-11

75. A beállítóoldalon érintéssel 0–8 között léptethető a DS18B20-szenzorok száma. Az alapérték 8, újraindításkor visszaáll. A rendszer az 1. bemenettől folyamatosan, csak a megadott számú szenzort olvassa; nullánál nem indít mérést és törli a DS18B20-hibát.
76. A beállítás módosítása megszakítja a korábbi függő konverzió feldolgozását, törli a kikapcsolt értékeket, és nem nulla értéknél új mérést indít. ARM-emulátoron sikeres a beállítás körbeléptetése és a 0/4 szenzoros működés tesztje. A Debug build 118 708 B text, 36 B data és 6 960 B BSS; a fizikai próba hátravan.

## DS18B20 GPIO-időzítés — 2026-12-11

77. Az 1. és 2. bemenet PB12 és PB13; a projektben nincs másik perifériához rendelve. A korábbi HAL GPIO-konfiguráció futása a lábszámmal nőtt: az ARM-emulátoros mérésben az olvasási résben PB5-nél 497, PB12-nél 651, PB13-nál 673 utasítás telt el a lehúzás és a mintavétel hívása között. Ez időzítési kockázat, és lehetséges magyarázat a hibára, de önmagában nem hardveres bizonyíték.
78. A driver közvetlenül váltja a GPIO irányát, SysTick-alapú késleltetést és az időkritikus részeknél megszakításvédelmet használ. ARM-emuláción PB5/PB8/PB12/PB13 lábakkal, Debug és optimalizált fordítással sikeres a kommunikációs és CRC-teszt; a szimulált idő nem helyettesíti a valós hullámforma mérését.
79. Az első két szenzor megjelenítési helye `(37,444)` és `(120,444)`; a teljes és részleges képernyőfrissítés emulátoros ellenőrzése sikeres. A Debug build 119 032 B text, 36 B data és 6 960 B BSS. A módosított driver és a tényleges impulzusidőzítések fizikai próbája hátravan.
80. A projektgazda visszajelzése szerint a módosított driverrel a szenzorok olvashatók. A tényleges impulzusidőzítések műszeres mérése nem történt meg.

## Kültéri projekt fordítása és debug-előkészítés — 2026-12-11

81. A kültéri projekt CubeIDE Debug buildje sikeres: 7 896 B text, 20 B data és 1 852 B BSS. A firmware a projektgazda által megerősített kültéri eszközre ST-LINK-en felkerült, a visszaellenőrzés sikerült.
82. A VS Code-ban külön beltéri és kültéri build/debug konfiguráció készült. A kültéri eszközön az ST-LINK GDB-szerverrel a `main` töréspont és a forrássoros léptetés sikeres; a projektgazda a VS Code-ból indított fordítást és debugolást is sikeresen kipróbálta. A cél-ST-LINK nincs automatikusan egységhez kötve, ezért csak a kiválasztott eszköz programozója legyen csatlakoztatva.

## Géphelyiségi rádiós mérések

83. A kültéri AM2320 és legfeljebb hat DS18B20 adata külön azonosított, 16 bájtos csomagban jut a beltérire; a nyugtázásig ismétlődik. A négy szivattyúérték és a két felső abszolút különbsége megjelenik. A két Debug build, a csomag-, kijelzés- és rádióállapot-teszt, valamint a beltéri runtime- és DS18B20-regresszió sikeres. A kültéri eszközön az AM2320 és négy DS18B20 érvényes értékét debuggerrel ellenőriztük; az eszköz nyugtára várt, miközben a beltérin még a régi firmware futott. A teljes rádiós adás-vétel és kijelzés két eszközös próbája még hátravan.
84. A projektgazda megerősítette, hogy a két eszköz együtt tökéletesen működik, és a vett adatok megjelennek a kijelzőn.
85. Az órafrissítéssel közös szivattyúmezők frissítési ablaka átnyúlt a statisztikán, ezért a szivattyúmezők külön részleges frissítést kaptak. A tényleges kijelzőablakokat a DEMO, LIVE és OFF statisztikamódban ARM-emuláción ellenőriztük; a projektgazda visszajelzése szerint a javítás hardveren megfelelően működik.

## Kültéri előzmények és statisztikanézetek

86. A kültéri egység a hőcserélő 4 csatornájának napi átlagát és óránkénti checkpointját a Flash utolsó 4 lapján (0x0801E000) tárolja, 31 napos gyűrűben; az időt az LSE/RTC adja. A beltéri rádión (0xD6/0xD7) kéri le a lezárt napokat. Az RTC-t a beltéri csak érvénytelen óra esetén állítja.
87. A beltéri statisztika 4 nézetet tud: külső+belső, gépház+belső, hőcserélő, kombinált. A nézet a KÜLTÉRI BEÁLLÍTÁS oldalon választható. Korlátok: Release-only funkciók, a gépház-statisztika csak RAM-ban él, a nézetválasztás nem perzisztens, 4 hőcserélő-csatorna, a mai nap nem kérhető le.
88. Emulátoros tesztek (kültéri runtime, csomag, kijelzés, graph demo/live/off) és mindkét projekt Debug/Release buildje sikeres. A hardveres rádiós/Flash/RTC próba és a Release FW feltöltése hátravan; a hőszivattyú-hőfokjavaslat későbbre marad.

## Fűtésoptimalizálás

89. Új `heating_optimizer.h` (header-only): órás napló, szintbecslés, defrost-állapotgép, napi javaslat (R01–R06), verziózott CRC-s Flash-blob (0x0801E800, FLASH 122K). Főoldali javaslat-mező és `FUTES >` beállítóoldal (cél, BE/KI, adat törlés kétlépéses). Csak Release.
90. Tesztek: `--heating` (T01–T15 jellegű esetek + tárolás), runtime, csomag, kijelzés, kültéri, graph demo/live/off; a graph-teszt elavult kültéri-oldal lépései frissítve (MENTES-re küld), utasításkorlát 3e9. Debug 123 176 B, Release 105 376 B text. Hardveres próba és a Release FW feltöltése hátravan.
91. Egyértelműbb fűtési feliratok: becsült vízhőmérsékleti szint, beltéri cél, érvényes órák és adatszint. Az aktuális oldal legfeljebb egy órával az utolsó sikeres teljes frissítés után teljesen újrarajzolódik. A graph-teszt ellenőrzi az időzítést, a számláló túlcsordulását, az oldalváltást és a beállítások megőrzését. Hardveres kijelzőpróba hátravan.
92. A fűtési javaslat alapja a kézzel megadott hőszivattyú-beállítás (25–45 °C, alapérték 35 °C), a DS2 mért értéke továbbra is szerepel a tanulásban. Beállításmódosítás után új beállási idő indul; a korábbi Flash-adat migrálható. A főoldal jelzi az utolsó érvényes gépházi csomag RTC szerinti vételi idejét. Az ARM-emulátoros fűtési, kijelző- és csomagteszt, valamint a Debug és Release fordítás sikeres; fizikai hardveres próba hátravan.

## Beltéri korrekció és nagy óra — 2026-12-23

93. A `BELSO HOM. >` oldalon −10,0…+10,0 °C között, 0,1 °C-onként állítható a beltéri AM2320 korrekciója. Visszalépéskor a rendszer a közös, CRC-védett fűtési Flash-adatban menti; a módosítás újraindítja a fűtési tanulást, a beállításokat megtartja. A kijelzés, a LIVE statisztika és a fűtési javaslat a korrigált mérést használja. Az 1-es és 2-es verziójú mentés betölthető; a meglévő statisztika nem íródik át.
94. A kezdőlapi óra érintésére nagy óra és alsó dátum jelenik meg, újabb érintés visszalép. Az óra percenként, a dátum napváltáskor frissül. A fűtési cél felhasználó által megadott 23,0 °C-os alapértéke megmaradt.
95. Sikeres a Release és Debug fordítás, valamint az ARM-emulátoros statisztikai, fűtési, futásidejű és mindhárom statisztikai módot lefedő grafikus teszt. A Debug méretkorlátja miatt a fűtési tárolás és néhány UI-rutin méretre optimalizált; 336 B firmware-hely maradt. A korábbi RTC- és RWX linkerfigyelmeztetések megmaradtak. Kijelzőn, érzékelővel és tényleges Flash-en végzett fizikai próba még szükséges.

## Négyérzékelős leolvasásfelismerés — 2026-12-23

96. A fűtési optimalizáló a helyes DS1–DS4 bekötést használja; a szintbecslés alapja DS4. A négy hőmérséklet különbsége és átlaga alapján, több mérésből, időbeli változásokkal vizsgálja a leolvasást, magyar állapotokat jelenít meg, és a hiányos vagy átmeneti adatot nem használja normál javaslathoz. Az 1–3-as mentések beállításai megmaradnak, a korábbi tanulás törlődik. A kültéri mérés és küldés alapja 1 perc.
97. A beltéri és kültéri Debug/Release fordítás sikeres. ARM-emulátorban sikeres a fűtési, migrációs, beltéri és kültéri futásidejű, rádiócsomag-, DS18B20-, statisztika-, kijelző- és LIVE/DEMO/KI grafikus teszt. Beltéri Release: 108 480 B text, 56 B data; Debug: 124 584 B text, 36 B data, a 122 KiB-os firmware-területből 308 B marad. A korábbi RTC- és RWX figyelmeztetések megmaradtak. A küszöbök kísérletiek; valós mérési sorral és fizikai eszközön ellenőrzés és hangolás szükséges.
98. A README az AI- és emberi közreműködésre bizonytalan, kifejezetten az új alkalmazáskód első megírására vonatkozó becslést és a feladatkörök leírását kapta.

## Adatgyűjtés és megőrzés javítása — 2026-12-25

99. A megadott DS1=31,4, DS2=33,3, DS3=26,8, DS4=31,3 °C minta −2,0 °C-os primer különbségén a korábbi pozitív kezdőfeltétel miatt a fűtési állapot `NINCS ELEG ADAT` maradhatott. Stabil negatív különbségből is indulhat az óragyűjtés; a napi értékelés rendellenes primer viszonynál továbbra sem ad javaslatot. A beltéri korrekció változtatása nem törli a fűtési előzményeket, de új beállási időt indít.
100. A gépházi AM2320 korábban csak RAM-ban őrzött statisztikája Release/LIVE üzemben bekerült a beltéri statisztikai Flash-be. Az 1-es statisztikaformátum a másik lapra migrál, a mentett rekordok megőrzésével; az órás mentés óta el nem mentett, illetve korábban RAM-ból már elveszett adat nem állítható vissza. A hibás, elkötelezett Flash-lapot nem kezeli új üres tárolóként.
101. A kültéri napi DS-átlag 1 perces méréssel is gyűlik; a mai folyó átlag mindkét új Release firmware-rel lekérhető, a korábbi napokat a beltéri a frissebbektől keresi. Sikertelen napzárás esetén nem lép át és nem keveri az új nap mintáit a régibe; a következő mérésnél újrapróbálja. Hibásan olvasható kültéri RTC-nél időszinkron szükséges.
102. Sikeres a két firmware Release/Debug fordítása, továbbá az ARM-emulátoros fűtési, 1440 egyperces négyszenzoros mintát és napzárási hibát vizsgáló kültéri, régi formátumos és megszakított migrációs statisztikai, rádiós, beltéri runtime-, kijelző-, DS18B20- és LIVE/DEMO/KI grafikus teszt. Beltéri Release: 109 076 B text, 56 B data; Debug: 123 272 B text, 36 B data. A korábbi RTC- és RWX fordítási figyelmeztetések megmaradtak. Fizikai mérés, kétpaneles próba és a meglévő Flash-adatok mentése a feltöltés előtt szükséges.

## Primer áramlási irány helyesbítése — 2026-12-25

103. A felhasználó megerősítette: DS2 a hőcserélő primer belépője, DS4 a kilépője. A 96. és 99. pont korábbi fordított feltételezését javítva a primer hőlépcső DS2 − DS4, a meleg/hideg oldali összehasonlítás DS2 − DS1, illetve DS4 − DS3. A leolvasásfelismerés is a helyes előjellel működik. A DS4-alapú tanulás megtartásával a főoldali szint neve `PR.KILEPO`; a 4-es fűtési mentésből az 5-ös megőrzi a tanulást és naplót, a régi javaslatot érvényteleníti.
104. ARM-emulátorban sikeres a fűtési és kijelzőteszt, köztük a megadott hőfokokkal történő óragyűjtés és javaslat, a leolvasási előjelváltás, valamint a 4-es mentés megőrzéses betöltése. A beltéri Release és Debug fordítás sikeres: 109 088 B text + 56 B data, illetve 123 296 B text + 36 B data; a korábbi RTC- és RWX figyelmeztetések megmaradtak. Fizikai készüléken és tényleges leolvasási mérési sorral ellenőrizni kell.
