# Copilot feladat – Adaptív fűtésoptimalizáló algoritmus fejlesztése

## 1. A fejlesztés célja

Készíts egy gyártófüggetlen, adaptív fűtésoptimalizáló algoritmust, amely a rendelkezésre álló hőmérséklet-érzékelők adataiból elemzi a fűtési rendszer és az épület viselkedését, majd javaslatot tesz a hőszivattyú optimális előremenő vízhőmérsékletére.

A fő cél a lehető legalacsonyabb előremenő hőmérséklet megtalálása úgy, hogy a beltéri komfort biztosított maradjon.

**Fontos működési korlátozás:** az algoritmus kizárólag javaslatot készít. Nem vezérelheti közvetlenül a hőszivattyút, nem módosíthatja annak beállításait. A felhasználó kézzel hajtja végre az ajánlott módosítást.

Az algoritmus legyen általánosan használható különböző gyártók hőszivattyús rendszereinél. Ne építs be Gree-specifikus kommunikációt vagy működési feltételezéseket.

## 2. Fejlesztési környezet és korlátozások

- Mikrokontroller: STM32F072CB.
- Programozási nyelv: C.
- Hardverkezelés: STM32 HAL.
- A modul a már létező firmware része lesz.
- A szenzoradatok már rendelkezésre állnak a firmware-ben.
- Ne készíts új szenzorillesztő réteget.
- Ne módosítsd szükségtelenül a meglévő perifériakezelést és a már működő funkciókat.
- Ne használj dinamikus memóriafoglalást.
- Kerüld a nagy számításigényű algoritmusokat és az összetett matematikai műveleteket.
- Lehetőleg egész számú vagy fixpontos számításokat használj.
- Ne használj lebegőpontos számításokat, ha azok egyszerű egész számú műveletekkel kiválthatók.
- A modul legyen determinisztikus, kis memóriaigényű és hosszú távon stabil.
- Ne használj MPC-t, neurális hálózatot vagy más, ehhez a mikrokontrollerhez szükségtelenül erőforrás-igényes megoldást.

## 3. Első lépés: a meglévő projekt vizsgálata

A fejlesztés megkezdése előtt vizsgáld meg a teljes projekt releváns részeit.

Azonosítsd:

1. A firmware felépítését és moduláris szerkezetét.
2. A szenzoradatok tárolási helyét és változóit.
3. A hőmérséklet-adatok mértékegységét és felbontását.
4. A fő ciklus és az időzítési mechanizmus működését.
5. A meglévő adattárolási lehetőségeket.
6. A felhasználói visszajelzések és javaslatok megjelenítésére alkalmas meglévő felületet vagy kommunikációs csatornát.

A meglévő struktúrához igazodj. Ne hozz létre párhuzamos szenzorkezelést vagy időzítési rendszert.

Ha valamelyik szükséges funkció már létezik, használd azt.

A fejlesztés során ne írj át működő, a feladathoz nem kapcsolódó kódot.

## 4. Rendelkezésre álló érzékelők

Az első verzió kizárólag az alábbi öt hőmérséklet-adatot használhatja.

### Négy DS18B20 érzékelő a gépházban

- DS1: hőcserélő szekunder belépő, a ház felé menő előremenő.
- DS2: hőcserélő primer belépő, a hőszivattyú/buffer felől érkező víz. Ez a tényleges hőszivattyú-előremenő hőmérséklet mérési pontja.
- DS3: hőcserélő szekunder kilépő, a házból visszatérő víz.
- DS4: hőcserélő primer kilépő.

A DS2 értéke normál fűtési üzemben a hőszivattyú beállított előremenő célértékét tükrözi. Leolvasztáskor ettől jelentősen eltérhet.

A következő különbségeket számítsd ki:

- Primer hőlépcső: DS2 − DS4.
- Szekunder hőlépcső: DS1 − DS3.
- Meleg oldali hőmérséklet-különbség: DS2 − DS1.
- Hideg oldali hőmérséklet-különbség: DS4 − DS3.

Ezekből a hőcserélő működésének és a hőátadás változásának tendenciáit kell vizsgálni.

