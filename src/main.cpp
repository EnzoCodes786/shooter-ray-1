// CARILLON - entry point and command line.
#include "Game.h"
#include <cstring>
#include <memory>

// Laptops with two GPUs: ask the driver for the fast one.
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

int main(int argc, char** argv) {
    LaunchOptions o;
    for (int i = 1; i < argc; i++) {
        auto is = [&](const char* s) { return !strcmp(argv[i], s); }; auto next = [&] { return i + 1 < argc ? argv[++i] : "0"; };
        if (is("--mission")) o.mission = std::clamp(atoi(next()), 1, 9);
        else if (is("--test")) o.testMission = std::clamp(atoi(next()), 1, 8);
        else if (is("--restore")) o.restore = true;
        else if (is("--mortal")) o.mortal = true;
        else if (is("--difficulty")) o.difficulty = std::clamp(atoi(next()), 0, 3);
        else if (is("--validate")) o.validate = true;
        else if (is("--tour")) o.tour = true;
        else if (is("--uitest")) o.uiDir = next();
        else if (is("--weapontest")) { o.weapons = true; o.shots = next(); }
        else if (is("--bench")) o.bench = true;
        else if (is("--shots")) o.shots = next();
        else if (is("--every")) o.shotEvery = (float)atof(next());
        else if (is("--frames")) o.frames = atoi(next());
        else if (is("--maxtime")) o.maxTime = (float)atof(next());
        else if (is("--quality")) o.quality = std::clamp(atoi(next()), 0, 3);
        else if (is("--size")) { o.w = std::max(320, atoi(next())); o.h = std::max(180, atoi(next())); }
        else { printf("Options: --mission N | --test N [--restore] [--mortal] [--difficulty 0..3] [--shots DIR --every S] [--maxtime S] | --validate | --tour | --bench [--frames N] | --uitest DIR | --weapontest DIR | --quality 0..3 | --size W H\n"); return 1; }
    }
    auto game = std::make_unique<Game>(o); // large object, keep it off the stack
    return game->Run();
}
