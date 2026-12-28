//-------------------------------------------------------------
//! @file    Wall.cpp
//! @brief   山の実装
//-------------------------------------------------------------
#include "Mahjong/Wall.hpp"

#include <Tsukino/Core/Math/Random.hpp>

namespace Mahjong {
    Wall::Wall(const RuleConfig& rules, std::uint64_t seed) {
        m_tiles.reserve(kTileTypeCount * kCopiesPerType);
        for(int type = 0; type < kTileTypeCount; ++type) {
            const TileType t = static_cast<TileType>(type);
            // 三人打ちは萬子 2〜8 を使わない
            if(rules.playerCount == 3 && SuitOf(t) == Suit::Man && !IsTerminal(t)) {
                continue;
            }
            for(int copy = 0; copy < kCopiesPerType; ++copy) {
                const bool red = IsFive(t) && copy < rules.redFivesPerSuit;
                m_tiles.push_back(MakeTile(static_cast<std::uint8_t>(type * kCopiesPerType + copy), red));
            }
        }
        Tsukino::Core::Math::Random random(seed);
        random.Shuffle(m_tiles);
        m_liveEnd      = DeadWallStart();
        m_doraRevealed = rules.initialDora;
    }

    Wall::Wall(std::vector<Tile> tiles, int initialDora)
        : m_tiles(std::move(tiles))
        , m_doraRevealed(initialDora) {
        m_liveEnd = DeadWallStart();
    }

    Tile Wall::Draw() {
        if(LiveRemaining() <= 0) {
            return Tile{};
        }
        return m_tiles[m_next++];
    }

    Tile Wall::DrawRinshan(bool kan) {
        if(kan ? !CanKan() : !CanKita()) {
            return Tile{};
        }
        // 嶺上牌は4枚。北抜きで足りなくなったら、ツモ山の最後から王牌へ回った牌を、回った順に引く
        const int  index = m_rinshanDrawn < kMaxKans ? DeadWallStart() + m_rinshanDrawn : DeadWallStart() - 1 - (m_rinshanDrawn - kMaxKans);
        const Tile tile  = m_tiles[index];
        ++m_rinshanDrawn;
        m_kans += kan ? 1 : 0;
        --m_liveEnd;    // 王牌を14枚に保つため、ツモ山の最後の1枚が王牌へ回る
        return tile;
    }

    void Wall::RevealNextDora() {
        if(m_doraRevealed < 1 + kMaxKans) {
            ++m_doraRevealed;
        }
    }

    std::vector<Tile> Wall::DoraIndicators() const {
        std::vector<Tile> result;
        for(int i = 0; i < m_doraRevealed; ++i) {
            result.push_back(m_tiles[DeadWallStart() + 4 + i * 2]);
        }
        return result;
    }

    std::vector<Tile> Wall::UraIndicators() const {
        std::vector<Tile> result;
        for(int i = 0; i < m_doraRevealed; ++i) {
            result.push_back(m_tiles[DeadWallStart() + 5 + i * 2]);
        }
        return result;
    }
}    // namespace Mahjong
