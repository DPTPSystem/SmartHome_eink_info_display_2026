# Copilot-használat és költség-munkanapló

## Kiegészítés: december 14-i későbbi használat

Második, rögzített pillanatkép: **2026. december 14. 13:04:38 UTC–18:16:48,799 UTC**; az utolsó határ nem része az időszaknak. Ez magyar idő szerint 14:04:38–19:16:48,799. A lentebbi eredeti táblázatok az első pillanatképet őrzik; ezt a kiegészítést hozzájuk kell adni, nem helyettesíti őket. Az első pillanatkép utolsó hívása és az új időszak kezdete között a helyi adatbázisban nem volt további esemény.

Az új időszakban a helyi események szerint **109 hívás** szerepel, mind `gpt-6.1-terra` azonosítóval: **11 063 975 bemeneti**, **61 387 kimeneti**, ezen belül **10 444 811 cache-olvasási** és **618 765 cache-írási** token. A bemeneti összeg már tartalmazza a cache-kategóriákat. A helyi elszámolási érték **112,212 kredit**, tájékoztatóan **1,1221 USD**.

| Későbbi munka a beszélgetés fordulói szerint | Modellhívás | Helyi kredit | Tájékoztató USD |
|---|---:|---:|---:|
| Használatelemzés folytatása és magyar költségnapló | 22 | 53,888 | 0,5389 |
| Költségkerettel és üzenetek elszámolásával kapcsolatos két válasz | 2 | 2,369 | 0,0237 |
| Fűtési beállítás és gépházi vételi idő: megvalósítás, egyeztetés és tesztek | 67 | 40,075 | 0,4007 |
| Az előző módosítás commitja és pusholása | 5 | 2,021 | 0,0202 |
| **Jelen munka:** memóriatérkép, költségnapló és commit előkészítése, csak a pillanatképig | 13 | 13,859 | 0,1386 |
| **Összesen** | **109** | **112,212** | **1,1221** |

A fűtési feladat 67 hívásából 30 a vételi időn dolgozó külön ügynökhöz tartozik, helyi értéke **15,570 kredit**; ez már benne van a 40,075 kreditben. Ebben a helyi eseménynaplóban az ügynök modellazonosítója is `gpt-6.1-terra`, nem igazolható külön olcsóbb modell használata. Egy forduló költsége tartalmazza az adott válaszhoz tartozó járulékos munkát is, nem kizárólag a rövid címben szereplő műveletet.

Az első pillanatkép kerekített értékeivel összeadva a **december 14-i résznap** 131 hívás, kb. **140,670 kredit**; a **december 8–14-i, helyben látható összesítés** 1 393 hívás, kb. **1 589,424 kredit**. A kerekítés az utolsó tizedesre hatással lehet. Ez változatlanul **nem teljes fiókszintű számla**, és nem azonos a fennmaradó vagy ténylegesen kifizetett kerettel.

**A jelen munkára megadott 13,859 kredit nem végleges:** a pillanatkép utáni naplóírás, ellenőrzés, commit és válasz hívásai itt még nem szerepelhetnek. A teljes végső költség és a keret betartása ebből nem állapítható meg; a végleges összeget a GitHub AI usage oldalán kell ellenőrizni.

## A kimutatás határai

Az alábbi eredeti táblázatok időszaka: **2026. december 8. 00:00 UTC – december 14. 13:04:38 UTC**, utóbbi időpontot nem beleértve. Ez december 14-én 14:04:38 magyarországi időnek felel meg. Az utolsó, ebbe a pillanatképbe bekerült helyi hívás 10:34:08 UTC-kor történt. A későbbi munkát a fenti kiegészítés mutatja.

Az adatok a Copilot helyben elérhető munkamenet-történetéből származnak: **12 beszélgetés 1 284 modellhívása**. Az egyik beszélgetés egy külön CubeMX-projekthez kapcsolódik, és az előző, angol összesítéshez hasonlóan itt is szerepel. Ez nem igazoltan teljes, fiókszintű kimutatás: más eszközökön, felületeken vagy hiányzó előzményekben további használat lehet.

**A modellhívás nem azonos a felhasználói kérdéssel.** Egy kérdés feldolgozása közben a modell többször is meghívható, és egy beszélgetés több feladatot is tartalmazhat.

### A költségértékek értelmezése

A helyi események `total_nano_aiu` mezőjét összegeztem. A Copilot SDK dokumentációjának példája 1 milliárd nano-AIU-val számol AI-kreditenként; a GitHub tájékoztatása szerint 1 AI-kredit elszámolási értéke 0,01 USD. A táblázatokban tehát:

`becsült kredit = összesített nano-AIU / 1 000 000 000`

