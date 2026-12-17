#pragma once
#include <stdint.h>
#include "i18n.h"  // gLang

// GENERADO por tools/gen_dex.py desde tools/dex_data.py - no editar

#define DEX_COUNT 493
#define DEX_EEVEE 133

// rareza: 0 = solo por evolucion, 1 = comun, 2 = raro, 3 = legendario
enum : uint8_t { R_EVO = 0, R_COMUN, R_RARO, R_LEGENDARIO };

struct DexEntry {
  const char *name;
  uint16_t evolvesTo;   // numero de dex (la primera si hay varias ramas), 0 = forma final
  uint16_t evolvesFrom; // numero de dex, 0 = forma base
  uint8_t evolveLevel;
  uint8_t rarity;       // sale de huevo si > 0
  uint16_t accent;      // color RGB565 del tipo para la UI
  uint8_t bHp, bAtk, bDef, bSpe;  // base stats reales de gen 1
  uint8_t biome;        // escena bgN.bin de tools/make_scenes.py
};

static const DexEntry DEX_TBL[DEX_COUNT + 1] = {
  { "?", 0, 0, 0, 0, 0x2946, 50, 50, 50, 50, 0 },  // 0: sin usar
  { "BULBASAUR", 2, 0, 16, R_COMUN, 0x3C49, 45, 49, 49, 45, 2 },  // 1 planta
  { "IVYSAUR", 3, 1, 32, R_EVO, 0x3C49, 60, 62, 63, 60, 2 },  // 2 planta
  { "VENUSAUR", 0, 2, 0, R_EVO, 0x3C49, 80, 82, 83, 80, 2 },  // 3 planta
  { "CHARMANDER", 5, 0, 16, R_COMUN, 0xEA87, 39, 52, 43, 65, 3 },  // 4 fuego
  { "CHARMELEON", 6, 4, 36, R_EVO, 0xEA87, 58, 64, 58, 80, 3 },  // 5 fuego
  { "CHARIZARD", 0, 5, 0, R_EVO, 0xEA87, 78, 84, 78, 100, 3 },  // 6 fuego
  { "SQUIRTLE", 8, 0, 16, R_COMUN, 0x4C98, 44, 48, 65, 43, 1 },  // 7 agua
  { "WARTORTLE", 9, 7, 36, R_EVO, 0x4C98, 59, 63, 80, 58, 1 },  // 8 agua
  { "BLASTOISE", 0, 8, 0, R_EVO, 0x4C98, 79, 83, 100, 78, 1 },  // 9 agua
  { "CATERPIE", 11, 0, 7, R_COMUN, 0x7CC4, 45, 30, 35, 45, 2 },  // 10 bicho
  { "METAPOD", 12, 10, 10, R_EVO, 0x7CC4, 50, 20, 55, 30, 2 },  // 11 bicho
  { "BUTTERFREE", 0, 11, 0, R_EVO, 0x7CC4, 60, 45, 50, 70, 2 },  // 12 bicho
  { "WEEDLE", 14, 0, 7, R_COMUN, 0x7CC4, 40, 35, 30, 50, 2 },  // 13 bicho
  { "KAKUNA", 15, 13, 10, R_EVO, 0x7CC4, 45, 25, 50, 35, 2 },  // 14 bicho
  { "BEEDRILL", 0, 14, 0, R_EVO, 0x7CC4, 65, 90, 40, 75, 2 },  // 15 bicho
  { "PIDGEY", 17, 0, 18, R_COMUN, 0x8C4D, 40, 45, 40, 56, 0 },  // 16 normal
  { "PIDGEOTTO", 18, 16, 36, R_EVO, 0x8C4D, 63, 60, 55, 71, 0 },  // 17 normal
  { "PIDGEOT", 0, 17, 0, R_EVO, 0x8C4D, 83, 80, 75, 101, 0 },  // 18 normal
  { "RATTATA", 20, 0, 20, R_COMUN, 0x8C4D, 30, 56, 35, 72, 0 },  // 19 normal
  { "RATICATE", 0, 19, 0, R_EVO, 0x8C4D, 55, 81, 60, 97, 0 },  // 20 normal
  { "SPEAROW", 22, 0, 20, R_COMUN, 0x8C4D, 40, 60, 30, 70, 0 },  // 21 normal
  { "FEAROW", 0, 21, 0, R_EVO, 0x8C4D, 65, 90, 65, 100, 0 },  // 22 normal
  { "EKANS", 24, 0, 22, R_COMUN, 0x8A73, 35, 60, 44, 55, 6 },  // 23 veneno
  { "ARBOK", 0, 23, 0, R_EVO, 0x8A73, 60, 95, 69, 80, 6 },  // 24 veneno
  { "PIKACHU", 26, 172, 30, R_EVO, 0xBCA1, 35, 55, 40, 90, 7 },  // 25 electrico
  { "RAICHU", 0, 25, 0, R_EVO, 0xBCA1, 60, 90, 55, 110, 7 },  // 26 electrico
  { "SANDSHREW", 28, 0, 22, R_COMUN, 0xB447, 50, 75, 85, 40, 4 },  // 27 tierra
  { "SANDSLASH", 0, 27, 0, R_EVO, 0xB447, 75, 100, 110, 65, 4 },  // 28 tierra
  { "NIDORAN H", 30, 0, 16, R_COMUN, 0x8A73, 55, 47, 52, 41, 6 },  // 29 veneno
  { "NIDORINA", 31, 29, 30, R_EVO, 0x8A73, 70, 62, 67, 56, 6 },  // 30 veneno
  { "NIDOQUEEN", 0, 30, 0, R_EVO, 0x8A73, 90, 92, 87, 76, 6 },  // 31 veneno
  { "NIDORAN M", 33, 0, 16, R_COMUN, 0x8A73, 46, 57, 40, 50, 6 },  // 32 veneno
  { "NIDORINO", 34, 32, 30, R_EVO, 0x8A73, 61, 72, 57, 65, 6 },  // 33 veneno
  { "NIDOKING", 0, 33, 0, R_EVO, 0x8A73, 81, 102, 77, 85, 6 },  // 34 veneno
  { "CLEFAIRY", 36, 173, 30, R_EVO, 0x8C4D, 70, 45, 48, 35, 0 },  // 35 normal
  { "CLEFABLE", 0, 35, 0, R_EVO, 0x8C4D, 95, 70, 73, 60, 0 },  // 36 normal
  { "VULPIX", 38, 0, 30, R_COMUN, 0xEA87, 38, 41, 40, 65, 3 },  // 37 fuego
  { "NINETALES", 0, 37, 0, R_EVO, 0xEA87, 73, 76, 75, 100, 3 },  // 38 fuego
  { "JIGGLYPUFF", 40, 174, 30, R_EVO, 0x8C4D, 115, 45, 20, 20, 0 },  // 39 normal
  { "WIGGLYTUFF", 0, 39, 0, R_EVO, 0x8C4D, 140, 70, 45, 45, 0 },  // 40 normal
  { "ZUBAT", 42, 0, 22, R_COMUN, 0x8A73, 40, 45, 35, 55, 6 },  // 41 veneno
  { "GOLBAT", 169, 41, 30, R_EVO, 0x8A73, 75, 80, 70, 90, 6 },  // 42 veneno
  { "ODDISH", 44, 0, 21, R_COMUN, 0x3C49, 45, 50, 55, 30, 2 },  // 43 planta
  { "GLOOM", 45, 43, 36, R_EVO, 0x3C49, 60, 65, 70, 40, 2 },  // 44 planta
  { "VILEPLUME", 0, 44, 0, R_EVO, 0x3C49, 75, 80, 85, 50, 2 },  // 45 planta
  { "PARAS", 47, 0, 24, R_COMUN, 0x7CC4, 35, 70, 55, 25, 2 },  // 46 bicho
  { "PARASECT", 0, 46, 0, R_EVO, 0x7CC4, 60, 95, 80, 30, 2 },  // 47 bicho
  { "VENONAT", 49, 0, 31, R_COMUN, 0x7CC4, 60, 55, 50, 45, 2 },  // 48 bicho
  { "VENOMOTH", 0, 48, 0, R_EVO, 0x7CC4, 70, 65, 60, 90, 2 },  // 49 bicho
  { "DIGLETT", 51, 0, 26, R_COMUN, 0xB447, 10, 55, 25, 95, 4 },  // 50 tierra
  { "DUGTRIO", 0, 50, 0, R_EVO, 0xB447, 35, 100, 50, 120, 4 },  // 51 tierra
  { "MEOWTH", 53, 0, 28, R_COMUN, 0x8C4D, 40, 45, 35, 90, 0 },  // 52 normal
  { "PERSIAN", 0, 52, 0, R_EVO, 0x8C4D, 65, 70, 60, 115, 0 },  // 53 normal
  { "PSYDUCK", 55, 0, 33, R_COMUN, 0x4C98, 50, 52, 48, 55, 1 },  // 54 agua
  { "GOLDUCK", 0, 54, 0, R_EVO, 0x4C98, 80, 82, 78, 85, 1 },  // 55 agua
  { "MANKEY", 57, 0, 28, R_COMUN, 0xA2A5, 40, 80, 35, 70, 0 },  // 56 lucha
  { "PRIMEAPE", 0, 56, 0, R_EVO, 0xA2A5, 65, 105, 60, 95, 0 },  // 57 lucha
  { "GROWLITHE", 59, 0, 30, R_RARO, 0xEA87, 55, 70, 45, 60, 3 },  // 58 fuego
  { "ARCANINE", 0, 58, 0, R_EVO, 0xEA87, 90, 110, 80, 95, 3 },  // 59 fuego
  { "POLIWAG", 61, 0, 25, R_COMUN, 0x4C98, 40, 50, 40, 90, 1 },  // 60 agua
  { "POLIWHIRL", 62, 60, 36, R_EVO, 0x4C98, 65, 65, 65, 90, 1 },  // 61 agua
  { "POLIWRATH", 0, 61, 0, R_EVO, 0x4C98, 90, 95, 95, 70, 1 },  // 62 agua
  { "ABRA", 64, 0, 16, R_COMUN, 0xD28F, 25, 20, 15, 90, 8 },  // 63 psiquico
  { "KADABRA", 65, 63, 40, R_EVO, 0xD28F, 40, 35, 30, 105, 8 },  // 64 psiquico
  { "ALAKAZAM", 0, 64, 0, R_EVO, 0xD28F, 55, 50, 45, 120, 8 },  // 65 psiquico
  { "MACHOP", 67, 0, 28, R_COMUN, 0xA2A5, 70, 80, 50, 35, 0 },  // 66 lucha
  { "MACHOKE", 68, 66, 40, R_EVO, 0xA2A5, 80, 100, 70, 45, 0 },  // 67 lucha
  { "MACHAMP", 0, 67, 0, R_EVO, 0xA2A5, 90, 130, 80, 55, 0 },  // 68 lucha
  { "BELLSPROUT", 70, 0, 21, R_COMUN, 0x3C49, 50, 75, 35, 40, 2 },  // 69 planta
  { "WEEPINBELL", 71, 69, 36, R_EVO, 0x3C49, 65, 90, 50, 55, 2 },  // 70 planta
  { "VICTREEBEL", 0, 70, 0, R_EVO, 0x3C49, 80, 105, 65, 70, 2 },  // 71 planta
  { "TENTACOOL", 73, 0, 30, R_COMUN, 0x4C98, 40, 40, 35, 70, 1 },  // 72 agua
  { "TENTACRUEL", 0, 72, 0, R_EVO, 0x4C98, 80, 70, 65, 100, 1 },  // 73 agua
  { "GEODUDE", 75, 0, 25, R_COMUN, 0x9407, 40, 80, 100, 20, 4 },  // 74 roca
  { "GRAVELER", 76, 74, 40, R_EVO, 0x9407, 55, 95, 115, 35, 4 },  // 75 roca
  { "GOLEM", 0, 75, 0, R_EVO, 0x9407, 80, 120, 130, 45, 4 },  // 76 roca
  { "PONYTA", 78, 0, 40, R_RARO, 0xEA87, 50, 85, 55, 90, 3 },  // 77 fuego
  { "RAPIDASH", 0, 77, 0, R_EVO, 0xEA87, 65, 100, 70, 105, 3 },  // 78 fuego
  { "SLOWPOKE", 80, 0, 37, R_COMUN, 0x4C98, 90, 65, 65, 15, 1 },  // 79 agua
  { "SLOWBRO", 0, 79, 0, R_EVO, 0x4C98, 95, 75, 110, 30, 1 },  // 80 agua
  { "MAGNEMITE", 82, 0, 30, R_COMUN, 0xBCA1, 25, 35, 70, 45, 7 },  // 81 electrico
  { "MAGNETON", 462, 81, 38, R_EVO, 0xBCA1, 50, 60, 95, 70, 7 },  // 82 electrico
  { "FARFETCHD", 0, 0, 0, R_RARO, 0x8C4D, 52, 90, 55, 60, 0 },  // 83 normal
  { "DODUO", 85, 0, 31, R_COMUN, 0x8C4D, 35, 85, 45, 75, 0 },  // 84 normal
  { "DODRIO", 0, 84, 0, R_EVO, 0x8C4D, 60, 110, 70, 110, 0 },  // 85 normal
  { "SEEL", 87, 0, 34, R_COMUN, 0x4C98, 65, 45, 55, 45, 1 },  // 86 agua
  { "DEWGONG", 0, 86, 0, R_EVO, 0x4C98, 90, 70, 80, 70, 1 },  // 87 agua
  { "GRIMER", 89, 0, 38, R_RARO, 0x8A73, 80, 80, 50, 25, 6 },  // 88 veneno
  { "MUK", 0, 88, 0, R_EVO, 0x8A73, 105, 105, 75, 50, 6 },  // 89 veneno
  { "SHELLDER", 91, 0, 30, R_COMUN, 0x4C98, 30, 65, 100, 40, 1 },  // 90 agua
  { "CLOYSTER", 0, 90, 0, R_EVO, 0x4C98, 50, 95, 180, 70, 1 },  // 91 agua
  { "GASTLY", 93, 0, 25, R_COMUN, 0x6AD3, 30, 35, 30, 80, 6 },  // 92 fantasma
  { "HAUNTER", 94, 92, 40, R_EVO, 0x6AD3, 45, 50, 45, 95, 6 },  // 93 fantasma
  { "GENGAR", 0, 93, 0, R_EVO, 0x6AD3, 60, 65, 60, 110, 6 },  // 94 fantasma
  { "ONIX", 208, 0, 40, R_RARO, 0x9407, 35, 45, 160, 70, 4 },  // 95 roca
  { "DROWZEE", 97, 0, 26, R_COMUN, 0xD28F, 60, 48, 45, 42, 8 },  // 96 psiquico
  { "HYPNO", 0, 96, 0, R_EVO, 0xD28F, 85, 73, 70, 67, 8 },  // 97 psiquico
  { "KRABBY", 99, 0, 28, R_COMUN, 0x4C98, 30, 105, 90, 50, 1 },  // 98 agua
  { "KINGLER", 0, 98, 0, R_EVO, 0x4C98, 55, 130, 115, 75, 1 },  // 99 agua
  { "VOLTORB", 101, 0, 30, R_COMUN, 0xBCA1, 40, 30, 50, 100, 7 },  // 100 electrico
  { "ELECTRODE", 0, 100, 0, R_EVO, 0xBCA1, 60, 50, 70, 150, 7 },  // 101 electrico
  { "EXEGGCUTE", 103, 0, 30, R_COMUN, 0x3C49, 60, 40, 80, 40, 2 },  // 102 planta
  { "EXEGGUTOR", 0, 102, 0, R_EVO, 0x3C49, 95, 95, 85, 55, 2 },  // 103 planta
  { "CUBONE", 105, 0, 28, R_COMUN, 0xB447, 50, 50, 95, 35, 4 },  // 104 tierra
  { "MAROWAK", 0, 104, 0, R_EVO, 0xB447, 60, 80, 110, 45, 4 },  // 105 tierra
  { "HITMONLEE", 0, 236, 0, R_EVO, 0xA2A5, 50, 120, 53, 87, 0 },  // 106 lucha
  { "HITMONCHAN", 0, 236, 0, R_EVO, 0xA2A5, 50, 105, 79, 76, 0 },  // 107 lucha
  { "LICKITUNG", 463, 0, 30, R_RARO, 0x8C4D, 90, 55, 75, 30, 0 },  // 108 normal
  { "KOFFING", 110, 0, 35, R_COMUN, 0x8A73, 40, 65, 95, 35, 6 },  // 109 veneno
  { "WEEZING", 0, 109, 0, R_EVO, 0x8A73, 65, 90, 120, 60, 6 },  // 110 veneno
  { "RHYHORN", 112, 0, 42, R_RARO, 0xB447, 80, 85, 95, 25, 4 },  // 111 tierra
  { "RHYDON", 464, 111, 50, R_EVO, 0xB447, 105, 130, 120, 40, 4 },  // 112 tierra
  { "CHANSEY", 242, 440, 30, R_EVO, 0x8C4D, 250, 5, 5, 50, 0 },  // 113 normal
  { "TANGELA", 465, 0, 30, R_RARO, 0x3C49, 65, 55, 115, 60, 2 },  // 114 planta
  { "KANGASKHAN", 0, 0, 0, R_RARO, 0x8C4D, 105, 95, 80, 90, 0 },  // 115 normal
  { "HORSEA", 117, 0, 32, R_COMUN, 0x4C98, 30, 40, 70, 60, 1 },  // 116 agua
  { "SEADRA", 230, 116, 40, R_EVO, 0x4C98, 55, 65, 95, 85, 1 },  // 117 agua
  { "GOLDEEN", 119, 0, 33, R_COMUN, 0x4C98, 45, 67, 60, 63, 1 },  // 118 agua
  { "SEAKING", 0, 118, 0, R_EVO, 0x4C98, 80, 92, 65, 68, 1 },  // 119 agua
  { "STARYU", 121, 0, 30, R_COMUN, 0x4C98, 30, 45, 55, 85, 1 },  // 120 agua
  { "STARMIE", 0, 120, 0, R_EVO, 0x4C98, 60, 75, 85, 115, 1 },  // 121 agua
  { "MR. MIME", 0, 439, 0, R_EVO, 0xD28F, 40, 45, 65, 90, 8 },  // 122 psiquico
  { "SCYTHER", 212, 0, 40, R_RARO, 0x7CC4, 70, 110, 80, 105, 2 },  // 123 bicho
  { "JYNX", 0, 238, 0, R_EVO, 0x4DB8, 65, 50, 35, 95, 5 },  // 124 hielo
  { "ELECTABUZZ", 466, 239, 40, R_EVO, 0xBCA1, 65, 83, 57, 105, 7 },  // 125 electrico
  { "MAGMAR", 467, 240, 40, R_EVO, 0xEA87, 65, 95, 57, 93, 3 },  // 126 fuego
  { "PINSIR", 0, 0, 0, R_RARO, 0x7CC4, 65, 125, 100, 85, 2 },  // 127 bicho
  { "TAUROS", 0, 0, 0, R_RARO, 0x8C4D, 75, 100, 95, 110, 0 },  // 128 normal
  { "MAGIKARP", 130, 0, 20, R_COMUN, 0x4C98, 20, 10, 55, 80, 1 },  // 129 agua
  { "GYARADOS", 0, 129, 0, R_EVO, 0x4C98, 95, 125, 79, 81, 1 },  // 130 agua
  { "LAPRAS", 0, 0, 0, R_RARO, 0x4C98, 130, 85, 80, 60, 1 },  // 131 agua
  { "DITTO", 0, 0, 0, R_RARO, 0x8C4D, 48, 48, 48, 48, 0 },  // 132 normal
  { "EEVEE", 134, 0, 30, R_COMUN, 0x8C4D, 55, 55, 50, 55, 0 },  // 133 normal
  { "VAPOREON", 0, 133, 0, R_EVO, 0x4C98, 130, 65, 60, 65, 1 },  // 134 agua
  { "JOLTEON", 0, 133, 0, R_EVO, 0xBCA1, 65, 65, 60, 130, 7 },  // 135 electrico
  { "FLAREON", 0, 133, 0, R_EVO, 0xEA87, 65, 130, 60, 65, 3 },  // 136 fuego
  { "PORYGON", 233, 0, 40, R_RARO, 0x8C4D, 65, 60, 70, 40, 0 },  // 137 normal
  { "OMANYTE", 139, 0, 40, R_RARO, 0x9407, 35, 40, 100, 35, 1 },  // 138 roca
  { "OMASTAR", 0, 138, 0, R_EVO, 0x9407, 70, 60, 125, 55, 1 },  // 139 roca
  { "KABUTO", 141, 0, 40, R_RARO, 0x9407, 30, 80, 90, 55, 1 },  // 140 roca
  { "KABUTOPS", 0, 140, 0, R_EVO, 0x9407, 60, 115, 105, 80, 1 },  // 141 roca
  { "AERODACTYL", 0, 0, 0, R_RARO, 0x9407, 80, 105, 65, 130, 4 },  // 142 roca
  { "SNORLAX", 0, 446, 0, R_EVO, 0x8C4D, 160, 110, 65, 30, 0 },  // 143 normal
  { "ARTICUNO", 0, 0, 0, R_LEGENDARIO, 0x4DB8, 90, 85, 100, 85, 5 },  // 144 hielo
  { "ZAPDOS", 0, 0, 0, R_LEGENDARIO, 0xBCA1, 90, 90, 85, 100, 7 },  // 145 electrico
  { "MOLTRES", 0, 0, 0, R_LEGENDARIO, 0xEA87, 90, 100, 90, 90, 3 },  // 146 fuego
  { "DRATINI", 148, 0, 30, R_RARO, 0x5A98, 41, 64, 45, 50, 8 },  // 147 dragon
  { "DRAGONAIR", 149, 147, 55, R_EVO, 0x5A98, 61, 84, 65, 70, 8 },  // 148 dragon
  { "DRAGONITE", 0, 148, 0, R_EVO, 0x5A98, 91, 134, 95, 80, 8 },  // 149 dragon
  { "MEWTWO", 0, 0, 0, R_LEGENDARIO, 0xD28F, 106, 110, 90, 130, 8 },  // 150 psiquico
  { "MEW", 0, 0, 0, R_LEGENDARIO, 0xD28F, 100, 100, 100, 100, 8 },  // 151 psiquico
  { "CHIKORITA", 153, 0, 16, R_COMUN, 0x3C49, 45, 49, 65, 45, 2 },  // 152 planta
  { "BAYLEEF", 154, 152, 32, R_EVO, 0x3C49, 60, 62, 80, 60, 2 },  // 153 planta
  { "MEGANIUM", 0, 153, 0, R_EVO, 0x3C49, 80, 82, 100, 80, 2 },  // 154 planta
  { "CYNDAQUIL", 156, 0, 14, R_COMUN, 0xEA87, 39, 52, 43, 65, 3 },  // 155 fuego
  { "QUILAVA", 157, 155, 36, R_EVO, 0xEA87, 58, 64, 58, 80, 3 },  // 156 fuego
  { "TYPHLOSION", 0, 156, 0, R_EVO, 0xEA87, 78, 84, 78, 100, 3 },  // 157 fuego
  { "TOTODILE", 159, 0, 18, R_COMUN, 0x4C98, 50, 65, 64, 43, 1 },  // 158 agua
  { "CROCONAW", 160, 158, 30, R_EVO, 0x4C98, 65, 80, 80, 58, 1 },  // 159 agua
  { "FERALIGATR", 0, 159, 0, R_EVO, 0x4C98, 85, 105, 100, 78, 1 },  // 160 agua
  { "SENTRET", 162, 0, 15, R_COMUN, 0x8C4D, 35, 46, 34, 20, 0 },  // 161 normal
  { "FURRET", 0, 161, 0, R_EVO, 0x8C4D, 85, 76, 64, 90, 0 },  // 162 normal
  { "HOOTHOOT", 164, 0, 20, R_COMUN, 0x8C4D, 60, 30, 30, 50, 0 },  // 163 normal
  { "NOCTOWL", 0, 163, 0, R_EVO, 0x8C4D, 100, 50, 50, 70, 0 },  // 164 normal
  { "LEDYBA", 166, 0, 18, R_COMUN, 0x7CC4, 40, 20, 30, 55, 2 },  // 165 bicho
  { "LEDIAN", 0, 165, 0, R_EVO, 0x7CC4, 55, 35, 50, 85, 2 },  // 166 bicho
  { "SPINARAK", 168, 0, 22, R_COMUN, 0x7CC4, 40, 60, 40, 30, 2 },  // 167 bicho
  { "ARIADOS", 0, 167, 0, R_EVO, 0x7CC4, 70, 90, 70, 40, 2 },  // 168 bicho
  { "CROBAT", 0, 42, 0, R_EVO, 0x8A73, 85, 90, 80, 130, 6 },  // 169 veneno
  { "CHINCHOU", 171, 0, 27, R_COMUN, 0x4C98, 75, 38, 38, 67, 1 },  // 170 agua
  { "LANTURN", 0, 170, 0, R_EVO, 0x4C98, 125, 58, 58, 67, 1 },  // 171 agua
  { "PICHU", 25, 0, 15, R_COMUN, 0xBCA1, 20, 40, 15, 60, 7 },  // 172 electrico
  { "CLEFFA", 35, 0, 15, R_COMUN, 0x8C4D, 50, 25, 28, 15, 0 },  // 173 normal
  { "IGGLYBUFF", 39, 0, 15, R_COMUN, 0x8C4D, 90, 30, 15, 15, 0 },  // 174 normal
  { "TOGEPI", 176, 0, 15, R_COMUN, 0x8C4D, 35, 20, 65, 20, 0 },  // 175 normal
  { "TOGETIC", 468, 175, 30, R_EVO, 0x8C4D, 55, 40, 85, 40, 0 },  // 176 normal
  { "NATU", 178, 0, 25, R_COMUN, 0xD28F, 40, 50, 45, 70, 8 },  // 177 psiquico
  { "XATU", 0, 177, 0, R_EVO, 0xD28F, 65, 75, 70, 95, 8 },  // 178 psiquico
  { "MAREEP", 180, 0, 15, R_COMUN, 0xBCA1, 55, 40, 40, 35, 7 },  // 179 electrico
  { "FLAAFFY", 181, 179, 30, R_EVO, 0xBCA1, 70, 55, 55, 45, 7 },  // 180 electrico
  { "AMPHAROS", 0, 180, 0, R_EVO, 0xBCA1, 90, 75, 85, 55, 7 },  // 181 electrico
  { "BELLOSSOM", 0, 44, 0, R_EVO, 0x3C49, 75, 80, 95, 50, 2 },  // 182 planta
  { "MARILL", 184, 298, 23, R_EVO, 0x4C98, 70, 20, 50, 40, 1 },  // 183 agua
  { "AZUMARILL", 0, 183, 0, R_EVO, 0x4C98, 100, 50, 80, 50, 1 },  // 184 agua
  { "SUDOWOODO", 0, 438, 0, R_EVO, 0x9407, 70, 100, 115, 30, 4 },  // 185 roca
  { "POLITOED", 0, 61, 0, R_EVO, 0x4C98, 90, 75, 75, 70, 1 },  // 186 agua
  { "HOPPIP", 188, 0, 18, R_COMUN, 0x3C49, 35, 35, 40, 50, 2 },  // 187 planta
  { "SKIPLOOM", 189, 187, 27, R_EVO, 0x3C49, 55, 45, 50, 80, 2 },  // 188 planta
  { "JUMPLUFF", 0, 188, 0, R_EVO, 0x3C49, 75, 55, 70, 110, 2 },  // 189 planta
  { "AIPOM", 424, 0, 30, R_RARO, 0x8C4D, 55, 70, 55, 85, 0 },  // 190 normal
  { "SUNKERN", 192, 0, 30, R_COMUN, 0x3C49, 30, 30, 30, 30, 2 },  // 191 planta
  { "SUNFLORA", 0, 191, 0, R_EVO, 0x3C49, 75, 75, 55, 30, 2 },  // 192 planta
  { "YANMA", 469, 0, 30, R_COMUN, 0x7CC4, 65, 65, 45, 95, 2 },  // 193 bicho
  { "WOOPER", 195, 0, 20, R_COMUN, 0x4C98, 55, 45, 45, 15, 1 },  // 194 agua
  { "QUAGSIRE", 0, 194, 0, R_EVO, 0x4C98, 95, 85, 85, 35, 1 },  // 195 agua
  { "ESPEON", 0, 133, 0, R_EVO, 0xD28F, 65, 65, 60, 110, 8 },  // 196 psiquico
  { "UMBREON", 0, 133, 0, R_EVO, 0x5A48, 95, 65, 110, 65, 6 },  // 197 siniestro
  { "MURKROW", 430, 0, 30, R_RARO, 0x5A48, 60, 85, 42, 91, 6 },  // 198 siniestro
  { "SLOWKING", 0, 79, 0, R_EVO, 0x4C98, 95, 75, 80, 30, 1 },  // 199 agua
  { "MISDREAVUS", 429, 0, 30, R_RARO, 0x6AD3, 60, 60, 60, 85, 6 },  // 200 fantasma
  { "UNOWN", 0, 0, 0, R_COMUN, 0xD28F, 48, 72, 48, 48, 8 },  // 201 psiquico
  { "WOBBUFFET", 0, 360, 0, R_EVO, 0xD28F, 190, 33, 58, 33, 8 },  // 202 psiquico
  { "GIRAFARIG", 0, 0, 0, R_RARO, 0x8C4D, 70, 80, 65, 85, 0 },  // 203 normal
  { "PINECO", 205, 0, 31, R_COMUN, 0x7CC4, 50, 65, 90, 15, 2 },  // 204 bicho
  { "FORRETRESS", 0, 204, 0, R_EVO, 0x7CC4, 75, 90, 140, 40, 2 },  // 205 bicho
  { "DUNSPARCE", 0, 0, 0, R_COMUN, 0x8C4D, 100, 70, 70, 45, 0 },  // 206 normal
  { "GLIGAR", 472, 0, 30, R_RARO, 0xB447, 65, 75, 105, 85, 4 },  // 207 tierra
  { "STEELIX", 0, 95, 0, R_EVO, 0x7C53, 75, 85, 200, 30, 4 },  // 208 acero
  { "SNUBBULL", 210, 0, 23, R_COMUN, 0x8C4D, 60, 80, 50, 30, 0 },  // 209 normal
  { "GRANBULL", 0, 209, 0, R_EVO, 0x8C4D, 90, 120, 75, 45, 0 },  // 210 normal
  { "QWILFISH", 0, 0, 0, R_RARO, 0x4C98, 65, 95, 85, 85, 1 },  // 211 agua
  { "SCIZOR", 0, 123, 0, R_EVO, 0x7CC4, 70, 130, 100, 65, 2 },  // 212 bicho
  { "SHUCKLE", 0, 0, 0, R_COMUN, 0x7CC4, 20, 10, 230, 5, 2 },  // 213 bicho
  { "HERACROSS", 0, 0, 0, R_RARO, 0x7CC4, 80, 125, 75, 85, 2 },  // 214 bicho
  { "SNEASEL", 461, 0, 30, R_RARO, 0x5A48, 55, 95, 55, 115, 6 },  // 215 siniestro
  { "TEDDIURSA", 217, 0, 30, R_COMUN, 0x8C4D, 60, 80, 50, 40, 0 },  // 216 normal
  { "URSARING", 0, 216, 0, R_EVO, 0x8C4D, 90, 130, 75, 55, 0 },  // 217 normal
  { "SLUGMA", 219, 0, 38, R_COMUN, 0xEA87, 40, 40, 40, 20, 3 },  // 218 fuego
  { "MAGCARGO", 0, 218, 0, R_EVO, 0xEA87, 60, 50, 120, 30, 3 },  // 219 fuego
  { "SWINUB", 221, 0, 33, R_COMUN, 0x4DB8, 50, 50, 40, 50, 5 },  // 220 hielo
  { "PILOSWINE", 473, 220, 41, R_EVO, 0x4DB8, 100, 100, 80, 50, 5 },  // 221 hielo
  { "CORSOLA", 0, 0, 0, R_RARO, 0x4C98, 65, 55, 95, 35, 1 },  // 222 agua
  { "REMORAID", 224, 0, 25, R_COMUN, 0x4C98, 35, 65, 35, 65, 1 },  // 223 agua
  { "OCTILLERY", 0, 223, 0, R_EVO, 0x4C98, 75, 105, 75, 45, 1 },  // 224 agua
  { "DELIBIRD", 0, 0, 0, R_RARO, 0x4DB8, 45, 55, 45, 75, 5 },  // 225 hielo
  { "MANTINE", 0, 458, 0, R_EVO, 0x4C98, 85, 40, 70, 70, 1 },  // 226 agua
  { "SKARMORY", 0, 0, 0, R_RARO, 0x7C53, 65, 80, 140, 70, 4 },  // 227 acero
  { "HOUNDOUR", 229, 0, 24, R_COMUN, 0x5A48, 45, 60, 30, 65, 6 },  // 228 siniestro
  { "HOUNDOOM", 0, 228, 0, R_EVO, 0x5A48, 75, 90, 50, 95, 6 },  // 229 siniestro
  { "KINGDRA", 0, 117, 0, R_EVO, 0x4C98, 75, 95, 95, 85, 1 },  // 230 agua
  { "PHANPY", 232, 0, 25, R_COMUN, 0xB447, 90, 60, 60, 40, 4 },  // 231 tierra
  { "DONPHAN", 0, 231, 0, R_EVO, 0xB447, 90, 120, 120, 50, 4 },  // 232 tierra
  { "PORYGON2", 474, 137, 48, R_EVO, 0x8C4D, 85, 80, 90, 60, 0 },  // 233 normal
  { "STANTLER", 0, 0, 0, R_RARO, 0x8C4D, 73, 95, 62, 85, 0 },  // 234 normal
  { "SMEARGLE", 0, 0, 0, R_RARO, 0x8C4D, 55, 20, 35, 75, 0 },  // 235 normal
  { "TYROGUE", 106, 0, 20, R_COMUN, 0xA2A5, 35, 35, 35, 35, 0 },  // 236 lucha
  { "HITMONTOP", 0, 236, 0, R_EVO, 0xA2A5, 50, 95, 95, 70, 0 },  // 237 lucha
  { "SMOOCHUM", 124, 0, 30, R_RARO, 0x4DB8, 45, 30, 15, 65, 5 },  // 238 hielo
  { "ELEKID", 125, 0, 30, R_RARO, 0xBCA1, 45, 63, 37, 95, 7 },  // 239 electrico
  { "MAGBY", 126, 0, 30, R_RARO, 0xEA87, 45, 75, 37, 83, 3 },  // 240 fuego
  { "MILTANK", 0, 0, 0, R_RARO, 0x8C4D, 95, 80, 105, 100, 0 },  // 241 normal
  { "BLISSEY", 0, 113, 0, R_EVO, 0x8C4D, 255, 10, 10, 55, 0 },  // 242 normal
  { "RAIKOU", 0, 0, 0, R_LEGENDARIO, 0xBCA1, 90, 85, 75, 115, 7 },  // 243 electrico
  { "ENTEI", 0, 0, 0, R_LEGENDARIO, 0xEA87, 115, 115, 85, 100, 3 },  // 244 fuego
  { "SUICUNE", 0, 0, 0, R_LEGENDARIO, 0x4C98, 100, 75, 115, 85, 1 },  // 245 agua
  { "LARVITAR", 247, 0, 30, R_RARO, 0x9407, 50, 64, 50, 41, 4 },  // 246 roca
  { "PUPITAR", 248, 246, 55, R_EVO, 0x9407, 70, 84, 70, 51, 4 },  // 247 roca
  { "TYRANITAR", 0, 247, 0, R_EVO, 0x9407, 100, 134, 110, 61, 4 },  // 248 roca
  { "LUGIA", 0, 0, 0, R_LEGENDARIO, 0xD28F, 106, 90, 130, 110, 8 },  // 249 psiquico
  { "HO-OH", 0, 0, 0, R_LEGENDARIO, 0xEA87, 106, 130, 90, 90, 3 },  // 250 fuego
  { "CELEBI", 0, 0, 0, R_LEGENDARIO, 0xD28F, 100, 100, 100, 100, 8 },  // 251 psiquico
  { "TREECKO", 253, 0, 16, R_COMUN, 0x3C49, 40, 45, 35, 70, 2 },  // 252 planta
  { "GROVYLE", 254, 252, 36, R_EVO, 0x3C49, 50, 65, 45, 95, 2 },  // 253 planta
  { "SCEPTILE", 0, 253, 0, R_EVO, 0x3C49, 70, 85, 65, 120, 2 },  // 254 planta
  { "TORCHIC", 256, 0, 16, R_COMUN, 0xEA87, 45, 60, 40, 45, 3 },  // 255 fuego
  { "COMBUSKEN", 257, 255, 36, R_EVO, 0xEA87, 60, 85, 60, 55, 3 },  // 256 fuego
  { "BLAZIKEN", 0, 256, 0, R_EVO, 0xEA87, 80, 120, 70, 80, 3 },  // 257 fuego
  { "MUDKIP", 259, 0, 16, R_COMUN, 0x4C98, 50, 70, 50, 40, 1 },  // 258 agua
  { "MARSHTOMP", 260, 258, 36, R_EVO, 0x4C98, 70, 85, 70, 50, 1 },  // 259 agua
  { "SWAMPERT", 0, 259, 0, R_EVO, 0x4C98, 100, 110, 90, 60, 1 },  // 260 agua
  { "POOCHYENA", 262, 0, 18, R_COMUN, 0x5A48, 35, 55, 35, 35, 6 },  // 261 siniestro
  { "MIGHTYENA", 0, 261, 0, R_EVO, 0x5A48, 70, 90, 70, 70, 6 },  // 262 siniestro
  { "ZIGZAGOON", 264, 0, 20, R_COMUN, 0x8C4D, 38, 30, 41, 60, 0 },  // 263 normal
  { "LINOONE", 0, 263, 0, R_EVO, 0x8C4D, 78, 70, 61, 100, 0 },  // 264 normal
  { "WURMPLE", 266, 0, 7, R_COMUN, 0x7CC4, 45, 45, 35, 20, 2 },  // 265 bicho
  { "SILCOON", 267, 265, 15, R_EVO, 0x7CC4, 50, 35, 55, 15, 2 },  // 266 bicho
  { "BEAUTIFLY", 0, 266, 0, R_EVO, 0x7CC4, 60, 70, 50, 65, 2 },  // 267 bicho
  { "CASCOON", 269, 265, 15, R_EVO, 0x7CC4, 50, 35, 55, 15, 2 },  // 268 bicho
  { "DUSTOX", 0, 268, 0, R_EVO, 0x7CC4, 60, 50, 70, 65, 2 },  // 269 bicho
  { "LOTAD", 271, 0, 14, R_COMUN, 0x4C98, 40, 30, 30, 30, 1 },  // 270 agua
  { "LOMBRE", 272, 270, 30, R_EVO, 0x4C98, 60, 50, 50, 50, 1 },  // 271 agua
  { "LUDICOLO", 0, 271, 0, R_EVO, 0x4C98, 80, 70, 70, 70, 1 },  // 272 agua
  { "SEEDOT", 274, 0, 14, R_COMUN, 0x3C49, 40, 40, 50, 30, 2 },  // 273 planta
  { "NUZLEAF", 275, 273, 30, R_EVO, 0x3C49, 70, 70, 40, 60, 2 },  // 274 planta
  { "SHIFTRY", 0, 274, 0, R_EVO, 0x3C49, 90, 100, 60, 80, 2 },  // 275 planta
  { "TAILLOW", 277, 0, 22, R_COMUN, 0x8C4D, 40, 55, 30, 85, 0 },  // 276 normal
  { "SWELLOW", 0, 276, 0, R_EVO, 0x8C4D, 60, 85, 60, 125, 0 },  // 277 normal
  { "WINGULL", 279, 0, 25, R_COMUN, 0x4C98, 40, 30, 30, 85, 1 },  // 278 agua
  { "PELIPPER", 0, 278, 0, R_EVO, 0x4C98, 60, 50, 100, 65, 1 },  // 279 agua
  { "RALTS", 281, 0, 20, R_COMUN, 0xD28F, 28, 25, 25, 40, 8 },  // 280 psiquico
  { "KIRLIA", 282, 280, 30, R_EVO, 0xD28F, 38, 35, 35, 50, 8 },  // 281 psiquico
  { "GARDEVOIR", 0, 281, 0, R_EVO, 0xD28F, 68, 65, 65, 80, 8 },  // 282 psiquico
  { "SURSKIT", 284, 0, 22, R_COMUN, 0x7CC4, 40, 30, 32, 65, 2 },  // 283 bicho
  { "MASQUERAIN", 0, 283, 0, R_EVO, 0x7CC4, 70, 60, 62, 80, 2 },  // 284 bicho
  { "SHROOMISH", 286, 0, 23, R_COMUN, 0x3C49, 60, 40, 60, 35, 2 },  // 285 planta
  { "BRELOOM", 0, 285, 0, R_EVO, 0x3C49, 60, 130, 80, 70, 2 },  // 286 planta
  { "SLAKOTH", 288, 0, 18, R_COMUN, 0x8C4D, 60, 60, 60, 30, 0 },  // 287 normal
  { "VIGOROTH", 289, 287, 36, R_EVO, 0x8C4D, 80, 80, 80, 90, 0 },  // 288 normal
  { "SLAKING", 0, 288, 0, R_EVO, 0x8C4D, 150, 160, 100, 100, 0 },  // 289 normal
  { "NINCADA", 291, 0, 20, R_COMUN, 0x7CC4, 31, 45, 90, 40, 2 },  // 290 bicho
  { "NINJASK", 0, 290, 0, R_EVO, 0x7CC4, 61, 90, 45, 160, 2 },  // 291 bicho
  { "SHEDINJA", 0, 290, 0, R_EVO, 0x7CC4, 1, 90, 45, 40, 2 },  // 292 bicho
  { "WHISMUR", 294, 0, 20, R_COMUN, 0x8C4D, 64, 51, 23, 28, 0 },  // 293 normal
  { "LOUDRED", 295, 293, 40, R_EVO, 0x8C4D, 84, 71, 43, 48, 0 },  // 294 normal
  { "EXPLOUD", 0, 294, 0, R_EVO, 0x8C4D, 104, 91, 63, 68, 0 },  // 295 normal
  { "MAKUHITA", 297, 0, 24, R_COMUN, 0xA2A5, 72, 60, 30, 25, 0 },  // 296 lucha
  { "HARIYAMA", 0, 296, 0, R_EVO, 0xA2A5, 144, 120, 60, 50, 0 },  // 297 lucha
  { "AZURILL", 183, 0, 15, R_COMUN, 0x8C4D, 50, 20, 40, 20, 0 },  // 298 normal
  { "NOSEPASS", 476, 0, 30, R_COMUN, 0x9407, 30, 45, 135, 30, 4 },  // 299 roca
  { "SKITTY", 301, 0, 30, R_COMUN, 0x8C4D, 50, 45, 45, 50, 0 },  // 300 normal
  { "DELCATTY", 0, 300, 0, R_EVO, 0x8C4D, 70, 65, 65, 90, 0 },  // 301 normal
  { "SABLEYE", 0, 0, 0, R_RARO, 0x5A48, 50, 75, 75, 50, 6 },  // 302 siniestro
  { "MAWILE", 0, 0, 0, R_RARO, 0x7C53, 50, 85, 85, 50, 4 },  // 303 acero
  { "ARON", 305, 0, 32, R_COMUN, 0x7C53, 50, 70, 100, 30, 4 },  // 304 acero
  { "LAIRON", 306, 304, 42, R_EVO, 0x7C53, 60, 90, 140, 40, 4 },  // 305 acero
  { "AGGRON", 0, 305, 0, R_EVO, 0x7C53, 70, 110, 180, 50, 4 },  // 306 acero
  { "MEDITITE", 308, 0, 37, R_COMUN, 0xA2A5, 30, 40, 55, 60, 0 },  // 307 lucha
  { "MEDICHAM", 0, 307, 0, R_EVO, 0xA2A5, 60, 60, 75, 80, 0 },  // 308 lucha
  { "ELECTRIKE", 310, 0, 26, R_COMUN, 0xBCA1, 40, 45, 40, 65, 7 },  // 309 electrico
  { "MANECTRIC", 0, 309, 0, R_EVO, 0xBCA1, 70, 75, 60, 105, 7 },  // 310 electrico
  { "PLUSLE", 0, 0, 0, R_COMUN, 0xBCA1, 60, 50, 40, 95, 7 },  // 311 electrico
  { "MINUN", 0, 0, 0, R_COMUN, 0xBCA1, 60, 40, 50, 95, 7 },  // 312 electrico
  { "VOLBEAT", 0, 0, 0, R_COMUN, 0x7CC4, 65, 73, 75, 85, 2 },  // 313 bicho
  { "ILLUMISE", 0, 0, 0, R_COMUN, 0x7CC4, 65, 47, 75, 85, 2 },  // 314 bicho
  { "ROSELIA", 407, 406, 30, R_EVO, 0x3C49, 50, 60, 45, 65, 2 },  // 315 planta
  { "GULPIN", 317, 0, 26, R_COMUN, 0x8A73, 70, 43, 53, 40, 6 },  // 316 veneno
  { "SWALOT", 0, 316, 0, R_EVO, 0x8A73, 100, 73, 83, 55, 6 },  // 317 veneno
  { "CARVANHA", 319, 0, 30, R_COMUN, 0x4C98, 45, 90, 20, 65, 1 },  // 318 agua
  { "SHARPEDO", 0, 318, 0, R_EVO, 0x4C98, 70, 120, 40, 95, 1 },  // 319 agua
  { "WAILMER", 321, 0, 40, R_COMUN, 0x4C98, 130, 70, 35, 60, 1 },  // 320 agua
  { "WAILORD", 0, 320, 0, R_EVO, 0x4C98, 170, 90, 45, 60, 1 },  // 321 agua
  { "NUMEL", 323, 0, 33, R_COMUN, 0xEA87, 60, 60, 40, 35, 3 },  // 322 fuego
  { "CAMERUPT", 0, 322, 0, R_EVO, 0xEA87, 70, 100, 70, 40, 3 },  // 323 fuego
  { "TORKOAL", 0, 0, 0, R_COMUN, 0xEA87, 70, 85, 140, 20, 3 },  // 324 fuego
  { "SPOINK", 326, 0, 32, R_COMUN, 0xD28F, 60, 25, 35, 60, 8 },  // 325 psiquico
  { "GRUMPIG", 0, 325, 0, R_EVO, 0xD28F, 80, 45, 65, 80, 8 },  // 326 psiquico
  { "SPINDA", 0, 0, 0, R_COMUN, 0x8C4D, 60, 60, 60, 60, 0 },  // 327 normal
  { "TRAPINCH", 329, 0, 35, R_COMUN, 0xB447, 45, 100, 45, 10, 4 },  // 328 tierra
  { "VIBRAVA", 330, 328, 45, R_EVO, 0xB447, 50, 70, 50, 70, 4 },  // 329 tierra
  { "FLYGON", 0, 329, 0, R_EVO, 0xB447, 80, 100, 80, 100, 4 },  // 330 tierra
  { "CACNEA", 332, 0, 32, R_COMUN, 0x3C49, 50, 85, 40, 35, 2 },  // 331 planta
  { "CACTURNE", 0, 331, 0, R_EVO, 0x3C49, 70, 115, 60, 55, 2 },  // 332 planta
  { "SWABLU", 334, 0, 35, R_COMUN, 0x8C4D, 45, 40, 60, 50, 0 },  // 333 normal
  { "ALTARIA", 0, 333, 0, R_EVO, 0x5A98, 75, 70, 90, 80, 8 },  // 334 dragon
  { "ZANGOOSE", 0, 0, 0, R_COMUN, 0x8C4D, 73, 115, 60, 90, 0 },  // 335 normal
  { "SEVIPER", 0, 0, 0, R_COMUN, 0x8A73, 73, 100, 60, 65, 6 },  // 336 veneno
  { "LUNATONE", 0, 0, 0, R_RARO, 0x9407, 90, 55, 65, 70, 4 },  // 337 roca
  { "SOLROCK", 0, 0, 0, R_RARO, 0x9407, 90, 95, 85, 70, 4 },  // 338 roca
  { "BARBOACH", 340, 0, 30, R_COMUN, 0x4C98, 50, 48, 43, 60, 1 },  // 339 agua
  { "WHISCASH", 0, 339, 0, R_EVO, 0x4C98, 110, 78, 73, 60, 1 },  // 340 agua
  { "CORPHISH", 342, 0, 30, R_COMUN, 0x4C98, 43, 80, 65, 35, 1 },  // 341 agua
  { "CRAWDAUNT", 0, 341, 0, R_EVO, 0x4C98, 63, 120, 85, 55, 1 },  // 342 agua
  { "BALTOY", 344, 0, 36, R_COMUN, 0xB447, 40, 40, 55, 55, 4 },  // 343 tierra
  { "CLAYDOL", 0, 343, 0, R_EVO, 0xB447, 60, 70, 105, 75, 4 },  // 344 tierra
  { "LILEEP", 346, 0, 40, R_RARO, 0x9407, 66, 41, 77, 23, 4 },  // 345 roca
  { "CRADILY", 0, 345, 0, R_EVO, 0x9407, 86, 81, 97, 43, 4 },  // 346 roca
  { "ANORITH", 348, 0, 40, R_RARO, 0x9407, 45, 95, 50, 75, 4 },  // 347 roca
  { "ARMALDO", 0, 347, 0, R_EVO, 0x9407, 75, 125, 100, 45, 4 },  // 348 roca
  { "FEEBAS", 350, 0, 30, R_COMUN, 0x4C98, 20, 15, 20, 80, 1 },  // 349 agua
  { "MILOTIC", 0, 349, 0, R_EVO, 0x4C98, 95, 60, 79, 81, 1 },  // 350 agua
  { "CASTFORM", 0, 0, 0, R_RARO, 0x8C4D, 70, 70, 70, 70, 0 },  // 351 normal
  { "KECLEON", 0, 0, 0, R_COMUN, 0x8C4D, 60, 90, 70, 40, 0 },  // 352 normal
  { "SHUPPET", 354, 0, 37, R_COMUN, 0x6AD3, 44, 75, 35, 45, 6 },  // 353 fantasma
  { "BANETTE", 0, 353, 0, R_EVO, 0x6AD3, 64, 115, 65, 65, 6 },  // 354 fantasma
  { "DUSKULL", 356, 0, 37, R_COMUN, 0x6AD3, 20, 40, 90, 25, 6 },  // 355 fantasma
  { "DUSCLOPS", 477, 355, 45, R_EVO, 0x6AD3, 40, 70, 130, 25, 6 },  // 356 fantasma
  { "TROPIUS", 0, 0, 0, R_COMUN, 0x3C49, 99, 68, 83, 51, 2 },  // 357 planta
  { "CHIMECHO", 0, 433, 0, R_EVO, 0xD28F, 75, 50, 80, 65, 8 },  // 358 psiquico
  { "ABSOL", 0, 0, 0, R_RARO, 0x5A48, 65, 130, 60, 75, 6 },  // 359 siniestro
  { "WYNAUT", 202, 0, 15, R_COMUN, 0xD28F, 95, 23, 48, 23, 8 },  // 360 psiquico
  { "SNORUNT", 362, 0, 42, R_COMUN, 0x4DB8, 50, 50, 50, 50, 5 },  // 361 hielo
  { "GLALIE", 0, 361, 0, R_EVO, 0x4DB8, 80, 80, 80, 80, 5 },  // 362 hielo
  { "SPHEAL", 364, 0, 32, R_COMUN, 0x4DB8, 70, 40, 50, 25, 5 },  // 363 hielo
  { "SEALEO", 365, 363, 44, R_EVO, 0x4DB8, 90, 60, 70, 45, 5 },  // 364 hielo
  { "WALREIN", 0, 364, 0, R_EVO, 0x4DB8, 110, 80, 90, 65, 5 },  // 365 hielo
  { "CLAMPERL", 367, 0, 40, R_COMUN, 0x4C98, 35, 64, 85, 32, 1 },  // 366 agua
  { "HUNTAIL", 0, 366, 0, R_EVO, 0x4C98, 55, 104, 105, 52, 1 },  // 367 agua
  { "GOREBYSS", 0, 366, 0, R_EVO, 0x4C98, 55, 84, 105, 52, 1 },  // 368 agua
  { "RELICANTH", 0, 0, 0, R_RARO, 0x4C98, 100, 90, 130, 55, 1 },  // 369 agua
  { "LUVDISC", 0, 0, 0, R_COMUN, 0x4C98, 43, 30, 55, 97, 1 },  // 370 agua
  { "BAGON", 372, 0, 30, R_RARO, 0x5A98, 45, 75, 60, 50, 8 },  // 371 dragon
  { "SHELGON", 373, 371, 50, R_EVO, 0x5A98, 65, 95, 100, 50, 8 },  // 372 dragon
  { "SALAMENCE", 0, 372, 0, R_EVO, 0x5A98, 95, 135, 80, 100, 8 },  // 373 dragon
  { "BELDUM", 375, 0, 20, R_RARO, 0x7C53, 40, 55, 80, 30, 4 },  // 374 acero
  { "METANG", 376, 374, 45, R_EVO, 0x7C53, 60, 75, 100, 50, 4 },  // 375 acero
  { "METAGROSS", 0, 375, 0, R_EVO, 0x7C53, 80, 135, 130, 70, 4 },  // 376 acero
  { "REGIROCK", 0, 0, 0, R_LEGENDARIO, 0x9407, 80, 100, 200, 50, 4 },  // 377 roca
  { "REGICE", 0, 0, 0, R_LEGENDARIO, 0x4DB8, 80, 50, 100, 50, 5 },  // 378 hielo
  { "REGISTEEL", 0, 0, 0, R_LEGENDARIO, 0x7C53, 80, 75, 150, 50, 4 },  // 379 acero
  { "LATIAS", 0, 0, 0, R_LEGENDARIO, 0x5A98, 80, 80, 90, 110, 8 },  // 380 dragon
  { "LATIOS", 0, 0, 0, R_LEGENDARIO, 0x5A98, 80, 90, 80, 110, 8 },  // 381 dragon
  { "KYOGRE", 0, 0, 0, R_LEGENDARIO, 0x4C98, 100, 100, 90, 90, 1 },  // 382 agua
  { "GROUDON", 0, 0, 0, R_LEGENDARIO, 0xB447, 100, 150, 140, 90, 4 },  // 383 tierra
  { "RAYQUAZA", 0, 0, 0, R_LEGENDARIO, 0x5A98, 105, 150, 90, 95, 8 },  // 384 dragon
  { "JIRACHI", 0, 0, 0, R_LEGENDARIO, 0x7C53, 100, 100, 100, 100, 4 },  // 385 acero
  { "DEOXYS", 0, 0, 0, R_LEGENDARIO, 0xD28F, 50, 150, 50, 150, 8 },  // 386 psiquico
  { "TURTWIG", 388, 0, 18, R_COMUN, 0x3C49, 55, 68, 64, 31, 2 },  // 387 planta
  { "GROTLE", 389, 387, 32, R_EVO, 0x3C49, 75, 89, 85, 36, 2 },  // 388 planta
  { "TORTERRA", 0, 388, 0, R_EVO, 0x3C49, 95, 109, 105, 56, 2 },  // 389 planta
  { "CHIMCHAR", 391, 0, 14, R_COMUN, 0xEA87, 44, 58, 44, 61, 3 },  // 390 fuego
  { "MONFERNO", 392, 390, 36, R_EVO, 0xEA87, 64, 78, 52, 81, 3 },  // 391 fuego
  { "INFERNAPE", 0, 391, 0, R_EVO, 0xEA87, 76, 104, 71, 108, 3 },  // 392 fuego
  { "PIPLUP", 394, 0, 16, R_COMUN, 0x4C98, 53, 51, 53, 40, 1 },  // 393 agua
  { "PRINPLUP", 395, 393, 36, R_EVO, 0x4C98, 64, 66, 68, 50, 1 },  // 394 agua
  { "EMPOLEON", 0, 394, 0, R_EVO, 0x4C98, 84, 86, 88, 60, 1 },  // 395 agua
  { "STARLY", 397, 0, 14, R_COMUN, 0x8C4D, 40, 55, 30, 60, 0 },  // 396 normal
  { "STARAVIA", 398, 396, 34, R_EVO, 0x8C4D, 55, 75, 50, 80, 0 },  // 397 normal
  { "STARAPTOR", 0, 397, 0, R_EVO, 0x8C4D, 85, 120, 70, 100, 0 },  // 398 normal
  { "BIDOOF", 400, 0, 15, R_COMUN, 0x8C4D, 59, 45, 40, 31, 0 },  // 399 normal
  { "BIBAREL", 0, 399, 0, R_EVO, 0x8C4D, 79, 85, 60, 71, 0 },  // 400 normal
  { "KRICKETOT", 402, 0, 10, R_COMUN, 0x7CC4, 37, 25, 41, 25, 2 },  // 401 bicho
  { "KRICKETUNE", 0, 401, 0, R_EVO, 0x7CC4, 77, 85, 51, 65, 2 },  // 402 bicho
  { "SHINX", 404, 0, 15, R_COMUN, 0xBCA1, 45, 65, 34, 45, 7 },  // 403 electrico
  { "LUXIO", 405, 403, 30, R_EVO, 0xBCA1, 60, 85, 49, 60, 7 },  // 404 electrico
  { "LUXRAY", 0, 404, 0, R_EVO, 0xBCA1, 80, 120, 79, 70, 7 },  // 405 electrico
  { "BUDEW", 315, 0, 15, R_COMUN, 0x3C49, 40, 30, 35, 55, 2 },  // 406 planta
  { "ROSERADE", 0, 315, 0, R_EVO, 0x3C49, 60, 70, 65, 90, 2 },  // 407 planta
  { "CRANIDOS", 409, 0, 30, R_RARO, 0x9407, 67, 125, 40, 58, 4 },  // 408 roca
  { "RAMPARDOS", 0, 408, 0, R_EVO, 0x9407, 97, 165, 60, 58, 4 },  // 409 roca
  { "SHIELDON", 411, 0, 30, R_RARO, 0x9407, 30, 42, 118, 30, 4 },  // 410 roca
  { "BASTIODON", 0, 410, 0, R_EVO, 0x9407, 60, 52, 168, 30, 4 },  // 411 roca
  { "BURMY", 413, 0, 20, R_COMUN, 0x7CC4, 40, 29, 45, 36, 2 },  // 412 bicho
  { "WORMADAM", 0, 412, 0, R_EVO, 0x7CC4, 60, 59, 85, 36, 2 },  // 413 bicho
  { "MOTHIM", 0, 412, 0, R_EVO, 0x7CC4, 70, 94, 50, 66, 2 },  // 414 bicho
  { "COMBEE", 416, 0, 21, R_COMUN, 0x7CC4, 30, 30, 42, 70, 2 },  // 415 bicho
  { "VESPIQUEN", 0, 415, 0, R_EVO, 0x7CC4, 70, 80, 102, 40, 2 },  // 416 bicho
  { "PACHIRISU", 0, 0, 0, R_COMUN, 0xBCA1, 60, 45, 70, 95, 7 },  // 417 electrico
  { "BUIZEL", 419, 0, 26, R_COMUN, 0x4C98, 55, 65, 35, 85, 1 },  // 418 agua
  { "FLOATZEL", 0, 418, 0, R_EVO, 0x4C98, 85, 105, 55, 115, 1 },  // 419 agua
  { "CHERUBI", 421, 0, 25, R_COMUN, 0x3C49, 45, 35, 45, 35, 2 },  // 420 planta
  { "CHERRIM", 0, 420, 0, R_EVO, 0x3C49, 70, 60, 70, 85, 2 },  // 421 planta
  { "SHELLOS", 423, 0, 30, R_COMUN, 0x4C98, 76, 48, 48, 34, 1 },  // 422 agua
  { "GASTRODON", 0, 422, 0, R_EVO, 0x4C98, 111, 83, 68, 39, 1 },  // 423 agua
  { "AMBIPOM", 0, 190, 0, R_EVO, 0x8C4D, 75, 100, 66, 115, 0 },  // 424 normal
  { "DRIFLOON", 426, 0, 28, R_COMUN, 0x6AD3, 90, 50, 34, 70, 6 },  // 425 fantasma
  { "DRIFBLIM", 0, 425, 0, R_EVO, 0x6AD3, 150, 80, 44, 80, 6 },  // 426 fantasma
  { "BUNEARY", 428, 0, 30, R_COMUN, 0x8C4D, 55, 66, 44, 85, 0 },  // 427 normal
  { "LOPUNNY", 0, 427, 0, R_EVO, 0x8C4D, 65, 76, 84, 105, 0 },  // 428 normal
  { "MISMAGIUS", 0, 200, 0, R_EVO, 0x6AD3, 60, 60, 60, 105, 6 },  // 429 fantasma
  { "HONCHKROW", 0, 198, 0, R_EVO, 0x5A48, 100, 125, 52, 71, 6 },  // 430 siniestro
  { "GLAMEOW", 432, 0, 38, R_COMUN, 0x8C4D, 49, 55, 42, 85, 0 },  // 431 normal
  { "PURUGLY", 0, 431, 0, R_EVO, 0x8C4D, 71, 82, 64, 112, 0 },  // 432 normal
  { "CHINGLING", 358, 0, 15, R_COMUN, 0xD28F, 45, 30, 50, 45, 8 },  // 433 psiquico
  { "STUNKY", 435, 0, 34, R_COMUN, 0x8A73, 63, 63, 47, 74, 6 },  // 434 veneno
  { "SKUNTANK", 0, 434, 0, R_EVO, 0x8A73, 103, 93, 67, 84, 6 },  // 435 veneno
  { "BRONZOR", 437, 0, 33, R_COMUN, 0x7C53, 57, 24, 86, 23, 4 },  // 436 acero
  { "BRONZONG", 0, 436, 0, R_EVO, 0x7C53, 67, 89, 116, 33, 4 },  // 437 acero
  { "BONSLY", 185, 0, 15, R_COMUN, 0x9407, 50, 80, 95, 10, 4 },  // 438 roca
  { "MIME JR.", 122, 0, 15, R_COMUN, 0xD28F, 20, 25, 45, 60, 8 },  // 439 psiquico
  { "HAPPINY", 113, 0, 15, R_COMUN, 0x8C4D, 100, 5, 5, 30, 0 },  // 440 normal
  { "CHATOT", 0, 0, 0, R_RARO, 0x8C4D, 76, 65, 45, 91, 0 },  // 441 normal
  { "SPIRITOMB", 0, 0, 0, R_COMUN, 0x6AD3, 50, 92, 108, 35, 6 },  // 442 fantasma
  { "GIBLE", 444, 0, 24, R_RARO, 0x5A98, 58, 70, 45, 42, 8 },  // 443 dragon
  { "GABITE", 445, 443, 48, R_EVO, 0x5A98, 68, 90, 65, 82, 8 },  // 444 dragon
  { "GARCHOMP", 0, 444, 0, R_EVO, 0x5A98, 108, 130, 95, 102, 8 },  // 445 dragon
  { "MUNCHLAX", 143, 0, 15, R_RARO, 0x8C4D, 135, 85, 40, 5, 0 },  // 446 normal
  { "RIOLU", 448, 0, 15, R_COMUN, 0xA2A5, 40, 70, 40, 60, 0 },  // 447 lucha
  { "LUCARIO", 0, 447, 0, R_EVO, 0xA2A5, 70, 110, 70, 90, 0 },  // 448 lucha
  { "HIPPOPOTAS", 450, 0, 34, R_COMUN, 0xB447, 68, 72, 78, 32, 4 },  // 449 tierra
  { "HIPPOWDON", 0, 449, 0, R_EVO, 0xB447, 108, 112, 118, 47, 4 },  // 450 tierra
  { "SKORUPI", 452, 0, 40, R_COMUN, 0x8A73, 40, 50, 90, 65, 6 },  // 451 veneno
  { "DRAPION", 0, 451, 0, R_EVO, 0x8A73, 70, 90, 110, 95, 6 },  // 452 veneno
  { "CROAGUNK", 454, 0, 37, R_COMUN, 0x8A73, 48, 61, 40, 50, 6 },  // 453 veneno
  { "TOXICROAK", 0, 453, 0, R_EVO, 0x8A73, 83, 106, 65, 85, 6 },  // 454 veneno
  { "CARNIVINE", 0, 0, 0, R_COMUN, 0x3C49, 74, 100, 72, 46, 2 },  // 455 planta
  { "FINNEON", 457, 0, 31, R_COMUN, 0x4C98, 49, 49, 56, 66, 1 },  // 456 agua
  { "LUMINEON", 0, 456, 0, R_EVO, 0x4C98, 69, 69, 76, 91, 1 },  // 457 agua
  { "MANTYKE", 226, 0, 15, R_RARO, 0x4C98, 45, 20, 50, 50, 1 },  // 458 agua
  { "SNOVER", 460, 0, 40, R_COMUN, 0x3C49, 60, 62, 50, 40, 2 },  // 459 planta
  { "ABOMASNOW", 0, 459, 0, R_EVO, 0x3C49, 90, 92, 75, 60, 2 },  // 460 planta
  { "WEAVILE", 0, 215, 0, R_EVO, 0x5A48, 70, 120, 65, 125, 6 },  // 461 siniestro
  { "MAGNEZONE", 0, 82, 0, R_EVO, 0xBCA1, 70, 70, 115, 60, 7 },  // 462 electrico
  { "LICKILICKY", 0, 108, 0, R_EVO, 0x8C4D, 110, 85, 95, 50, 0 },  // 463 normal
  { "RHYPERIOR", 0, 112, 0, R_EVO, 0xB447, 115, 140, 130, 40, 4 },  // 464 tierra
  { "TANGROWTH", 0, 114, 0, R_EVO, 0x3C49, 100, 100, 125, 50, 2 },  // 465 planta
  { "ELECTIVIRE", 0, 125, 0, R_EVO, 0xBCA1, 75, 123, 67, 95, 7 },  // 466 electrico
  { "MAGMORTAR", 0, 126, 0, R_EVO, 0xEA87, 75, 95, 67, 83, 3 },  // 467 fuego
  { "TOGEKISS", 0, 176, 0, R_EVO, 0x8C4D, 85, 50, 95, 80, 0 },  // 468 normal
  { "YANMEGA", 0, 193, 0, R_EVO, 0x7CC4, 86, 76, 86, 95, 2 },  // 469 bicho
  { "LEAFEON", 0, 133, 0, R_EVO, 0x3C49, 65, 110, 130, 95, 2 },  // 470 planta
  { "GLACEON", 0, 133, 0, R_EVO, 0x4DB8, 65, 60, 110, 65, 5 },  // 471 hielo
  { "GLISCOR", 0, 207, 0, R_EVO, 0xB447, 75, 95, 125, 95, 4 },  // 472 tierra
  { "MAMOSWINE", 0, 221, 0, R_EVO, 0x4DB8, 110, 130, 80, 80, 5 },  // 473 hielo
  { "PORYGON-Z", 0, 233, 0, R_EVO, 0x8C4D, 85, 80, 70, 90, 0 },  // 474 normal
  { "GALLADE", 0, 281, 0, R_EVO, 0xD28F, 68, 125, 65, 80, 8 },  // 475 psiquico
  { "PROBOPASS", 0, 299, 0, R_EVO, 0x9407, 60, 55, 145, 40, 4 },  // 476 roca
  { "DUSKNOIR", 0, 356, 0, R_EVO, 0x6AD3, 45, 100, 135, 45, 6 },  // 477 fantasma
  { "FROSLASS", 0, 361, 0, R_EVO, 0x4DB8, 70, 80, 70, 110, 5 },  // 478 hielo
  { "ROTOM", 0, 0, 0, R_RARO, 0xBCA1, 50, 50, 77, 91, 7 },  // 479 electrico
  { "UXIE", 0, 0, 0, R_LEGENDARIO, 0xD28F, 75, 75, 130, 95, 8 },  // 480 psiquico
  { "MESPRIT", 0, 0, 0, R_LEGENDARIO, 0xD28F, 80, 105, 105, 80, 8 },  // 481 psiquico
  { "AZELF", 0, 0, 0, R_LEGENDARIO, 0xD28F, 75, 125, 70, 115, 8 },  // 482 psiquico
  { "DIALGA", 0, 0, 0, R_LEGENDARIO, 0x7C53, 100, 120, 120, 90, 4 },  // 483 acero
  { "PALKIA", 0, 0, 0, R_LEGENDARIO, 0x4C98, 90, 120, 100, 100, 1 },  // 484 agua
  { "HEATRAN", 0, 0, 0, R_LEGENDARIO, 0xEA87, 91, 90, 106, 77, 3 },  // 485 fuego
  { "REGIGIGAS", 0, 0, 0, R_LEGENDARIO, 0x8C4D, 110, 160, 110, 100, 0 },  // 486 normal
  { "GIRATINA", 0, 0, 0, R_LEGENDARIO, 0x6AD3, 150, 100, 120, 90, 6 },  // 487 fantasma
  { "CRESSELIA", 0, 0, 0, R_LEGENDARIO, 0xD28F, 120, 70, 110, 85, 8 },  // 488 psiquico
  { "PHIONE", 0, 0, 0, R_LEGENDARIO, 0x4C98, 80, 80, 80, 80, 1 },  // 489 agua
  { "MANAPHY", 0, 0, 0, R_LEGENDARIO, 0x4C98, 100, 100, 100, 100, 1 },  // 490 agua
  { "DARKRAI", 0, 0, 0, R_LEGENDARIO, 0x5A48, 70, 90, 90, 125, 6 },  // 491 siniestro
  { "SHAYMIN", 0, 0, 0, R_LEGENDARIO, 0x3C49, 100, 100, 100, 100, 2 },  // 492 planta
  { "ARCEUS", 0, 0, 0, R_LEGENDARIO, 0x8C4D, 120, 120, 120, 120, 0 },  // 493 normal
};

