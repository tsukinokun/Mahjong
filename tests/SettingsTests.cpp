//-------------------------------------------------------------
//! @file    SettingsTests.cpp
//! @brief   設定の保存と読み込みのテスト
//-------------------------------------------------------------
#include "Game/Settings.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <filesystem>
#include <fstream>

using namespace Mahjong::Game;

namespace {
    std::string TempPath() { return (std::filesystem::temp_directory_path() / "MahjongSettingsTest" / "Settings.ini").string(); }
}    // namespace

TEST(Settings_RoundTrip) {
    UserSettings saved;
    saved.speed     = 2;
    saved.volume    = 1;
    saved.redFives  = false;
    saved.length    = 1;
    saved.extraWind = true;
    saved.doubleRon = true;
    saved.special   = 2;
    saved.sanma     = true;
    saved.showTells = false;
    saved.assist    = 2;
    saved.cast      = {4, 5, 0, 3};
    CHECK(SaveSettings(saved, TempPath()));
    const UserSettings loaded = LoadSettings(TempPath());
    CHECK(loaded.speed == 2 && loaded.volume == 1 && !loaded.redFives && loaded.length == 1 && !loaded.showTells && loaded.openTanyao);
    CHECK(loaded.assist == 2);
    CHECK(loaded.extraWind && loaded.doubleRon && loaded.special == 2 && loaded.Rules().wareme && loaded.Rules().extraWind);
    CHECK(loaded.sanma && loaded.Rules().playerCount == 3 && loaded.Rules().startingPoints == 35000 && loaded.Rules().redFivesPerSuit == 0);
    CHECK(!UserSettings{}.sanma && UserSettings{}.Rules().playerCount == 4);
    CHECK(loaded.cast == saved.cast);
}

TEST(Settings_ReadsOldFormat) {
    CHECK(SaveSettings(UserSettings{}, TempPath()));
    std::ofstream(TempPath()) << "speed=1\ntonpuusen=1\nsanma=0\n";
    CHECK(LoadSettings(TempPath()).length == 1);
    CHECK(LoadSettings(TempPath()).Rules().roundWindCount == 1 && !LoadSettings(TempPath()).Rules().singleRound);
}

TEST(Settings_BrokenCastFallsBack) {
    CHECK(!IsValidCast({0, 1, 2, 2}));
    CHECK(!IsValidCast({0, 1, 2, 99}));
    for(const char* cast : {"1 1 2 3", "0 1 2", "0 1 2 99", "abc"}) {
        CHECK(SaveSettings(UserSettings{}, TempPath()));
        std::ofstream(TempPath(), std::ios::app) << "cast=" << cast << "\n";
        CHECK(LoadSettings(TempPath()).cast == UserSettings{}.cast);
    }
}
