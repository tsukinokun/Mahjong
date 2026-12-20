//-------------------------------------------------------------
//! @file    Tile.hpp
//! @brief   牌の種類と、物理的な1枚の牌
//!
//! 種類（TileType）は 0〜33。
//!   0〜8: 萬子 1〜9 / 9〜17: 筒子 1〜9 / 18〜26: 索子 1〜9 / 27〜30: 東南西北 / 31〜33: 白發中
//! 1枚の牌（Tile）は山の中で一意な id（0〜135 = 種類 * 4 + 何枚目）を持つ。赤5は「何枚目」が 0 の5。
//-------------------------------------------------------------
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace Mahjong {
    using TileType = std::uint8_t;
    inline constexpr int      kTileTypeCount = 34;
    inline constexpr int      kCopiesPerType = 4;
    inline constexpr TileType kInvalidType   = 0xFF;

    enum class Suit : std::uint8_t { Man, Pin, Sou, Honor };

    namespace Types {
        inline constexpr TileType Man1 = 0, Pin1 = 9, Sou1 = 18;
        inline constexpr TileType East = 27, South = 28, West = 29, North = 30;
        inline constexpr TileType White = 31, Green = 32, Red = 33;
    }    // namespace Types

    constexpr Suit SuitOf(TileType t) { return t < 27 ? static_cast<Suit>(t / 9) : Suit::Honor; }
    //! 数牌は 1〜9、字牌は 1〜7（東=1 … 中=7）
    constexpr int  NumberOf(TileType t) { return t < 27 ? t % 9 + 1 : t - 27 + 1; }
    constexpr bool IsHonor(TileType t) { return t >= 27; }
    constexpr bool IsSuited(TileType t) { return t < 27; }
    constexpr bool IsTerminal(TileType t) { return t < 27 && (t % 9 == 0 || t % 9 == 8); }
    constexpr bool IsYaochu(TileType t) { return IsHonor(t) || IsTerminal(t); }
    constexpr bool IsWind(TileType t) { return t >= 27 && t <= 30; }
    constexpr bool IsDragon(TileType t) { return t >= 31; }
    constexpr bool IsFive(TileType t) { return t < 27 && t % 9 == 4; }
    constexpr TileType MakeType(Suit s, int number) {
        return s == Suit::Honor ? static_cast<TileType>(27 + number - 1) : static_cast<TileType>(static_cast<int>(s) * 9 + number - 1);
    }
    //! 席の風（0=東 … 3=北）を牌の種類へ
    constexpr TileType WindType(int wind) { return static_cast<TileType>(Types::East + wind); }

    //! ドラ表示牌からドラの種類を求める。三人打ちでは萬子の 1 の次が 9
    TileType DoraFromIndicator(TileType indicator, int playerCount);

    //-------------------------------------------------------------
    //! @struct  Tile
    //! @brief   物理的な1枚の牌
    //-------------------------------------------------------------
    struct Tile {
        std::uint8_t id   = 0xFF;            // 山の中で一意（種類 * 4 + 何枚目）
        TileType     type = kInvalidType;    // 種類
        bool         red  = false;           // 赤5か

        constexpr bool IsValid() const { return type != kInvalidType; }
        friend constexpr bool operator==(const Tile& a, const Tile& b) { return a.id == b.id; }
    };

    //! id と赤の規則から牌を作る
    constexpr Tile MakeTile(std::uint8_t id, bool red) { return Tile{id, static_cast<TileType>(id / kCopiesPerType), red}; }

    using TileCounts = std::array<std::uint8_t, kTileTypeCount>;
    TileCounts CountTypes(const std::vector<Tile>& tiles);

    //! "1m" "0p"（赤）"7z" の形
    std::string ToNotation(TileType type);
    std::string ToNotation(const Tile& tile);
    std::string ToNotation(const std::vector<Tile>& tiles);
    //! 画面表示用の日本語名（"一萬" "五筒" "東" "中"）
    std::string ToJapanese(TileType type);

    //! "123m456p789s11z" の形を牌の列にする（'0' は赤5）。テストと開発用。id は種類ごとに重ならないよう振る
    std::vector<Tile> ParseTiles(std::string_view text);
    //! 同上を種類の数え上げにする
    TileCounts ParseCounts(std::string_view text);
}    // namespace Mahjong
