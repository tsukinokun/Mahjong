//-------------------------------------------------------------
//! @file    HumanInput.hpp
//! @brief   人の操作（手牌のクリックで打牌、鳴き・リーチ・和了のボタン）
//!
//! 手牌の上に透明な UI の四角を重ね、カーソルの下の牌を浮かせ、押された牌を打つ。
//! 四角の位置は、牌の置き場所を毎フレーム画面へ写して決める。
//-------------------------------------------------------------
#pragma once
#include "Game/MatchDriver.hpp"
#include "UI/UiKit.hpp"
#include "View/SoundBank.hpp"
#include "View/TableView.hpp"

#include <array>
#include <vector>

namespace Mahjong::UI {
    class HumanInput {
    public:
        void Initialize(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera, const View::SoundBank* sounds);
        //! シーンの更新のあと、毎フレーム呼ぶ
        void Update(Game::MatchDriver& driver, View::TableView& table);

    private:
        static constexpr int kMaxPickers = 14;
        static constexpr int kMaxButtons = 8;

        void Activate(Game::MatchDriver& driver, View::TableView& table);
        void Deactivate(View::TableView& table);
        void RefreshDimming(Game::MatchDriver& driver, View::TableView& table);
        void PlacePickers(Game::MatchDriver& driver, View::TableView& table);
        bool IsSelectable(const Tile& tile) const;
        void Submit(Game::MatchDriver& driver, View::TableView& table, const Action& action);

        Tsukino::ECS::Scene*                       m_scene = nullptr;
        Tsukino::ECS::Entity                       m_camera{entt::null};
        const View::SoundBank*                     m_sounds = nullptr;
        std::array<Tsukino::ECS::Entity, kMaxPickers> m_pickers{};
        std::array<Button, kMaxButtons>            m_buttons{};
        std::vector<Action>                        m_buttonActions;    // ボタンの順。Riichi はリーチの切り替え
        std::vector<Action>                        m_discards;
        std::vector<Action>                        m_riichiDiscards;
        std::vector<Tile>                          m_dimmed;
        bool                                       m_active     = false;
        bool                                       m_selfTurn   = false;
        bool                                       m_riichiMode = false;
    };
}    // namespace Mahjong::UI
