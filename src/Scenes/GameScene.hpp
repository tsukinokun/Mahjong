//-------------------------------------------------------------
//! @file    GameScene.hpp
//! @brief   対局シーンの宣言
//-------------------------------------------------------------
#pragma once
#include "Game/MatchDriver.hpp"
#include "UI/HumanInput.hpp"
#include "UI/RequestCard.hpp"
#include "View/ClubRoom.hpp"
#include "View/MatchPresenter.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <array>
#include <cstdint>
#include <memory>

namespace Mahjong::Scenes {
    //! 対局の設定
    struct GameSettings {
        std::uint64_t seed      = 1;
        int           humanSeat = -1;      // -1 なら全員 CPU（観戦）
        float         speed     = 1.0f;    // 演出の速さ
        bool          autoHuman = false;   // 人の席をおまかせで進める（確かめる用）
        bool          keepBond  = true;    // 終局で仲良し度とおみやげを増やして保存する（人が打つときだけ）
        bool          showTells = true;    // くせ（読みのヒント）を見せる。観戦では出さない
        bool          testTells = false;   // 打牌のたびにくせを出す（確かめる用）
        std::array<int, 4> cast = {3, 0, 1, 2};    // 席の順のキャラ（Character::AllCharacters() の番号）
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
        //! 半荘を打ち終えたら仲良し度を増やし、結果の画面に出す
        void GrowFriendship();
        //! おみやげとお願いを「もふもふ荘」の記録に入れ、結果の画面に出す
        void BringSouvenirs();
        //! お願いがかなったら札の色を変える
        void RefreshRequest();

        GameSettings                        m_settings;
        RuleConfig                          m_rules;
        View::ClubRoom                      m_room;
        Game::Clubhouse                     m_club;
        UI::RequestCard                     m_request;
        bool                                m_requestMet = false;
        View::MatchPresenter                m_presenter;
        UI::HumanInput                      m_input;
        std::unique_ptr<Game::MatchDriver>  m_driver;
        Tsukino::ECS::Entity                m_camera{entt::null};
        bool                                m_bondGrown   = false;
        float                               m_autoConfirm = 0.0f;
    };
}    // namespace Mahjong::Scenes
