//-------------------------------------------------------------
//! @file    ClubScene.hpp
//! @brief   「もふもふ荘」の部屋を飾る画面
//!
//! 部屋の8か所の丸い印を押すと、そこに置ける家具の札が下に並ぶ。札に乗せると部屋で試し置きし、
//! 押すと（無ければ材料で作って）置く。変えるたびに保存する。
//-------------------------------------------------------------
#pragma once
#include "Game/Clubhouse.hpp"
#include "Scenes/ClubVisitors.hpp"
#include "UI/UiKit.hpp"
#include "View/ClubRoom.hpp"
#include "View/SoundBank.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <array>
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
        static constexpr int kMaxCards = 6;    // 1か所に置ける家具のいちばん多い数（床）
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
            std::vector<Tsukino::ECS::Entity> faces;    // 大好きな子（全員分を重ね、1つだけ見せる）
            const Game::Furniture*            furniture = nullptr;
        };

        void BuildTopBar();
        void BuildPanel();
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
        Tsukino::ECS::Entity m_camera{entt::null};
        float                m_lookY = 0.0f;
        int                  m_open  = -1;    // 開いている場所

        std::array<Tsukino::ECS::Entity, Game::kMaterialCount> m_counts{};
        std::array<UI::Soft, Game::kMaterialCount>             m_chips{};
        std::array<UI::SoftButton, Game::kSpotCount>           m_marks{};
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