Fontos: térfogatáram- vagy tömegáram-mérés hiányában ezekből az adatokból ne számíts valós hőteljesítményt vagy COP-értéket.

### Egy AM2320 érzékelő

- Beltéri levegő hőmérsékletét méri.
- A nappali-konyha közös helyiségében található.
- A helyiség hőmérsékletét az épület reprezentatív beltéri hőmérsékleteként használhatod.

### Későbbi bővíthetőség

A későbbiekben további nyolc DS18B20 érzékelő és kültéri hőmérsékleti adat is rendelkezésre áll majd.

Ezek jelenleg nem használhatók az algoritmusban.

A modul felépítése azonban tegye lehetővé, hogy később további érzékelőket és adatforrásokat lehessen hozzáadni anélkül, hogy az algoritmust alapjaiban át kellene írni.

## 5. Optimalizációs alapbeállítások

Az alábbi paramétereket kezeld módosítható konfigurációként:

- Alapértelmezett beltéri célhőmérséklet: 22 °C.
- A célhőmérséklet legyen felhasználó által módosítható.
- Komforttartomány: a beállított célérték ±1 °C.
- Ajánlható előremenő hőmérséklet minimuma: 25 °C.
- Ajánlható előremenő hőmérséklet maximuma: 45 °C.
- Az ajánlás egész Celsius-fokos érték legyen.
- A javaslatok gyakorisága legfeljebb napi egy alkalom legyen, és csak akkor jelenjen meg új javaslat, ha azt a rendelkezésre álló adatok indokolják.

A rendszer jelenlegi előremenő célértékét ne külön felhasználói paraméterként kérd be: normál működésben a DS2 mérési értékéből következtess rá.

## 6. Az algoritmus működési elve

Egyszerű, szabályalapú, adaptív algoritmust készíts.

Az algoritmus ne pillanatnyi mérési értékekből hozzon döntést, hanem hosszabb időszakok tendenciáit vizsgálja.

A következő működési lépéseket valósítsd meg.

### 6.1. Adatgyűjtés és szűrés

- A rendelkezésre álló öt hőmérséklet-adatot rendszeresen dolgozd fel.
- Használj egyszerű mozgóátlagos vagy más kis erőforrás-igényű szűrést.
- A pillanatnyi mérési zajokat és rövid idejű hőmérséklet-ingadozásokat szűrd ki.
- A hosszabb távú trendek megőrzése legyen fontosabb, mint a gyors reakció.
- Kezeld a hibás, hiányzó, irreális vagy elavult mérési adatokat.
- Szenzorhiba esetén ne hozz létre megbízhatatlan optimalizációs javaslatot.

### 6.2. Beltéri hőmérséklet és trendbecslés

Vizsgáld:

- Az aktuális szűrt beltéri hőmérsékletet.
- A célhőmérséklettől való eltérést.
- A beltéri hőmérséklet hosszabb távú emelkedését vagy csökkenését.
- A hőmérséklet változási sebességét.
- A komforttartományban töltött időt.

A trendbecsléshez használj legalább két különböző időablakot vagy más, hasonlóan egyszerű megoldást.

A ház és a padlófűtés jelentős hőtehetetlensége miatt a rövid idejű változásokat ne tekintsd valódi trendnek.

### 6.3. Hőcserélő működésének elemzése

A négy DS18B20 adataiból folyamatosan elemezd:

- A primer és szekunder hőlépcsőt.
- A meleg és hideg oldali hőmérséklet-különbséget.
- A hőmérséklet-különbségek időbeli változását.
- A hőcserélő működésének stabilitását.

A cél annak felismerése, hogy a beltéri hőmérséklet változását valóban a ház hőigénye okozza-e, vagy a hőcserélő/primer oldal működésében történt változás.

A hőcserélő hőmérsékleti adataiból önmagukban ne állapíts meg pontos hatásfokot.

### 6.4. A ház hőtechnikai viselkedésének megtanulása

Az algoritmusnak idővel meg kell tanulnia, hogyan reagál az épület az előremenő hőmérséklet változásaira.

Figyelje meg:

