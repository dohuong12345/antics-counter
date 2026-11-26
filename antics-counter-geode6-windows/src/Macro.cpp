#include "Macro.hpp"

#include <gdr/gdr.hpp>

#include <algorithm>
#include <span>
#include <sstream>

using namespace geode::prelude;

namespace {
    struct WCReplay : gdr::Replay<WCReplay, gdr::Input<>> {
        WCReplay() : Replay("WindowCounter", 1) {}
    };

    // Text format: optional "fps N" line, then "tick button down [player2]" per line.
    // Lines starting with # are comments.
    std::string parseText(std::string const& text, Macro& out) {
        std::istringstream in(text);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;

            std::istringstream ls(line);
            std::string first;
            ls >> first;
            if (first == "fps") {
                double fps = 0;
                if (ls >> fps && fps > 0) out.fps = fps;
                continue;
            }

            std::istringstream fields(line);
            unsigned long long tick = 0;
            int button = 1, down = 0, p2 = 0;
            if (!(fields >> tick >> button >> down)) continue;
            fields >> p2;

            MacroInput input;
            input.tick = tick;
            input.button = button;
            input.down = down != 0;
            input.player2 = p2 != 0;
            out.inputs.push_back(input);
        }
        if (out.inputs.empty()) return "No inputs found in the text macro";
        return "";
    }
}

void sortMacroInputs(std::vector<MacroInput>& inputs) {
    std::stable_sort(inputs.begin(), inputs.end(), [](MacroInput const& a, MacroInput const& b) {
        if (a.tick != b.tick) return a.tick < b.tick;
        return a.down < b.down; // releases first
    });
}

Result<Macro> loadMacroFile(asp::fs::PathView path, std::string const& name) {
    auto bytes = file::readBinary(path);
    if (bytes.isErr()) {
        return Err("Could not read the macro file");
    }
    auto& data = bytes.unwrap();

    Macro macro;
    macro.name = name;

    if (data.size() >= 3 && data[0] == 'G' && data[1] == 'D' && data[2] == 'R') {
        auto replay = WCReplay::importData(std::span<uint8_t>(data.data(), data.size()));
        if (replay.isErr()) {
            return Err("Could not parse this GDR replay. This build currently supports GDR2; legacy GDR v1 files need conversion first. Details: " + replay.unwrapErr());
        }
        auto const& rep = replay.unwrap();
        if (rep.framerate > 0) macro.fps = rep.framerate;
        for (auto const& i : rep.inputs) {
            MacroInput input;
            input.tick = i.frame;
            input.button = static_cast<int>(i.button);
            input.player2 = i.player2;
            input.down = i.down;
            macro.inputs.push_back(input);
        }
        if (macro.inputs.empty()) {
            return Err("The macro has no inputs");
        }
    } else {
        std::string text(data.begin(), data.end());
        auto error = parseText(text, macro);
        if (!error.empty()) {
            return Err(error);
        }
    }

    sortMacroInputs(macro.inputs);
    return Ok(std::move(macro));
}
