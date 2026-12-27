//-------------------------------------------------------------
//! @file    HumanChoices.cpp
//! @brief   選べる行動を画面の操作に分ける実装
//-------------------------------------------------------------
#include "Game/HumanChoices.hpp"

#include <algorithm>

namespace Mahjong::Game {
    bool HumanChoices::HasButton(ActionType type) const {
        return std::any_of(buttons.begin(), buttons.end(), [type](const Action& a) { return a.type == type; });
    }

    int HumanChoices::ButtonOf(const Action& action) const {
        for(std::size_t i = 0; i < buttons.size(); ++i) {
            if(buttons[i].type == action.type && (action.type == ActionType::Riichi || buttons[i].SameAs(action))) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    HumanChoices MakeHumanChoices(const std::vector<Action>& legal, int seat) {
        HumanChoices choices;
        bool         hasPass = false;
        for(const Action& a : legal) {
            switch(a.type) {
                case ActionType::Discard: choices.discards.push_back(a); break;
                case ActionType::Riichi: choices.riichi.push_back(a); break;
                case ActionType::Pass: hasPass = true; break;
                default: choices.buttons.push_back(a); break;
            }
        }
        if(!choices.riichi.empty()) {
            choices.buttons.insert(choices.buttons.begin(), Action{ActionType::Riichi, seat, {}, {}});
        }
        // 万一あふれても、スキップの場所は残す（押せないと先へ進めなくなる）
        const std::size_t room = static_cast<std::size_t>(kMaxHumanButtons - (hasPass ? 1 : 0));
        if(choices.buttons.size() > room) {
            choices.buttons.resize(room);
        }
        if(hasPass) {
            choices.buttons.push_back(Action{ActionType::Pass, seat, {}, {}});
        }
        return choices;
    }

    const Action* FindByTile(const std::vector<Action>& actions, const Tile& tile) {
        for(const Action& a : actions) {
            if(a.tile.id == tile.id) {
                return &a;
            }
        }
        for(const Action& a : actions) {
            if(a.tile.type == tile.type && a.tile.red == tile.red) {
                return &a;
            }
        }
        return nullptr;
    }
}    // namespace Mahjong::Game