- Milyen előremenő hőmérséklet mellett stabil a beltéri hőmérséklet.
- Milyen előremenő hőmérséklet mellett kezd emelkedni vagy csökkenni a beltéri hőmérséklet.
- Milyen késleltetéssel reagál a ház az előremenő hőmérséklet változására.
- Milyen eredményt hoztak a korábbi beállítások.

A tanulás legyen egyszerű, fokozatos és kis memóriaigényű.

A korábbi mérési eredményeket a rendelkezésre álló adattárolási lehetőségek felhasználásával őrizd meg, amennyiben ez a meglévő firmware struktúrájával megoldható.

A felhasználó kézzel állítja át a hőszivattyút. Az algoritmus a DS2 értékének tartós változásából következtethet a ténylegesen végrehajtott beállításra.

Ne tekints egy rövid idejű DS2-ingadozást új beállításnak.

### 6.5. Optimalizációs döntési logika

Az algoritmus célja a lehető legalacsonyabb előremenő hőmérséklet megtalálása a komforttartomány megtartása mellett.

Alapvető döntési irányok:

- Ha a beltéri hőmérséklet tartósan a cél alatt van, és a trend csökkenő, vizsgáld az előremenő emelésének szükségességét.
- Ha a beltéri hőmérséklet stabil a komforttartományban, ne módosíts szükségtelenül.
- Ha a beltéri hőmérséklet tartósan a cél felett van, és emelkedő tendenciát mutat, vizsgáld az előremenő csökkentésének lehetőségét.
- Ha a beltéri hőmérséklet a komforttartományon belül van, ne reagálj túl a kisebb eltérésekre.
- Ha a hőcserélő működésében rendellenesség vagy jelentős változás észlelhető, ezt vedd figyelembe a döntésben.
- Ha a rendelkezésre álló adatok ellentmondásosak vagy nem megbízhatóak, inkább ne adj új javaslatot.

A döntési logika használjon hiszterézist és megfelelő várakozási időket, hogy ne alakuljon ki folyamatos fel-le állítgatás.

Az algoritmus ne csak az aktuális hőmérsékletet vizsgálja, hanem vegye figyelembe a korábbi beállításokat és azok eredményeit is.

A kezdeti tanulási időszakban legyen konzervatív. Kevés adatból ne készíts magabiztos optimalizációs javaslatot.

## 7. Defrost felismerése és kizárása

A rendszer jelenleg nem rendelkezik közvetlen defrost státuszjellel.

Ezért a négy DS18B20 mérési adatából kell felismerni a leolvasztásra jellemző hőmérsékleti mintázatokat.

A felismerés során vizsgáld például:

- A primer oldali hőmérsékletek gyors változását.
- A primer és szekunder oldal közötti hőmérséklet-különbségek hirtelen megváltozását.
- A normál fűtési működéstől eltérő hőmérsékleti viselkedést.
- A normál működéshez történő visszatérés folyamatát.

A defrosttal érintett időszakot és az azt követő átmeneti időszakot zárd ki az optimalizációból és a tanulásból.

Defrost alatt vagy közvetlenül utána tilos kizárólag a hirtelen hőmérséklet-csökkenés miatt előremenő-emelést javasolni.

A felismerés legyen óvatos: bizonytalan esetben inkább minősítsd az adott időszakot optimalizációra alkalmatlannak.

## 8. Időzítés és javaslatkészítés

Különítsd el az adatfeldolgozást és az optimalizációs döntést.

- A szenzoradatok feldolgozása történhet rövid időközönként.
- Az optimalizációs döntés ennél lényegesen ritkábban történjen.
- A döntés alapja hosszabb időszak megbízható adatsora legyen.
- Új javaslat legfeljebb naponta egyszer szülessen.
- Ne készíts automatikusan reggeli és esti javaslatokat.
- Ha nincs elegendő adat vagy nincs indokolt változtatás, ne jelenjen meg új javaslat.

Használd a meglévő firmware időzítési mechanizmusát. Ne vezess be blokkoló várakozásokat vagy olyan ciklust, amely akadályozza a többi firmware-funkció működését.

## 9. Biztonság és hibakezelés

