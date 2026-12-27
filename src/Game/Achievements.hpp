//-------------------------------------------------------------
//! @file    Achievements.hpp
//! @brief   実績。目標まで進むと、アルバムでお礼の材料を受け取れる
//!
//! 進み具合は記録から毎回数える。保存するのは「受け取ったか」だけ（Records::claimed）。
//-------------------------------------------------------------
#pragma once
#include "Game/Clubhouse.hpp"
#include "Game/Friendship.hpp"
#include "Game/Records.hpp"

#include <functional>
#include <set>
#include <string>
#include <vector>

namespace Mahjong::Game {
    //! 実績が見る、いまの遊びの進み具合
    struct Progress {
        const Records&        records;
        const Clubhouse&      club;
        const FriendshipBook& friends;
    };

    struct Achievement {
        std::string                         id;
        std::string                         name;    // 10文字まで
        std::string                         goal;    // すること（16文字まで）
        int                                 target = 1;
        Material                            reward = Material::Yarn;
        int                                 count  = 1;    // お礼の数
        std::function<int(const Progress&)> value;    // いまの数（target に届けば達成）

        bool IsMet(const Progress& progress) const { return value(progress) >= target; }
    };

    const std::vector<Achievement>& AllAchievements();

    //! 目標に届いている実績の id（受け取ったかは問わない）。前後で比べると、新しく届いたものが分かる
    std::set<std::string> MetAchievements(const Progress& progress);
    //! お礼を受け取れる（届いていて、まだ受け取っていない）数
    int CountClaimable(const Progress& progress);
    //! お礼を受け取る。受け取れなければ何も変えずに false
    bool Claim(const Achievement& achievement, Records& records, Clubhouse& club, const FriendshipBook& friends);
}    // namespace Mahjong::Game
