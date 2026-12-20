//-------------------------------------------------------------
//! @file    Agari.cpp
//! @brief   和了形の分解の実装
//-------------------------------------------------------------
#include "Mahjong/Agari.hpp"

#include "Mahjong/Shanten.hpp"

namespace Mahjong {
    namespace {
        //! 雀頭を抜いた残りを面子だけに分ける方法を全て集める
        void SplitBlocks(TileCounts& c, int i, std::vector<Block>& current, std::vector<std::vector<Block>>& out) {
            while(i < kTileTypeCount && c[i] == 0) {
                ++i;
            }
            if(i >= kTileTypeCount) {
                out.push_back(current);
                return;
            }
            const TileType t = static_cast<TileType>(i);
            if(c[i] >= 3) {
                c[i] -= 3;
                current.push_back(Block{BlockKind::Triplet, t});
                SplitBlocks(c, i, current, out);
                current.pop_back();
                c[i] += 3;
            }
            if(IsSuited(t) && NumberOf(t) <= 7 && c[i + 1] > 0 && c[i + 2] > 0) {
                --c[i], --c[i + 1], --c[i + 2];
                current.push_back(Block{BlockKind::Sequence, t});
                SplitBlocks(c, i, current, out);
                current.pop_back();
                ++c[i], ++c[i + 1], ++c[i + 2];
            }
            // どちらにも使えない牌があれば、この分け方は成り立たない
        }

        Block BlockFromMeld(const Meld& meld) {
            Block block;
            block.kind     = meld.IsSequence() ? BlockKind::Sequence : BlockKind::Triplet;
            block.first    = meld.BaseType();
            block.open     = meld.IsOpen();
            block.kan      = meld.IsKan();
            block.fromMeld = true;
            return block;
        }
    }    // namespace

    std::vector<AgariShape> DecomposeAgari(const TileCounts& concealed, const std::vector<Meld>& melds) {
        std::vector<AgariShape> shapes;
        const int               meldCount = static_cast<int>(melds.size());

        if(KokushiShanten(concealed, meldCount) == -1) {
            AgariShape shape;
            shape.form = AgariForm::Kokushi;
            shapes.push_back(shape);
            return shapes;
        }
        if(ChiitoitsuShanten(concealed, meldCount) == -1) {
            AgariShape shape;
            shape.form = AgariForm::Chiitoitsu;
            shapes.push_back(shape);
            // 二盃口などは一般形でも取れるので、下で一般形も探す
        }

        TileCounts c = concealed;
        for(int p = 0; p < kTileTypeCount; ++p) {
            if(c[p] < 2) {
                continue;
            }
            c[p] -= 2;
            std::vector<std::vector<Block>> splits;
            std::vector<Block>              current;
            SplitBlocks(c, 0, current, splits);
            c[p] += 2;
            for(auto& blocks : splits) {
                if(static_cast<int>(blocks.size()) + meldCount != 4) {
                    continue;
                }
                AgariShape shape;
                shape.form = AgariForm::Regular;
                shape.pair = static_cast<TileType>(p);
                for(const Meld& meld : melds) {
                    shape.blocks.push_back(BlockFromMeld(meld));
                }
                shape.blocks.insert(shape.blocks.end(), blocks.begin(), blocks.end());
                shapes.push_back(std::move(shape));
            }
        }
        return shapes;
    }

    std::vector<WaitChoice> EnumerateWaits(const AgariShape& shape, TileType winTile) {
        std::vector<WaitChoice> choices;
        if(shape.form != AgariForm::Regular) {
            choices.push_back(WaitChoice{WaitKind::Tanki, -1});
            return choices;
        }
        if(shape.pair == winTile) {
            choices.push_back(WaitChoice{WaitKind::Tanki, -1});
        }
        for(int i = 0; i < static_cast<int>(shape.blocks.size()); ++i) {
            const Block& block = shape.blocks[i];
            if(block.fromMeld || !block.Contains(winTile)) {
                continue;
            }
            if(block.kind == BlockKind::Triplet) {
                choices.push_back(WaitChoice{WaitKind::Shanpon, i});
                continue;
            }
            const int offset = winTile - block.first;
            const int number = NumberOf(block.first);
            WaitKind  kind;
            if(offset == 1) {
                kind = WaitKind::Kanchan;
            } else if(offset == 0) {
                kind = number == 7 ? WaitKind::Penchan : WaitKind::Ryanmen;    // 89 で 7 待ち
            } else {
                kind = number == 1 ? WaitKind::Penchan : WaitKind::Ryanmen;    // 12 で 3 待ち
            }
            choices.push_back(WaitChoice{kind, i});
        }
        return choices;
    }
}    // namespace Mahjong
