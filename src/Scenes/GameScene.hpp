//-------------------------------------------------------------
//! @file    GameScene.hpp
//! @brief   対局シーンの宣言
//-------------------------------------------------------------
#pragma once
#include "Game/Kifu.hpp"
#include "Game/MatchDriver.hpp"
#include "UI/HelpButtons.hpp"
#include "UI/HumanInput.hpp"
#include "UI/LeavePanel.hpp"
#include "UI/RiverPanel.hpp"
#include "UI/RequestCard.hpp"
#include "View/ClubRoom.hpp"
#include "View/MatchPresenter.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <array>
#include <cstdint>
#include <memory>
#include <set>
#include <string>

namespace Mahjong::Scenes {
    //! 対局の設定
    struct GameSettings {
        std::uint64_t seed      = 1;
        int           humanSeat = -1;      // -1 なら全員 CPU（観戦）
        float         speed     = 1.0f;    // 演出の速さ
        bool          autoHuman = false;   // 人の席をおまかせで進める（確かめる用）
        bool          keepBond  = true;    // 終局で仲良し度とおみやげを増やして保存する（人が打つときだけ）
        bool          showTells = true;    // くせ（読みのヒント）を見せる。観戦では出さない
        int           assist    = 1;       // 助言（そうだん）。UserSettings::assist と同じ
        bool          testTells = false;   // 打牌のたびにくせを出す（確かめる用）
        std::array<int, 4> cast = {3, 0, 1, 2};    // 席の順のキャラ（Character::AllCharacters() の番号）
        std::string   challenge;           // 挑戦状の id（ふつうの対局は空）
        RuleConfig    rules;               // ルール（設定の赤ドラ・喰いタン・東風戦を入れたもの）
    };

    //! 対局の会場（光と、飾った部屋と、自分の席から見るカメラ）を作り、カメラを返す
    Tsukino::ECS::Entity BuildMatchRoom(Tsukino::ECS::Scene& scene, const Game::Clubhouse& club, View::ClubRoom& room);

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
        //! 対局の後（途中でやめたときも）に戻る画面へ
        void Leave(Tsukino::EngineIntegration::EngineAPI& api);
        //! 半荘を打ち終えたら仲良し度を増やし、結果の画面に出す
        void GrowFriendship();
        //! おみやげとお願いを「もふもふ荘」の記録に入れ、結果の画面に出す
        void BringSouvenirs();
        //! この半荘で新しく届いた実績を、結果の画面に出す
        void TellAchievements();
        //! 牌譜を残して、「ふりかえる」を出す
        void KeepKifu();
        //! 挑戦状の結果を記録し、結果の画面に出す。もらったお礼は reward に足す
        void SettleChallenge(Game::Records& records, Game::MatchReward& reward);
        //! お願いがかなったら札の色を変える
        void RefreshRequest();

        GameSettings                        m_settings;
        RuleConfig                          m_rules;
        View::ClubRoom                      m_room;
        Game::Clubhouse                     m_club;
        UI::RequestCard                     m_request;
        bool                                m_requestMet = false;
        const Game::Challenge*              m_challenge  = nullptr;    // ふつうの対局では nullptr
        std::string                         m_challengeText;
        View::MatchPresenter                m_presenter;
        UI::HumanInput                      m_input;
        UI::HelpButtons                      m_help;
        UI::RiverPanel                      m_rivers;
        UI::LeavePanel                      m_leave;
        bool                                m_choosingCall = false;    // 前のフレームで、鳴くかどうかを選んでいたか
        std::unique_ptr<Game::MatchDriver>  m_driver;
        Tsukino::ECS::Entity                m_camera{entt::null};
        bool                                m_bondGrown   = false;
        Game::KifuEntry                     m_kifu;    // 残した牌譜（まだなら path が空）
        std::set<std::string>               m_metBefore;     // この半荘の前に、もう届いていた実績
        std::set<std::string>               m_awayBefore;    // この半荘の前に、まだ来ていなかった子
        float                               m_autoConfirm = 0.0f;
    };
}    // namespace Mahjong::Scenes
