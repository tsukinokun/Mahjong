//-------------------------------------------------------------
//! @file    TitleScene.hpp
//! @brief   タイトル画面（対局開始・観戦・終了）
//-------------------------------------------------------------
#pragma once
#include "Game/Settings.hpp"
#include "UI/SettingsPanel.hpp"
#include "UI/UiKit.hpp"
#include "View/SoundBank.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

namespace Mahjong::Scenes {
    class TitleScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        //! openSettings なら、設定画面を開いた状態で始める（確かめる用）
        explicit TitleScene(bool openSettings = false)
            : m_openSettingsAtStart(openSettings) {}

        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        UI::SoftButton m_play;
        UI::SoftButton m_watch;
        UI::SoftButton m_club;
        UI::SoftButton m_album;
        UI::SoftButton m_challenge;
        UI::SoftButton m_practice;
        UI::SoftButton m_quit;
        UI::SoftButton m_settingsButton;
        UI::SoftButton m_players[2];    // 4人・3人
        UI::SettingsPanel  m_settingsPanel;
        Game::UserSettings m_user;
        Tsukino::ECS::Entity m_subtitle{entt::null};
        //! 人数・長さの表示を、いまの設定に合わせる
        void RefreshFormat();

        Tsukino::ECS::Entity m_logo[2]{entt::null, entt::null};
        float                m_logoTimer = 0.0f;
        int                  m_logoTurn  = 0;
        bool                 m_openSettingsAtStart = false;
        View::SoundBank m_sounds;
    };
}    // namespace Mahjong::Scenes
