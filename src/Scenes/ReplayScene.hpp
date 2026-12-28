//-------------------------------------------------------------
//! @file    ReplayScene.hpp
//! @brief   牌譜の再生と、ふりかえりの画面
//!
//! 始めに、一致の割合と点の流れの札を出す。札を閉じると、1手ずつ進めたり戻したりできる。
//! 自分が選んだ場面では、「そうだん」のおすすめとくらべた札と、理由の吹き出しを出す。
//-------------------------------------------------------------
#pragma once
#include "Game/Clubhouse.hpp"
#include "Game/Kifu.hpp"
#include "Game/Review.hpp"
#include "UI/Widgets.hpp"
#include "View/ClubRoom.hpp"
#include "View/MatchPresenter.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <deque>
#include <memory>
#include <vector>

namespace Mahjong::Scenes {
    class ReplayScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        //! review は MakeReview(entry.kifu) の結果。fromAlbum なら、終わるとアルバムへ戻る（そうでなければタイトルへ）
        ReplayScene(Game::KifuEntry entry, Game::Review review, bool fromAlbum)
            : m_entry(std::move(entry)), m_review(std::move(review)), m_fromAlbum(fromAlbum) {}

        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        //! 止まる場面。page が 0 以上なら、局の結果の札（何人目の和了か）
        struct Stop {
            int position = 0;    // 打ち終わった行動の数
            int round    = 0;
            int page     = -1;
        };

        void FindStops();
        void BuildControls();
        void BuildNote();
        void BuildSummary();
        //! 次の場面へ、演出しながら進む
        void Forward();
        //! その場面へすぐに飛ぶ（局の始めから、牌だけを並べ直す）
        void JumpTo(int stop);
        void JumpRound(int step);
        void JumpToHighlight();
        void ShowSummary(bool on);
        //! 演出の残りを、すぐに終わらせる
        void Flush();
        //! 今の場面の札・印・吹き出しを出す
        void RefreshNote();
        void PlaceMarks();
        const Game::ReviewEntry* CurrentEntry() const;
        bool                     AtEnd() const { return m_stop + 1 >= static_cast<int>(m_stops.size()); }

        Game::KifuEntry m_entry;
        Game::Review    m_review;
        bool            m_fromAlbum = false;

        View::ClubRoom                    m_room;
        View::MatchPresenter              m_presenter;
        Tsukino::ECS::Entity              m_camera{entt::null};
        std::unique_ptr<Game::KifuPlayer> m_player;
        std::vector<Stop>                 m_stops;
        int                               m_stop      = 0;
        int                               m_roundAt   = 0;    // m_player がいる局
        std::deque<Event>                 m_events;           // これから見せる出来事
        float                             m_wait      = 0.0f;
        bool                              m_auto      = false;
        float                             m_autoWait  = 0.0f;
        bool                              m_noteStale = true;
        bool                              m_showAll   = false;
        std::string                       m_selfId;

        UI::SoftButton       m_leave;
        UI::SoftButton       m_star;
        UI::SoftButton       m_highlight;
        UI::SoftButton       m_open;
        UI::SoftButton       m_flow;
        UI::SoftButton       m_back;
        UI::SoftButton       m_play;
        UI::SoftButton       m_next;
        UI::SoftButton       m_roundBack;
        UI::SoftButton       m_roundNext;
        UI::Soft             m_note;
        UI::Soft             m_verdict;
        Tsukino::ECS::Entity m_verdictText{entt::null};
        Tsukino::ECS::Entity m_placeText{entt::null};
        Tsukino::ECS::Entity m_mineText{entt::null};
        Tsukino::ECS::Entity m_adviceText{entt::null};
        Tsukino::ECS::Entity m_reasonText{entt::null};
        UI::Soft             m_paw;     // すすめる牌の印
        UI::Soft             m_mine;    // 自分が切った牌の印
        Tsukino::ECS::Entity m_summary{entt::null};
        UI::SoftButton       m_start;
        UI::SoftButton       m_startHighlight;
        UI::Soft             m_summaryPanel;
    };
}    // namespace Mahjong::Scenes