`tájékoztató USD-érték = becsült kredit × 0,01`

Az SDK külön felhívja a figyelmet arra, hogy ezt az átváltást a számlázási adatokkal ellenőrizni kell. Az összegek ezért **helyi eseményekből számolt tájékoztató elszámolási értékek**, nem igazolt számlatételek, nem feltétlenül ténylegesen fizetett összegek, és nem a közvetlen OpenAI- vagy Anthropic-számla összegei. A csomagba foglalt keret, kedvezmények és az esetleges többletdíj tényleges elszámolása a GitHub-jelentésből állapítható meg. A kerekítés miatt a kijelzett részösszegek pár utolsó tizedesben eltérhetnek az összegtől.

## Összesítés modellek szerint

| Helyben rögzített modellazonosító | Hívás | Bemeneti token | Kimeneti token | Cache-olvasás | Cache-írás | Helyi kreditérték | Tájékoztató USD |
|---|---:|---:|---:|---:|---:|---:|---:|
| `claude-haiku-4.5` | 179 | 9 710 844 | 126 556 | 9 115 743 | 593 998 | 228,795 | 2,2880 |
| `claude-sonnet-5.5` | 211 | 20 857 895 | 263 907 | 19 616 227 | 1 241 206 | 539,324 | 5,3932 |
| `gpt-6-luna` | 133 | 7 757 863 | 111 796 | 6 928 696 | 828 768 | 16,861 | 0,1686 |
| `gpt-6.1-terra` | 759 | 96 768 221 | 435 796 | 94 377 745 | 2 387 839 | 691,971 | 6,9197 |
| `mai-code-2-flash` | 2 | 45 106 | 429 | 23 552 | 0 | 0,261 | 0,0026 |
| **Összesen** | **1 284** | **135 139 929** | **938 484** | **130 061 963** | **5 051 811** | **1 477,212** | **14,7721** |

A helyi **bemeneti összesítés tartalmazza a cache-olvasás és cache-írás értékeit**; ezeket nem szabad még egyszer hozzáadni. A helyi mintában `gpt-5.3-codex` hívás nem szerepel, de ebből nem következik, hogy a teljes GitHub-fiókban sem volt ilyen.

### Gondolkodási tokenek

| Modell | Rögzített gondolkodási token | Ezt a mezőt tartalmazó hívások |
|---|---:|---:|
| Haiku 4.5 | 4 454 | 86 / 179 |
| Sonnet 5.5 | 84 769 | 208 / 211 |
| GPT-6 Luna | 75 996 | 133 / 133 |
| GPT-6.1 Terra | 144 990 | 754 / 759 |
| MAI Code 2 Flash | 133 | 2 / 2 |

A hiányzó mező nem feltétlenül nulla. A gondolkodási tokeneket nem szabad automatikusan a kimenethez adni: az OpenAI szerint ezek a kimeneti tokenhasználat részei.

## Napi összesítés

A dátumok UTC szerint értendők; a magyarországi napváltás télen ettől egy órával eltér.

| UTC-nap | Hívás | Bemeneti token | Kimeneti token | Helyi kreditérték | Tájékoztató USD |
|---|---:|---:|---:|---:|---:|
| December 8. | 145 | 12 708 968 | 96 218 | 93,023 | 0,9302 |
| December 9. | 355 | 21 402 977 | 231 581 | 347,407 | 3,4741 |
| December 10. | 308 | 40 194 820 | 223 483 | 283,291 | 2,8329 |
| December 11. | 227 | 30 903 027 | 97 618 | 200,083 | 2,0008 |
| December 12. | 129 | 18 290 712 | 158 474 | 272,000 | 2,7200 |
| December 13. | 98 | 9 336 982 | 121 248 | 252,950 | 2,5295 |
| December 14., résznap | 22 | 2 302 443 | 9 862 | 28,458 | 0,2846 |

## Költség-munkanapló feladatok szerint

A következő első táblázat 11 rövidebb beszélgetés teljes, az időablakba eső hívásait sorolja fel. A feladatnevek a beszélgetések témáját foglalják össze; egy beszélgetésen belül további kérdések és feladatok is lehettek. A költség **nem bizonyítottan kizárólag** a rövid címben szereplő művelethez tartozik.

