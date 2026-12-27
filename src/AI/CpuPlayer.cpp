//-------------------------------------------------------------
//! @file    CpuPlayer.cpp
//! @brief   CPU の思考の実装
//-------------------------------------------------------------
#include "AI/CpuPlayer.hpp"

#include "Mahjong/Shanten.hpp"

#include <algorithm>
#include <limits>

namespace Mahjong::AI {
    std::vector<CpuProfile> DefaultProfiles() {
        return {
            CpuProfile{"ミナト", 0.8f, 0.6f, 0.95f},    // 攻め寄り
            CpuProfile{"シオン", 0.3f, 0.3f, 0.85f},    // 守り寄り
            CpuProfile{"ハル", 0.5f, 0.8f, 0.8f},       // 鳴き寄り
            CpuProfile{"ツムギ", 0.55f, 0.45f, 0.9f},   // 釣り合い型
            CpuProfile{"ルカ", 0.45f, 0.15f, 1.0f},     // 面前寄り（鳴かずにリーチ）
            CpuProfile{"モコ", 0.75f, 0.4f, 0.6f},      // 気まま（降りずに、黙って待つことも多い）
            CpuProfile{"コハク", 0.6f, 0.3f, 0.3f},     // だまし上手（リーチせずに待つ）
            CpuProfile{"リン", 0.25f, 0.1f, 0.9f},      // どっしり（鳴かずに大きく作り、危なければ降りる）
            CpuProfile{"アメ", 0.65f, 0.95f, 0.7f},     // はやあがり（どんどん鳴く）
            CpuProfile{"トゲマル", 0.15f, 0.4f, 1.0f},  // 気が小さい（すぐ降りるが、張れば必ずリーチ）
        };
    }

    namespace {
        const Action* Find(const std::vector<Action>& legal, ActionType type) {
            auto it = std::find_if(legal.begin(), legal.end(), [type](const Action& a) { return a.type == type; });
            return it == legal.end() ? nullptr : &*it;
        }

        bool IsYakuhaiFor(const Round& round, int seat, TileType t) {
            return IsDragon(t) || t == WindType(round.SeatWind(seat)) || t == WindType(round.Setup().roundWind);
        }

        //! 脅威（リーチ者、または3副露以上）の席
        std::vector<int> Threats(const Round& round, int seat) {
            std::vector<int> threats;
            for(int other = 0; other < round.PlayerCount(); ++other) {
                if(other == seat) {
                    continue;
                }
                const PlayerState& p = round.Player(other);
                if(p.riichi || p.hand.MeldCount() >= 3) {
                    threats.push_back(other);
                }
            }
            return threats;
        }

        //! 牌の価値（手に残したい度合い）。有効牌の枚数が同じときの決め手
        int TileValue(const Round& round, int seat, const Tile& tile, const TileCounts& counts) {
            const TileType t     = tile.type;
            int            value = 0;
            if(IsHonor(t)) {
                value = IsYakuhaiFor(round, seat, t) ? (counts[t] >= 2 ? 30 : 8) : (counts[t] >= 2 ? 12 : 0);
            } else if(IsTerminal(t)) {
                value = 5;
            } else if(NumberOf(t) == 2 || NumberOf(t) == 8) {
                value = 8;
            } else {
                value = 10;
            }
            for(const Tile& indicator : round.GetWall().DoraIndicators()) {
                if(DoraFromIndicator(indicator.type, round.PlayerCount()) == t) {
                    value += 25;
                }
            }
            if(tile.red) {
                value += 25;
            }
            return value;
        }

        //! counts から1枚切ったときの最小の向聴数（forbidden の種類は切らない）
        int BestShantenAfterDiscard(const TileCounts& counts, int meldCount, TileType forbidden) {
            int        best = 99;
            TileCounts c    = counts;
            for(int i = 0; i < kTileTypeCount; ++i) {
                if(c[i] == 0 || i == forbidden) {
                    continue;
                }
                --c[i];
                best = std::min(best, Shanten(c, meldCount));
                ++c[i];
            }
            return best;
        }
    }    // namespace

    bool HasThreat(const Round& round, int seat) { return !Threats(round, seat).empty(); }

