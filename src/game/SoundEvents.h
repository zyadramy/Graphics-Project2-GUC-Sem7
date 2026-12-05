#pragma once
// [AU3] sound effects the game can ask for. game logic (World, menus) bey-sammy
// el event bas, audio/Audio.h turns it into sound, fa code el game has no audio library
// header-only: no CMakeLists.txt change needed

enum class Sfx {
    Laser,      // Laser Ranger beydrab a bolt
    AlienShot,  // Void Jelly aw Burrower beydrab
    DrillHit,   // Drill Miner drill nezelt
    CrusherHit, // claws beta3et Crusher nezlo
    AlienDown,  // alien defeated
    Crystal,    // helium-3 crystal etgama3et
    Place,      // crew member placed
    Select,     // lane aw card et3amal-laha select
    Button,     // menu button clicked
    Wave,       // wave bedayet
    Win,        // all 3 waves et8alabo
    Lose,       // alien reached el dome
    Count       // number of effects (mesh sot)
};