// Nombres oficiales por idioma. FR y DE son los unicos latinos que difieren
// del ingles en gen 1 (ES/IT/PT usan el de DEX_TBL); JA y KO van en UTF-8,
// que se pinta con la fuente U8g2. nullptr = sin nombre propio.
static const char *const DEX_NAME_FR[DEX_COUNT + 1] = {
  nullptr, "BULBIZARRE", "HERBIZARRE", "FLORIZARRE",
  "SALAMECHE", "REPTINCEL", "DRACAUFEU", "CARAPUCE",
  "CARABAFFE", "TORTANK", "CHENIPAN", "CHRYSACIER",
  "PAPILUSION", "ASPICOT", "COCONFORT", "DARDARGNAN",
  "ROUCOOL", "ROUCOUPS", "ROUCARNAGE", nullptr,
  "RATTATAC", "PIAFABEC", "RAPASDEPIC", "ABO",
  nullptr, nullptr, nullptr, "SABELETTE",
  "SABLAIREAU", nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, "MELOFEE",
  "MELODELFE", "GOUPIX", "FEUNARD", "RONDOUDOU",
  "GRODOUDOU", "NOSFERAPTI", "NOSFERALTO", "MYSTHERBE",
  "ORTIDE", "RAFFLESIA", nullptr, nullptr,
  "MIMITOSS", "AEROMITE", "TAUPIQUEUR", "TRIOPIKEUR",
  "MIAOUSS", nullptr, "PSYKOKWAK", "AKWAKWAK",
  "FEROSINGE", "COLOSSINGE", "CANINOS", "ARCANIN",
  "PTITARD", "TETARTE", "TARTARD", nullptr,
  nullptr, nullptr, "MACHOC", "MACHOPEUR",
  "MACKOGNEUR", "CHETIFLOR", "BOUSTIFLOR", "EMPIFLOR",
  nullptr, nullptr, "RACAILLOU", "GRAVALANCH",
  "GROLEM", nullptr, "GALOPA", "RAMOLOSS",
  "FLAGADOSS", "MAGNETI", nullptr, "CANARTICHO",
  nullptr, nullptr, "OTARIA", "LAMANTINE",
  "TADMORV", "GROTADMORV", "KOKIYAS", "CRUSTABRI",
  "FANTOMINUS", "SPECTRUM", "ECTOPLASMA", nullptr,
  "SOPORIFIK", "HYPNOMADE", nullptr, "KRABBOSS",
  "VOLTORBE", nullptr, "NOEUNOEUF", "NOADKOKO",
  "OSSELAIT", "OSSATUEUR", "KICKLEE", "TYGNON",
  "EXCELANGUE", "SMOGO", "SMOGOGO", "RHINOCORNE",
  "RHINOFEROS", "LEVEINARD", "SAQUEDENEU", "KANGOUREX",
  "HYPOTREMPE", "HYPOCEAN", "POISSIRENE", "POISSOROY",
  "STARI", "STAROSS", "M. MIME", "INSECATEUR",
  "LIPPOUTOU", "ELEKTEK", nullptr, "SCARABRUTE",
  nullptr, "MAGICARPE", "LEVIATOR", "LOKHLASS",
  "METAMORPH", "EVOLI", "AQUALI", "VOLTALI",
  "PYROLI", nullptr, "AMONITA", "AMONISTAR",
  nullptr, nullptr, "PTERA", "RONFLEX",
  "ARTIKODIN", "ELECTHOR", "SULFURA", "MINIDRACO",
  "DRACO", "DRACOLOSSE", nullptr, nullptr,
  "GERMIGNON", "MACRONIUM", nullptr, "HERICENDRE",
  "FEURISSON", nullptr, "KAIMINUS", "CROCRODIL",
  "ALIGATUEUR", "FOUINETTE", "FOUINAR", nullptr,
  "NOARFANG", "COXY", "COXYCLAQUE", "MIMIGAL",
  "MIGALOS", "NOSTENFER", "LOUPIO", nullptr,
  nullptr, "MELO", "TOUDOUDOU", nullptr,
  nullptr, nullptr, nullptr, "WATTOUAT",
  "LAINERGIE", "PHARAMP", "JOLIFLOR", nullptr,
  nullptr, "SIMULARBRE", "TARPAUD", "GRANIVOL",
  "FLORAVOL", "COTOVOL", "CAPUMAIN", "TOURNEGRIN",
  "HELIATRONC", nullptr, "AXOLOTO", "MARAISTE",
  "MENTALI", "NOCTALI", "CORNEBRE", "ROIGADA",
  "FEUFOREVE", "ZARBI", "QULBUTOKE", nullptr,
  "POMDEPIK", "FORETRESS", "INSOLOURDO", "SCORPLANE",
  nullptr, nullptr, nullptr, nullptr,
  "CIZAYOX", "CARATROC", "SCARHINO", "FARFURET",
  nullptr, nullptr, "LIMAGMA", "VOLCAROPOD",
  "MARCACRIN", "COCHIGNON", "CORAYON", nullptr,
  nullptr, "CADOIZO", "DEMANTA", "AIRMURE",
  "MALOSSE", "DEMOLOSSE", "HYPOROI", nullptr,
  nullptr, nullptr, "CERFROUSSE", "QUEULORIOR",
  "DEBUGANT", "KAPOERA", "LIPPOUTI", nullptr,
  nullptr, "ECREMEUH", "LEUPHORIE", nullptr,
  nullptr, nullptr, "EMBRYLEX", "YMPHECT",
  "TYRANOCIF", nullptr, nullptr, nullptr,
  "ARCKO", "MASSKO", "JUNGKO", "POUSSIFEU",
  "GALIFEU", "BRASEGALI", "GOBOU", "FLOBIO",
  "LAGGRON", "MEDHYENA", "GRAHYENA", "ZIGZATON",
  "LINEON", "CHENIPOTTE", "ARMULYS", "CHARMILLON",
  "BLINDALYS", "PAPINOX", "NENUPIOT", nullptr,
  nullptr, "GRAINIPIOT", "PIFEUIL", "TENGALICE",
  "NIRONDELLE", "HELEDELLE", "GOELISE", "BEKIPAN",
  "TARSAL", nullptr, nullptr, "ARAKDO",
  "MASKADRA", "BALIGNON", "CHAPIGNON", "PARECOOL",
  nullptr, "MONAFLEMIT", "NINGALE", nullptr,
  "MUNJA", "CHUCHMUR", "RAMBOUM", "BROUHABAM",
  nullptr, nullptr, nullptr, "TARINOR",
  nullptr, nullptr, "TENEFIX", "MYSDIBULE",
  "GALEKID", "GALEGON", "GALEKING", "MEDITIKKA",
  "CHARMINA", "DYNAVOLT", "ELECSPRINT", "POSIPI",
  "NEGAPI", "MUCIOLE", "LUMIVOLE", nullptr,
  "GLOUPTI", "AVALTOUT", nullptr, nullptr,
  nullptr, nullptr, "CHAMALLOT", nullptr,
  "CHARTOR", nullptr, "GRORET", nullptr,
  "KRAKNOIX", "VIBRANINF", "LIBEGON", nullptr,
  nullptr, "TYLTON", nullptr, "MANGRIFF",
  nullptr, "SELEROC", "SOLAROC", "BARLOCHE",
  "BARBICHA", "ECRAPINCE", "COLHOMARD", "BALBUTO",
  "KAORINE", "LILIA", "VACILYS", nullptr,
  nullptr, "BARPAU", "MILOBELLUS", "MORPHEO",
  nullptr, "POLICHOMBR", "BRANETTE", "SKELENOX",
  "TERACLOPE", nullptr, "EOKO", nullptr,
  "OKEOKE", "STALGAMIN", "ONIGLALI", "OBALIE",
  "PHOGLEUR", "KAIMORSE", "COQUIPERL", "SERPANG",
  "ROSABYSS", nullptr, "LOVDISC", "DRABY",
  "DRACKHAUS", "DRATTAK", "TERHAL", nullptr,
  "METALOSSE", nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, "TORTIPOUSS",
  "BOSKARA", nullptr, "OUISTICRAM", "CHIMPENFEU",
  "SIMIABRAZ", "TIPLOUF", "PRINPLOUF", "PINGOLEON",
  "ETOURMI", "ETOURVOL", "ETOURAPTOR", "KEUNOTOR",
  "CASTORNO", "CRIKZIK", "MELOKRIK", "LIXY",
  nullptr, nullptr, "ROZBOUTON", nullptr,
  "KRANIDOS", "CHARKOS", "DINOCLIER", nullptr,
  "CHENITI", "CHENISELLE", "PAPILORD", "APITRINI",
  "APIREINE", nullptr, "MUSTEBOUEE", "MUSTEFLOTT",
  "CERIBOU", "CERIFLOR", "SANCOKI", "TRITOSOR",
  "CAPIDEXTRE", "BAUDRIVE", "GRODRIVE", "LAPOREILLE",
  "LOCKPIN", "MAGIREVE", "CORBOSS", "CHAGLAM",
  "CHAFFREUX", "KORILLON", "MOUFOUETTE", "MOUFFLAIR",
  "ARCHEOMIRE", "ARCHEODONG", "MANZAI", nullptr,
  "PTIRAVI", "PIJAKO", nullptr, "GRIKNOT",
  "CARMACHE", "CARCHACROK", "GOINFREX", nullptr,
  nullptr, nullptr, "HIPPODOCUS", "RAPION",
  "DRASCORE", "CRADOPAUD", "COATOX", "VORTENTE",
  "ECAYON", nullptr, "BABIMANTA", "BLIZZI",
  "BLIZZAROI", "DIMORET", nullptr, "COUDLANGUE",
  "RHINASTOC", "BOULDENEU", "ELEKABLE", "MAGANON",
  nullptr, nullptr, "PHYLLALI", "GIVRALI",
  "SCORVOL", "MAMMOCHON", nullptr, "GALLAME",
  "TARINORME", "NOCTUNOIR", "MOMARTIK", "MOTISMA",
  "CREHELF", "CREFOLLET", "CREFADET", nullptr,
  nullptr, nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, nullptr,
  nullptr, nullptr,
};

