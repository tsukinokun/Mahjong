//-------------------------------------------------------------
//! @file    RiverPanel.hpp
//! @brief   捨て牌の一覧（4人の河を正面向きに大きく並べる板）
//!
//! 「すてはい」のボタンか Tab キーで開き、もう一度押すか、板の外を押すと閉じる。
//! 開いている間も河に牌が増えればその場で足す。下の手牌は押せない（後ろの幕がクリックを受ける）。
//-------------------------------------------------------------
#pragma once
#include "Character/Characters.hpp"
#include "UI/Widgets.hpp"
#include "View/SoundBank.hpp"
#include "View/TableView.hpp"

#include <array>
#include <string>
#include <vector>

namespace Mahjong::UI {
    class RiverPanel {
    public:
        //! characters は席の順。humanSeat が -1 なら、席の呼び名（下家など）を出さない
        void Initialize(Tsukino::ECS::Scene& scene, const std::vector<Character::CharacterInfo>& characters, int humanSeat, const View::SoundBank* sounds);
        //! 毎フレーム呼ぶ。canOpen が false の間（局の結果など）は開けず、開いていれば閉じる
        void Update(const View::TableView& table, bool canOpen);
        bool IsOpen() const { return m_open; }
        void Close();

    private:
        struct Column {
            Tsukino::ECS::Entity         node{entt::null};
            std::vector<TileChip>        chips;    // 足りなくなったら作り足し、使い回す
            std::vector<RiverTile>       shown;
        };

        void Open(const View::TableView& table);
        void Refresh(const View::TableView& table, bool animate);
        void Fill(Column& column, const std::vector<RiverTile>& river, const Tile& last, bool animate);

        Tsukino::ECS::Scene*   m_scene  = nullptr;
        const View::SoundBank* m_sounds = nullptr;
        SoftButton             m_button;
        Tsukino::ECS::Entity   m_root{entt::null};
        Tsukino::ECS::Entity   m_backdrop{entt::null};
        Soft                   m_panel;
        std::vector<Column>    m_columns;    // 添字は席
        Tile                   m_last{};
        bool                   m_open = false;
    };
}    // namespace Mahjong::UI
