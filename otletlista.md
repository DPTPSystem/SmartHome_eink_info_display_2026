# Ötletek listája

## 1. Fűtés teljesítmény optimalizáció

Optimálizáló, előrejelző előremenő vízhőfok algoritmus, amely 3-6 adatból határozná meg az optimális fűtési teljesítményt, 
amely egyben az előre menő víz hőfoka. 

1. előremenő víz hőfoka
2. visszatérő víz hőfoka
3. padló átlag hőmérésglete
4. ház átlag hőmérséklete
5. külső hőmérségklet
6. esetleg figyelembe lehetne venni a hőcserélő optimális működését is, amely adat a bemeneti és kimeneti hőfok külömbsége

Az adatok számolásához minimum 1 napi adatállomány szükséges, amely minimum 1 órás felbontásban tárolódik. 
Továbbá szükséges lehet 1 heti és 1 havi adattárolás, amely a finomhangolás érdekében elengedhetettlen.
Ha megoldható későbbiekben érdemes lenne 1 fűtési szezont folyamatosan tárolni, 
így a következő szezonnál már az előzőekben elmentett adatok lennének a kiindulú adatok. 

## 2. Vett adatok alapján készítsünk egy látványos hőmérsékleti és páratartalom pont vagy oszlopdiagrammot
7 napos mentett adatok egy megadott területen alkotnak egy pont vagy vonal, oszlopdiagrammot, hőmérséklet és pára tartalom adatait felhasználval.
Az adatokat flash memória utolsó lapjára mentenénk és azt módosítgatnánk úgy, hogy minden megkezdett következő hét sorban felülírná az alőző heti mentett adatot.
Később ezt meg lehetne nagyobb memória területen is csinálni, úgy akkor lehetne 1 hónapot vagy akárt egy teljes évet menteni.
Az adatok, amelyeket gyűjtenénk:

**uint8_t LastWeekData[7][9] = {0};**

0. {27, 8, 5, 62, 56, 23, 21, 56, 53}
1. Dátum, nap (pl.: 1-31)
2. legmagasabb külső napi hőmérséklet
3. legalacsonyabb külső napi hőmérséklet
4. legmagasabb külső napi páratartalom
5. legalacsonyabb külső napi páratartalom
6. legmagasabb belső napi hőmérséklet
7. legalacsonyabb belső napi hőmérséklet
8. legmagasabb belső napi páratartalom
9. legalacsonyabb belső napi páratartalom

Az adatokat már kedvünk szerint lehet majd manipulálni, átlagolni pl.: átlag heti adatok megjelenítése...stb

## 3. Beltéri egységről konfigurálható kültéri egység.
Néha szükséges lehet a kültéri egységen paramétereket állítani, erre érdemes lenne kialakítani egy a beltéri egységnél már használt beállítási módot.
Állítható paraméterek, amelyek fontosabbak lehetnek:

Kültéri egység most 1 percenként küldi az adatokat. Hogy ne keljen mindig FW írni, ha változás van, kellene egy paraméter beállító parancs struktúrát felépíteni. Több parancs is lenne. 
1. mennyi percenként küldje az adatokat (alaphelyzet 15 perc)
2. Hány szenzor adatát küldje fel a kültéri egység (alap értelmezetten 4, de a hardver jelenleg 6ot tud )
3. Kültéri egység a flash memóra utolsó lapjára vagy lapjaira, függően mennyi területre van szükség menthetné a hőcserélő 4 adatát, ezt majd beltéri kérésére szintén beküldi és beltéri feldolgozza. Minimum 1 hónapot kellene menteni, ha kell használható az RTC mert rendelkezésre áll, időnél figyelj a belső órajelre, mert a beltérinél is volt egy kis hiba emiatt. Használd a már elkészített beltéri kódját, nem kell feltalálni újra semmit. Mentés itt is mint a beltérinél, áraszünet esetére óránként, de amúgy napi egy átlag mindegyikre, mivel vannak olyan esetek, amikor a hőszivattyúnak le kell olvasztania, ilyenkor a hőmérséklet leesik. Ha megtelt az egy hónap, akkor felülírható az elejétől, pont mint a beltérinél.

Utóbbi esetben a statisztikát úgy kellene módosítani, hogy választható legyen, hogy mely adatot akarjuk látni. Ezt a beállításoknál lehessen állítani. 
a, belső és külső adatok, ez van most
b, belső és gépház adatát (hőfok és pára)
c, hőcserélő 4 adatát (1, 2, 3, 4 DS18B20)
d, ha marad még annyi memóriánk, akkor lehetne egy kombinált megjelenítés vagy is belső hőmérséklet, páratartalom kombinálva valahogy a hőcserélő 4 adatával. Itt érdekes lehet az, hogy a kettes és négyes szenzor a hőszivattyú be és visszatérő hőfokát, az 1-es és 3-as szenzor a ház be és visszatérő víz hőmérsékletét mutatja.

Hogy miért kell:
A ház hőmérsékleti tényezője a hőszívattyú előremenő hőjéből és hőcserélőn okozott veszteség folyamatos monitorozása miatt szükséges. Optimális fűtés meghatározása céljából ezen adatokat jó lenne egyben látni, hogy miképpen alakulnak mondjuk hőszivattyú álltal előálított magasabb és alacsonyabb előremenő vízhőfok változtatása kapcsán. 

## 4. Hőszivattyú hőfok javaslat
Ha marad flash lehetne egy optimailizációs javaslatot kalkulálni, hogy mekkora előremenő hőt állítsak be a hőszivatyúnak, egy erre alkalmas algoritmus alapján, amely a rendelkezésre álló adatokat dolgozza fel, ami jobb hatásfokot eredményezne. Ezt ki lehetne íratni az üresen hagyott részen a 10, 278 és maximum 390, 385, x, y helyre. 
Az algoritmus dolgozhatna a belső és külső hőmérséklet és az 1-es és 2-es illetve a 3-as hőcserélőn mért adatokkal. A külső hőmérséklet lehetne állítható, mivel nem feltétlen lesz olyan adat vagy nem mindig kell. Az állítást a beállítások felületen lehetne elvégezni, hogy kalkulájon e a kültéri szenzorral vagy sem. 
**Javítási ötlet**
1. A hőszivattyú előremenő beállított hőmérséklete és a valós a 2. szenzor álltal a hőcserélőnél mért érték közt változó, de ~2fok körüli külömbség (veszteség) jenetkezik ezért a programon belül kell egy állítható paraméter a hőszivattyún beállított hőmérsékletének. Ezt is figyelembe kell vennie az algoritmusnak, mint referencia érték.
2. Ki kell írni a képernyőre az utolsó gépházi adat frissitésének idejét. 421, 241 poziciótol ki lehetne írni, 16-os font mérettel. 