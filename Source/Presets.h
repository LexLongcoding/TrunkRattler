#pragma once
#include <utility>
#include <vector>

// Factory presets. Each one starts from the defaults and changes only what is listed.
// Values are in parameter units (percent, dB).
struct FactoryPreset
{
    const char* name;
    const char* description;
    std::vector<std::pair<const char*, float>> values;
};

inline const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> list = {
        { "FACTORY BUMP", "The default: a healthy aftermarket sub, some loose trim, standing a few steps away.", {} },
        { "PARKING LOT PARTY", "Doors closed, system up, everything in the trunk is moving.",
          { { "woof", 75 }, { "rattle", 65 }, { "buzz", 45 }, { "clip", 50 }, { "flex", 70 }, { "distance", 40 }, { "trunk_size", 60 } } },
        { "CRUISE BY", "Heard from the sidewalk as the car rolls past: muffled music, huge bass, rattles on top.",
          { { "woof", 70 }, { "rattle", 55 }, { "buzz", 40 }, { "clip", 45 }, { "flex", 65 }, { "distance", 85 }, { "trunk_size", 55 }, { "width", 60 } } },
        { "BLOWN TWELVES", "An amp run way past its rails into two tired 12-inch subs.",
          { { "woof", 80 }, { "rattle", 40 }, { "buzz", 30 }, { "clip", 92 }, { "flex", 55 }, { "distance", 25 } } },
        { "LICENSE TO RATTLE", "The rear plate is held on by one bolt. It buzzes on every kick.",
          { { "woof", 65 }, { "rattle", 45 }, { "buzz", 90 }, { "clip", 35 }, { "flex", 85 }, { "distance", 20 }, { "trunk_size", 40 } } },
        { "TRUNK FULL OF JUNK", "Big trunk, loose jack, empty bottles and a spare that was never bolted down.",
          { { "woof", 70 }, { "rattle", 95 }, { "buzz", 55 }, { "clip", 40 }, { "flex", 80 }, { "distance", 30 }, { "trunk_size", 85 } } },
        { "NEXT LANE OVER", "Stopped at a red light beside it, windows up.",
          { { "woof", 65 }, { "rattle", 40 }, { "buzz", 30 }, { "clip", 45 }, { "flex", 55 }, { "distance", 60 }, { "trunk_size", 45 }, { "width", 70 } } },
        { "SUBTLE THUMP", "Mix-bus friendly: a little extra weight and pressure, a hint of trim buzz, half wet.",
          { { "woof", 35 }, { "rattle", 15 }, { "buzz", 10 }, { "clip", 15 }, { "flex", 40 }, { "distance", 0 }, { "mix", 50 } } },
        { "TWO-DOOR TIN CAN", "A tiny coupe with a sub it should not have. Tight, boxy and buzzy.",
          { { "woof", 60 }, { "rattle", 70 }, { "buzz", 60 }, { "clip", 55 }, { "flex", 75 }, { "distance", 30 }, { "trunk_size", 8 } } },
        { "SPL COMPETITION", "Everything at maximum. The limiter keeps your speakers alive.",
          { { "woof", 100 }, { "rattle", 100 }, { "buzz", 100 }, { "clip", 100 }, { "flex", 100 }, { "distance", 15 }, { "trunk_size", 100 } } },
    };
    return list;
}