Kezeld különösen:

- Szenzorhibák.
- Érvénytelen vagy hiányzó mérések.
- Elavult adatok.
- Defrost.
- Indítás utáni kezdeti időszak.
- Nem elegendő tanulási adat.
- Hirtelen, nem magyarázható hőmérséklet-változások.
- A hőcserélő szokatlan működése.

Bizonytalan helyzetben ne adj új optimalizációs javaslatot.

A modul semmilyen körülmények között ne módosítsa automatikusan a hőszivattyú beállításait.

## 10. A modul kimenete

Az algoritmus adjon vissza egyértelmű eredményt, amely legalább az alábbi információkat tartalmazza:

- Van-e új javaslat.
- Az ajánlott előremenő hőmérséklet egész Celsius-fokban.
- Az aktuális, mért előremenő hőmérséklet.
- A beltéri hőmérséklet és annak célértéktől való eltérése.
- A beltéri hőmérséklet trendje.
- A döntés megbízhatósága vagy az adatminőség állapota.
- A javaslat rövid indoklása.
- Ha nincs javaslat, annak oka.

A kimenet illeszkedjen a meglévő firmware felépítéséhez és a meglévő felhasználói visszajelzési lehetőségekhez.

## 11. Kódstruktúra és integráció

A fűtésoptimalizáló algoritmust lehetőség szerint önálló, jól elkülönített modulban valósítsd meg.

A modul:

- Ne kezeljen közvetlenül hardverperifériákat.
- A szenzoradatokat a meglévő firmware-ből kapja meg.
- Legyen jól definiált bemeneti és kimeneti adatszerkezete.
- Legyen könnyen tesztelhető.
- Legyen később további szenzorokkal bővíthető.
- Ne függjön közvetlenül a hőszivattyú gyártójától.

A konfigurálható paramétereket különítsd el az algoritmus belső logikájától.

A küszöbértékeket, időablakokat és hiszteréziseket ne szórd szét a kódban: legyenek központilag módosíthatók, és dokumentáld az alkalmazott értékeket.

## 12. Tesztelés

Készíts teszteket vagy tesztelhető szimulációs eseteket legalább az alábbi helyzetekre:

1. Stabil beltéri hőmérséklet a célérték közelében.
2. Tartós beltéri hőmérséklet-csökkenés.
3. Tartós beltéri hőmérséklet-emelkedés.
4. Komforttartományon kívüli beltéri hőmérséklet.
5. Hőcserélő működésének megváltozása.
6. Defrosthoz hasonló hőmérsékleti mintázat.
7. Szenzorhiba vagy hiányzó adat.
8. Kevés rendelkezésre álló tanulási adat.
9. Újraindítás utáni állapot-visszaállítás, amennyiben a tanult adatok tárolása megvalósult.
10. A napi javaslatkészítési korlátozás működése.

Ellenőrizd, hogy az algoritmus nem ad indokolatlanul gyakori vagy egymásnak ellentmondó javaslatokat.

## 13. Fejlesztési és dokumentációs elvárások

A feladat végrehajtásakor:

1. Először elemezd a meglévő projektet.
2. Azonosítsd a szükséges bemeneti adatokat és az integrációs pontokat.
3. Készíts rövid tervet arról, hogyan illeszted be az új modult.
4. Ezután valósítsd meg a modult.
5. Ellenőrizd a fordíthatóságot és az esetleges regressziókat.
6. Dokumentáld a működést, a konfigurációs paramétereket és a döntési logikát.

Ne módosíts a feladathoz nem kapcsolódó meglévő funkciókat.

Ha valamelyik szükséges adat vagy meglévő interfész nem található a projektben, ne találj ki hozzá önkényesen változóneveket vagy hardverkapcsolatokat. Jelezd a hiányt, és a meglévő struktúrához illeszkedő megoldást válassz.

**A végeredmény egy kis erőforrás-igényű, adaptív, hosszú távon tanuló fűtésoptimalizáló modul legyen, amely a meglévő firmware részeként megbízhatóan működik, és a felhasználónak megalapozott javaslatot ad a hőszivattyú előremenő hőmérsékletére.**