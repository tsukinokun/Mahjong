//-------------------------------------------------------------
//! @file    Shanten.hpp
//! @brief   向聴数と待ち
//!
//! 向聴数: 0 = 聴牌、-1 = 和了形。counts は門前の牌だけ（副露は meldCount で渡す）。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Tile.hpp"

#include <vector>

namespace Mahjong {
    //! 一般形（4面子1雀頭）の向聴数
    int RegularShanten(const TileCounts& counts, int meldCount);
    //! 七対子の向聴数（副露があれば対象外なので大きな値）
    int ChiitoitsuShanten(const TileCounts& counts, int meldCount);
    //! 国士無双の向聴数（副露があれば対象外なので大きな値）
    int KokushiShanten(const TileCounts& counts, int meldCount);
    //! 3つの形のうち最小の向聴数
    int Shanten(const TileCounts& counts, int meldCount);

    //! 13枚（- 3*副露）の手で、和了になる牌の種類。手の中で4枚使い切っている種類は含めない
    std::vector<TileType> WaitingTypes(const TileCounts& counts, int meldCount);

    //! 向聴数を下げる牌の種類と、その残り枚数の合計（visible は見えている枚数。手牌も含めて渡す）
    struct Ukeire {
        std::vector<TileType> types;
        int                   count = 0;
    };
    Ukeire CalcUkeire(const TileCounts& counts, int meldCount, const TileCounts& visible);
}    // namespace Mahjong
