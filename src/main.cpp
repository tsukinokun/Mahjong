//-------------------------------------------------------------
//! @file    main.cpp
//! @brief   エントリポイント
//!
//! 引数
//!   --frames=N   N フレームで終了する（人がいなくても起動を確かめるため）
//!   --autoplay   窓を開かず全員 CPU で半荘を打つ（--seed=N --matches=N --players=3|4）
//!   --play / --watch  タイトルを飛ばして対局 / 観戦（--seed=N --speed=N。--play --auto で人の席もおまかせ）
//-------------------------------------------------------------
#include "Game/AutoPlay.hpp"
#include "Game/Settings.hpp"
#include "Scenes/GameScene.hpp"
#include "Scenes/TitleScene.hpp"
#include "UI/Motion.hpp"
#include "View/SoundBank.hpp"

#include <Tsukino/Core/Log.hpp>
#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineIntegration.hpp>

#include <SDL3/SDL_main.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <string>
#include <string_view>

namespace {
    //! @brief  "--name=value" の value を数として読む。無ければ fallback
    long long ReadIntArg(int argc, char* argv[], std::string_view name, long long fallback) {
        for(int i = 1; i < argc; ++i) {
            std::string_view arg = argv[i];
            if(arg.size() > name.size() + 1 && arg.substr(0, name.size()) == name && arg[name.size()] == '=') {
                return std::strtoll(argv[i] + name.size() + 1, nullptr, 10);
            }
        }
        return fallback;
    }

    bool HasFlag(int argc, char* argv[], std::string_view name) {
        for(int i = 1; i < argc; ++i) {
            if(name == argv[i]) {
                return true;
            }
        }
        return false;
    }
}    // namespace

int main(int argc, char* argv[]) {
    Tsukino::Core::Log::SetLogFile("Logs/Game.log");

    const long long maxFrames = ReadIntArg(argc, argv, "--frames", 0);

    // 画面なしの自動対戦（全員 CPU）。結果はログへ、終了コード 0 なら問題なし
    if(HasFlag(argc, argv, "--autoplay")) {
        const auto seed    = static_cast<std::uint64_t>(ReadIntArg(argc, argv, "--seed", 1));
        const int  matches = static_cast<int>(ReadIntArg(argc, argv, "--matches", 1));
        const int  players = static_cast<int>(ReadIntArg(argc, argv, "--players", 4));
        return Mahjong::Game::RunAutoPlay(seed, matches, players == 3 ? 3 : 4);
    }

    Tsukino::EngineIntegration::EngineIntegration engine;
    if(!engine.Initialize(1280, 720, "麻雀")) {
        return EXIT_FAILURE;
    }
    // UI の画像はミップマップを作らない（9 スライスの細い帯で縮小のにじみが出て、縁の線がはみ出して見えるため）
    engine.GetContext().assetManager->SetTextureImportRule("Assets/Textures/UI", Tsukino::Asset::TextureImportRule{});
    Tsukino::EngineIntegration::EngineAPI api(engine.GetContext());
    // 遊ぶ人の設定（音量・動きの強さ）を先に当てる
    const Mahjong::Game::UserSettings user = Mahjong::Game::LoadSettings();
    Mahjong::View::SoundBank::SetMasterVolume(user.VolumeScale());
    Mahjong::UI::Motion::SetAmount(user.MotionAmount());
    // --play / --watch でタイトルを飛ばす（確かめるため）
    if(HasFlag(argc, argv, "--play") || HasFlag(argc, argv, "--watch")) {
        Mahjong::Scenes::GameSettings settings;
        settings.seed      = static_cast<std::uint64_t>(ReadIntArg(argc, argv, "--seed", static_cast<long long>(std::time(nullptr))));
        settings.speed     = static_cast<float>(ReadIntArg(argc, argv, "--speed", 1));
        settings.humanSeat = HasFlag(argc, argv, "--play") ? 0 : -1;
        settings.autoHuman = HasFlag(argc, argv, "--auto");
        settings.rules     = user.ApplyTo(Mahjong::RuleConfig{});
        api.ChangeScene(std::make_unique<Mahjong::Scenes::GameScene>(settings));
    } else {
        api.ChangeScene(std::make_unique<Mahjong::Scenes::TitleScene>(HasFlag(argc, argv, "--settings")));
    }

    long long frame = 0;
    auto last = std::chrono::steady_clock::now();
    while(api.ProcessMessages()) {
        auto now = std::chrono::steady_clock::now();
        float dt = std::min(std::chrono::duration<float>(now - last).count(), 1.0f / 15.0f);
        last = now;
        api.Update(dt);
        api.Render();
        if(maxFrames > 0 && ++frame >= maxFrames) {
            Tsukino::Core::Log::Info("main: reached --frames=" + std::to_string(maxFrames));
            break;
        }
    }
    return 0;
}
