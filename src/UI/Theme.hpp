//-------------------------------------------------------------
//! @file    Theme.hpp
//! @brief   画面 UI の色と文字の大きさ（かわいい・ふわふわの見た目の決まりごと）
//!
//! 色数を絞り、純黒・純白は使わない。線と文字は黒の代わりにこげ茶（Choco）。
//! 席ごとに1色を決め、名札・吹き出し・結果画面で同じ色を使う。
//-------------------------------------------------------------
#pragma once
#include <hlsl++.h>

#include <cstdint>

namespace Mahjong::UI::Theme {
    //! 0xRRGGBB の見た目の色（sRGB）を UI に渡す linear の色へ
    hlslpp::float4 Hex(std::uint32_t rgb, float alpha = 1.0f);

    hlslpp::float4 Cream();       //!< 地
    hlslpp::float4 Milk();        //!< 明るい地・文字の縁取り
    hlslpp::float4 Sakura();      //!< 主役の色
    hlslpp::float4 Mint();
    hlslpp::float4 Lavender();
    hlslpp::float4 Hiyoko();
    hlslpp::float4 Choco();       //!< 線と文字
    hlslpp::float4 Ichigo();      //!< 強調（和了など）

    //! 席の色（さくら・ミント・ひよこ・ラベンダー）
    hlslpp::float4 SeatColor(int seat);

    // 文字の大きさ（FontComponent::scale）
    constexpr float kTextSmall  = 0.5f;
    constexpr float kTextBody   = 0.62f;
    constexpr float kTextButton = 0.72f;
    constexpr float kTextTitle  = 1.1f;
}    // namespace Mahjong::UI::Theme
