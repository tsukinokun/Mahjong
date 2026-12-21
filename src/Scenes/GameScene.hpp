//-------------------------------------------------------------
//! @file    GameScene.hpp
//! @brief   対局シーンの宣言
//-------------------------------------------------------------
#pragma once
#include "Game/MatchDriver.hpp"
#include "UI/HumanInput.hpp"
#include "View/MatchPresenter.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <cstdint>
#include <memory>

namespace Mahjong::Scenes {
    //! 対局の設定
    struct GameSettings {
        std::uint64_t seed      = 1;
        int           humanSeat = -1;      // -1 なら全員 CPU（観戦）
        float         speed     = 1.0f;    // 演出の速さ
        bool          autoHuman = false;   // 人の席をおまかせで進める（確かめる用）
        RuleConfig    rules;               // ルール（設定の赤ドラ・喰いタン・東風戦を入れたもの）
    };

    //-------------------------------------------------------------
    //! @class   GameScene
    //! @brief   3Dの卓で半荘を打つシーン
    //-------------------------------------------------------------
    class GameScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        explicit GameScene(const GameSettings& settings)
            : m_settings(settings) {}

        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override;

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        void BuildRoom();

        GameSettings                        m_settings;
        RuleConfig                          m_rules;
        View::MatchPresenter                m_presenter;
        UI::HumanInput                      m_input;
        std::unique_ptr<Game::MatchDriver>  m_driver;
        Tsukino::ECS::Entity                m_camera{entt::null};
        float                               m_autoConfirm = 0.0f;
    };
}    // namespace Mahjong::Scenes
