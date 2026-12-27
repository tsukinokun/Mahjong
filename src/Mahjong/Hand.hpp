//-------------------------------------------------------------
//! @file    Hand.hpp
//! @brief   手牌と副露
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Tile.hpp"

#include <cstdint>
#include <vector>

namespace Mahjong {
    enum class MeldType : std::uint8_t {
        Chi,          // チー
        Pon,          // ポン
        Daiminkan,    // 大明槓
        Kakan,        // 加槓
        Ankan,        // 暗槓
    };

    //-------------------------------------------------------------
    //! @struct  Meld
    //! @brief   副露（暗槓を含む）
    //-------------------------------------------------------------
    struct Meld {
        MeldType          type = MeldType::Chi;
        std::vector<Tile> tiles;             // 3 枚（チー・ポン）または 4 枚（カン）。種類の小さい順
        Tile              calledTile;        // 鳴いた牌（暗槓は無効）
        int               fromSeat = -1;     // 鳴いた相手の席（暗槓は -1）

        bool     IsOpen() const { return type != MeldType::Ankan; }
        bool     IsKan() const { return type == MeldType::Daiminkan || type == MeldType::Kakan || type == MeldType::Ankan; }
        bool     IsSequence() const { return type == MeldType::Chi; }
        TileType BaseType() const { return tiles.front().type; }
    };

    //-------------------------------------------------------------
    //! @struct  Hand
    //! @brief   1人分の手牌（門前の牌と副露）
    //-------------------------------------------------------------
    struct Hand {
        std::vector<Tile> concealed;
        std::vector<Meld> melds;
        std::vector<Tile> kita;    // 抜いた北（三人打ち）。1枚がドラ1つ。鳴きではないので、門前のまま

        //! 門前か（暗槓だけなら門前）
        bool       IsClosed() const;
        TileCounts ConcealedCounts() const { return CountTypes(concealed); }
        int        MeldCount() const { return static_cast<int>(melds.size()); }
        //! 種類順（同じ種類は赤を先）に並べる
        void       Sort();
        //! 牌を1枚取り除く。無ければ false
        bool       Remove(const Tile& tile);
        //! その種類の牌を1枚探す（赤でない物を優先）。無ければ無効な牌
        Tile       FindType(TileType type, bool preferRed = false) const;
        //! 副露を含む全ての牌（抜いた北は含まない）
        std::vector<Tile> AllTiles() const;
    };
}    // namespace Mahjong
