// VeyAmux for Linux: the light gun games (the "Light gun games" list on the Games page): FinalBurn Neo's arcade
// romsets, and console games by title.
//
// Made by tools/lightgun-games.py from FinalBurn Neo's drivers (src/burn/drv, at its master of 2026-12-07): the
// romsets whose driver starts FBNeo's gun support (BurnGunInit) and whose inputs have a gun / crosshair axis, or a
// player 1 axis on "mouse x-axis" that is not a trackball, spinner, dial, paddle or wheel. These are the games where
// FBNeo offers its libretro light gun, so VeyAmux makes players 1 and 2 guns there. Only names; a game played with a
// gun that is not here is added by itself (games/gunGames).
#pragma once

namespace veyamux {

inline constexpr const char* kLightgunGames[] = {
    "alien3", "alien3j", "alien3u", "bang", "banga", "bangb", "bangj", "bangja", "bangjb", "bbusters", "bbustersj",
    "bbustersja", "bbustersu", "bbustersua", "bel", "bronx", "bshark", "bsharkj", "bsharku", "bsharkuo", "bubbletr",
    "bubbletrj", "catch22", "cheyenne", "chiller", "claybust", "claypign", "colt", "combat", "cracksht", "crossbow",
    "cybertnk", "cyclshtg", "dday", "ddayc", "deerhunt", "deerhunta", "deerhuntb", "deerhuntc", "deerhuntd",
    "deerhunte", "deerhuntj", "desertgu", "dragngun", "dragngunj", "gdfs", "gollygho", "gunblade", "gunbuletj",
    "gunbuletw", "gunbustr", "gunbustrj", "gunbustru", "gunchamp", "hitnmiss", "hitnmiss2", "hotd", "hotdo", "hotdp",
    "jpark", "jparkj", "jparkja", "jparkjc", "le2", "le2j", "le2u", "lethalen", "lethaleneaa", "lethaleneab",
    "lethalenead", "lethaleneae", "lethalenj", "lethalenua", "lethalenub", "lethalenux", "lghost", "lghostd",
    "lghostj", "lghostu", "lghostud", "loffire", "loffired", "loffirej", "loffirejd", "loffireu", "loffireud",
    "lordgun", "lordgunu", "luckywld", "luckywldj", "mechatt", "mechattj", "mechattu", "mechattu1", "metlhawk",
    "metlhawkj", "nycaptor", "oneshot", "opwolf", "opwolf3", "opwolf3j", "opwolf3u", "opwolfa", "opwolfb", "opwolfj",
    "opwolfjsc", "opwolfu", "othunder", "othunderj", "othunderjsc", "othundero", "othunderu", "othunderua", "ptblank",
    "ptblanka", "quickshts", "rchase", "rchase2", "rchase2a", "rchasej", "rchasejb", "revx", "revx1", "revxp5",
    "roadrunm", "seawolf", "seawolfa", "seawolfo", "sgunner", "sgunner2", "sgunner2j", "sgunnerj", "shoottv",
    "showdown", "showdown4", "shtngmst", "spacegun", "spacegunj", "spacegunu", "targeth", "targeth10", "targetha",
    "targethb", "term2", "term2la1", "term2la2", "term2la3", "term2lg1", "term2pa2", "timecris", "timecrisa",
    "timecrisj", "trophyh", "turkhunt", "undrfire", "undrfirej", "undrfireu", "vcop", "vcop2", "vcopa", "whodunit",
    "whodunit8", "wildplt", "wschamp", "wschampa", "wschampb", "yukon", "yukon1", "zeropnt", "zeropnt2", "zeropnta",
    "zeropntj", "zombraid", "zombraidp", "zombraidpj",
};

// Console light gun games, by the start of their title (lower case, without "(...)" / "[...]", other characters as
// single spaces): the device the core calls it (a word of its controller list) and the players that hold a gun (bit 0
// player 1, bit 1 player 2; the NES Zapper, Super Scope, Menacer and Justifier plug into the second port).
struct ConsoleGunGame { const char* system; const char* title; const char* device; int ports; };
inline constexpr ConsoleGunGame kConsoleGunGames[] = {
    // NES: Zapper (port 2)
    {"nes", "duck hunt", "zapper", 2}, {"nes", "hogan s alley", "zapper", 2}, {"nes", "wild gunman", "zapper", 2},
    {"nes", "gumshoe", "zapper", 2}, {"nes", "freedom force", "zapper", 2}, {"nes", "mechanized attack", "zapper", 2},
    {"nes", "operation wolf", "zapper", 2}, {"nes", "shooting range", "zapper", 2}, {"nes", "to the earth", "zapper", 2},
    {"nes", "barker bill s trick shooting", "zapper", 2}, {"nes", "baby boomer", "zapper", 2}, {"nes", "chiller", "zapper", 2},
    {"nes", "laser invasion", "zapper", 2}, {"nes", "the adventures of bayou billy", "zapper", 2},
    {"nes", "adventures of bayou billy", "zapper", 2}, {"nes", "gotcha", "zapper", 2}, {"nes", "lone ranger", "zapper", 2},
    {"nes", "the lone ranger", "zapper", 2}, {"nes", "day dreamin davey", "zapper", 2}, {"nes", "duck hunt super mario", "zapper", 2},
    {"nes", "super mario bros duck hunt", "zapper", 2}, {"nes", "track meet", "zapper", 2},
    // Super Nintendo: Super Scope, Justifier (port 2)
    {"snes", "super scope 6", "scope", 2}, {"snes", "battle clash", "scope", 2}, {"snes", "metal combat", "scope", 2},
    {"snes", "t2 the arcade game", "scope", 2}, {"snes", "x zone", "scope", 2}, {"snes", "yoshi s safari", "scope", 2},
    {"snes", "bazooka blitzkrieg", "scope", 2}, {"snes", "tin star", "scope", 2}, {"snes", "operation thunderbolt", "scope", 2},
    {"snes", "lamborghini american challenge", "scope", 2}, {"snes", "lethal enforcers", "justifier", 2},
    // Mega Drive: Menacer, Justifier (port 2)
    {"md", "menacer", "menacer", 2}, {"md", "t2 the arcade game", "menacer", 2}, {"md", "body count", "menacer", 2},
    {"md", "lethal enforcers", "justifier", 2}, {"md", "lethal enforcers ii", "justifier", 2},
    // Mega-CD: Justifier, Menacer
    {"segacd", "lethal enforcers", "justifier", 2}, {"segacd", "snatcher", "justifier", 2}, {"segacd", "corpse killer", "menacer", 2},
    {"segacd", "crime patrol", "menacer", 2}, {"segacd", "mad dog mccree", "menacer", 2}, {"segacd", "who shot johnny rock", "menacer", 2},
    {"segacd", "space pirates", "menacer", 2}, {"segacd", "drug wars", "menacer", 2}, {"segacd", "mad dog ii", "menacer", 2},
    // Master System: Light Phaser (port 1)
    {"sms", "shooting gallery", "phaser", 1}, {"sms", "safari hunt", "phaser", 1}, {"sms", "gangster town", "phaser", 1},
    {"sms", "marksman shooting", "phaser", 1}, {"sms", "rambo iii", "phaser", 1}, {"sms", "operation wolf", "phaser", 1},
    {"sms", "space gun", "phaser", 1}, {"sms", "wanted", "phaser", 1}, {"sms", "laser ghost", "phaser", 1},
    {"sms", "assault city", "phaser", 1}, {"sms", "missile defense 3 d", "phaser", 1}, {"sms", "hang on safari hunt", "phaser", 1},
    // PlayStation: GunCon / Justifier (players 1 and 2)
    {"psx", "time crisis", "guncon", 3}, {"psx", "point blank", "guncon", 3}, {"psx", "die hard trilogy", "guncon", 3},
    {"psx", "elemental gearbolt", "guncon", 3}, {"psx", "ghoul panic", "guncon", 3}, {"psx", "gunfighter", "guncon", 3},
    {"psx", "rescue shot", "guncon", 3}, {"psx", "judge dredd", "guncon", 3}, {"psx", "maximum force", "guncon", 3},
    {"psx", "area 51", "guncon", 3}, {"psx", "crypt killer", "justifier", 3}, {"psx", "project horned owl", "justifier", 3},
    {"psx", "resident evil survivor", "guncon", 3}, {"psx", "mighty hits", "guncon", 3}, {"psx", "lethal enforcers", "justifier", 3},
    // Saturn: Virtua Gun / Stunner (players 1 and 2)
    {"saturn", "virtua cop", "gun", 3}, {"saturn", "the house of the dead", "gun", 3}, {"saturn", "house of the dead", "gun", 3},
    {"saturn", "area 51", "gun", 3}, {"saturn", "maximum force", "gun", 3}, {"saturn", "death crimson", "gun", 3},
    {"saturn", "mighty hits", "gun", 3}, {"saturn", "chaos control", "gun", 3}, {"saturn", "crypt killer", "gun", 3},
    {"saturn", "die hard trilogy", "gun", 3}, {"saturn", "mechanical violator hakaider", "gun", 3},
};

} // namespace veyamux
