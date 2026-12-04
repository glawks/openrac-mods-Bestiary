// SPDX-License-Identifier: GPL-3.0-or-later
#include "catalog.hpp"

namespace bestiary {
namespace {

// Level numbers come from RAC1's SDK. Portrait candidates are ordered by preference.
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
    {"horned-toad", false, hornedToadLevels, hornedToadModels},
    {"electroid", false, veldinRobotLevels, veldinRobotModels},
    {"birdbot", false, birdbotLevels, birdbotModels},
    {"peckbot", false, peckbotLevels, peckbotModels},
    {"amoeboid", false, amoeboidLevels, amoeboidModels},
    {"sand-shark", false, sandSharkLevels, sandSharkModels},
    {"sand-shark-nest", false, sandNestLevels, sandNestModels},
    {"constructorbot", false, constructorLevels, constructorModels},
    {"robot-dog", false, robotDogLevels, robotDogModels},
    {"blarg-generator", false, blargGeneratorLevels, blargGeneratorModels},
    {"mine-layer", false, mineLayerLevels, mineLayerModels},
    {"blarg-commander", false, commanderLevels, commanderModels},
    {"blarg-gunship", false, gunshipLevels, gunshipModels},
    {"sawbot", false, sawbotLevels, sawbotModels},
    {"woodcut-bot", false, woodcutBotLevels, woodcutBotModels},
    {"big-axebot", false, bigAxebotLevels, bigAxebotModels},
    {"blarg-trooper", false, blargTrooperLevels, blargTrooperModels},
    {"extermibot", false, extermibotLevels, extermibotModels},
    {"extermitank", false, extermitankLevels, extermitankModels},
    {"sharkigator", false, sharkigatorLevels, sharkigatorModels},
    {"alien-snapper", false, alienSnapperLevels, alienSnapperModels},
    {"alien-swarmer", false, alienSwarmerLevels, alienSwarmerModels},
    {"space-commando", false, spaceCommandoLevels, spaceCommandoModels},
    {"bombomatic", false, bombomaticLevels, bombomaticModels},
    {"homing-mine", false, homingMineLevels, homingMineModels},
    {"machine-turret", false, machineTurretLevels, machineTurretModels},
    {"scoutbot", false, scoutbotLevels, scoutbotModels},
    {"bomb-thrower", false, bombThrowerLevels, bombThrowerModels},
    {"paratrooper", false, paratrooperLevels, paratrooperModels},
    {"bomber-tank", false, bomberTankLevels, bomberTankModels},
    {"blarg-destroyer", false, destroyerLevels, destroyerModels},
    {"bolt-thief", false, boltThiefLevels, boltThiefModels},
    {"seeker", false, seekerLevels, seekerModels},
    {"chomper", false, chomperLevels, chomperModels},
    {"bomb-plant", false, bombPlantLevels, bombPlantModels},
    {"screamer", false, screamerLevels, screamerModels},
    {"darter", false, darterLevels, darterModels},
    {"toxic-crab", false, toxicCrabLevels, toxicCrabModels},
    {"blarg-saucer", false, saucerLevels, saucerModels},
    {"psytcopus", false, psytcopusLevels, psytcopusModels},
    {"puffoid", false, puffoidLevels, puffoidModels},
    {"pollution-tanker", false, tankerLevels, tankerModels},
    {"anklebiter", false, anklebiterLevels, anklebiterModels},
    {"robosquawker", false, roboSquawkerLevels, roboSquawkerModels},
    {"gemlik-turret", false, gemlikTurretLevels, gemlikTurretModels},
    {"blarg-space-fighter", false, spaceFighterLevels, spaceFighterModels},
    {"heavy-interceptor", false, blargInterceptorLevels, blargInterceptorModels},
    {"plasmabot", false, plasmabotLevels, plasmabotModels},
    {"minibomber", false, minibomberLevels, minibomberModels},
    {"sentrybot", false, sentrybotLevels, sentrybotModels},
    {"spiderbot", false, spiderbotLevels, spiderbotModels},
    {"test-dummy", false, testDummyLevels, testDummyModels},
    {"elite-commando", false, eliteCommandoLevels, eliteCommandoModels},
    {"armed-transport", false, armedTransportLevels, armedTransportModels},
    {"fleet-turret", false, fleetTurretLevels, fleetTurretModels},
    {"dark-gadgebot", false, darkGadgebotLevels, darkGadgebotModels},
    {"rocket-tank", false, rocketTankLevels, rocketTankModels},
    {"alien-queen", true, queenLevels, queenModels},
    {"snagglebeast", true, snagglebeastLevels, snagglebeastModels},
    {"planetbuster", true, planetbusterLevels, planetbusterModels},
    {"qwark-starfighter", true, qwarkLevels, qwarkModels},
    {"ultramech", true, ultramechLevels, ultramechModels},
    {"chairman-drek", true, drekLevels, drekModels},
};

}  // namespace

std::span<const Entry> catalog() {
    return entries;
}

}  // namespace bestiary
