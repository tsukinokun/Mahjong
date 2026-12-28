//-------------------------------------------------------------
//! @file    Wall.hpp
//! @brief   山（ツモ山と王牌）
//!
//! 並びは種（seed）だけで決まる。同じ種なら同じ並び（リプレイ・オンライン同期に使う）。
//! 王牌は並びの末尾 14 枚: [0..3] 嶺上牌、[4,6,8,10,12] ドラ表示牌、[5,7,9,11,13] 裏ドラ表示牌。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/RuleConfig.hpp"
#include "Mahjong/Tile.hpp"

#include <cstdint>
#include <vector>

namespace Mahjong {
    class Wall {
    public:
        static constexpr int kDeadWallSize = 14;
        static constexpr int kMaxKans      = 4;

        Wall(const RuleConfig& rules, std::uint64_t seed);
        //! 並びを直接指定する（テスト・リプレイ用）
        explicit Wall(std::vector<Tile> tiles, int initialDora = 1);

        //! ツモ山の残り枚数
        int  LiveRemaining() const { return m_liveEnd - m_next; }
        //! ツモ山から1枚引く。残りが無ければ無効な牌
        Tile Draw();
        //! カンか北抜きの後の1枚を引く（ツモ山の最後が1枚減る）。もう引けなければ無効な牌
        Tile DrawRinshan(bool kan = true);
        //! カンの後に新しいドラ表示牌をめくる
        void RevealNextDora();

        int  KanCount() const { return m_kans; }
        bool CanKan() const { return m_kans < kMaxKans && LiveRemaining() > 0; }
        //! 北を抜けるか（抜いた後に引く牌があるか）
        bool CanKita() const { return LiveRemaining() > 0; }

        std::vector<Tile> DoraIndicators() const;
        std::vector<Tile> UraIndicators() const;

        //! 山の並び全体（表示用）。先頭からツモ順、末尾 14 枚が王牌
        const std::vector<Tile>& AllTiles() const { return m_tiles; }
        //! 次にツモる位置（AllTiles の添字）
        int NextDrawIndex() const { return m_next; }

    private:
        int DeadWallStart() const { return static_cast<int>(m_tiles.size()) - kDeadWallSize; }

        std::vector<Tile> m_tiles;
        int               m_next          = 0;
        int               m_liveEnd       = 0;    // ツモ山の終わり（この添字は含まない）
        int               m_rinshanDrawn  = 0;    // カンと北抜きの後に引いた枚数
        int               m_kans          = 0;
        int               m_doraRevealed  = 1;
    };
}    // namespace Mahjong
