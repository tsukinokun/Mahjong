//-------------------------------------------------------------
//! @file    Settings.cpp
//! @brief   遊ぶ人の設定の保存と読み込み
//-------------------------------------------------------------
#include "Game/Settings.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>

namespace Mahjong::Game {
    float UserSettings::SpeedScale() const {
        static constexpr float kScales[] = {0.7f, 1.0f, 1.6f};
        return kScales[std::clamp(speed, 0, 2)];
    }

    float UserSettings::VolumeScale() const { return static_cast<float>(std::clamp(volume, 0, 5)) / 5.0f; }

    RuleConfig UserSettings::ApplyTo(RuleConfig rules) const {
        rules.redFivesPerSuit = redFives ? 1 : 0;
        rules.openTanyao      = openTanyao;
        rules.roundWindCount  = tonpuusen ? 1 : 2;
        return rules;
    }

    UserSettings LoadSettings(const std::string& path) {
        UserSettings  s;
        std::ifstream file(path);
        std::string   line;
        while(std::getline(file, line)) {
            const auto eq = line.find('=');
            if(eq == std::string::npos) {
                continue;
            }
            const std::string key   = line.substr(0, eq);
            const int         value = std::atoi(line.c_str() + eq + 1);
            if(key == "speed") s.speed = std::clamp(value, 0, 2);
            else if(key == "volume") s.volume = std::clamp(value, 0, 5);
            else if(key == "calmMotion") s.calmMotion = value != 0;
            else if(key == "redFives") s.redFives = value != 0;
            else if(key == "openTanyao") s.openTanyao = value != 0;
            else if(key == "tonpuusen") s.tonpuusen = value != 0;
        }
        return s;
    }

    bool SaveSettings(const UserSettings& s, const std::string& path) {
        std::error_code error;
        std::filesystem::create_directories(std::filesystem::path(path).parent_path(), error);
        std::ofstream file(path, std::ios::trunc);
        if(!file) {
            return false;
        }
        file << "speed=" << s.speed << "\n"
             << "volume=" << s.volume << "\n"
             << "calmMotion=" << (s.calmMotion ? 1 : 0) << "\n"
             << "redFives=" << (s.redFives ? 1 : 0) << "\n"
             << "openTanyao=" << (s.openTanyao ? 1 : 0) << "\n"
             << "tonpuusen=" << (s.tonpuusen ? 1 : 0) << "\n";
        return static_cast<bool>(file);
    }
}    // namespace Mahjong::Game