    int DangerOf(const Round& round, int seat, TileType type, bool countPassed) {
        int              danger  = 0;
        const TileCounts visible = round.VisibleCounts(seat);
        for(int other : Threats(round, seat)) {
            TileCounts river = round.Player(other).discardedTypes;
            if(countPassed) {
                for(int i = 0; i < kTileTypeCount; ++i) {
                    river[i] = static_cast<TileCounts::value_type>(river[i] + round.Player(other).passedTypes[i]);
                }
            }
            int               d     = 0;
            if(river[type] > 0) {
                d = 0;    // 現物
            } else if(IsHonor(type)) {
                d = visible[type] >= 3 ? 1 : visible[type] == 2 ? 2 : 4;
                d += IsYakuhaiFor(round, other, type) ? 1 : 0;
            } else {
                const int  n     = NumberOf(type);
                const bool low   = n - 3 >= 1 && river[type - 3] > 0;
                const bool high  = n + 3 <= 9 && river[type + 3] > 0;
                const bool fullSuji = (n <= 3) ? high : (n >= 7) ? low : (low && high);
                const bool halfSuji = low || high;
                if(IsTerminal(type)) {
                    d = fullSuji ? 2 : 5;
                } else if(n == 2 || n == 8) {
                    d = fullSuji ? 3 : 7;
                } else {
                    d = fullSuji ? 4 : halfSuji ? 6 : 9;
                }
            }
            danger = std::max(danger, d);
        }
        return danger;
    }

    std::vector<DiscardOption> EvaluateDiscards(const Round& round, int seat, const std::vector<Action>& legal, bool countPassed) {
        const PlayerState&         player    = round.Player(seat);
        const TileCounts           counts    = player.hand.ConcealedCounts();
        const int                  meldCount = player.hand.MeldCount();
        std::vector<DiscardOption> options;
        for(const Action& a : legal) {
            if(a.type != ActionType::Discard) {
                continue;
            }
            TileCounts c = counts;
            --c[a.tile.type];
            DiscardOption option;
            option.action  = a;
            option.shanten = Shanten(c, meldCount);
            option.value   = TileValue(round, seat, a.tile, counts);
            option.danger  = DangerOf(round, seat, a.tile.type, countPassed);
            options.push_back(option);
        }
        // 有効牌は、向聴数が最小のものだけ数える
        const int        best    = BestShanten(options);
        const TileCounts visible = round.VisibleCounts(seat);
        for(DiscardOption& option : options) {
            if(option.shanten == best) {
                TileCounts c = counts;
                --c[option.action.tile.type];
                option.ukeire = CalcUkeire(c, meldCount, visible).count;
            }
        }
        return options;
    }

    int BestShanten(const std::vector<DiscardOption>& options) {
        int best = 99;
        for(const DiscardOption& option : options) {
            best = std::min(best, option.shanten);
        }
        return best;
    }

    const DiscardOption* PickDiscard(const std::vector<DiscardOption>& options, bool fold) {
        const DiscardOption* chosen = nullptr;
        if(fold) {
            // 一番安全な牌。同じなら手を崩さない方
            for(const DiscardOption& o : options) {
                if(chosen == nullptr || o.danger < chosen->danger ||
                   (o.danger == chosen->danger && (o.shanten < chosen->shanten || (o.shanten == chosen->shanten && o.value < chosen->value)))) {
                    chosen = &o;
                }
            }
            return chosen;
        }
        // 押すときも、同じ程度の手なら危ない牌は避ける（脅威がいなければ危険度は 0）
        auto score = [](const DiscardOption& o) { return -o.shanten * 100000 + o.ukeire * 100 - o.value - o.danger * 3; };
        for(const DiscardOption& o : options) {
            if(chosen == nullptr || score(o) > score(*chosen)) {
                chosen = &o;
            }
        }
        return chosen;
    }

    bool ShouldFold(const Round& round, int seat, int shanten, float aggression) {
        if(round.Player(seat).riichi || Threats(round, seat).empty()) {
            return false;
        }
        if(shanten <= 0) {
            return aggression < 0.15f;
        }
        if(shanten == 1) {
            return aggression < 0.6f;
        }
        return aggression < 0.95f;
    }

