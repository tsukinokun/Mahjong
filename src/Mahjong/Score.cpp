//-------------------------------------------------------------
//! @file    Score.cpp
//! @brief   符・翻・点数の計算
//-------------------------------------------------------------
#include "Mahjong/Score.hpp"

#include <algorithm>

namespace Mahjong {
    const char* LimitName(LimitKind limit) {
        switch(limit) {
            case LimitKind::Mangan: return "満貫";
            case LimitKind::Haneman: return "跳満";
            case LimitKind::Baiman: return "倍満";
            case LimitKind::Sanbaiman: return "三倍満";
            case LimitKind::KazoeYakuman: return "数え役満";
            case LimitKind::Yakuman: return "役満";
            default: return "";
        }
    }

    int WinResult::Total(bool tsumo, bool dealer, int playerCount) const {
        if(!tsumo) {
            return ronPayment;
        }
        const int others = playerCount - 1;
        if(dealer) {
            return tsumoChildPayment * others;
        }
        return tsumoDealerPayment + tsumoChildPayment * (others - 1);
    }

    int CalcFu(const AgariShape& shape, const WaitChoice& wait, const Hand& hand, const WinContext& ctx, bool pinfu) {
        if(shape.form == AgariForm::Chiitoitsu) {
            return 25;
        }
        if(shape.form == AgariForm::Kokushi) {
            return 30;    // 役満なので点数には効かない
        }
        if(pinfu) {
            return ctx.tsumo ? 20 : 30;
        }
        const bool menzen = hand.IsClosed();
        int        fu     = 20;
        if(menzen && !ctx.tsumo) {
            fu += 10;
        }
        if(ctx.tsumo) {
            fu += 2;
        }
        for(int i = 0; i < static_cast<int>(shape.blocks.size()); ++i) {
            const Block& b = shape.blocks[i];
            if(b.kind != BlockKind::Triplet) {
                continue;
            }
            const bool ronCompleted = !ctx.tsumo && wait.kind == WaitKind::Shanpon && wait.blockIndex == i;
            const bool concealed    = !b.open && !ronCompleted;
            int        value        = IsYaochu(b.first) ? 4 : 2;
            if(concealed) {
                value *= 2;
            }
            if(b.kan) {
                value *= 4;
            }
            fu += value;
        }
        if(IsDragon(shape.pair)) {
            fu += 2;
        }
        if(shape.pair == WindType(ctx.seatWind)) {
            fu += 2;
        }
        if(shape.pair == WindType(ctx.roundWind)) {
            fu += 2;
        }
        if(wait.kind == WaitKind::Kanchan || wait.kind == WaitKind::Penchan || wait.kind == WaitKind::Tanki) {
            fu += 2;
        }
        if(!menzen && fu == 20) {
            fu = 30;    // 喰い平和形
        }
        return (fu + 9) / 10 * 10;
    }

    namespace {
        void SetPayments(WinResult& r, bool dealer) {
            if(dealer) {
                r.ronPayment         = RoundUp100(r.basePoints * 6);
                r.tsumoChildPayment  = RoundUp100(r.basePoints * 2);
                r.tsumoDealerPayment = 0;
            } else {
                r.ronPayment         = RoundUp100(r.basePoints * 4);
                r.tsumoDealerPayment = RoundUp100(r.basePoints * 2);
                r.tsumoChildPayment  = RoundUp100(r.basePoints);
            }
        }

        void SetBasePoints(WinResult& r, const RuleConfig& rules) {
            if(r.yakuman > 0) {
                r.basePoints = 8000 * r.yakuman;
                r.limit      = LimitKind::Yakuman;
                return;
            }
            if(r.han >= 13 && rules.kazoeYakuman) {
                r.basePoints = 8000;
                r.limit      = LimitKind::KazoeYakuman;
            } else if(r.han >= 11) {
                r.basePoints = 6000;
                r.limit      = LimitKind::Sanbaiman;
            } else if(r.han >= 8) {
                r.basePoints = 4000;
                r.limit      = LimitKind::Baiman;
            } else if(r.han >= 6) {
                r.basePoints = 3000;
                r.limit      = LimitKind::Haneman;
            } else {
                r.basePoints = r.fu * (1 << (2 + r.han));
                r.limit      = LimitKind::None;
                if(r.han >= 5 || r.basePoints >= 2000) {
                    r.basePoints = 2000;
                    r.limit      = LimitKind::Mangan;
                }
            }
        }

        int CountDora(const std::vector<Tile>& tiles, const std::vector<TileType>& indicators, int playerCount) {
            int count = 0;
            for(TileType indicator : indicators) {
                const TileType dora = DoraFromIndicator(indicator, playerCount);
                for(const Tile& tile : tiles) {
                    count += tile.type == dora ? 1 : 0;
                }
            }
            return count;
        }

        bool IsBetter(const WinResult& a, const WinResult& b) {
            if(a.valid != b.valid) {
                return a.valid;
            }
            if(a.basePoints != b.basePoints) {
                return a.basePoints > b.basePoints;
            }
            if(a.han != b.han) {
                return a.han > b.han;
            }
            return a.fu > b.fu;
        }
    }    // namespace

    WinResult EvaluateWin(const Hand& hand, const Tile& winTile, const WinContext& ctx, const RuleConfig& rules) {
        WinResult best;
        const std::vector<AgariShape> shapes = DecomposeAgari(hand.ConcealedCounts(), hand.melds);
        if(shapes.empty()) {
            return best;
        }

        // 抜いた北は1枚で1翻。北がドラなら、その分も重なる
        const int         nuki     = static_cast<int>(hand.kita.size());
        std::vector<Tile> allTiles = hand.AllTiles();
        allTiles.insert(allTiles.end(), hand.kita.begin(), hand.kita.end());
        const int dora = CountDora(allTiles, ctx.doraIndicators, ctx.playerCount);
        const int ura  = (ctx.riichi || ctx.doubleRiichi) ? CountDora(allTiles, ctx.uraIndicators, ctx.playerCount) : 0;
        const int aka  = static_cast<int>(std::count_if(allTiles.begin(), allTiles.end(), [](const Tile& t) { return t.red; }));

        bool first = true;
        for(const AgariShape& shape : shapes) {
            for(const WaitChoice& wait : EnumerateWaits(shape, winTile.type)) {
                const YakuResult yaku = DetectYaku(shape, wait, hand, winTile.type, ctx, rules);

                WinResult r;
                r.form    = shape.form;
                r.wait    = wait.kind;
                r.yaku    = yaku.list;
                r.yakuman = yaku.yakuman;
                r.valid   = !yaku.list.empty();
                if(r.yakuman == 0) {
                    const bool pinfu = std::any_of(yaku.list.begin(), yaku.list.end(), [](const YakuEntry& e) { return e.yaku == Yaku::Pinfu; });
                    r.fu   = CalcFu(shape, wait, hand, ctx, pinfu);
                    r.dora = dora;
                    r.aka  = aka;
                    r.ura  = ura;
                    r.nuki = nuki;
                    r.han  = yaku.han + dora + aka + ura + nuki;
                } else {
                    r.han = 13 * yaku.yakuman;
                }
                SetBasePoints(r, rules);
                SetPayments(r, ctx.IsDealer());
                if(first || IsBetter(r, best)) {
                    best  = r;
                    first = false;
                }
            }
        }
        return best;
    }
}    // namespace Mahjong
