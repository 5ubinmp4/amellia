#pragma once

#include <Geode/Geode.hpp>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>

using namespace geode::prelude;

/**
 * Represents a single recorded input action at a specific frame.
 * - frame:   physics frame number when the action occurred
 * - button:  PlayerButton enum value (1=Jump, 2=Left, 3=Right)
 * - press:   true = pushButton, false = releaseButton
 * - player2: true = Player 2, false = Player 1
 */
struct MacroAction {
    uint32_t frame;
    int button;
    bool press;
    bool player2;
};

/**
 * A complete macro containing all recorded actions and level metadata.
 * Supports saving to and loading from .amellia text files.
 */
struct Macro {
    std::vector<MacroAction> actions;
    std::string levelName;
    int levelID = 0;

    void clear() {
        actions.clear();
        levelName.clear();
        levelID = 0;
    }

    /// Save macro to a .amellia text file
    bool saveToFile(const std::string& path) const {
        std::ofstream file(path);
        if (!file.is_open()) return false;

        file << "AMELLIA_MACRO_V1\n";
        file << "level_name:" << levelName << "\n";
        file << "level_id:" << levelID << "\n";
        file << "action_count:" << actions.size() << "\n";

        for (const auto& a : actions) {
            file << a.frame << " " << a.button << " "
                 << (a.press ? 1 : 0) << " " << (a.player2 ? 1 : 0) << "\n";
        }
        return true;
    }

    /// Load macro from a .amellia text file
    bool loadFromFile(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) return false;

        std::string line;
        std::getline(file, line);
        if (line != "AMELLIA_MACRO_V1") return false;

        actions.clear();
        levelName.clear();
        levelID = 0;

        while (std::getline(file, line)) {
            if (line.empty()) continue;

            // Portable starts_with (C++20 starts_with may not be available everywhere)
            if (line.rfind("level_name:", 0) == 0) {
                levelName = line.substr(12);
            } else if (line.rfind("level_id:", 0) == 0) {
                levelID = std::stoi(line.substr(9));
            } else if (line.rfind("action_count:", 0) == 0) {
                // Informational only — we read all actions regardless
            } else {
                // Parse action line: "frame button press player2"
                MacroAction a{};
                int press = 0, p2 = 0;
                std::istringstream iss(line);
                iss >> a.frame >> a.button >> press >> p2;
                a.press = press != 0;
                a.player2 = p2 != 0;
                actions.push_back(a);
            }
        }
        return true;
    }
};
