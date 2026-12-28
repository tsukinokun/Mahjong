//-------------------------------------------------------------
//! @file    AutoHelp.hpp
//! @brief   便利ボタン（オート和了・鳴かない・ツモ切り・北抜き）で、代わりに選ぶ行動を決める
//!
//! 選べる行動とボタンの状態だけで決まる。エンジンには依存しない。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Action.hpp"

#include <optional>
#include <vector>

namespace Mahjong::Game {
    struct AutoHelp {
        bool win       = false;    //!< ツモ・ロンできたら和了る
        bool noCall    = false;    //!< ポン・チー・カンを聞かれたらスキップする（ロンできるときは止まる）
        bool tsumogiri = false;    //!< ツモった牌をそのまま切り、鳴きもスキップする（和了・リーチ・カン・北抜きができるときは止まる）
        bool kita      = false;    //!< 北を引いたら抜く（三人打ち）

        bool Any() const { return win || noCall || tsumogiri || kita; }
        bool operator==(const AutoHelp&) const = default;
    };

    //! 代わりに選ぶ行動。人が選ぶ場面なら無し。drawn はツモった牌（鳴いた後は無効な牌）
    std::optional<Action> PickAutoHelp(const AutoHelp& help, const std::vector<Action>& legal, const Tile& drawn);
}    // namespace Mahjong::Game
