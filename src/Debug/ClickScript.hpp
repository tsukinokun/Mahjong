//-------------------------------------------------------------
//! @file    ClickScript.hpp
//! @brief   決めた時刻に決めた場所を押す（確かめる用。--clicks="x,y@秒;Space@秒"）
//!
//! 本物のマウスは動かさず、SDL の入力の列へ直接入れる。座標は 1280×720 の画面で書く。
//! 数字の代わりにキーの名前（Space, Left, Return, Escape など、SDL の呼び名）を書くと、キーを押す。
//-------------------------------------------------------------
#pragma once
#include <string>
#include <vector>

namespace Mahjong::Debug {
    class ClickScript {
    public:
        explicit ClickScript(const std::string& text);
        void Update(float deltaTime);

    private:
        struct Step {
            float at = 0.0f, x = 0.0f, y = 0.0f;
            int   key   = 0;    // SDL のキー。0 ならマウス
            int   phase = 0;    // 0 = 動かす, 1 = 押す, 2 = 離す
        };
        std::vector<Step> m_steps;
        std::size_t       m_next = 0;
        float             m_time = 0.0f;
    };
}    // namespace Mahjong::Debug