    const Action* PickKita(const Round& round, int seat, const std::vector<Action>& legal, int bestShanten, bool fold) {
        const Action* kita = Find(legal, ActionType::Kita);
        if(kita == nullptr) {
            return nullptr;
        }
        const PlayerState& player = round.Player(seat);
        if(player.riichi) {
            return kita;    // 抜かなければ切るだけ
        }
        if(fold) {
            return nullptr;    // 北はロンされることがある。降りている間は、安全な牌として持っておく
        }
        const TileCounts counts = player.hand.ConcealedCounts();
        const int        melds  = player.hand.MeldCount();
        TileCounts       after  = counts;
        --after[Types::North];
        if(Shanten(after, melds) <= bestShanten) {
            return kita;    // 手は後れない
        }
        // 雀頭になりそうな2枚でも、まだ遠い手なら、ドラと引き直しの方がよい
        return bestShanten >= 2 && counts[Types::North] < 3 && KokushiShanten(counts, melds) > 3 ? kita : nullptr;
    }

    CpuPlayer::CpuPlayer(CpuProfile profile, std::uint64_t seed)
        : m_profile(std::move(profile))
        , m_random(seed) {}

    Action CpuPlayer::Decide(const Round& round, int seat, const std::vector<Action>& legal) {
        if(const Action* win = Find(legal, ActionType::Tsumo)) {
            return *win;
        }
        if(const Action* win = Find(legal, ActionType::Ron)) {
            return *win;
        }
        const bool selfTurn = std::any_of(legal.begin(), legal.end(), [](const Action& a) { return a.type == ActionType::Discard; });
        return selfTurn ? DecideSelfTurn(round, seat, legal) : DecideResponse(round, seat, legal);
    }

    Action CpuPlayer::DecideSelfTurn(const Round& round, int seat, const std::vector<Action>& legal) {
        const PlayerState& player    = round.Player(seat);
        const TileCounts   counts    = player.hand.ConcealedCounts();
        const int          meldCount = player.hand.MeldCount();

        // 九種九牌: 国士が遠ければ流す
        if(const Action* kyuushu = Find(legal, ActionType::KyuushuKyuuhai)) {
            if(KokushiShanten(counts, 0) > 3) {
                return *kyuushu;
            }
        }

        const std::vector<DiscardOption> options     = EvaluateDiscards(round, seat, legal);
        const int                        bestShanten = BestShanten(options);

        // 暗槓・加槓（降りていないとき）
        const bool fold = ShouldFold(round, seat, bestShanten, m_profile.aggression);
        if(const Action* kita = PickKita(round, seat, legal, bestShanten, fold)) {
            return *kita;
        }
        if(!fold) {
            if(const Action* ankan = Find(legal, ActionType::Ankan)) {
                TileCounts after = counts;
                after[ankan->tile.type] = 0;
                if(Shanten(after, meldCount + 1) <= bestShanten) {
                    return *ankan;
                }
            }
            if(const Action* kakan = Find(legal, ActionType::Kakan); kakan && Threats(round, seat).empty() && m_random.NextFloat() < 0.7f) {
                return *kakan;
            }
        }

        const DiscardOption* chosen = PickDiscard(options, fold);
        if(chosen == nullptr) {
            return legal.front();
        }

        // リーチ: 選んだ牌でリーチでき、待ちが残っていれば
        if(!fold && chosen->shanten == 0 && chosen->ukeire > 0 && m_random.NextFloat() < m_profile.riichiTendency) {
            for(const Action& a : legal) {
                if(a.type == ActionType::Riichi && a.tile == chosen->action.tile) {
                    return a;
                }
            }
        }
        return chosen->action;
    }

