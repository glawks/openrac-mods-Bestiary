# Fonti del Bestiario

Il catalogo usa il censimento di 56 voci del rapporto di ricerca fornito con il progetto. I nomi italiani sono etichette redazionali. I nomi propri e i riferimenti alle missioni seguono il gioco dove riscontrabili. I testi delle schede provengono dalle colonne «Testo UI» del rapporto allegato. [Catalogo del gioco del 2002](https://ratchetandclank.fandom.com/wiki/Category:Enemies_in_Ratchet_%26_Clank_(2002_game))

Gli identificatori delle classi provengono dall'SDK, dalle tabelle dei piazzamenti e dai manifest estratti localmente. Il controllo ha coperto i livelli 0–18 di PAL v2.00 e NTSC-U. Un file di modello può essere presente anche se l'attore è generato durante una missione o riutilizzato da una versione dello stesso incontro. Per stabilire il ruolo si consulta anche la funzione di aggiornamento. [Catalogo delle classi RAC1](https://github.com/OpenRAC/OpenRAC/blob/sdk-v1.42.2/sdk/catalogue/rac1/classes.json) · [Lettura dei piazzamenti](https://github.com/OpenRAC/OpenRAC/blob/sdk-v1.42.2/extractor/mobys.py)

## Corrispondenza con il rapporto

| Voce del rapporto | Scheda o comportamento | Classi usate per controllare i ritratti |
|---|---|---|
| Alien snapper | Alien Snapper | 1048 |
| Alien swarmer | Alien Swarmer, chiamato `frog` nelle tabelle | 827 |
| Amoeboid | Amoeboid, tre taglie nella stessa scheda | 572, 865, 866 |
| Anklebiter | Anklebiter, aggiornamento `HovenTrollUpdate` | 238 |
| Axebot | Axebot | 563 |
| Big axebot | Heavy Axebot | 217 |
| Birdbot | Birdbot | 459 |
| Blarg armored transport | Blarg Armed Transport | 1356 |
| Blarg bombthrower | Blarg Bomb Thrower | 333 |
| Blarg commander | Blarg Commander, ritratto dell'ufficiale associato all'elicottero di Hoven | 1371 |
| Blarg destroyer | Blarg Destroyer, scontro col cannone a Batalia | 444 e parti associate |
| Blarg elite commando | Blarg Elite Commando | 638 |
| Blarg generator | Blarg Generator, varianti di pattuglia nella stessa scheda | 455 |
| Blarg gunner | Blarg Gunner, postazione protetta | 36, 29 |
| Blarg heavy interceptor | Blarg Heavy Interceptor | 1417, 8 |
| Blarg heli-commander | Blarg Heli-Commander | 631, 326, 233 |
| Blarg paratrooper | Blarg Paratrooper | 1023 |
| Blarg saucer | Blarg Saucer, varianti di pattuglia nella stessa scheda | 1229, 1319, 1843 |
| Blarg space commando | Blarg Space Commando | 1068, 1262 |
| Blarg space fighter | Blarg Space Fighter | 101, 111 |
| Blarg trooper | Blarg Trooper | 294, 427 |
| Bolt thief | Bolt Thief | 452, 923, 1401 |
| Bomb-o-matic | Bomb-O-Matic | 1041 |
| Cannonball tank | Cannonball Tank | 253 |
| Chomper | Chomper, varianti nella stessa scheda | 193, 1445 |
| Constructo bot | Constructo Bot, il robot da cantiere armato di Aridia | 612 |
| Dark Gadge-Bot | Dark Gadge-Bot, il gruppo ostile di Veldin | 1906 |
| Darter | Darter, funzione di picchiata di Orxon | 1199 |
| Electroid | Electroid, il robot ostile del prologo | 1440 |
| Extermibot | Extermibot | 623 |
| Extermitank | Extermitank | 625 |
| Homing mine | Homing Mine, variante con inseguimento attivo | 1110, 1269 |
| Horned toad | Horned Toad | 749 |
| Machinegun turret | Machine-Gun Turret | 30, 1126 |
| Mine layer | Mine Layer | 578 |
| Minibomber | Minibomber | 31 |
| Peckbot | Peckbot | 577 |
| PlanetBuster Maximus | PlanetBuster Maximus, bersaglio dell'incontro con la torretta | 1274, 1272, 1278 |
| Plasmabot | Plasmabot | 28, 211 |
| Psy-tcopus | Psy-tcopus | 1231 |
| Puffoid | Puffoid | 1246 |
| Robomutt | Robomutt | 573, 574, 1382 |
| Robosquawker | Robosquawker | 63 |
| Rocket tank | Rocket Tank | 1454 |
| Sandshark | Sand Shark | 580 |
| Sandshark nest | Sand Shark Nest | 668 |
| Sawbot | Sawbot | 340 |
| Scoutbot | Scoutbot | 252 |
| Screamer | Screamer | 1196 |
| Seeker | Seeker | 52 |
| Sentry-bot | Sentry-bot | 44 |
| Sharkigator | Sharkigator | 1059, 35 |
| Test dummy | Gadgetron Test Bot, tre configurazioni d'arma in una scheda | 541 |
| Toxic crab | Toxic Crab | 1202 |
| Ultra-Mech Unlimited | Ultra-Mech Unlimited, scontro con Clank gigante | 491 |

Il rapporto annuncia 56 voci. L'elenco nominale nel testo ne enumera 55, tutte riportate nella tabella. Il catalogo aggiunge anche gli incontri di Alien Queen (1051), Snagglebeast (1106), Qwark (388) e Drek (1422), oltre a velivoli di missione, la pianta lanciabombe e le difese mobili. [Riepilogo strategico storico](https://gamefaqs.gamespot.com/ps2/561107-ratchet-and-clank/faqs/20971)

## Riscontri che cambiano la classificazione

- Il Commando di Batalia (1130) è un personaggio di dialogo. Il Blarg Commander della scheda ha un proprio modello che su Hoven viene creato e collegato all'elicottero. [Dialogo del Commando di Batalia](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l08_batalia/commando_deserter_and_effects.c#L1206) · [Meccanica del Blarg Commander](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/shared/blarg_commander.c#L101)
- Il Dark Gadge-Bot ha un aggiornamento ostile a Veldin (1906). I normali Gadget-bot di Clank sono aiutanti. Il nome di classe `gadgebot` è condiviso. [Aggiornamento dell'unità ostile](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l18_veldin2/deplanetizer_and_gadgebots.c#L929)
- Il robot da cantiere di Aridia spara agli intrusi. Il Darter di Orxon ha una logica di picchiata distinta dai rettili volanti di sfondo. Il Test Dummy usa lo stesso identificatore per i tre comportamenti. [Robot da cantiere](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l02_aridia/sand_shark.c#L1392) · [Darter](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l10_orxon/platforms_doors_and_bombthrower.c#L2760) · [Test Dummy](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l16_kalebo3/test_dummies_and_conveyors.c#L1036)
- Nella scheda delle mine contano solo le varianti con inseguimento. Tra le difese mobili del catalogo, il Ragno laser rappresenta il crawler nelle sezioni di raffreddamento. Binari, barriere, treni, mine fisse, bersagli di abilità non aggressivi e veicoli inerti restano elementi dell'ambiente.
- Le schede raggruppano le parti, gli attori e le fasi di ogni scontro. Per Qwark e Drek si usa il modello del pilota (447 e 1249), con lo scafo centrale e il mech come alternative. Per il PlanetBuster e il cacciatorpediniere si usa il modello dello scafo centrale, mentre le parti mobili sono montate dal gioco. [Caccia di Qwark](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l13_gemlik/qwark_starfighter_and_forcefield.c#L585) · [PlanetBuster](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l12_hoven/reservoir_turret_planetbuster.c#L2069) · [Scontro con Drek](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l18_veldin2/drek_boss_fight.c)

## Provenienza dei testi in gioco

La colonna italiana riproduce i testi UI di `deep-research-report.md` parola per parola.
Per PlanetBuster Maximus e Ultra-Mech Unlimited è stata scelta la riga della tabella dei boss.
Le 59 schede corrispondenti hanno una traduzione inglese fedele allo stesso testo.
Per le quattro schede senza testo UI nel rapporto il riquadro resta vuoto.

| ID | Voce del rapporto | Riga del testo UI |
|---|---|---|
| `horned-toad` | Horned toad | 85 |
| `electroid` | Electroid | 81 |
| `birdbot` | Birdbot | 59 |
| `peckbot` | Peckbot | 89 |
| `amoeboid` | Amoeboid | 55 |
| `sand-shark` | Sandshark | 97 |
| `sand-shark-nest` | Sandshark nest | 98 |
| `constructorbot` | Constructo bot | 78 |
| `robot-dog` | Robomutt | 94 |
| `blarg-generator` | Blarg generator | 65 |
| `mine-layer` | Mine layer | 87 |
| `blarg-commander` | Blarg commander | 62 |
| `blarg-gunship` | Blarg heli-commander | 68 |
| `sawbot` | Sawbot | 99 |
| `woodcut-bot` | Axebot | 57 |
| `big-axebot` | Big axebot | 58 |
| `blarg-trooper` | Blarg trooper | 73 |
| `extermibot` | Extermibot | 82 |
| `extermitank` | Extermitank | 83 |
| `sharkigator` | Sharkigator | 104 |
| `alien-snapper` | Alien snapper | 53 |
| `alien-swarmer` | Alien swarmer | 54 |
| `space-commando` | Blarg space commando | 71 |
| `bombomatic` | Bomb-o-matic | 75 |
| `homing-mine` | Homing mine | 84 |
| `machine-turret` | Machinegun turret | 86 |
| `scoutbot` | Scoutbot | 100 |
| `bomb-thrower` | Blarg bombthrower | 61 |
| `paratrooper` | Blarg paratrooper | 69 |
| `bomber-tank` | Cannonball tank | 76 |
| `blarg-destroyer` | Blarg destroyer | 63 |
| `bolt-thief` | Bolt thief | 74 |
| `seeker` | Seeker | 102 |
| `chomper` | Chomper | 77 |
| `bomb-plant` | — | — |
| `screamer` | Screamer | 101 |
| `darter` | Darter | 80 |
| `toxic-crab` | Toxic crab | 106 |
| `blarg-saucer` | Blarg saucer | 70 |
| `psytcopus` | Psy-tcopus | 92 |
| `puffoid` | Puffoid | 93 |
| `pollution-tanker` | — | — |
| `anklebiter` | Anklebiter | 56 |
| `robosquawker` | Robosquawker | 95 |
| `gemlik-turret` | Blarg gunner | 66 |
| `blarg-space-fighter` | Blarg space fighter | 72 |
| `heavy-interceptor` | Blarg heavy interceptor | 67 |
| `plasmabot` | Plasmabot | 91 |
| `minibomber` | Minibomber | 88 |
| `sentrybot` | Sentry-bot | 103 |
| `spiderbot` | — | — |
| `test-dummy` | Test dummy | 105 |
| `elite-commando` | Blarg elite commando | 64 |
| `armed-transport` | Blarg armored transport | 60 |
| `fleet-turret` | — | — |
| `dark-gadgebot` | Dark Gadge-Bot | 79 |
| `rocket-tank` | Rocket tank | 96 |
| `alien-queen` | Alien Queen | 119 |
| `snagglebeast` | Blargian Snagglebeast | 120 |
| `planetbuster` | PlanetBuster Maximus | 122 |
| `qwark-starfighter` | Qwark's starfighter | 121 |
| `ultramech` | Ultra-Mech Unlimited | 123 |
| `chairman-drek` | Ultra Supreme Executive Chairman Drek-Mech | 124 |
