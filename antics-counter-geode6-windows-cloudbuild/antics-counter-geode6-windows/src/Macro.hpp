#pragma once

#include <Geode/Geode.hpp>
#include <cstdint>
#include <string>
#include <vector>

struct MacroInput {
    uint64_t tick = 0;
    int button = 1;
    bool player2 = false;
    bool down = false;
};

struct Macro {
    std::string name;
    double fps = 240.0;
    // sorted by tick, releases before presses when on the same tick
    std::vector<MacroInput> inputs;
};

void sortMacroInputs(std::vector<MacroInput>& inputs);

// Loads a .gdr/.gdr2 replay or a simple text macro.
geode::Result<Macro> loadMacroFile(asp::fs::PathView path, std::string const& name);
