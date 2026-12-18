// Bird Racer by Syed Musab | MIT License
#pragma once

#include "Config.hpp"
#include <raylib.h>

struct Profile {
    const char* name;
    const char* perk;
    const char* flaw;
    config::Ratings stats;
    Color body, wings, scarf;
    float span, head, beak;
};

inline constexpr Profile birds[]{
    {"Snowy Owl", "Steady in a collision", "Slow to build speed",
     {3,2,4,3,3,5,Species::Owl}, {244,249,255,255},{150,181,215,255},{185,31,70,255}, .97f,.35f,.19f},
    {"Peregrine Falcon", "Fast in a straight line", "Wide turns",
     {5,4,2,2,3,3,Species::Falcon}, {153,175,210,255},{49,70,119,255},GOLD, 1.05f,.22f,.29f},
    {"Golden Eagle", "Large boost reserve", "Slow acceleration",
     {4,1,3,5,2,4,Species::Eagle}, {226,155,60,255},{99,52,31,255},LIME, 1.15f,.27f,.35f},
    {"Kingfisher", "50% stronger ring surges", "Timed items last 25% less",
     {3,4,4,3,3,2,Species::Kingfisher}, {255,135,45,255},{9,156,193,255},RED, .92f,.24f,.63f},
    {"Sparrow", "Sharp turns", "Low top speed",
     {1,4,5,3,4,2,Species::Sparrow}, {241,210,163,255},{135,77,51,255},SKYBLUE, .84f,.24f,.18f},
    {"Hummingbird", "Quickest acceleration", "Hits knock off more speed",
     {3,5,5,2,2,1,Species::Hummingbird}, {57,245,183,255},{18,126,137,255},MAGENTA, .77f,.19f,.75f},
    {"Raven", "Fast drift charging", "Dirt lasts 50% longer",
     {3,3,4,2,5,3,Species::Raven}, {84,75,136,255},{32,31,65,255},VIOLET, 1.03f,.25f,.37f},
    {"Phoenix", "Free burst after taking a hit", "Lower cruising speed",
     {2,4,3,3,4,3,Species::Phoenix}, {255,197,37,255},{246,49,20,255},ORANGE, 1.12f,.24f,.28f},
    {"Albatross", "Highest top speed", "Slowest turns",
     {5,2,1,3,3,4,Species::Albatross}, {248,240,219,255},{37,55,74,255},SKYBLUE, 1.32f,.22f,.47f},
    {"Pelican", "Largest boost reserve", "Slow passive recharge",
     {3,2,3,5,2,5,Species::Pelican}, {255,246,222,255},{172,156,141,255},ORANGE, 1.14f,.30f,.74f}
};
inline constexpr int birdCount = sizeof(birds)/sizeof(birds[0]);
