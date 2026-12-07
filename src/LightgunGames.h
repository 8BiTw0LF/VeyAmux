// VeyAmux for Linux: FinalBurn Neo's light gun games (the "Light gun games" list on the Games page).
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

} // namespace veyamux
