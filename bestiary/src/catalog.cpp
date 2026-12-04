// SPDX-License-Identifier: GPL-3.0-or-later
#include "catalog.hpp"

namespace bestiary {
namespace {

// Level numbers come from RAC1's SDK. Portrait candidates are ordered by preference.
// Italian labels are editorial names, following retail terminology where available.
constexpr int hornedToadLevels[] = {0, 18};
constexpr Model hornedToadModels[] = {{0, 749}, {18, 749}};
constexpr int veldinRobotLevels[] = {0};
constexpr Model veldinRobotModels[] = {{0, 1440}};
constexpr int peckbotLevels[] = {1};
constexpr Model peckbotModels[] = {{1, 577}};
constexpr int birdbotLevels[] = {1};
constexpr Model birdbotModels[] = {{1, 459}};
constexpr int amoeboidLevels[] = {1, 5, 11};
constexpr Model amoeboidModels[] = {{5, 572}, {5, 865}, {5, 866}, {11, 572}, {1, 572}};
constexpr int sandSharkLevels[] = {2};
constexpr Model sandSharkModels[] = {{2, 580}};
constexpr int sandNestLevels[] = {2};
constexpr Model sandNestModels[] = {{2, 668}};
constexpr int constructorLevels[] = {2};
constexpr Model constructorModels[] = {{2, 612}};
constexpr int robotDogLevels[] = {3, 17};
constexpr Model robotDogModels[] = {{3, 573}, {3, 574}, {17, 1382}};
constexpr int blargGeneratorLevels[] = {3, 8, 14};
constexpr Model blargGeneratorModels[] = {{3, 455}, {8, 455}, {14, 455}};
constexpr int mineLayerLevels[] = {3};
constexpr Model mineLayerModels[] = {{3, 578}};
constexpr int commanderLevels[] = {3, 12};
constexpr Model commanderModels[] = {{12, 1371}};
constexpr int gunshipLevels[] = {3, 12, 15};
constexpr Model gunshipModels[] = {{3, 631}, {12, 326}, {15, 233}};
constexpr int sawbotLevels[] = {4};
constexpr Model sawbotModels[] = {{4, 340}};
constexpr int woodcutBotLevels[] = {4};
constexpr Model woodcutBotModels[] = {{4, 563}};
constexpr int bigAxebotLevels[] = {4};
constexpr Model bigAxebotModels[] = {{4, 217}};
constexpr int blargTrooperLevels[] = {4, 12};
constexpr Model blargTrooperModels[] = {{12, 294}, {4, 427}};
constexpr int extermibotLevels[] = {5};
constexpr Model extermibotModels[] = {{5, 623}};
constexpr int extermitankLevels[] = {5};
constexpr Model extermitankModels[] = {{5, 625}};
constexpr int sharkigatorLevels[] = {5, 7};
constexpr Model sharkigatorModels[] = {{7, 1059}, {5, 35}};
constexpr int alienSnapperLevels[] = {6};
constexpr Model alienSnapperModels[] = {{6, 1048}};
constexpr int alienSwarmerLevels[] = {6, 10};
constexpr Model alienSwarmerModels[] = {{6, 827}, {10, 827}};
constexpr int spaceCommandoLevels[] = {6, 10, 13};
constexpr Model spaceCommandoModels[] = {{6, 1068}, {10, 1068}, {13, 1262}};
constexpr int bombomaticLevels[] = {7};
constexpr Model bombomaticModels[] = {{7, 1041}};
constexpr int homingMineLevels[] = {7, 12};
constexpr Model homingMineModels[] = {{7, 1110}, {12, 1269}};
constexpr int machineTurretLevels[] = {7, 14};
constexpr Model machineTurretModels[] = {{14, 30}, {7, 1126}};
constexpr int scoutbotLevels[] = {8, 14};
constexpr Model scoutbotModels[] = {{8, 252}, {14, 252}};
constexpr int bombThrowerLevels[] = {8};
constexpr Model bombThrowerModels[] = {{8, 333}};
constexpr int paratrooperLevels[] = {8, 9};
constexpr Model paratrooperModels[] = {{8, 1023}, {9, 1023}};
constexpr int bomberTankLevels[] = {8};
constexpr Model bomberTankModels[] = {{8, 253}};
constexpr int destroyerLevels[] = {8};
constexpr Model destroyerModels[] = {{8, 444}};
constexpr int boltThiefLevels[] = {8, 14, 16};
constexpr Model boltThiefModels[] = {{8, 452}, {14, 923}, {16, 1401}};
constexpr int seekerLevels[] = {9, 16};
constexpr Model seekerModels[] = {{9, 52}, {16, 52}};
constexpr int darterLevels[] = {10};
constexpr Model darterModels[] = {{10, 1199}};
constexpr int toxicCrabLevels[] = {10};
constexpr Model toxicCrabModels[] = {{10, 1202}};
constexpr int screamerLevels[] = {10};
constexpr Model screamerModels[] = {{10, 1196}};
constexpr int bombPlantLevels[] = {10};
constexpr Model bombPlantModels[] = {{10, 939}};
constexpr int puffoidLevels[] = {11};
constexpr Model puffoidModels[] = {{11, 1246}};
constexpr int psytcopusLevels[] = {11};
constexpr Model psytcopusModels[] = {{11, 1231}};
constexpr int tankerLevels[] = {11};
constexpr Model tankerModels[] = {{11, 1264}};
constexpr int saucerLevels[] = {10, 11, 17};
constexpr Model saucerModels[] = {{10, 1229}, {11, 1319}, {17, 1843}};
constexpr int anklebiterLevels[] = {12};
constexpr Model anklebiterModels[] = {{12, 238}};
constexpr int roboSquawkerLevels[] = {13};
constexpr Model roboSquawkerModels[] = {{13, 63}};
constexpr int gemlikTurretLevels[] = {13};
constexpr Model gemlikTurretModels[] = {{13, 36}, {13, 29}};
constexpr int spaceFighterLevels[] = {13};
constexpr Model spaceFighterModels[] = {{13, 101}, {13, 111}};
constexpr int blargInterceptorLevels[] = {14};
constexpr Model blargInterceptorModels[] = {{14, 1417}, {14, 8}};
constexpr int plasmabotLevels[] = {14, 15};
constexpr Model plasmabotModels[] = {{14, 28}, {15, 28}, {14, 211}};
constexpr int minibomberLevels[] = {14};
constexpr Model minibomberModels[] = {{14, 31}};
constexpr int sentrybotLevels[] = {15, 17};
constexpr Model sentrybotModels[] = {{15, 44}, {17, 44}};
constexpr int spiderbotLevels[] = {15, 17};
constexpr Model spiderbotModels[] = {{15, 123}, {17, 123}};
constexpr int testDummyLevels[] = {16};
constexpr Model testDummyModels[] = {{16, 541}};
constexpr int chomperLevels[] = {9, 15, 16};
constexpr Model chomperModels[] = {{9, 193}, {15, 193}, {16, 1445}};
constexpr int eliteCommandoLevels[] = {16, 18};
constexpr Model eliteCommandoModels[] = {{16, 638}, {18, 638}};
constexpr int armedTransportLevels[] = {16, 18};
constexpr Model armedTransportModels[] = {{16, 1356}, {18, 1356}};
constexpr int fleetTurretLevels[] = {17};
constexpr Model fleetTurretModels[] = {{17, 347}};
constexpr int rocketTankLevels[] = {18};
constexpr Model rocketTankModels[] = {{18, 1454}};
constexpr int darkGadgebotLevels[] = {18};
constexpr Model darkGadgebotModels[] = {{18, 1906}};
constexpr int queenLevels[] = {6};
constexpr Model queenModels[] = {{6, 1051}};
constexpr int snagglebeastLevels[] = {7};
constexpr Model snagglebeastModels[] = {{7, 1106}};
constexpr int planetbusterLevels[] = {12};
constexpr Model planetbusterModels[] = {{12, 1274}, {12, 1272}, {12, 1278}};
constexpr int qwarkLevels[] = {13};
constexpr Model qwarkModels[] = {{13, 447}, {13, 388}};
constexpr int ultramechLevels[] = {15};
constexpr Model ultramechModels[] = {{15, 491}};
constexpr int drekLevels[] = {18};
constexpr Model drekModels[] = {{18, 1249}, {18, 1422}};

constexpr Entry entries[] = {
    {"horned-toad", "Horned Toad", "Rospo cornuto",
     "A small Veldin native that hops up close to bite.", "Un piccolo abitante di Veldin che salta addosso per mordere.",
     "Swing the wrench before it lands. Take the whole group with one sweep.",
     "Usa la chiave prima che atterri. Con una spazzata puoi colpirne più d'uno.",
     false, hornedToadLevels, hornedToadModels},
    {"electroid", "Electroid", "Elettroide",
     "A Veldin patrol robot that turns toward intruders and discharges at close range.",
     "Un robot di pattuglia di Veldin che attacca gli intrusi con scariche elettriche.",
     "Use a wrench throw or a bomb to stay outside its reach.",
     "Lancia la chiave o usa una bomba per restare fuori dalla sua portata.",
     false, veldinRobotLevels, veldinRobotModels},
    {"birdbot", "Birdbot", "Uccellobot",
     "A flying combat robot that opens fire on its patrol and flees when hit.",
     "Un robot volante che spara lungo la pattuglia e fugge quando viene colpito.",
     "Lead it as it flies and watch the next pass before taking another shot.",
     "Anticipa la traiettoria e aspetta il prossimo passaggio per sparare.",
     false, birdbotLevels, birdbotModels},
    {"peckbot", "Peckbot", "Beccabot",
     "A little mechanical bird that runs in and pecks at anything in its path.",
     "Un uccellino meccanico che corre verso il bersaglio e lo prende a beccate.",
     "Funnel several into a narrow approach and sweep them with the wrench.",
     "Attirali in un passaggio stretto e colpiscili con una spazzata della chiave.",
     false, peckbotLevels, peckbotModels},
    {"amoeboid", "Amoeboid", "Ameboide",
     "A gelatinous creature that can split into smaller, quicker bodies.",
     "Una creatura gelatinosa che può dividersi in corpi più piccoli e veloci.",
     "Back away after the split and catch the smaller bodies together.",
     "Arretra dopo la divisione e colpisci insieme gli esemplari più piccoli.",
     false, amoeboidLevels, amoeboidModels},
    {"sand-shark", "Sand Shark", "Squalo delle sabbie",
     "A small predator that swarms across the sand and lunges at your ankles.",
     "Un piccolo predatore che si muove in branco e azzanna alle caviglie.",
     "Keep the pack in front of you and hit several at once.",
     "Tieni il branco davanti a te e cerca di colpire più esemplari insieme.",
     false, sandSharkLevels, sandSharkModels},
    {"sand-shark-nest", "Sand Shark Nest", "Nido di squali delle sabbie",
     "A living nest that hatches more Sand Sharks as the pack thins out.",
     "Un nido vivente che fa schiudere altri squali quando il branco si riduce.",
     "Open a path through the pack, then destroy the nest to stop new arrivals.",
     "Apriti un varco nel branco e distruggi il nido per fermare i rinforzi.",
     false, sandNestLevels, sandNestModels},
    {"constructorbot", "Constructo Bot", "Robot costruttore",
     "Aridia's construction robot turns from its post to fire on intruders.",
     "Un robot da cantiere di Aridia che lascia il lavoro per sparare agli intrusi.",
     "Stay beyond its sweep or close the distance as it turns back to its post.",
     "Resta fuori dal suo raggio o avvicinati mentre torna verso la postazione.",
     false, constructorLevels, constructorModels},
    {"robot-dog", "Robomutt", "Robocane",
     "A mechanical guard dog that closes in quickly before biting.",
     "Un cane da guardia meccanico che si avvicina in fretta prima di mordere.",
     "Meet a lone dog with the wrench. Use a bomb if the pack surrounds you.",
     "Usa la chiave contro un esemplare isolato, una bomba contro il branco.",
     false, robotDogLevels, robotDogModels},
    {"blarg-generator", "Blarg Generator", "Generatore Blarg",
     "A generator that replenishes the local patrol with Robomutts or Scoutbots.",
     "Un generatore che rimpiazza le perdite delle pattuglie di robocani o esploratori.",
     "Fight your way to the generator before the next patrol comes out.",
     "Fatti strada fino al generatore prima che esca la prossima pattuglia.",
     false, blargGeneratorLevels, blargGeneratorModels},
    {"mine-layer", "Mine Layer", "Robot posamine",
     "A heavy patrol robot that litters its route with explosive mines.",
     "Un grosso robot di ronda che dissemina mine esplosive lungo il percorso.",
     "Shoot from outside its mine trail and watch where you land after a jump.",
     "Spara dall'esterno della scia di mine e fai attenzione a dove atterri.",
     false, mineLayerLevels, mineLayerModels},
    {"blarg-commander", "Blarg Commander", "Comandante Blarg",
     "A Blarg officer deployed in the assault forces and seen aboard gunships.",
     "Un ufficiale Blarg delle forze d'assalto, anche a bordo degli elicotteri.",
     "Use cover and take out the vehicle if the commander is airborne.",
     "Sfrutta i ripari e abbatti il velivolo se il comandante è in volo.",
     false, commanderLevels, commanderModels},
    {"blarg-gunship", "Blarg Heli-Commander", "Elicottero Blarg",
     "A hovering gunship with different weapons depending on its assignment.",
     "Un elicottero d'attacco con armamento diverso a seconda della missione.",
     "Break its line of fire and shoot back as it turns for another pass.",
     "Esci dalla sua linea di tiro e colpiscilo mentre vira per ripassare.",
     false, gunshipLevels, gunshipModels},
    {"sawbot", "Sawbot", "Robot sega",
     "A logging robot that charges with a spinning circular blade.",
     "Un robot da disboscamento che si lancia in avanti con una lama rotante.",
     "Sidestep its charge and hit it as it turns around.",
     "Schiva la carica di lato e colpisci il robot mentre si volta.",
     false, sawbotLevels, sawbotModels},
    {"woodcut-bot", "Axebot", "Robot boscaiolo",
     "An industrial robot that puts its logging tool to use against intruders.",
     "Un robot industriale che usa i suoi attrezzi da taglio contro gli intrusi.",
     "Approach after its swing or use a ranged weapon from across the clearing.",
     "Avvicinati dopo il fendente oppure colpiscilo da lontano.",
     false, woodcutBotLevels, woodcutBotModels},
    {"big-axebot", "Heavy Axebot", "Robot ascia pesante",
     "A heavy logging machine with a big axe and a wide swing.",
     "Un robot da disboscamento con una grande ascia e fendenti molto ampi.",
     "Let the axe come down, then answer from the side or fire at range.",
     "Lascia che l'ascia cali, poi colpiscilo di lato o spara da lontano.",
     false, bigAxebotLevels, bigAxebotModels},
    {"blarg-trooper", "Blarg Trooper", "Soldato Blarg",
     "A Blarg foot soldier that covers open approaches with ranged fire.",
     "Un fante Blarg che tiene sotto tiro i passaggi allo scoperto.",
     "Move between cover and return fire during a break in its attack.",
     "Passa da un riparo all'altro e rispondi quando il nemico smette di sparare.",
     false, blargTrooperLevels, blargTrooperModels},
    {"extermibot", "Extermibot", "Sterminabot",
     "A city exterminator reprogrammed for combat during the Blackwater crisis.",
     "Un robot disinfestatore trasformato in una minaccia durante la crisi di Rilgar.",
     "Take it out from range before entering the space it is covering.",
     "Eliminalo a distanza prima di attraversare la zona che tiene sotto tiro.",
     false, extermibotLevels, extermibotModels},
    {"extermitank", "Extermitank", "Carro sterminatore",
     "An armored extermination unit deployed in Blackwater City.",
     "Un mezzo corazzato per la disinfestazione schierato a Blackwater City.",
     "Use cover and keep your distance. Save heavier fire for this unit.",
     "Usa i ripari, mantieni le distanze e riserva le armi pesanti per il carro.",
     false, extermitankLevels, extermitankModels},
    {"sharkigator", "Sharkigator", "Squalocodrillo",
     "An aquatic hunter that uses its pool to ambush anyone who swims too close.",
     "Un predatore acquatico che tende agguati a chi gli nuota troppo vicino.",
     "Watch its route from dry ground and cross while it is far away.",
     "Osservalo dalla terraferma e attraversa quando si allontana.",
     false, sharkigatorLevels, sharkigatorModels},
    {"alien-snapper", "Alien Snapper", "Morsicatore alieno",
     "A large lab creature that rushes intruders and bites at close range.",
     "Una grossa creatura da laboratorio che corre verso gli intrusi e li morde.",
     "With Clank, send Gadge-Bots ahead. With Ratchet, stop the rush early.",
     "Con Clank fai avanzare i Gadget-bot. Con Ratchet, fermalo prima che arrivi.",
     false, alienSnapperLevels, alienSnapperModels},
    {"alien-swarmer", "Alien Swarmer", "Sciamante alieno",
     "A fast lab creature that gathers in packs around the Blarg facilities.",
     "Una rapida creatura da laboratorio che si muove in branco nelle strutture Blarg.",
     "Keep the swarm together. Use Gadge-Bots when you are playing as Clank.",
     "Tieni il branco raggruppato e usa i Gadget-bot quando giochi come Clank.",
     false, alienSwarmerLevels, alienSwarmerModels},
    {"space-commando", "Blarg Space Commando", "Commando spaziale Blarg",
     "A Blarg guard equipped to fight on stations and inhospitable surfaces.",
     "Una guardia Blarg addestrata a combattere su stazioni e terreni ostili.",
     "Move across its line of fire and use a ranged weapon between attacks.",
     "Spostati di lato rispetto al suo fuoco e spara nella pausa tra gli attacchi.",
     false, spaceCommandoLevels, spaceCommandoModels},
    {"bombomatic", "Bomb-O-Matic", "Bomb-O-Matic",
     "A defensive robot that lobs explosives toward approaching targets.",
     "Un robot difensivo che lancia esplosivi contro i bersagli in avvicinamento.",
     "Move as soon as the bomb leaves the launcher and return fire between throws.",
     "Spostati appena parte la bomba e rispondi tra un lancio e l'altro.",
     false, bombomaticLevels, bombomaticModels},
    {"homing-mine", "Homing Mine", "Mina a ricerca",
     "An explosive defense that leaves its route to follow nearby intruders.",
     "Una difesa esplosiva che abbandona il percorso per inseguire gli intrusi.",
     "Shoot it before it reaches you and clear the blast area.",
     "Sparale prima che ti raggiunga e allontanati dalla zona dell'esplosione.",
     false, homingMineLevels, homingMineModels},
    {"machine-turret", "Machine-Gun Turret", "Torretta mitragliatrice",
     "A fixed gun that sweeps a firing lane with bursts.",
     "Una postazione fissa che copre un settore di tiro con raffiche.",
     "Use solid cover while it fires, then step out to shoot in the gap.",
     "Riparati mentre spara, poi esci per colpirla tra una raffica e l'altra.",
     false, machineTurretLevels, machineTurretModels},
    {"scoutbot", "Scoutbot", "Robot esploratore",
     "A mobile patrol robot that hovers over the ground and closes in on targets.",
     "Un robot da ricognizione che si avvicina ai bersagli fluttuando sul terreno.",
     "Take it out early and look for the generator if more keep arriving.",
     "Fermalo presto e cerca il generatore se continuano ad arrivarne altri.",
     false, scoutbotLevels, scoutbotModels},
    {"bomb-thrower", "Blarg Bomb Thrower", "Bombarolo Blarg",
     "A Blarg soldier that lobs bombs and uses their blast to control a crossing.",
     "Un soldato Blarg che controlla i passaggi lanciando bombe ad arco.",
     "Strafe away from each landing spot and fire before the next throw.",
     "Spostati dal punto di caduta e rispondi prima che lanci un'altra bomba.",
     false, bombThrowerLevels, bombThrowerModels},
    {"paratrooper", "Blarg Paratrooper", "Paracadutista Blarg",
     "Blarg reinforcements that drop from transports into the middle of a fight.",
     "Rinforzi Blarg che si lanciano dai trasporti nel mezzo dello scontro.",
     "Track the landing spot and keep clear of the group as it forms.",
     "Segui con lo sguardo il punto di atterraggio e allontanati dal gruppo.",
     false, paratrooperLevels, paratrooperModels},
    {"bomber-tank", "Cannonball Tank", "Carro a cannonate",
     "Armored support that fires heavy shots into the fighting around the fort.",
     "Mezzo di supporto corazzato che bombarda la zona intorno al forte.",
     "Leave the shot's landing area and use the opening to attack from range.",
     "Esci dalla zona d'impatto e sfrutta la pausa per colpire a distanza.",
     false, bomberTankLevels, bomberTankModels},
    {"blarg-destroyer", "Blarg Destroyer", "Cacciatorpediniere Blarg",
     "A large Blarg warship that carries the attack on Fort Krontos.",
     "Una grande nave da guerra Blarg che conduce l'attacco a Forte Krontos.",
     "Use the fort's defense cannon. Track its course and aim for exposed sections.",
     "Usa il cannone del forte e prendi di mira le sezioni esposte della nave.",
     false, destroyerLevels, destroyerModels},
    {"bolt-thief", "Bolt Thief", "Ladro di bulloni",
     "This elusive runner snatches bolts and flees ahead of anyone in pursuit.",
     "Un corridore sfuggente che arraffa bulloni e scappa davanti a chi lo insegue.",
     "Watch the route and get ahead of its next turn.",
     "Studia il percorso e cerca di anticiparlo alla prossima svolta.",
     false, boltThiefLevels, boltThiefModels},
    {"seeker", "Seeker", "Cercatore",
     "A compact tracker that pursues targets around industrial sites.",
     "Un piccolo robot da caccia che insegue i bersagli nei complessi industriali.",
     "Keep it out in the open so its next approach is easy to see.",
     "Tienilo allo scoperto per vedere da dove arriva il prossimo attacco.",
     false, seekerLevels, seekerModels},
    {"chomper", "Chomper", "Azzannatore",
     "A small quadruped combat robot that rushes its target from ground level.",
     "Un piccolo robot quadrupede che si avventa sul bersaglio correndo a terra.",
     "Hold your ground until it commits, then dodge sideways and strike.",
     "Aspetta che si lanci, schiva di lato e colpisci mentre si riprende.",
     false, chomperLevels, chomperModels},
    {"bomb-plant", "Bomb Plant", "Pianta lanciabombe",
     "It blends into Orxon's vegetation, then launches timed shots.",
     "Si confonde con la vegetazione di Orxon e lancia colpi a intervalli.",
     "Look for the shot's origin and keep moving until you can fire back.",
     "Individua da dove parte il colpo e muoviti finché puoi rispondere al fuoco.",
     false, bombPlantLevels, bombPlantModels},
    {"screamer", "Screamer", "Strillatore",
     "An Orxon creature whose call can stir up the creatures around it.",
     "Una creatura di Orxon che può allertare le altre con un grido acuto.",
     "Find it by the sound and stop it before the area fills with threats.",
     "Individua da dove viene il verso e fermala prima che la zona si affolli.",
     false, screamerLevels, screamerModels},
    {"darter", "Darter", "Volatile in picchiata",
     "An Orxon flyer that circles above its prey and dives to attack.",
     "Un volatile di Orxon che volteggia sopra la preda e attacca in picchiata.",
     "Watch the air and sidestep the dive before it reaches ground level.",
     "Tieni d'occhio il cielo e spostati di lato appena parte in picchiata.",
     false, darterLevels, darterModels},
    {"toxic-crab", "Toxic Crab", "Granchio tossico",
     "A fast scavenger that patrols Orxon's refinery and snaps at intruders.",
     "Uno spazzino veloce che si aggira per la raffineria e attacca gli intrusi.",
     "Protect Clank with Gadge-Bots. Ratchet can clear groups from range.",
     "Proteggi Clank con i Gadget-bot. Ratchet può eliminare i gruppi da lontano.",
     false, toxicCrabLevels, toxicCrabModels},
    {"blarg-saucer", "Blarg Saucer", "Disco volante Blarg",
     "A small Blarg patrol craft used over Orxon, around Pokitaru and at the fleet.",
     "Un piccolo velivolo da pattuglia Blarg.",
     "Keep moving as it lines up, and attack when it makes its next pass.",
     "Muoviti mentre si allinea e attacca appena effettua un altro passaggio.",
     false, saucerLevels, saucerModels},
    {"psytcopus", "Psy-tcopus", "Polpo di Pokitaru",
     "A large tentacled creature that makes the resort's boat route dangerous.",
     "Una grossa creatura tentacolata che rende pericoloso il tragitto in barca.",
     "Spot it from the boat and keep firing before it can crowd the deck.",
     "Individua il polpo dalla barca e spara prima che raggiunga il ponte.",
     false, psytcopusLevels, psytcopusModels},
    {"puffoid", "Puffoid", "Pesce palla",
     "Pokitaru's spined fish attacks in groups around the resort's waters.",
     "I pesci spinosi di Pokitaru attaccano in gruppo nelle acque del resort.",
     "Give the spines room and catch several fish with a wide attack.",
     "Tieni le spine a distanza e colpisci più pesci con un attacco ampio.",
     false, puffoidLevels, puffoidModels},
    {"pollution-tanker", "Pollution Tanker", "Cisterna inquinante",
     "A Blarg tanker dumping waste into the resort's waters.",
     "Una nave cisterna Blarg che scarica rifiuti nelle acque del resort.",
     "Attack from the fighter and stay moving while lining up another pass.",
     "Attacca con il caccia e continua a muoverti per preparare un altro passaggio.",
     false, tankerLevels, tankerModels},
    {"anklebiter", "Anklebiter", "Mordicaviglie",
     "A fast Hoven creature that runs low and leaps into close range.",
     "Una creatura di Hoven che corre bassa e balza addosso da vicino.",
     "Break up a pack with the Suck Cannon before it surrounds you.",
     "Usa il Cannone a risucchio per disperdere il branco prima che ti circondi.",
     false, anklebiterLevels, anklebiterModels},
    {"robosquawker", "Robosquawker", "Volatile mascherato",
     "A masked mechanical bird that rushes intruders around Gemlik Base.",
     "Un uccello meccanico mascherato che si avventa sugli intrusi a Gemlik.",
     "Let the pack bunch up before striking, or retreat to a clear approach.",
     "Lascia che il gruppo si raduni prima di colpire o arretra in una zona libera.",
     false, roboSquawkerLevels, roboSquawkerModels},
    {"gemlik-turret", "Blarg Gunner", "Mitragliere Blarg",
     "A Blarg soldier manning a shielded gun position at Gemlik Base.",
     "Un soldato Blarg che presidia una postazione protetta alla base di Gemlik.",
     "Stay out of the firing lane and go around the shield.",
     "Evita la linea di tiro e aggira lo scudo per colpire sul fianco.",
     false, gemlikTurretLevels, gemlikTurretModels},
    {"blarg-space-fighter", "Blarg Space Fighter", "Caccia spaziale Blarg",
     "A fighter flown by the Blarg to defend the space around Gemlik Base.",
     "Un caccia dei Blarg che difende lo spazio intorno alla base di Gemlik.",
     "Turn into its approach so you can fire before it passes your fighter.",
     "Vira verso il caccia in arrivo per sparare prima che ti superi.",
     false, spaceFighterLevels, spaceFighterModels},
    {"heavy-interceptor", "Blarg Heavy Interceptor", "Intercettore pesante Blarg",
     "An armored Blarg aircraft patrolling the ruins of Gorda City.",
     "Un velivolo corazzato dei Blarg in pattuglia sulle rovine di Gorda City.",
     "Use a ranged attack from a clear vantage point as it passes.",
     "Trova un punto con buona visuale e colpiscilo a distanza quando passa.",
     false, blargInterceptorLevels, blargInterceptorModels},
    {"plasmabot", "Plasmabot", "Plasmabot",
     "A security robot that covers nearby ground with a plasma attack.",
     "Un robot di sicurezza che protegge l'area vicina con un attacco al plasma.",
     "Stay beyond its reach and attack after it discharges.",
     "Resta al di fuori della sua portata e attacca dopo la scarica.",
     false, plasmabotLevels, plasmabotModels},
    {"minibomber", "Minibomber", "Minibombardiere",
     "A small Blarg aircraft that drops explosives on the ruins below.",
     "Un piccolo velivolo Blarg che sgancia esplosivi sulle rovine sottostanti.",
     "Step away from the drop zone and shoot when it flies into view.",
     "Lascia la zona di caduta e spara quando il velivolo torna in vista.",
     false, minibomberLevels, minibomberModels},
    {"sentrybot", "Sentry-bot", "Robot sentinella",
     "A factory guard that watches for intruders and can call for reinforcements.",
     "Una guardia robotica che cerca gli intrusi e può chiamare rinforzi.",
     "Use the Hologuise to get past it or strike before it raises the alarm.",
     "Superalo con il travestimento o colpiscilo prima che faccia scattare l'allarme.",
     false, sentrybotLevels, sentrybotModels},
    {"spiderbot", "Laser Spiderbot", "Ragno laser",
     "A mechanical crawler that sweeps coolant passages with a laser beam.",
     "Un ragno meccanico che scandaglia i condotti di raffreddamento con un laser.",
     "Watch the beam's sweep and cross after it has moved away.",
     "Osserva il movimento del raggio e attraversa quando si allontana.",
     false, spiderbotLevels, spiderbotModels},
    {"test-dummy", "Gadgetron Test Bot", "Robot da collaudo Gadgetron",
     "A Gadgetron test bot fitted with a Bomb Glove, Pyrocitor or Walloper.",
     "Un robot Gadgetron con Guanto bomba, lanciafiamme o guanto da mischia.",
     "Watch which weapon it is using before deciding whether to close in.",
     "Guarda che arma sta usando prima di decidere se avvicinarti.",
     false, testDummyLevels, testDummyModels},
    {"elite-commando", "Blarg Elite Commando", "Commando d'élite Blarg",
     "An elite Blarg soldier that hovers and fires from above the ground.",
     "Un soldato scelto Blarg che fluttua e spara dall'alto.",
     "Keep moving across its aim and use a ranged weapon to bring it down.",
     "Spostati di lato rispetto al tiro e abbattilo con un'arma a distanza.",
     false, eliteCommandoLevels, eliteCommandoModels},
    {"armed-transport", "Blarg Armed Transport", "Trasporto armato Blarg",
     "An armed transporter supporting Blarg troops near the end of the campaign.",
     "Un trasporto armato che appoggia i soldati Blarg nelle ultime missioni.",
     "Watch the sky and attack from cover when the transport comes into range.",
     "Tieni d'occhio il cielo e spara da un riparo quando il trasporto è a portata.",
     false, armedTransportLevels, armedTransportModels},
    {"fleet-turret", "Fleet Defense Turret", "Torretta della flotta",
     "A heavy gun set into Drek's fleet to defend the flagship's airspace.",
     "Un cannone pesante della flotta di Drek che difende l'accesso all'ammiraglia.",
     "On the fighter, line up a pass, fire and turn away from the return shot.",
     "Allinea un passaggio con il caccia, spara e vira per evitare il contrattacco.",
     false, fleetTurretLevels, fleetTurretModels},
    {"dark-gadgebot", "Dark Gadge-Bot", "Gadget-bot oscuro",
     "A hostile Gadge-Bot deployed in groups around the Deplanetizer.",
     "Una variante ostile dei Gadget-bot che attacca in gruppo sul Deplanetizzatore.",
     "Keep moving when a group launches and hit them before they close in.",
     "Continua a muoverti quando parte il gruppo e colpiscilo da lontano.",
     false, darkGadgebotLevels, darkGadgebotModels},
    {"rocket-tank", "Rocket Tank", "Carro lanciarazzi",
     "An armored Veldin assault vehicle with a turret that tracks Ratchet.",
     "Un mezzo d'assalto corazzato con una torretta che segue i movimenti di Ratchet.",
     "Keep moving across its aim and shoot from range after a salvo.",
     "Spostati di lato rispetto alla torretta e spara da lontano dopo una salva.",
     false, rocketTankLevels, rocketTankModels},
    {"alien-queen", "Alien Queen", "Regina aliena",
     "A huge creature loose in the Blarg research station's laboratories.",
     "Una creatura gigantesca in libertà nei laboratori della stazione Blarg.",
     "Keep room to retreat and attack in the gap after a lunge.",
     "Lasciati spazio per arretrare e attacca subito dopo un affondo.",
     true, queenLevels, queenModels},
    {"snagglebeast", "Blargian Snagglebeast", "Bestiadentuta Blargiana",
     "Qwark's arena beast breathes fire and sends shock waves across the floor.",
     "La bestia di Qwark sputa fuoco e scuote il terreno dell'arena.",
     "Jump the shock waves and make it charge onto the bridges.",
     "Salta le onde d'urto e attira la bestia sui ponti quando parte alla carica.",
     true, snagglebeastLevels, snagglebeastModels},
    {"planetbuster", "PlanetBuster Maximus", "PlanetBuster Maximus",
     "The Blarg bomber carrying Drek's weapon into battle at Hoven.",
     "Il bombardiere Blarg che trasporta su Hoven l'arma di Drek.",
     "Use Hoven's turret to hit the bomber between waves of escorts.",
     "Usa la torretta di Hoven contro il bombardiere tra un'ondata di scorta e l'altra.",
     true, planetbusterLevels, planetbusterModels},
    {"qwark-starfighter", "Captain Qwark", "Capitano Qwark",
     "Captain Qwark meets Ratchet in orbit aboard his armed starfighter.",
     "Il capitano Qwark affronta Ratchet in orbita sul suo caccia armato.",
     "Follow the turns, fire when you have a clear line and break off incoming shots.",
     "Segui le virate, spara quando hai campo libero e scarta i colpi in arrivo.",
     true, qwarkLevels, qwarkModels},
    {"ultramech", "Ultra-Mech Unlimited", "Ultra-Mech Unlimited",
     "A giant war machine tested in the Quartu factory's combat arena.",
     "Una gigantesca macchina da guerra collaudata nell'arena della fabbrica di Quartu.",
     "Use Giant Clank's heavy attacks and move out of the missile salvos.",
     "Usa gli attacchi pesanti di Clank gigante e scarta le raffiche di missili.",
     true, ultramechLevels, ultramechModels},
    {"chairman-drek", "Chairman Drek", "Presidente Drek",
     "Drek's combat mech confronts Giant Clank and Ratchet around the Deplanetizer.",
     "Drek affronta Clank gigante e Ratchet dal suo robot sul Deplanetizzatore.",
     "Keep moving as the arena changes and jump the ground waves before firing.",
     "Continua a muoverti quando cambia l'arena e salta le onde prima di sparare.",
     true, drekLevels, drekModels},
};

}  // namespace

std::span<const Entry> catalog() {
    return entries;
}

}  // namespace bestiary