static const char *const DEX_NAME_DE[DEX_COUNT + 1] = {
  nullptr, "BISASAM", "BISAKNOSP", "BISAFLOR",
  "GLUMANDA", "GLUTEXO", "GLURAK", "SCHIGGY",
  "SCHILLOK", "TURTOK", "RAUPY", "SAFCON",
  "SMETTBO", "HORNLIU", "KOKUNA", "BIBOR",
  "TAUBSI", "TAUBOGA", "TAUBOSS", "RATTFRATZ",
  "RATTIKARL", "HABITAK", "IBITAK", "RETTAN",
  nullptr, nullptr, nullptr, "SANDAN",
  "SANDAMER", nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, "PIEPI",
  "PIXI", nullptr, "VULNONA", "PUMMELUFF",
  "KNUDDELUFF", nullptr, nullptr, "MYRAPLA",
  "DUFLOR", "GIFLOR", nullptr, "PARASEK",
  "BLUZUK", "OMOT", "DIGDA", "DIGDRI",
  "MAUZI", "SNOBILIKAT", "ENTON", "ENTORON",
  "MENKI", "RASAFF", "FUKANO", "ARKANI",
  "QUAPSEL", "QUAPUTZI", "QUAPPO", nullptr,
  nullptr, "SIMSALA", "MACHOLLO", "MASCHOCK",
  "MACHOMEI", "KNOFENSA", "ULTRIGARIA", "SARZENIA",
  "TENTACHA", "TENTOXA", "KLEINSTEIN", "GEOROK",
  "GEOWAZ", "PONITA", "GALLOPA", "FLEGMON",
  "LAHMUS", "MAGNETILO", nullptr, "PORENTA",
  "DODU", "DODRI", "JUROB", "JUGONG",
  "SLEIMA", "SLEIMOK", "MUSCHAS", "AUSTOS",
  "NEBULAK", "ALPOLLO", nullptr, nullptr,
  "TRAUMATO", nullptr, nullptr, nullptr,
  "VOLTOBAL", "LEKTROBAL", "OWEI", "KOKOWEI",
  "TRAGOSSO", "KNOGGA", "KICKLEE", "NOCKCHAN",
  "SCHLURP", "SMOGON", "SMOGMOG", "RIHORN",
  "RIZEROS", "CHANEIRA", nullptr, "KANGAMA",
  "SEEPER", "SEEMON", "GOLDINI", "GOLKING",
  "STERNDU", nullptr, "PANTIMOS", "SICHLOR",
  "ROSSANA", "ELEKTEK", nullptr, nullptr,
  nullptr, "KARPADOR", "GARADOS", nullptr,
  nullptr, "EVOLI", "AQUANA", "BLITZA",
  "FLAMARA", nullptr, "AMONITAS", "AMOROSO",
  nullptr, nullptr, nullptr, "RELAXO",
  "ARKTOS", nullptr, "LAVADOS", nullptr,
  "DRAGONIR", "DRAGORAN", "MEWTU", nullptr,
  "ENDIVIE", "LORBLATT", "MEGANIE", "FEURIGEL",
  "IGELAVAR", "TORNUPTO", "KARNIMANI", "TYRACROC",
  "IMPERGATOR", "WIESOR", "WIESENIOR", nullptr,
  "NOCTUH", nullptr, nullptr, "WEBARAK",
  nullptr, "IKSBAT", "LAMPI", nullptr,
  nullptr, "PII", "FLUFFELUFF", nullptr,
  nullptr, nullptr, nullptr, "VOLTILAMM",
  "WAATY", nullptr, "BLUBELLA", nullptr,
  nullptr, "MOGELBAUM", "QUAXO", "HOPPSPROSS",
  "HUBELUPF", "PAPUNGHA", "GRIFFEL", "SONNKERN",
  "SONNFLORA", nullptr, "FELINO", "MORLORD",
  "PSIANA", "NACHTARA", "KRAMURX", "LASCHOKING",
  "TRAUNFUGIL", "ICOGNITO", "WOINGENAU", nullptr,
  "TANNZA", "FORSTELLKA", "DUMMISEL", "SKORGLA",
  "STAHLOS", nullptr, nullptr, "BALDORFISH",
  "SCHEROX", "POTTROTT", "SKARABORN", "SNIEBEL",
  nullptr, nullptr, "SCHNECKMAG", nullptr,
  "QUIEKEL", "KEIFEL", "CORASONN", nullptr,
  nullptr, "BOTOGEL", "MANTAX", "PANZAERON",
  "HUNDUSTER", "HUNDEMON", "SEEDRAKING", nullptr,
  nullptr, nullptr, "DAMHIRPLEX", "FARBEAGLE",
  "RABAUZ", "KAPOERA", "KUSSILLA", nullptr,
  nullptr, nullptr, "HEITEIRA", nullptr,
  nullptr, nullptr, nullptr, nullptr,
  "DESPOTAR", nullptr, nullptr, nullptr,
  "GECKARBOR", "REPTAIN", "GEWALDRO", "FLEMMLI",
  "JUNGGLUT", "LOHGOCK", "HYDROPI", "MOORABBEL",
  "SUMPEX", "FIFFYEN", "MAGNAYEN", "ZIGZACHS",
  "GERADAKS", "WAUMPEL", "SCHALOKO", "PAPINELLA",
  "PANEKON", "PUDOX", "LOTURZEL", "LOMBRERO",
  "KAPPALORES", "SAMURZEL", "BLANAS", "TENGULIST",
  "SCHWALBINI", "SCHWALBOSS", nullptr, nullptr,
  "TRASLA", nullptr, "GUARDEVOIR", "GEHWEIHER",
  "MASKEREGEN", "KNILZ", "KAPILZ", "BUMMELZ",
  "MUNTIER", "LETARKING", nullptr, nullptr,
  "NINJATOM", "FLURMEL", "KRAKEELO", "KRAWUMMS",
  nullptr, nullptr, nullptr, "NASGNET",
  "ENECO", "ENEKORO", "ZOBIRIS", "FLUNKIFER",
  "STOLLUNIOR", "STOLLRAK", "STOLLOSS", "MEDITIE",
  "MEDITALIS", "FRIZELBLIZ", "VOLTENSO", nullptr,
  nullptr, nullptr, nullptr, nullptr,
  "SCHLUPPUCK", "SCHLUKWECH", "KANIVANHA", "TOHAIDO",
  nullptr, nullptr, "CAMAUB", nullptr,
  "QURTEL", nullptr, "GROINK", "PANDIR",
  "KNACKLION", nullptr, "LIBELLDRA", "TUSKA",
  "NOKTUSKA", "WABLU", nullptr, "SENGO",
  "VIPITIS", "LUNASTEIN", "SONNFEL", "SCHMERBE",
  "WELSAR", "KREBSCORPS", "KREBUTACK", "PUPPANCE",
  "LEPUMENTAS", "LILIEP", "WIELIE", nullptr,
  nullptr, "BARSCHWA", nullptr, "FORMEO",
  nullptr, nullptr, nullptr, "ZWIRRLICHT",
  "ZWIRRKLOP", nullptr, "PALIMPALIM", nullptr,
  "ISSO", "SCHNEPPKE", "FIRNONTOR", "SEEMOPS",
  "SEEJONG", "WALRAISA", "PERLU", "AALABYSS",
  "SAGANABYSS", nullptr, "LIEBISKUS", "KINDWURM",
  "DRASCHEL", "BRUTALANDA", "TANHEL", nullptr,
  nullptr, nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, "CHELAST",
  "CHELCARAIN", "CHELTERRAR", "PANFLAM", "PANPYRO",
  "PANFERNO", "PLINFA", "PLIPRIN", "IMPOLEON",
  "STARALILI", nullptr, nullptr, "BIDIZA",
  "BIDIFAS", "ZIRPURZE", "ZIRPEISE", "SHEINUX",
  nullptr, "LUXTRA", "KNOSPI", nullptr,
  "KOKNODON", "RAMEIDON", "SCHILTERUS", "BOLLTERUS",
  nullptr, "BURMADAME", "MOTERPEL", "WADRIBIE",
  "HONWEISEL", nullptr, "BAMELIN", "BOJELIN",
  "KIKUGI", "KINOSO", "SCHALELLOS", nullptr,
  "AMBIDIFFEL", "DRIFTLON", "DRIFZEPELI", "HASPIROR",
  "SCHLAPOR", "TRAUNMAGIL", "KRAMSHEF", "CHARMIAN",
  "SHNURGARST", "KLINGPLIM", "SKUNKAPUH", nullptr,
  "BRONZEL", nullptr, "MOBAI", "PANTIMIMI",
  "WONNEIRA", "PLAUDAGEI", "KRYPPUK", "KAUMALAT",
  "KNARKSEL", "KNAKRACK", "MAMPFAXO", nullptr,
  nullptr, nullptr, "HIPPOTERUS", "PIONSKORA",
  "PIONDRAGI", "GLIBUNKEL", "TOXIQUAK", "VENUFLIBIS",
  nullptr, nullptr, "MANTIRPS", "SHNEBEDECK",
  "REXBLISAR", "SNIBUNNA", nullptr, "SCHLURPLEK",
  "RIHORNIOR", "TANGOLOSS", "ELEVOLTEK", "MAGBRANT",
  nullptr, nullptr, "FOLIPURBA", "GLAZIOLA",
  "SKORGRO", "MAMUTEL", nullptr, "GALAGLADI",
  "VOLUMINAS", "ZWIRRFINST", "FROSDEDJE", nullptr,
  "SELFE", "VESPRIT", "TOBUTZ", nullptr,
  nullptr, nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, nullptr,
  nullptr, nullptr,
};

