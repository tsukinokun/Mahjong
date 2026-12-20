//-------------------------------------------------------------
//! @file    Shanten.cpp
//! @brief   向聴数の計算
//!
//! 一般形は、面子・塔子（搭子と対子）・雀頭の取り方を全て試す深さ優先探索。
//! 向聴数 = 8 - 2*面子 - 塔子 - 雀頭（面子+塔子は4まで数える）
//-------------------------------------------------------------
#include "Mahjong/Shanten.hpp"

#include <algorithm>

namespace Mahjong {
    namespace {
        constexpr int kNotApplicable = 99;

        struct RegularSearch {
            TileCounts c{};
            int        best = 8;

            void Run(int i, int mentsu, int taatsu, int pair) {
                while(i < kTileTypeCount && c[i] == 0) {
                    ++i;
                }
                if(i >= kTileTypeCount) {
                    int t = taatsu;
                    if(mentsu + t > 4) {
                        t = 4 - mentsu;
                    }
                    best = std::min(best, 8 - 2 * mentsu - t - pair);
                    return;
                }
                const TileType t      = static_cast<TileType>(i);
                const bool     suited = IsSuited(t);
                const int      n      = suited ? NumberOf(t) : 0;

                if(c[i] >= 3) {
                    c[i] -= 3;
                    Run(i, mentsu + 1, taatsu, pair);
                    c[i] += 3;
                }
                if(suited && n <= 7 && c[i + 1] > 0 && c[i + 2] > 0) {
                    --c[i], --c[i + 1], --c[i + 2];
                    Run(i, mentsu + 1, taatsu, pair);
                    ++c[i], ++c[i + 1], ++c[i + 2];
                }
                if(c[i] >= 2) {
                    c[i] -= 2;
                    if(pair == 0) {
                        Run(i, mentsu, taatsu, 1);
                    }
                    Run(i, mentsu, taatsu + 1, pair);
                    c[i] += 2;
                }
                if(suited && n <= 8 && c[i + 1] > 0) {
                    --c[i], --c[i + 1];
                    Run(i, mentsu, taatsu + 1, pair);
                    ++c[i], ++c[i + 1];
                }
                if(suited && n <= 7 && c[i + 2] > 0) {
                    --c[i], --c[i + 2];
                    Run(i, mentsu, taatsu + 1, pair);
                    ++c[i], ++c[i + 2];
                }
                // 孤立牌として使わない
                --c[i];
                Run(i, mentsu, taatsu, pair);
                ++c[i];
            }
        };
    }    // namespace

    int RegularShanten(const TileCounts& counts, int meldCount) {
        RegularSearch search;
        search.c    = counts;
        search.best = 8 - 2 * meldCount;
        search.Run(0, meldCount, 0, 0);
        return search.best;
    }

    int ChiitoitsuShanten(const TileCounts& counts, int meldCount) {
        if(meldCount > 0) {
            return kNotApplicable;
        }
        int pairs = 0, kinds = 0;
        for(std::uint8_t n : counts) {
            pairs += n >= 2 ? 1 : 0;
            kinds += n >= 1 ? 1 : 0;
        }
        return 6 - pairs + std::max(0, 7 - kinds);
    }

    int KokushiShanten(const TileCounts& counts, int meldCount) {
        if(meldCount > 0) {
            return kNotApplicable;
        }
        int  kinds   = 0;
        bool hasPair = false;
        for(int i = 0; i < kTileTypeCount; ++i) {
            if(IsYaochu(static_cast<TileType>(i)) && counts[i] > 0) {
                ++kinds;
                hasPair = hasPair || counts[i] >= 2;
            }
        }
        return 13 - kinds - (hasPair ? 1 : 0);
    }

    int Shanten(const TileCounts& counts, int meldCount) {
        return std::min({RegularShanten(counts, meldCount), ChiitoitsuShanten(counts, meldCount), KokushiShanten(counts, meldCount)});
    }

    std::vector<TileType> WaitingTypes(const TileCounts& counts, int meldCount) {
        std::vector<TileType> waits;
        TileCounts            c = counts;
        for(int i = 0; i < kTileTypeCount; ++i) {
            if(c[i] >= kCopiesPerType) {
                continue;
            }
            ++c[i];
            if(Shanten(c, meldCount) == -1) {
                waits.push_back(static_cast<TileType>(i));
            }
            --c[i];
        }
        return waits;
    }

    Ukeire CalcUkeire(const TileCounts& counts, int meldCount, const TileCounts& visible) {
        Ukeire     result;
        const int  current = Shanten(counts, meldCount);
        TileCounts c       = counts;
        for(int i = 0; i < kTileTypeCount; ++i) {
            const int remaining = kCopiesPerType - visible[i];
            if(remaining <= 0) {
                continue;
            }
            ++c[i];
            if(Shanten(c, meldCount) < current) {
                result.types.push_back(static_cast<TileType>(i));
                result.count += remaining;
            }
            --c[i];
        }
        return result;
    }
}    // namespace Mahjong