    bool CallHasYakuPath(const Round& round, int seat, const Action& call) {
        const PlayerState& player = round.Player(seat);
        const RuleConfig&  rules  = round.Rules();

        // 鳴いた後の全ての牌
        Hand after = player.hand;
        for(const Tile& t : call.tiles) {
            after.Remove(t);
        }
        std::vector<Tile> meldTiles = call.tiles;
        meldTiles.push_back(call.tile);

        // 役牌
        if(call.type != ActionType::Chi && IsYakuhaiFor(round, seat, call.tile.type)) {
            return true;
        }
        for(const Meld& m : player.hand.melds) {
            if(m.type != MeldType::Chi && IsYakuhaiFor(round, seat, m.BaseType())) {
                return true;
            }
        }
        const TileCounts concealed = after.ConcealedCounts();
        for(int i = 0; i < kTileTypeCount; ++i) {
            if(concealed[i] >= 3 && IsYakuhaiFor(round, seat, static_cast<TileType>(i))) {
                return true;
            }
        }

        std::vector<Tile> all = after.AllTiles();
        all.insert(all.end(), meldTiles.begin(), meldTiles.end());

        // 断幺九（門前の么九牌は1枚までなら切れる）
        if(rules.openTanyao) {
            bool meldsOk = std::none_of(meldTiles.begin(), meldTiles.end(), [](const Tile& t) { return IsYaochu(t.type); });
            for(const Meld& m : player.hand.melds) {
                for(const Tile& t : m.tiles) {
                    meldsOk = meldsOk && !IsYaochu(t.type);
                }
            }
            const int yaochuInHand = static_cast<int>(std::count_if(after.concealed.begin(), after.concealed.end(), [](const Tile& t) { return IsYaochu(t.type); }));
            if(meldsOk && yaochuInHand <= 1) {
                return true;
            }
        }

        // 染め手（1色＋字牌がほぼ全部）
        for(int s = 0; s < 3; ++s) {
            const Suit suit    = static_cast<Suit>(s);
            const int  matched = static_cast<int>(std::count_if(all.begin(), all.end(), [suit](const Tile& t) { return IsHonor(t.type) || SuitOf(t.type) == suit; }));
            bool       meldsOk = std::all_of(meldTiles.begin(), meldTiles.end(), [suit](const Tile& t) { return IsHonor(t.type) || SuitOf(t.type) == suit; });
            for(const Meld& m : player.hand.melds) {
                meldsOk = meldsOk && (IsHonor(m.BaseType()) || SuitOf(m.BaseType()) == suit);
            }
            if(meldsOk && matched >= static_cast<int>(all.size()) - 2) {
                return true;
            }
        }
        return false;
    }

    std::vector<CallOption> EvaluateCalls(const Round& round, int seat, const std::vector<Action>& legal) {
        const PlayerState&      player = round.Player(seat);
        const TileCounts        counts = player.hand.ConcealedCounts();
        std::vector<CallOption> options;
        for(const Action& a : legal) {
            if(a.type != ActionType::Pon && a.type != ActionType::Chi) {
                continue;    // 大明槓は手が進まないことが多いので考えない
            }
            TileCounts after = counts;
            for(const Tile& t : a.tiles) {
                --after[t.type];
            }
            CallOption option;
            option.action   = a;
            option.shanten  = BestShantenAfterDiscard(after, player.hand.MeldCount() + 1, a.tile.type);
            option.yakuPath = CallHasYakuPath(round, seat, a);
            option.yakuhai  = a.type == ActionType::Pon && IsYakuhaiFor(round, seat, a.tile.type);
            options.push_back(option);
        }
        return options;
    }

    Action CpuPlayer::DecideResponse(const Round& round, int seat, const std::vector<Action>& legal) {
        const Action* pass = Find(legal, ActionType::Pass);
        const Action  passAction = pass ? *pass : legal.front();

        const PlayerState& player    = round.Player(seat);
        const TileCounts   counts    = player.hand.ConcealedCounts();
        const int          meldCount = player.hand.MeldCount();
        const int          current   = Shanten(counts, meldCount);
        if(ShouldFold(round, seat, current, m_profile.aggression)) {
            return passAction;
        }

        const std::vector<CallOption> options   = EvaluateCalls(round, seat, legal);
        const CallOption*             best      = nullptr;
        int                           bestAfter = current;
        for(const CallOption& option : options) {
            if(option.shanten < bestAfter && option.yakuPath) {
                best      = &option;
                bestAfter = option.shanten;
            }
        }
        if(best == nullptr) {
            return passAction;
        }
        // 役牌のポンはほぼ鳴く。それ以外は個性で
        const float chance = best->yakuhai ? std::max(0.8f, m_profile.callTendency) : m_profile.callTendency;
        return m_random.NextFloat() < chance ? best->action : passAction;
    }
}    // namespace Mahjong::AI
