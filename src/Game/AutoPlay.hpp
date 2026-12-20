//-------------------------------------------------------------
//! @file    AutoPlay.hpp
//! @brief   画面なしの自動対戦（全員 CPU）
//!
//! main の --autoplay から呼ぶ。局ごとの結果と最終順位をログへ書き、
//! 点数の合計が変わらないこと・不正な行動が無いことを確かめる。
//-------------------------------------------------------------
#pragma once
#include <cstdint>

namespace Mahjong::Game {
    //! seed から始めて matches 回の半荘を打つ。問題が無ければ 0
    int RunAutoPlay(std::uint64_t seed, int matches, int playerCount);
}    // namespace Mahjong::Game
