//-------------------------------------------------------------
//! @file    AdviceLines.hpp
//! @brief   「そうだん」で自分のキャラが話す言葉
//!
//! 1行目はその子らしいひとこと、2行目は助言の中身。中身はどの子でも同じ。
//-------------------------------------------------------------
#pragma once
#include "AI/Adviser.hpp"

#include <string>
#include <vector>

namespace Mahjong::Character {
    //! その子のひとこと（1つずつ順に使う。1行・12文字まで）
    const std::vector<std::string>& AdviceOpeners(const std::string& characterId, AI::AdviceKind kind);
    //! 助言の中身（1行）
    std::string AdviceFact(const AI::Advice& advice);
    //! 吹き出しに出す2行。turn は何回目の助言か（同じひとことを続けないため）
    std::string AdviceText(const std::string& characterId, const AI::Advice& advice, int turn);
}    // namespace Mahjong::Character
