//-------------------------------------------------------------
//! @file    Settings.cpp
//! @brief   遊ぶ人の設定の保存と読み込み
//-------------------------------------------------------------
#include "Game/Settings.hpp"

#include "Character/Characters.hpp"
#include "Game/SaveFile.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace Mahjong::Game {
    float UserSettings::SpeedScale() const {
        static constexpr float kScales[] = {0.7f, 1.0f, 1.6f};
        return kScales[std::clamp(speed, 0, 2)];
    }

    float UserSettings::VolumeScale() const { return static_cast<float>(std::clamp(volume, 0, 5)) / 5.0f; }

    RuleConfig UserSettings::Rules() const {
        RuleConfig rules      = sanma ? RuleConfig::ThreePlayers() : RuleConfig{};
        rules.redFivesPerSuit = redFives ? 1 : 0;
        rules.openTanyao      = openTanyao;
        rules.roundWindCount  = length == 0 ? 2 : 1;
        rules.singleRound     = length == 2;
        rules.extraWind       = extraWind && length != 2;
        rules.doubleRon       = doubleRon;
        rules.initialDora     = special == 1 ? 2 : 1;
        rules.wareme          = special == 2;
        return rules;
    }

    std::string UserSettings::FormatName() const { return std::string(sanma ? "三人打ち" : "四人打ち") + (length == 0 ? " 半荘戦" : length == 1 ? " 東風戦" : " 一局戦"); }

    bool IsValidCast(const std::array<int, 4>& cast) {
        const int count = static_cast<int>(Character::AllCharacters().size());
        for(std::size_t i = 0; i < cast.size(); ++i) {
            if(cast[i] < 0 || cast[i] >= count || std::find(cast.begin(), cast.begin() + static_cast<std::ptrdiff_t>(i), cast[i]) != cast.begin() + static_cast<std::ptrdiff_t>(i)) {
                return false;
            }
        }
        return true;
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
            else if(key == "showTells") s.showTells = value != 0;
            else if(key == "assist") s.assist = std::clamp(value, 0, 2);
            else if(key == "tonpuusen") s.length = value != 0 ? 1 : 0;    // 前の形の保存
            else if(key == "length") s.length = std::clamp(value, 0, 2);
            else if(key == "extraWind") s.extraWind = value != 0;
            else if(key == "doubleRon") s.doubleRon = value != 0;
            else if(key == "special") s.special = std::clamp(value, 0, 2);
            else if(key == "sanma") s.sanma = value != 0;
            else if(key == "cast") {
                std::array<int, 4> cast{-1, -1, -1, -1};
                std::istringstream values(line.substr(eq + 1));
                for(int& index : cast) {
                    values >> index;
                }
                if(values && IsValidCast(cast)) {
                    s.cast = cast;
                }
            }
        }
        return s;
    }

    bool SaveSettings(const UserSettings& s, const std::string& path) {
        std::ostringstream file;
        file << "speed=" << s.speed << "\n"
             << "volume=" << s.volume << "\n"
             << "calmMotion=" << (s.calmMotion ? 1 : 0) << "\n"
             << "redFives=" << (s.redFives ? 1 : 0) << "\n"
             << "openTanyao=" << (s.openTanyao ? 1 : 0) << "\n"
             << "showTells=" << (s.showTells ? 1 : 0) << "\n"
             << "assist=" << s.assist << "\n"
             << "length=" << s.length << "\n"
             << "extraWind=" << (s.extraWind ? 1 : 0) << "\n"
             << "doubleRon=" << (s.doubleRon ? 1 : 0) << "\n"
             << "special=" << s.special << "\n"
             << "sanma=" << (s.sanma ? 1 : 0) << "\n"
             << "cast=" << s.cast[0] << " " << s.cast[1] << " " << s.cast[2] << " " << s.cast[3] << "\n";
        return WriteSaveFile(path, file.str());
    }
}    // namespace Mahjong::Game
