//-------------------------------------------------------------
//! @file    Lesson.hpp
//! @brief   「はじめての麻雀」の中身（モコが教える短い8話）
//-------------------------------------------------------------
#pragma once
#include "Character/Story.hpp"

#include <string>
#include <vector>

namespace Mahjong::Character {
    struct LessonPage {
        Feeling     feeling = Feeling::Calm;
        std::string text;     // 2行まで
        std::string tiles;    // 見せる牌（"123m 55z" の形。空白で組を分ける。無ければ空）
    };

    struct Lesson {
        std::string             title;
        std::vector<LessonPage> pages;
        // 終わりの問題。牌を1つ選ぶ
        std::string             question;
        std::string             tiles;
        std::string             answer;    // 正解の牌（"6z" の形）
        std::string             right;
        std::string             wrong;     // もう1回えらべるように、ヒントを書く
    };

    inline constexpr int kLessonCount = 8;
    const std::vector<Lesson>& AllLessons();
}    // namespace Mahjong::Character
