//-------------------------------------------------------------
//! @file    Theme.cpp
//! @brief   画面 UI の色の実装
//-------------------------------------------------------------
#include "UI/Theme.hpp"

#include <cmath>

namespace Mahjong::UI::Theme {
    hlslpp::float4 Hex(std::uint32_t rgb, float alpha) {
        auto channel = [&](int shift) { return std::pow(static_cast<float>((rgb >> shift) & 0xFF) / 255.0f, 2.2f); };
        return hlslpp::float4(channel(16), channel(8), channel(0), alpha);
    }

    hlslpp::float4 Cream() { return Hex(0xFFF6E6); }
    hlslpp::float4 Milk() { return Hex(0xFFFDF7); }
    hlslpp::float4 Sakura() { return Hex(0xF7A8B8); }
    hlslpp::float4 Mint() { return Hex(0x9FDCC4); }
    hlslpp::float4 Lavender() { return Hex(0xC6B5F0); }
    hlslpp::float4 Hiyoko() { return Hex(0xFFD66B); }
    hlslpp::float4 Choco() { return Hex(0x5A3A35); }
    hlslpp::float4 Ichigo() { return Hex(0xE8657E); }

    hlslpp::float4 SeatColor(int seat) {
        switch(seat & 3) {
            case 0: return Sakura();
            case 1: return Mint();
            case 2: return Hiyoko();
            default: return Lavender();
        }
    }
}    // namespace Mahjong::UI::Theme