static const char *const DEX_NAME_JA[DEX_COUNT + 1] = {
  nullptr, "フシギダネ", "フシギソウ", "フシギバナ",
  "ヒトカゲ", "リザード", "リザードン", "ゼニガメ",
  "カメール", "カメックス", "キャタピー", "トランセル",
  "バタフリー", "ビードル", "コクーン", "スピアー",
  "ポッポ", "ピジョン", "ピジョット", "コラッタ",
  "ラッタ", "オニスズメ", "オニドリル", "アーボ",
  "アーボック", "ピカチュウ", "ライチュウ", "サンド",
  "サンドパン", "ニドランF", "ニドリーナ", "ニドクイン",
  "ニドランM", "ニドリーノ", "ニドキング", "ピッピ",
  "ピクシー", "ロコン", "キュウコン", "プリン",
  "プクリン", "ズバット", "ゴルバット", "ナゾノクサ",
  "クサイハナ", "ラフレシア", "パラス", "パラセクト",
  "コンパン", "モルフォン", "ディグダ", "ダグトリオ",
  "ニャース", "ペルシアン", "コダック", "ゴルダック",
  "マンキー", "オコリザル", "ガーディ", "ウインディ",
  "ニョロモ", "ニョロゾ", "ニョロボン", "ケーシィ",
  "ユンゲラー", "フーディン", "ワンリキー", "ゴーリキー",
  "カイリキー", "マダツボミ", "ウツドン", "ウツボット",
  "メノクラゲ", "ドククラゲ", "イシツブテ", "ゴローン",
  "ゴローニャ", "ポニータ", "ギャロップ", "ヤドン",
  "ヤドラン", "コイル", "レアコイル", "カモネギ",
  "ドードー", "ドードリオ", "パウワウ", "ジュゴン",
  "ベトベター", "ベトベトン", "シェルダー", "パルシェン",
  "ゴース", "ゴースト", "ゲンガー", "イワーク",
  "スリープ", "スリーパー", "クラブ", "キングラー",
  "ビリリダマ", "マルマイン", "タマタマ", "ナッシー",
  "カラカラ", "ガラガラ", "サワムラー", "エビワラー",
  "ベロリンガ", "ドガース", "マタドガス", "サイホーン",
  "サイドン", "ラッキー", "モンジャラ", "ガルーラ",
  "タッツー", "シードラ", "トサキント", "アズマオウ",
  "ヒトデマン", "スターミー", "バリヤード", "ストライク",
  "ルージュラ", "エレブー", "ブーバー", "カイロス",
  "ケンタロス", "コイキング", "ギャラドス", "ラプラス",
  "メタモン", "イーブイ", "シャワーズ", "サンダース",
  "ブースター", "ポリゴン", "オムナイト", "オムスター",
  "カブト", "カブトプス", "プテラ", "カビゴン",
  "フリーザー", "サンダー", "ファイヤー", "ミニリュウ",
  "ハクリュー", "カイリュー", "ミュウツー", "ミュウ",
  "チコリータ", "ベイリーフ", "メガニウム", "ヒノアラシ",
  "マグマラシ", "バクフーン", "ワニノコ", "アリゲイツ",
  "オーダイル", "オタチ", "オオタチ", "ホーホー",
  "ヨルノズク", "レディバ", "レディアン", "イトマル",
  "アリアドス", "クロバット", "チョンチー", "ランターン",
  "ピチュー", "ピィ", "ププリン", "トゲピー",
  "トゲチック", "ネイティ", "ネイティオ", "メリープ",
  "モココ", "デンリュウ", "キレイハナ", "マリル",
  "マリルリ", "ウソッキー", "ニョロトノ", "ハネッコ",
  "ポポッコ", "ワタッコ", "エイパム", "ヒマナッツ",
  "キマワリ", "ヤンヤンマ", "ウパー", "ヌオー",
  "エーフィ", "ブラッキー", "ヤミカラス", "ヤドキング",
  "ムウマ", "アンノーン", "ソーナンス", "キリンリキ",
  "クヌギダマ", "フォレトス", "ノコッチ", "グライガー",
  "ハガネール", "ブルー", "グランブル", "ハリーセン",
  "ハッサム", "ツボツボ", "ヘラクロス", "ニューラ",
  "ヒメグマ", "リングマ", "マグマッグ", "マグカルゴ",
  "ウリムー", "イノムー", "サニーゴ", "テッポウオ",
  "オクタン", "デリバード", "マンタイン", "エアームド",
  "デルビル", "ヘルガー", "キングドラ", "ゴマゾウ",
  "ドンファン", "ポリゴン２", "オドシシ", "ドーブル",
  "バルキー", "カポエラー", "ムチュール", "エレキッド",
  "ブビィ", "ミルタンク", "ハピナス", "ライコウ",
  "エンテイ", "スイクン", "ヨーギラス", "サナギラス",
  "バンギラス", "ルギア", "ホウオウ", "セレビィ",
  "キモリ", "ジュプトル", "ジュカイン", "アチャモ",
  "ワカシャモ", "バシャーモ", "ミズゴロウ", "ヌマクロー",
  "ラグラージ", "ポチエナ", "グラエナ", "ジグザグマ",
  "マッスグマ", "ケムッソ", "カラサリス", "アゲハント",
  "マユルド", "ドクケイル", "ハスボー", "ハスブレロ",
  "ルンパッパ", "タネボー", "コノハナ", "ダーテング",
  "スバメ", "オオスバメ", "キャモメ", "ペリッパー",
  "ラルトス", "キルリア", "サーナイト", "アメタマ",
  "アメモース", "キノココ", "キノガッサ", "ナマケロ",
  "ヤルキモノ", "ケッキング", "ツチニン", "テッカニン",
  "ヌケニン", "ゴニョニョ", "ドゴーム", "バクオング",
  "マクノシタ", "ハリテヤマ", "ルリリ", "ノズパス",
  "エネコ", "エネコロロ", "ヤミラミ", "クチート",
  "ココドラ", "コドラ", "ボスゴドラ", "アサナン",
  "チャーレム", "ラクライ", "ライボルト", "プラスル",
  "マイナン", "バルビート", "イルミーゼ", "ロゼリア",
  "ゴクリン", "マルノーム", "キバニア", "サメハダー",
  "ホエルコ", "ホエルオー", "ドンメル", "バクーダ",
  "コータス", "バネブー", "ブーピッグ", "パッチール",
  "ナックラー", "ビブラーバ", "フライゴン", "サボネア",
  "ノクタス", "チルット", "チルタリス", "ザングース",
  "ハブネーク", "ルナトーン", "ソルロック", "ドジョッチ",
  "ナマズン", "ヘイガニ", "シザリガー", "ヤジロン",
  "ネンドール", "リリーラ", "ユレイドル", "アノプス",
  "アーマルド", "ヒンバス", "ミロカロス", "ポワルン",
  "カクレオン", "カゲボウズ", "ジュペッタ", "ヨマワル",
  "サマヨール", "トロピウス", "チリーン", "アブソル",
  "ソーナノ", "ユキワラシ", "オニゴーリ", "タマザラシ",
  "トドグラー", "トドゼルガ", "パールル", "ハンテール",
  "サクラビス", "ジーランス", "ラブカス", "タツベイ",
  "コモルー", "ボーマンダ", "ダンバル", "メタング",
  "メタグロス", "レジロック", "レジアイス", "レジスチル",
  "ラティアス", "ラティオス", "カイオーガ", "グラードン",
  "レックウザ", "ジラーチ", "デオキシス", "ナエトル",
  "ハヤシガメ", "ドダイトス", "ヒコザル", "モウカザル",
  "ゴウカザル", "ポッチャマ", "ポッタイシ", "エンペルト",
  "ムックル", "ムクバード", "ムクホーク", "ビッパ",
  "ビーダル", "コロボーシ", "コロトック", "コリンク",
  "ルクシオ", "レントラー", "スボミー", "ロズレイド",
  "ズガイドス", "ラムパルド", "タテトプス", "トリデプス",
  "ミノムッチ", "ミノマダム", "ガーメイル", "ミツハニー",
  "ビークイン", "パチリス", "ブイゼル", "フローゼル",
  "チェリンボ", "チェリム", "カラナクシ", "トリトドン",
  "エテボース", "フワンテ", "フワライド", "ミミロル",
  "ミミロップ", "ムウマージ", "ドンカラス", "ニャルマー",
  "ブニャット", "リーシャン", "スカンプー", "スカタンク",
  "ドーミラー", "ドータクン", "ウソハチ", "マネネ",
  "ピンプク", "ペラップ", "ミカルゲ", "フカマル",
  "ガバイト", "ガブリアス", "ゴンベ", "リオル",
  "ルカリオ", "ヒポポタス", "カバルドン", "スコルピ",
  "ドラピオン", "グレッグル", "ドクロッグ", "マスキッパ",
  "ケイコウオ", "ネオラント", "タマンタ", "ユキカブリ",
  "ユキノオー", "マニューラ", "ジバコイル", "ベロベルト",
  "ドサイドン", "モジャンボ", "エレキブル", "ブーバーン",
  "トゲキッス", "メガヤンマ", "リーフィア", "グレイシア",
  "グライオン", "マンムー", "ポリゴンＺ", "エルレイド",
  "ダイノーズ", "ヨノワール", "ユキメノコ", "ロトム",
  "ユクシー", "エムリット", "アグノム", "ディアルガ",
  "パルキア", "ヒードラン", "レジギガス", "ギラティナ",
  "クレセリア", "フィオネ", "マナフィ", "ダークライ",
  "シェイミ", "アルセウス",
};

