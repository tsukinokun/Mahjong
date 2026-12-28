//-------------------------------------------------------------
//! @file    AutoHelp.cpp
//! @brief   便利ボタンの行動を決める実装
//-------------------------------------------------------------
#include "Game/AutoHelp.hpp"

#include <algorithm>

namespace Mahjong::Game {
    std::optional<Action> PickAutoHelp(const AutoHelp& help, const std::vector<Action>& legal, const Tile& drawn) {
        const auto find = [&legal](ActionType type) {
            return std::find_if(legal.begin(), legal.end(), [type](const Action& a) { return a.type == type; });
        };
        const auto has = [&](ActionType type) { return find(type) != legal.end(); };

        for(ActionType type : {ActionType::Tsumo, ActionType::Ron}) {
            if(has(type)) {    // 和了できるときは、ほかのボタンでは見逃さない
                return help.win ? std::optional<Action>(*find(type)) : std::nullopt;
            }
        }
        if(has(ActionType::Pass)) {
            return help.noCall || help.tsumogiri ? std::optional<Action>(*find(ActionType::Pass)) : std::nullopt;
        }
        if(help.kita && has(ActionType::Kita)) {
            return *find(ActionType::Kita);
        }
        if(!help.tsumogiri || !drawn.IsValid()) {
            return std::nullopt;
        }
        for(const Action& a : legal) {
            if(a.type != ActionType::Discard) {
                return std::nullopt;
            }
        }
        const auto cut = std::find_if(legal.begin(), legal.end(), [&drawn](const Action& a) { return a.tile == drawn; });
        return cut != legal.end() ? std::optional<Action>(*cut) : std::nullopt;
    }
}    // namespace Mahjong::Game