| Beszélgetés témája | Helyben használt modell(ek) | Hívás | Helyi kreditérték | Tájékoztató USD |
|---|---|---:|---:|---:|
| Háttérkép-korlátok és kijelző | MAI Code 2 Flash, GPT-6 Luna | 36 | 7,021 | 0,0702 |
| Eltűnt nRF-init és GT911 a kód átszervezése után | GPT-6 Luna, Claude Sonnet 5.5 | 11 | 11,281 | 0,1128 |
| `NRF24_Init` hivatkozás vizsgálata | Claude Haiku 4.5 | 5 | 5,644 | 0,0564 |
| nRF-regiszter és rádiócsatorna vizsgálata | GPT-6 Luna, GPT-6.1 Terra | 93 | 69,076 | 0,6908 |
| Debug-időtúllépés | Claude Sonnet 5.5 | 37 | 72,535 | 0,7254 |
| Régebbi nRF-projekt összehasonlítása | Claude Haiku 4.5 | 43 | 49,788 | 0,4979 |
| Beragadt CubeMX és kapcsolódó feladatok | GPT-6 Luna, GPT-6.1 Terra | 55 | 21,034 | 0,2103 |
| Padlófűtés-projekt önálló fordítása és futtatása | Claude Haiku 4.5 | 55 | 66,669 | 0,6667 |
| Padlófűtés-projekt fordítási problémája | GPT-6 Luna | 34 | 5,128 | 0,0513 |
| Külön CubeMX-projekt beállítása | Claude Haiku 4.5 | 76 | 106,693 | 1,0669 |
| Aktuális Git-ág és kapcsolódó kérdések | GPT-6 Luna | 16 | 0,863 | 0,0086 |

### Hosszabb SmartHome-beszélgetés részletezése

A fő, nRF-fel indult beszélgetés **823 hívásának** helyi értéke összesen **1 061,478 kredit**, tájékoztatóan **10,6148 USD**. Ezt a beszélgetést az egymást követő felhasználói fordulók témái alapján csoportosítottam. Ez munkanapló-szintű hozzárendelés: az egyes válaszokban elvégzett kapcsolódó, későbbi vagy járulékos munka szintén az adott csoportban szerepel.

| Feladatcsoport | Modell | Hívás | Helyi kreditérték | Tájékoztató USD |
|---|---|---:|---:|---:|
| nRF-küldés, fogadás, nyugta és kódrendezés | GPT-6.1 Terra | 39 | 24,696 | 0,2470 |
| Háttérkép-konvertálás, pozíciók és hibajelzés | GPT-6.1 Terra | 83 | 84,784 | 0,8478 |
| Flash, statisztika, diagram és beállítási felület | GPT-6.1 Terra | 225 | 198,508 | 1,9851 |
| DS18B20-integráció és hibakeresés | GPT-6.1 Terra | 101 | 93,629 | 0,9363 |
| Kültéri egység, rádiós összehangolás és javítások | GPT-6.1 Terra | 126 | 106,455 | 1,0645 |
| Kültéri beállítások, adattörténet és kapcsolódó funkciók | GPT-6.1 Terra | 56 | 68,775 | 0,6877 |
| Kültéri beállítások, adattörténet és kapcsolódó funkciók | Claude Sonnet 5.5 | 96 | 260,678 | 2,6068 |
| Fűtésoptimalizálás: tervezés és megvalósítás | Claude Sonnet 5.5 | 75 | 195,497 | 1,9550 |
| Fűtési feliratok és óránkénti teljes kijelzőfrissítés | GPT-6.1 Terra | 22 | 28,458 | 0,2846 |

**A fenti kilenc sor a 823 hívás részletezése; nem szabad a 1 284 hívásos végösszeghez újra hozzáadni.** A csoportosítás a felhasználói fordulóhoz rendelt modellhívásokat használja. Az események és fordulók helyi kapcsolata rendelkezésre áll, de önmagában nem igazolja a teljes számlázott használatot.

## Modellazonosítók, Fusion és elszámolás

- A táblázatok a Copilot által rögzített modellazonosítókat mutatják. Nem igazolják a modellszolgáltató által használt pontos történeti snapshotot.
- A közvetlen API-ban a releváns azonosítók például `gpt-6.1-terra`, `gpt-6-luna`, `claude-sonnet-5-5` és `claude-haiku-4-5`. A Haiku alias a szolgáltató leírása szerint egy konkrét snapshotra mutat.
- A GitHub szerint a Fusion Standard egy feladathoz egy modellt választ, de a választás a beszélgetés során változhat. A High és Max több modellt is használhat. A válasz alatti Fusion-erőfeszítési szint fölé húzva az e válasznál használt modellek megtekinthetők. A helyben megjelenő MAI-hívásról önmagában nem bizonyítható, hogy a Fusion irányította oda.
- Az aktuális használatalapú rendszerben a modell és a tokenkategória egységára határozza meg a kreditfogyasztást; **nincs általános, fix modellenkénti kérdésszorzó**. A régi, kérdésalapú éves csomagok mások: a GitHub ott Haiku 4.5-re 0,33×, GPT-5.3-Codexre 6× szorzót közöl. Ez a régi szorzó nem azonos a tokenalapú árazással.
- A GitHub szerint fizetős csomagokon 2026. december 31-ig a Fusion modellköltségére 30% kedvezmény jár. A helyi adatok alapján nem igazolható, hogy a felhasználó mely csomagot használta, illetve ez a kedvezmény minden egyes történeti hívásra érvényesült-e.

