# Bestiary catalog and sources

The catalog draws on the research report's enemy roster. The Italian names are editorial labels. Proper names and mission references follow the game where they can be verified. The descriptions come from the report's UI text columns. [Enemy catalog for the 2002 game](https://ratchetandclank.fandom.com/wiki/Category:Enemies_in_Ratchet_%26_Clank_(2002_game))

Class IDs come from the SDK, placement tables, and locally extracted manifests. The audit covered levels 0–18 on PAL v2.00 and NTSC-U. A model file may be present even if an actor spawns during a mission or is reused in another version of the same encounter. Actor update functions help confirm their roles. [RAC1 class catalog](https://github.com/OpenRAC/OpenRAC/blob/sdk-v1.42.2/sdk/catalogue/rac1/classes.json) · [Placement table reader](https://github.com/OpenRAC/OpenRAC/blob/sdk-v1.42.2/extractor/mobys.py)

## Research report cross-reference

| Report entry | Bestiary entry or behavior | Class IDs used to check portraits |
|---|---|---|
| Alien snapper | Alien Snapper | 1048 |
| Alien swarmer | Alien Swarmer, named `frog` in the tables | 827 |
| Amoeboid | Amoeboid, three sizes in one entry | 572, 865, 866 |
| Anklebiter | Anklebiter, updated by `HovenTrollUpdate` | 238 |
| Axebot | Axebot | 563 |
| Big axebot | Heavy Axebot | 217 |
| Birdbot | Birdbot | 459 |
| Blarg armored transport | Blarg Armed Transport | 1356 |
| Blarg bombthrower | Blarg Bomb Thrower | 333 |
| Blarg commander | Blarg Commander, portrait of the officer assigned to the Hoven helicopter | 1371 |
| Blarg destroyer | Blarg Destroyer, cannon encounter on Batalia | 444 and associated parts |
| Blarg elite commando | Blarg Elite Commando | 638 |
| Blarg generator | Blarg Generator, patrol variants share one entry | 455 |
| Blarg gunner | Blarg Gunner, protected gun emplacement | 36, 29 |
| Blarg heavy interceptor | Blarg Heavy Interceptor | 1417, 8 |
| Blarg heli-commander | Blarg Heli-Commander | 631, 326, 233 |
| Blarg paratrooper | Blarg Paratrooper | 1023 |
| Blarg saucer | Blarg Saucer, patrol variants share one entry | 1229, 1319, 1843 |
| Blarg space commando | Blarg Space Commando | 1068, 1262 |
| Blarg space fighter | Blarg Space Fighter | 101, 111 |
| Blarg trooper | Blarg Trooper | 294, 427 |
| Bolt thief | Bolt Thief | 452, 923, 1401 |
| Bomb-o-matic | Bomb-O-Matic | 1041 |
| Cannonball tank | Cannonball Tank | 253 |
| Chomper | Chomper, variants share one entry | 193, 1445 |
| Constructo bot | Constructo Bot, the armed construction robot on Aridia | 612 |
| Dark Gadge-Bot | Dark Gadge-Bot, the hostile group on Veldin | 1906 |
| Darter | Darter, the diving enemy on Orxon | 1199 |
| Electroid | Electroid, the hostile robot from the prologue | 1440 |
| Extermibot | Extermibot | 623 |
| Extermitank | Extermitank | 625 |
| Homing mine | Homing Mine, the active tracking variant | 1110, 1269 |
| Horned toad | Horned Toad | 749 |
| Machinegun turret | Machine-Gun Turret | 30, 1126 |
| Mine layer | Mine Layer | 578 |
| Minibomber | Minibomber | 31 |
| Peckbot | Peckbot | 577 |
| PlanetBuster Maximus | PlanetBuster Maximus, the target in the turret encounter | 1274, 1272, 1278 |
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
| Test dummy | Gadgetron Test Bot, three weapon configurations in one entry | 541 |
| Toxic crab | Toxic Crab | 1202 |
| Ultra-Mech Unlimited | Ultra-Mech Unlimited, the Giant Clank encounter | 491 |

The report states a total of 56 entries and lists 55 by name. All 55 appear in the table. The catalog also includes the Alien Queen (1051), Snagglebeast (1106), Qwark (388), and Drek (1422) encounters, along with mission aircraft, the Bomb Plant, and mobile defenses. [Contemporary strategy guide](https://gamefaqs.gamespot.com/ps2/561107-ratchet-and-clank/faqs/20971)

## Classification notes

- The Batalia Commando (1130) serves as a dialogue character. The Blarg Commander in the Bestiary uses a separate model that the game spawns and attaches to the helicopter on Hoven. [Batalia Commando dialogue](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l08_batalia/commando_deserter_and_effects.c#L1206) · [Blarg Commander behavior](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/shared/blarg_commander.c#L101)
- The Dark Gadge-Bot uses a hostile update function on Veldin (1906). Clank's ordinary Gadget-bots act as helpers. Both use the `gadgebot` class name. [Hostile unit update function](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l18_veldin2/deplanetizer_and_gadgebots.c#L929)
- The Aridia construction robot fires at intruders. The Orxon Darter has its own dive behavior, separate from the flying reptiles in the background. The Test Dummy uses one ID for all three behaviors. [Construction robot](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l02_aridia/sand_shark.c#L1392) · [Darter](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l10_orxon/platforms_doors_and_bombthrower.c#L2760) · [Test Dummy](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l16_kalebo3/test_dummies_and_conveyors.c#L1036)
- The Homing Mine entry covers tracking variants. The Laser Spider entry represents the crawler in the cooling sections. Rails, barriers, trains, stationary mines, passive skill targets, and inactive vehicles are environment objects.
- Each encounter gets a single entry for its parts, actors, and phases. The Qwark and Drek portraits use the pilot models (447 and 1249), with the central hull and mech as fallbacks. The PlanetBuster and the Destroyer use their central hull models. The game attaches their moving parts at runtime. [Qwark's starfighter](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l13_gemlik/qwark_starfighter_and_forcefield.c#L585) · [PlanetBuster](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l12_hoven/reservoir_turret_planetbuster.c#L2069) · [Drek encounter](https://github.com/OpenRAC/rac1-decomp/blob/f911d6e4b9711071f0daaad95b4a04c2c8aa3c61/src/overlays/l18_veldin2/drek_boss_fight.c)

## Sources for in-game descriptions

The Italian descriptions reproduce the UI text of `deep-research-report.md` word for word. The PlanetBuster Maximus and Ultra-Mech Unlimited descriptions come from the boss table. The English descriptions translate the same 59 passages. Four description panels are blank because the report provides no UI text for those entries.

| ID | Report entry | UI text line |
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
