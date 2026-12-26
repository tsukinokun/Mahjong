//-------------------------------------------------------------
//! @file    Arrivals.hpp
//! @brief   あとからもふもふ荘にやって来る子たちと、その条件
//!
//! 来ているかは、図鑑・部屋・仲良し度から毎回決める（別に保存しない）。どの条件も減ることの無い数なので、
//! 一度来た子がいなくなることはない。
//-------------------------------------------------------------
#pragma once
#include "Game/Achievements.hpp"

#include <functional>
#include <set>
#include <string>
#include <vector>

namespace Mahjong::Game {
    struct Arrival {
        std::string                         id;      // キャラの id
        std::string                         hint;    // 来る条件（選ぶ画面で見せる）
        int                                 target = 1;
        std::function<int(const Progress&)> value;    // いまの数（target に届けば来る）
    };

    const std::vector<Arrival>& AllArrivals();
    //! はじめからいる子なら nullptr
    const Arrival* FindArrival(const std::string& characterId);
    bool HasArrived(const std::string& characterId, const Progress& progress);
    //! まだ来ていない子の id
    std::set<std::string> AwayCharacters(const Progress& progress);
}    // namespace Mahjong::Game