## Közvetlen API és Cline: szemléltető újraárazás

Az előző helyi tokenek **változatlan mennyiségét és cache-megoszlását feltételezve**, standard rövid kontextusú árazással, a rögzített összes munkát egyetlen modellre átárazva:

| Feltételezett egyetlen közvetlen API-modell | Számított szemléltető érték |
|---|---:|
| GPT-6.1 Terra | 17,54 USD |
| Claude Sonnet 5.5 | 35,07 USD |

Számítási alap: 26 155 nem cache-elt bemeneti, 130 061 963 cache-olvasási, 5 051 811 cache-írási és 938 484 kimeneti token. Az OpenAI példánál 30 perces, az Anthropic példánál 5 perces cache-írási árat használtam. A helyi hívások legnagyobb rögzített bemenete 228 232 token volt, tehát a GPT-6.1 Terra 272 ezres rövidkontextus-határa alatt maradt.

Ezek **nem mért Cline-költségek** és nem bizonyítják, hogy ugyanaz a fejlesztési eredmény ennyibe kerülne: más tokenizáló, promptok, eszközhívások, kimeneti hossz, kontextuskezelés, cache és modellminőség más fogyasztást eredményezhet. A hiányzó fiókszintű használat sincs bennük. A tényleges összevetéshez a GitHub-jelentés és egy azonos feladatokra lefuttatott, mért Cline-próba szükséges.

## A teljesebb fiókszintű adatok lekérése

1. Nyisd meg a [GitHub számlázási beállításait](https://github.com/settings/billing), majd az **AI usage** oldalt.
2. Válaszd a **Get usage report** lehetőséget, add meg a december 8–14. közötti időszakot, majd az **Email me the report** parancsot.
3. Az AI usage jelentés UTC-naponként és modellenként tartalmazza az `input`, `output`, `cache_read`, `cache_write`, mennyiség, bruttó összeg, kedvezmény és nettó összeg mezőket. A jelentés legfeljebb 31 napot fedhet le.
4. A GitHub AI-kredit REST-végpontjai 2026. december 1-jétől modellenkénti tokenszámokat is adnak. A számlázási riport dokumentált mezői között nincs külön gondolkodási token- vagy felhasználói kérdésszám. Egyes SDK-munkamenetekben ezek részben rendelkezésre állhatnak.

Szervezeti vagy vállalati Copilot-csomagnál a jogosultság és a hozzáférhető bontás eltérhet; a fiók tulajdonosa vagy számlázási felelőse tudhat részletes riportot kérni. Az ide bemásolt vagy átadott riportból érdemes előbb eltávolítani a nem szükséges személyes és számlázási adatokat.

## Nyers beszélgetésnapló

A 12 helyben látható beszélgetés nem bizonyítja, hogy az összes, hét nap alatt feltett kérdés és minden teljes válasz rendelkezésre áll. A kérésnek megfelelően ezért **nem készült nyers kérdés–válasz napló**.

## Források

- [GitHub: modellek és tokenárak](https://docs.github.com/en/copilot/reference/copilot-billing/models-and-pricing)
- [GitHub: Fusion működése és kedvezménye](https://docs.github.com/en/copilot/concepts/models/copilot-fusion)
- [GitHub: használati jelentések mezői](https://docs.github.com/en/billing/reference/billing-reports)
- [GitHub: AI-használat megfigyelése](https://docs.github.com/en/copilot/how-tos/manage-and-track-spending/monitor-ai-usage)
- [GitHub: SDK-használati és számlázási adatok](https://docs.github.com/en/copilot/how-tos/copilot-sdk/features/usage-and-billing)
- [GitHub: régi éves csomagok szorzói](https://docs.github.com/en/copilot/reference/copilot-billing/request-based-billing-legacy/model-multipliers-for-annual-plans)
- [OpenAI: API-árak](https://developers.openai.com/api/docs/pricing)
- [OpenAI: gondolkodási tokenek](https://help.openai.com/en/articles/4936856-understanding-and-counting-tokens)
- [Anthropic: API-árak](https://platform.claude.com/docs/en/about-claude/pricing)
- [Anthropic: Claude Sonnet 5.5 modellazonosító](https://platform.claude.com/docs/en/models/sonnet-5-5/overview)
- [Anthropic: Claude Haiku 4.5 modellazonosító](https://platform.claude.com/docs/en/models/haiku-4-5/overview)
