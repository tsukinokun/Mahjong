//-------------------------------------------------------------
//! @file    AlbumScene.hpp
//! @brief   アルバム（役の図鑑・これまでの記録・実績）の画面
//!
//! 役と実績は、札に乗せるか押すと、下の帯に説明が出る。届いた実績の札を押すとお礼を受け取る。
//-------------------------------------------------------------
#pragma once
#include "Game/Achievements.hpp"
#include "UI/UiKit.hpp"
#include "Game/Kifu.hpp"
#include "UI/Widgets.hpp"
#include "View/SoundBank.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <array>
#include <string>
#include <vector>

namespace Mahjong::Scenes {
    class AlbumScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        explicit AlbumScene(bool openKifu = false)
            : m_openKifu(openKifu) {}

        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        enum Tab { Yaku, Record, Goal, KifuList, TabCount };
        static constexpr int kGoalsPerPage = 8;
        static constexpr int kKifuPerPage  = 8;

        struct GoalCard {
            UI::SoftButton                                         button;
            Tsukino::ECS::Entity                                   goal{entt::null};
            Tsukino::ECS::Entity                                   state{entt::null};
            Tsukino::ECS::Entity                                   count{entt::null};
            std::array<Tsukino::ECS::Entity, Game::kMaterialCount> icons{};
        };

        void BuildTop();
        //! 牌譜の札
        struct KifuCard {
            UI::SoftButton                      button;
            UI::SoftButton                      star;     // お気に入り
            Tsukino::ECS::Entity                date{entt::null};
            Tsukino::ECS::Entity                points{entt::null};
            Tsukino::ECS::Entity                rivals{entt::null};
            std::vector<Tsukino::ECS::Entity>   faces;    // 全部の子の顔を重ね、1つだけ見せる
        };
        void BuildKifu();
        void ShowKifu(int page);
        void UpdateKifu(Tsukino::EngineIntegration::EngineAPI& api);

        void BuildYaku();
        void BuildRecord();
        void BuildGoals();
        void Show(Tab tab);
        void ShowGoals(int page);
        void RefreshBadge();
        void ExplainYaku(int index);
        //! 下の帯の文字
        void Say(const std::string& title, const std::string& text);
        void ClaimGoal(int index, const GoalCard& card);

        Game::Records        m_records;
        Game::Clubhouse      m_club;
        Game::FriendshipBook m_friends;
        View::SoundBank      m_sounds;

        std::array<UI::SoftButton, TabCount>             m_tabs{};
        std::array<Tsukino::ECS::Entity, TabCount>       m_pages{};
        std::array<UI::SoftButton, Game::kYakuCount>     m_yaku{};
        std::array<GoalCard, kGoalsPerPage>              m_goals{};
        std::array<KifuCard, kKifuPerPage>               m_kifuCards{};
        std::vector<Game::KifuEntry>                     m_kifu;
        UI::SoftButton                                   m_kifuPrevious;
        UI::SoftButton                                   m_kifuNext;
        Tsukino::ECS::Entity                             m_kifuPageText{entt::null};
        int                                              m_kifuPage = 0;
        bool                                             m_openKifu = false;
        UI::SoftButton                                   m_back;
        UI::SoftButton                                   m_previous;
        UI::SoftButton                                   m_next;
        Tsukino::ECS::Entity                             m_pageText{entt::null};
        UI::Soft                                         m_badge;    // 受け取れる実績の数
        Tsukino::ECS::Entity                             m_badgeText{entt::null};
        UI::Soft                                         m_strip;
        Tsukino::ECS::Entity                             m_stripTitle{entt::null};
        Tsukino::ECS::Entity                             m_stripText{entt::null};
        UI::SparkleBurst                                 m_sparkle;
        Tab                                              m_tab      = Yaku;
        int                                              m_page     = 0;
        int                                              m_explained = -1;
    };
}    // namespace Mahjong::Scenes
