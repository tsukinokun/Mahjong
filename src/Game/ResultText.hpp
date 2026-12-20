//-------------------------------------------------------------
//! @file    ResultText.hpp
//! @brief   局の結果を文章にする（ログと結果画面で使う）
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Round.hpp"

#include <string>

namespace Mahjong::Game {
    //! "立直 平和 ドラ2" の形（役満は役の名前だけ）
    std::string DescribeYaku(const WinResult& result);
    //! "3翻40符 5200点" / "満貫 8000点" の形（points は受け取った点）
    std::string DescribePoints(const WinResult& result, int points);
    //! 局の結果を1行で
    std::string DescribeRound(const Round& round);
}    // namespace Mahjong::Game
