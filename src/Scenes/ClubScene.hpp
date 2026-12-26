//-------------------------------------------------------------
//! @file    ClubScene.hpp
//! @brief   「もふもふ荘」の部屋を飾る画面
//!
//! 部屋の8か所の丸い印を押すと、そこに置ける家具の札が下に並ぶ。札に乗せると部屋で試し置きし、
//! 押すと（無ければ材料で作って）置く。変えるたびに保存する。
//-------------------------------------------------------------
#pragma once
#include "Game/Arrivals.hpp"
#include "Game/Clubhouse.hpp"
#include "Scenes/ClubVisitors.hpp"
#include "UI/UiKit.hpp"
#include "View/ClubRoom.hpp"
#include "View/SoundBank.hpp"
#include "View/ThemeAir.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <array>
#include <string>
#include <set>
#include <string>
#include <vector>

namespace Mahjong::Scenes {
    class ClubScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        static constexpr int kMaxCards = 6;    // 1ページに並べる札
        static constexpr int kMaxCosts = 3;    // 1つの家具に要る材料の種類

        struct Cost {
            Tsukino::ECS::Entity                                   node{entt::null};
            std::array<Tsukino::ECS::Entity, Game::kMaterialCount> icons{};
            Tsukino::ECS::Entity                                   count{entt::null};
        };
        struct Card {
            UI::SoftButton                    button;
            Tsukino::ECS::Entity              name{entt::null};
            Tsukino::ECS::Entity              state{entt::null};
            std::array<Cost, kMaxCosts>       costs{};
            UI::Soft                          tag;    // テーマの名前
            Tsukino::ECS::Entity              tagText{entt::null};
            std::vector<Tsukino::ECS::Entity> faces;    // 大好きな子（全員分を重ね、1つだけ見せる）
            const Game::Furniture*            furniture = nullptr;
        };

        void BuildTopBar();
        void BuildPanel();
        void BuildLayouts();
        //! その場所に置ける家具
        std::vector<const Game::Furniture*> Choices() const;
        void TurnPage(int step);
        void ShowLayouts(bool shown);
        void RefreshLayouts();
        //! 飾り付けが変わったあと。遊びに来る子・テーマの変化・下の案内を合わせる
        void RefreshRoom();
        //! 控えの札が押されたら処理する
        void UpdateLayouts();
        void PlaceMarks();
        void Open(int spot);    // -1 で閉じる
        void RefreshMaterials();
        void RefreshCards();
        void RefreshMarks();
        void Choose(const Game::Furniture& furniture, Card& card);
        //! 記念品を1つずつ名前で紹介する（無ければ、どうするともらえるか）
        void TellKeepsake();
        void Toast(const std::string& text, const hlslpp::float4& color);
        void Save();
        Game::Spot OpenSpot() const { return static_cast<Game::Spot>(m_open); }

        Game::Clubhouse      m_club;
        View::ClubRoom       m_room;
        ClubVisitors         m_visitors;
        View::SoundBank      m_sounds;
        View::ThemeAir       m_air;
        Game::Theme          m_theme = Game::Theme::None;
        Game::Records         m_records;    // あとから来る子の条件を見るため
        Game::FriendshipBook  m_friends;
        std::set<std::string> m_away;       // まだ来ていない子
        Tsukino::ECS::Entity m_camera{entt::null};
        float                m_lookY = 0.0f;
        int                  m_open  = -1;    // 開いている場所

        std::array<Tsukino::ECS::Entity, Game::kMaterialCount> m_counts{};
        std::array<UI::Soft, Game::kMaterialCount>             m_chips{};
        std::array<UI::SoftButton, Game::kFurnitureSpots>      m_marks{};
        std::array<UI::SoftButton, 3>                          m_tools{};    // かべがみ・ゆか・ひかえ
        Tsukino::ECS::Entity                                   m_hintText{entt::null};
        UI::SoftButton                                         m_previous;
        UI::SoftButton                                         m_next;
        Tsukino::ECS::Entity                                   m_pageText{entt::null};
        int                                                    m_page = 0;
        struct LayoutCard {
            UI::Soft             soft;
            Tsukino::ECS::Entity state{entt::null};
            UI::SoftButton       keep;
            UI::SoftButton       use;
        };
        UI::Soft                                               m_layoutPanel;
        UI::SoftButton                                         m_layoutClose;
        std::array<LayoutCard, Game::Clubhouse::kLayoutCount>  m_layouts{};
        bool                                                   m_layoutsOpen = false;
        UI::SoftButton                                         m_back;
        UI::SoftButton                                         m_keepsake;
        int                                                    m_keepsakeIndex = 0;
        UI::Soft                                               m_hint;
        UI::Soft                                               m_panel;
        Tsukino::ECS::Entity                                   m_panelTitle{entt::null};
        UI::SoftButton                                         m_close;
        UI::SoftButton                                         m_clear;
        std::array<Card, kMaxCards>                            m_cards{};
        UI::Soft                                               m_toast;
        Tsukino::ECS::Entity                                   m_toastText{entt::null};
    };
}    // namespace Mahjong::Scenes
