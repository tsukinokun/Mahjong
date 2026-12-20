//-------------------------------------------------------------
//! @file    Yaku.cpp
//! @brief   役の判定
//-------------------------------------------------------------
#include "Mahjong/Yaku.hpp"

#include <array>

namespace Mahjong {
    const char* YakuName(Yaku yaku) {
        static constexpr std::array<const char*, static_cast<int>(Yaku::Count)> kNames = {
            "立直", "一発", "門前清自摸和", "平和", "断幺九", "一盃口",
            "役牌 白", "役牌 發", "役牌 中", "自風牌", "場風牌",
            "海底摸月", "河底撈魚", "嶺上開花", "槍槓",
            "ダブル立直", "三色同順", "一気通貫", "混全帯幺九", "七対子", "対々和", "三暗刻",
            "三色同刻", "三槓子", "小三元", "混老頭",
            "二盃口", "混一色", "純全帯幺九", "清一色",
            "国士無双", "四暗刻", "大三元", "字一色", "緑一色", "清老頭",
            "小四喜", "大四喜", "九蓮宝燈", "四槓子", "天和", "地和",
        };
        return kNames[static_cast<int>(yaku)];
    }

    namespace {
        struct Collector {
            YakuResult result;
            void Add(Yaku yaku, int han) {
                result.list.push_back(YakuEntry{yaku, han});
                result.han += han;
            }
            void AddYakuman(Yaku yaku, int multiple = 1) {
                result.list.push_back(YakuEntry{yaku, 13 * multiple});
                result.yakuman += multiple;
            }
        };

        //! 副露を含む全ての牌の種類の数
        TileCounts AllCounts(const Hand& hand) {
            TileCounts counts = hand.ConcealedCounts();
            for(const Meld& meld : hand.melds) {
                for(const Tile& tile : meld.tiles) {
                    ++counts[tile.type];
                }
            }
            return counts;
        }

        bool AllMatch(const TileCounts& counts, bool (*predicate)(TileType)) {
            for(int i = 0; i < kTileTypeCount; ++i) {
                if(counts[i] > 0 && !predicate(static_cast<TileType>(i))) {
                    return false;
                }
            }
            return true;
        }

        bool IsGreen(TileType t) {
            return t == Types::Green || (SuitOf(t) == Suit::Sou && (NumberOf(t) == 2 || NumberOf(t) == 3 || NumberOf(t) == 4 ||
                                                                    NumberOf(t) == 6 || NumberOf(t) == 8));
        }

        //! 混一色・清一色。0 = どちらでもない、1 = 混一色、2 = 清一色
        int FlushKind(const TileCounts& counts) {
            int  suitMask  = 0;
            bool hasHonors = false;
            for(int i = 0; i < kTileTypeCount; ++i) {
                if(counts[i] == 0) {
                    continue;
                }
                const TileType t = static_cast<TileType>(i);
                if(IsHonor(t)) {
                    hasHonors = true;
                } else {
                    suitMask |= 1 << static_cast<int>(SuitOf(t));
                }
            }
            if(suitMask != 1 && suitMask != 2 && suitMask != 4) {
                return 0;
            }
            return hasHonors ? 1 : 2;
        }

        //! 状況だけで決まる役（リーチ・ツモ・海底など）
        void AddSituationYaku(Collector& out, const WinContext& ctx, bool menzen) {
            if(ctx.doubleRiichi) {
                out.Add(Yaku::DoubleRiichi, 2);
            } else if(ctx.riichi) {
                out.Add(Yaku::Riichi, 1);
            }
            if(ctx.ippatsu && (ctx.riichi || ctx.doubleRiichi)) {
                out.Add(Yaku::Ippatsu, 1);
            }
            if(ctx.tsumo && menzen) {
                out.Add(Yaku::MenzenTsumo, 1);
            }
            if(ctx.lastTile && !ctx.rinshan) {
                out.Add(ctx.tsumo ? Yaku::Haitei : Yaku::Houtei, 1);
            }
            if(ctx.rinshan) {
                out.Add(Yaku::Rinshan, 1);
            }
            if(ctx.chankan) {
                out.Add(Yaku::Chankan, 1);
            }
        }

        void AddTenhouChiihou(Collector& out, const WinContext& ctx) {
            if(ctx.tenhou) {
                out.AddYakuman(Yaku::Tenhou);
            }
            if(ctx.chiihou) {
                out.AddYakuman(Yaku::Chiihou);
            }
        }

        YakuResult DetectKokushi(const Hand& hand, TileType winTile, const WinContext& ctx, const RuleConfig& rules) {
            Collector  out;
            TileCounts before = hand.ConcealedCounts();
            --before[winTile];
            // 13面待ち: 和了牌を除いた13枚が全て違う么九牌
            const bool thirteenWait = before[winTile] == 1;
            out.AddYakuman(Yaku::Kokushi, rules.doubleYakuman && thirteenWait ? 2 : 1);
            AddTenhouChiihou(out, ctx);
            return out.result;
        }