static const char *const DEX_NAME_KO[DEX_COUNT + 1] = {
  nullptr, "이상해씨", "이상해풀", "이상해꽃",
  "파이리", "리자드", "리자몽", "꼬부기",
  "어니부기", "거북왕", "캐터피", "단데기",
  "버터플", "뿔충이", "딱충이", "독침붕",
  "구구", "피죤", "피죤투", "꼬렛",
  "레트라", "깨비참", "깨비드릴조", "아보",
  "아보크", "피카츄", "라이츄", "모래두지",
  "고지", "니드런 암", "니드리나", "니드퀸",
  "니드런 수", "니드리노", "니드킹", "삐삐",
  "픽시", "식스테일", "나인테일", "푸린",
  "푸크린", "주뱃", "골뱃", "뚜벅쵸",
  "냄새꼬", "라플레시아", "파라스", "파라섹트",
  "콘팡", "도나리", "디그다", "닥트리오",
  "나옹", "페르시온", "고라파덕", "골덕",
  "망키", "성원숭", "가디", "윈디",
  "발챙이", "슈륙챙이", "강챙이", "캐이시",
  "윤겔라", "후딘", "알통몬", "근육몬",
  "괴력몬", "모다피", "우츠동", "우츠보트",
  "왕눈해", "독파리", "꼬마돌", "데구리",
  "딱구리", "포니타", "날쌩마", "야돈",
  "야도란", "코일", "레어코일", "파오리",
  "두두", "두트리오", "쥬쥬", "쥬레곤",
  "질퍽이", "질뻐기", "셀러", "파르셀",
  "고오스", "고우스트", "팬텀", "롱스톤",
  "슬리프", "슬리퍼", "크랩", "킹크랩",
  "찌리리공", "붐볼", "아라리", "나시",
  "탕구리", "텅구리", "시라소몬", "홍수몬",
  "내루미", "또가스", "또도가스", "뿔카노",
  "코뿌리", "럭키", "덩쿠리", "캥카",
  "쏘드라", "시드라", "콘치", "왕콘치",
  "별가사리", "아쿠스타", "마임맨", "스라크",
  "루주라", "에레브", "마그마", "쁘사이저",
  "켄타로스", "잉어킹", "갸라도스", "라프라스",
  "메타몽", "이브이", "샤미드", "쥬피썬더",
  "부스터", "폴리곤", "암나이트", "암스타",
  "투구", "투구푸스", "프테라", "잠만보",
  "프리져", "썬더", "파이어", "미뇽",
  "신뇽", "망나뇽", "뮤츠", "뮤",
  "치코리타", "베이리프", "메가니움", "브케인",
  "마그케인", "블레이범", "리아코", "엘리게이",
  "장크로다일", "꼬리선", "다꼬리", "부우부",
  "야부엉", "레디바", "레디안", "페이검",
  "아리아도스", "크로뱃", "초라기", "랜턴",
  "피츄", "삐", "푸푸린", "토게피",
  "토게틱", "네이티", "네이티오", "메리프",
  "보송송", "전룡", "아르코", "마릴",
  "마릴리", "꼬지모", "왕구리", "통통코",
  "두코", "솜솜코", "에이팜", "해너츠",
  "해루미", "왕자리", "우파", "누오",
  "에브이", "블래키", "니로우", "야도킹",
  "무우마", "안농", "마자용", "키링키",
  "피콘", "쏘콘", "노고치", "글라이거",
  "강철톤", "블루", "그랑블루", "침바루",
  "핫삼", "단단지", "헤라크로스", "포푸니",
  "깜지곰", "링곰", "마그마그", "마그카르고",
  "꾸꾸리", "메꾸리", "코산호", "총어",
  "대포무노", "딜리버드", "만타인", "무장조",
  "델빌", "헬가", "킹드라", "코코리",
  "코리갑", "폴리곤2", "노라키", "루브도",
  "배루키", "카포에라", "뽀뽀라", "에레키드",
  "마그비", "밀탱크", "해피너스", "라이코",
  "앤테이", "스이쿤", "애버라스", "데기라스",
  "마기라스", "루기아", "칠색조", "세레비",
  "나무지기", "나무돌이", "나무킹", "아차모",
  "영치코", "번치코", "물짱이", "늪짱이",
  "대짱이", "포챠나", "그라에나", "지그제구리",
  "직구리", "개무소", "실쿤", "뷰티플라이",
  "카스쿤", "독케일", "연꽃몬", "로토스",
  "로파파", "도토링", "잎새코", "다탱구",
  "테일로", "스왈로", "갈모매", "패리퍼",
  "랄토스", "킬리아", "가디안", "비구술",
  "비나방", "버섯꼬", "버섯모", "게을로",
  "발바로", "게을킹", "토중몬", "아이스크",
  "껍질몬", "소곤룡", "노공룡", "폭음룡",
  "마크탕", "하리뭉", "루리리", "코코파스",
  "에나비", "델케티", "깜까미", "입치트",
  "가보리", "갱도라", "보스로라", "요가랑",
  "요가램", "썬더라이", "썬더볼트", "플러시",
  "마이농", "볼비트", "네오비트", "로젤리아",
  "꼴깍몬", "꿀꺽몬", "샤프니아", "샤크니아",
  "고래왕자", "고래왕", "둔타", "폭타",
  "코터스", "피그점프", "피그킹", "얼루기",
  "톱치", "비브라바", "플라이곤", "선인왕",
  "밤선인", "파비코", "파비코리", "쟝고",
  "세비퍼", "루나톤", "솔록", "미꾸리",
  "메깅", "가재군", "가재장군", "오뚝군",
  "점토도리", "릴링", "릴리요", "아노딥스",
  "아말도", "빈티나", "밀로틱", "캐스퐁",
  "켈리몬", "어둠대신", "다크펫", "해골몽",
  "미라몽", "트로피우스", "치렁", "앱솔",
  "마자", "눈꼬마", "얼음귀신", "대굴레오",
  "씨레오", "씨카이저", "진주몽", "헌테일",
  "분홍장이", "시라칸", "사랑동이", "아공이",
  "쉘곤", "보만다", "메탕", "메탕구",
  "메타그로스", "레지락", "레지아이스", "레지스틸",
  "라티아스", "라티오스", "가이오가", "그란돈",
  "레쿠쟈", "지라치", "테오키스", "모부기",
  "수풀부기", "토대부기", "불꽃숭이", "파이숭이",
  "초염몽", "팽도리", "팽태자", "엠페르트",
  "찌르꼬", "찌르버드", "찌르호크", "비버니",
  "비버통", "귀뚤뚜기", "귀뚤톡크", "꼬링크",
  "럭시오", "렌트라", "꼬몽울", "로즈레이드",
  "두개도스", "램펄드", "방패톱스", "바리톱스",
  "도롱충이", "도롱마담", "나메일", "세꿀버리",
  "비퀸", "파치리스", "브이젤", "플로젤",
  "체리버", "체리꼬", "깝질무", "트리토돈",
  "겟핸보숭", "흔들풍손", "둥실라이드", "이어롤",
  "이어롭", "무우마직", "돈크로우", "나옹마",
  "몬냥이", "랑딸랑", "스컹뿡", "스컹탱크",
  "동미러", "동탁군", "꼬지지", "흉내내",
  "핑복", "페라페", "화강돌", "딥상어동",
  "한바이트", "한카리아스", "먹고자", "리오르",
  "루카리오", "히포포타스", "하마돈", "스콜피",
  "드래피온", "삐딱구리", "독개굴", "무스틈니",
  "형광어", "네오라이트", "타만타", "눈쓰개",
  "눈설왕", "포푸니라", "자포코일", "내룸벨트",
  "거대코뿌리", "덩쿠림보", "에레키블", "마그마번",
  "토게키스", "메가자리", "리피아", "글레이시아",
  "글라이온", "맘모꾸리", "폴리곤Z", "엘레이드",
  "대코파스", "야느와르몽", "눈여아", "로토무",
  "유크시", "엠라이트", "아그놈", "디아루가",
  "펄기아", "히드런", "레지기가스", "기라티나",
  "크레세리아", "피오네", "마나피", "다크라이",
  "쉐이미", "아르세우스",
};

// Nombre de la especie en el idioma activo (cae al de DEX_TBL si ese
// idioma no tiene nombre propio para ella).
static inline const char *dexName(int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return DEX_TBL[0].name;
  const char *n = (gLang == LANG_FR)   ? DEX_NAME_FR[dex]
                  : (gLang == LANG_DE) ? DEX_NAME_DE[dex]
                  : (gLang == LANG_JA) ? DEX_NAME_JA[dex]
                  : (gLang == LANG_KO) ? DEX_NAME_KO[dex]
                                       : nullptr;
  return n ? n : DEX_TBL[dex].name;
}

// el primer huevo de la partida: iniciales clasicos
static const int16_t CLASSIC_DEX[] = { 1, 4, 7, 133, 152, 155, 158, 252, 255, 258, 387, 390, 393 };
#define NUM_CLASSIC_DEX 13
