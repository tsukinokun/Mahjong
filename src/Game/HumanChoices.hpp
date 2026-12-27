//-------------------------------------------------------------
//! @file    HumanChoices.hpp
//! @brief   選べる行動を、画面の操作（牌を押す・リーチ・ボタン）に分ける
//!
//! 画面はここで作った行動をそのまま Round へ渡す。エンジンに依存しないので、
//! 「画面に出したボタンは必ず受け付けられる」ことを単体テストで確かめられる。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Round.hpp"

#include <vector>

namespace Mahjong::Game {
    //! 画面に並べるボタンの数の上限
    inline constexpr int kMaxHumanButtons = 12;

    struct HumanChoices {
        std::vector<Action> discards;    // 牌を押して打つ
        std::vector<Action> riichi;      // リーチを押した後に、牌を押して打つ
        std::vector<Action> buttons;     // ボタンの順。Riichi は渡す行動ではなく、リーチの切り替え。スキップは必ず最後

        bool HasButton(ActionType type) const;
        //! action と同じ行動のボタンの番号。無ければ -1（リーチは切り替えのボタン）
        int ButtonOf(const Action& action) const;
    };

    HumanChoices MakeHumanChoices(const std::vector<Action>& legal, int seat);

    //! 牌を押したときの行動。同じ種類の別の牌で出ている行動も探す。無ければ nullptr
    const Action* FindByTile(const std::vector<Action>& actions, const Tile& tile);
}    // namespace Mahjong::Game