        YakuResult DetectChiitoitsu(const Hand& hand, const WinContext& ctx, const RuleConfig& rules) {
            Collector        out;
            const TileCounts counts = AllCounts(hand);
            AddTenhouChiihou(out, ctx);
            if(AllMatch(counts, IsHonor)) {
                out.AddYakuman(Yaku::Tsuuiisou);
            }
            if(out.result.yakuman > 0) {
                return out.result;
            }
            out.Add(Yaku::Chiitoitsu, 2);
            AddSituationYaku(out, ctx, true);
            if(AllMatch(counts, [](TileType t) { return !IsYaochu(t); })) {
                out.Add(Yaku::Tanyao, 1);
            }
            if(AllMatch(counts, IsYaochu)) {
                out.Add(Yaku::Honroutou, 2);
            }
            const int flush = FlushKind(counts);
            if(flush == 1) {
                out.Add(Yaku::Honitsu, 3);
            } else if(flush == 2) {
                out.Add(Yaku::Chinitsu, 6);
            }
            (void)rules;
            return out.result;
        }
    }    // namespace

    YakuResult DetectYaku(const AgariShape& shape, const WaitChoice& wait, const Hand& hand, TileType winTile,
                          const WinContext& ctx, const RuleConfig& rules) {
        if(shape.form == AgariForm::Kokushi) {
            return DetectKokushi(hand, winTile, ctx, rules);
        }
        if(shape.form == AgariForm::Chiitoitsu) {
            return DetectChiitoitsu(hand, ctx, rules);
        }

        Collector        out;
        const bool       menzen   = hand.IsClosed();
        const TileCounts counts   = AllCounts(hand);
        const TileType   seatType = WindType(ctx.seatWind);
        const TileType   roundTyp = WindType(ctx.roundWind);

        // 面子の集計
        int sequences = 0, triplets = 0, concealedTriplets = 0, kans = 0;
        int dragonTriplets = 0, windTriplets = 0;
        for(int i = 0; i < static_cast<int>(shape.blocks.size()); ++i) {
            const Block& b = shape.blocks[i];
            kans += b.kan ? 1 : 0;
            if(b.kind == BlockKind::Sequence) {
                ++sequences;
                continue;
            }
            ++triplets;
            // ロンで完成したシャンポンの刻子は明刻扱い
            const bool ronCompleted = !ctx.tsumo && wait.kind == WaitKind::Shanpon && wait.blockIndex == i;
            if(!b.open && !ronCompleted) {
                ++concealedTriplets;
            }
            dragonTriplets += IsDragon(b.first) ? 1 : 0;
            windTriplets += IsWind(b.first) ? 1 : 0;
        }

        // ---- 役満 ----
        AddTenhouChiihou(out, ctx);
        if(concealedTriplets == 4) {
            out.AddYakuman(Yaku::Suuankou, rules.doubleYakuman && wait.kind == WaitKind::Tanki ? 2 : 1);
        }
        if(dragonTriplets == 3) {
            out.AddYakuman(Yaku::Daisangen);
        }
        if(AllMatch(counts, IsHonor)) {
            out.AddYakuman(Yaku::Tsuuiisou);
        }
        if(AllMatch(counts, IsGreen)) {
            out.AddYakuman(Yaku::Ryuuiisou);
        }
        if(AllMatch(counts, IsTerminal)) {
            out.AddYakuman(Yaku::Chinroutou);
        }
        if(windTriplets == 4) {
            out.AddYakuman(Yaku::Daisuushii, rules.doubleYakuman ? 2 : 1);
        } else if(windTriplets == 3 && IsWind(shape.pair)) {
            out.AddYakuman(Yaku::Shousuushii);
        }
        if(kans == 4) {
            out.AddYakuman(Yaku::Suukantsu);
        }
        if(hand.melds.empty() && FlushKind(counts) == 2) {
            // 九蓮宝燈: 1112345678999 + 同じ色の1枚
            const int  base    = static_cast<int>(SuitOf(shape.pair)) * 9;
            bool       chuuren = true;
            for(int n = 0; n < 9 && chuuren; ++n) {
                const int need = (n == 0 || n == 8) ? 3 : 1;
                chuuren        = counts[base + n] >= need;
            }
            if(chuuren) {
                // 純正: 和了牌を除いた13枚がちょうど 1112345678999（9面待ち）
                TileCounts before = counts;
                --before[winTile];
                bool pure = true;
                for(int n = 0; n < 9 && pure; ++n) {
                    pure = before[base + n] == ((n == 0 || n == 8) ? 3 : 1);
                }
                out.AddYakuman(Yaku::Chuuren, rules.doubleYakuman && pure ? 2 : 1);
            }
        }
        if(out.result.yakuman > 0) {
            return out.result;
        }

        // ---- 通常の役 ----
        AddSituationYaku(out, ctx, menzen);

        const bool pairIsYakuhai = IsDragon(shape.pair) || shape.pair == seatType || shape.pair == roundTyp;
        if(menzen && hand.melds.empty() && sequences == 4 && !pairIsYakuhai && wait.kind == WaitKind::Ryanmen) {
            out.Add(Yaku::Pinfu, 1);
        }
        if((menzen || rules.openTanyao) && AllMatch(counts, [](TileType t) { return !IsYaochu(t); })) {
            out.Add(Yaku::Tanyao, 1);
        }
        if(menzen) {
            std::array<int, kTileTypeCount> sameSeq{};
            for(const Block& b : shape.blocks) {
                if(b.kind == BlockKind::Sequence) {
                    ++sameSeq[b.first];
                }
            }
            int peiko = 0;
            for(int n : sameSeq) {
                peiko += n / 2;
            }
            if(peiko >= 2) {
                out.Add(Yaku::Ryanpeikou, 3);
            } else if(peiko == 1) {
                out.Add(Yaku::Iipeikou, 1);
            }
        }
        for(const Block& b : shape.blocks) {
            if(b.kind != BlockKind::Triplet) {
                continue;
            }
            if(b.first == Types::White) out.Add(Yaku::Haku, 1);
            if(b.first == Types::Green) out.Add(Yaku::Hatsu, 1);
            if(b.first == Types::Red) out.Add(Yaku::Chun, 1);
            if(b.first == seatType) out.Add(Yaku::SeatWind, 1);
            if(b.first == roundTyp) out.Add(Yaku::RoundWind, 1);
        }

        // 三色同順・一気通貫・三色同刻
        {
            std::array<bool, kTileTypeCount> hasSeq{}, hasTri{};
            for(const Block& b : shape.blocks) {
                (b.kind == BlockKind::Sequence ? hasSeq : hasTri)[b.first] = true;
            }
            for(int n = 0; n < 9; ++n) {
                if(n < 7 && hasSeq[n] && hasSeq[9 + n] && hasSeq[18 + n]) {
                    out.Add(Yaku::Sanshoku, menzen ? 2 : 1);
                    break;
                }
            }
            for(int n = 0; n < 9; ++n) {
                if(hasTri[n] && hasTri[9 + n] && hasTri[18 + n]) {
                    out.Add(Yaku::SanshokuDoukou, 2);
                    break;
                }
            }
            for(int s = 0; s < 3; ++s) {
                if(hasSeq[s * 9] && hasSeq[s * 9 + 3] && hasSeq[s * 9 + 6]) {
                    out.Add(Yaku::Ittsu, menzen ? 2 : 1);
                    break;
                }
            }
        }

        // 混全帯幺九・純全帯幺九（順子が1つは要る。無ければ混老頭）
        {
            bool allHaveYaochu = IsYaochu(shape.pair);
            for(const Block& b : shape.blocks) {
                if(b.kind == BlockKind::Sequence) {
                    allHaveYaochu = allHaveYaochu && (NumberOf(b.first) == 1 || NumberOf(b.first) == 7);
                } else {
                    allHaveYaochu = allHaveYaochu && IsYaochu(b.first);
                }
            }
            if(allHaveYaochu && sequences > 0) {
                const bool hasHonor = !AllMatch(counts, IsSuited);
                if(hasHonor) {
                    out.Add(Yaku::Chanta, menzen ? 2 : 1);
                } else {
                    out.Add(Yaku::Junchan, menzen ? 3 : 2);
                }
            }
        }

        if(triplets == 4) {
            out.Add(Yaku::Toitoi, 2);
        }
        if(concealedTriplets == 3) {
            out.Add(Yaku::Sanankou, 2);
        }
        if(kans == 3) {
            out.Add(Yaku::Sankantsu, 2);
        }
        if(dragonTriplets == 2 && IsDragon(shape.pair)) {
            out.Add(Yaku::Shousangen, 2);
        }
        if(AllMatch(counts, IsYaochu)) {
            out.Add(Yaku::Honroutou, 2);
        }
        const int flush = FlushKind(counts);
        if(flush == 1) {
            out.Add(Yaku::Honitsu, menzen ? 3 : 2);
        } else if(flush == 2) {
            out.Add(Yaku::Chinitsu, menzen ? 6 : 5);
        }
        return out.result;
    }
}    // namespace Mahjong
