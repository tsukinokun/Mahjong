//-------------------------------------------------------------
//! @file    Agari.hpp
//! @brief   和了形の分解（面子・雀頭）と待ちの形
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Hand.hpp"
#include "Mahjong/Tile.hpp"

#include <cstdint>
#include <vector>

namespace Mahjong {
    enum class AgariForm : std::uint8_t { Regular, Chiitoitsu, Kokushi };

    enum class BlockKind : std::uint8_t { Sequence, Triplet };

    //! 面子1つ。副露から来た物は fromMeld が true
    struct Block {
        BlockKind kind     = BlockKind::Sequence;
        TileType  first    = 0;        // 順子は一番小さい牌、刻子はその牌
        bool      open     = false;    // 明順・明刻・明槓（ロンで完成したシャンポンの刻子は待ちの選び方で決まる）
        bool      kan      = false;
        bool      fromMeld = false;

        bool Contains(TileType t) const {
            return kind == BlockKind::Triplet ? t == first : (t >= first && t <= first + 2);
        }
    };

    //! 和了形の分解1通り
    struct AgariShape {
        AgariForm          form = AgariForm::Regular;
        TileType           pair = kInvalidType;    // 一般形の雀頭
        std::vector<Block> blocks;                 // 一般形の4面子（副露を含む）
    };

    //! 門前の牌（和了牌を含む）と副露から、和了形の分解を全て挙げる。和了形でなければ空
    std::vector<AgariShape> DecomposeAgari(const TileCounts& concealed, const std::vector<Meld>& melds);

    enum class WaitKind : std::uint8_t { Ryanmen, Kanchan, Penchan, Shanpon, Tanki };

    //! 1つの分解で、和了牌をどの面子（または雀頭）が受けたかの選び方
    struct WaitChoice {
        WaitKind kind       = WaitKind::Tanki;
        int      blockIndex = -1;    // 雀頭なら -1
    };

    //! その分解で、和了牌を受けられる選び方を全て挙げる（副露の面子は選ばない）
    std::vector<WaitChoice> EnumerateWaits(const AgariShape& shape, TileType winTile);
}    // namespace Mahjong
