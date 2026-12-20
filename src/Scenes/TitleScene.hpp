//-------------------------------------------------------------
//! @file    TitleScene.hpp
//! @brief   タイトル画面（対局開始・観戦・終了）
//-------------------------------------------------------------
#pragma once
#include "UI/UiKit.hpp"
#include "View/SoundBank.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

namespace Mahjong::Scenes {
    class TitleScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        UI::Button m_play;
        UI::Button m_watch;
        UI::Button m_quit;
        View::SoundBank m_sounds;
    };
}    // namespace Mahjong::Scenes
