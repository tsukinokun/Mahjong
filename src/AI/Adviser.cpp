//-------------------------------------------------------------
//! @file    Adviser.cpp
//! @brief   人への助言の実装
//-------------------------------------------------------------
#include "AI/Adviser.hpp"

#include "Mahjong/Score.hpp"
#include "Mahjong/Shanten.hpp"

#include <algorithm>

namespace Mahjong::AI {
    namespace {
        constexpr float kAdviserAggression = 0.5f;    // 押し引きは真ん中（危ない相手がいたら、テンパイのときだけ押す）

        //! 待ちに制限があり、危ない牌を切ってまで押す価値が無いか
        bool IsWeakWait(const WaitCheck& waits) { return waits.limit == WaitLimit::Furiten || waits.limit == WaitLimit::NoWin; }
    }    // namespace

    TileSafety SafetyOf(const Round& round, int seat, TileType type) {
        const int danger = DangerOf(round, seat, type, true);
        return danger == 0 ? TileSafety::Safe : danger < kRiskyDanger ? TileSafety::Unclear : TileSafety::Risky;
    }

    WaitCheck CheckWaits(const Round& round, int seat, const Tile* discard) {
        WaitCheck          check;
        const PlayerState& player = round.Player(seat);
        Hand               hand   = player.hand;
        if(discard != nullptr && !hand.Remove(*discard)) {
            return check;
        }
        if(hand.concealed.size() % 3 != 1) {
            return check;
        }
        const TileCounts visible = round.VisibleCounts(seat);
        WinContext       context;
        context.seatWind     = round.SeatWind(seat);
        context.roundWind    = round.Setup().roundWind;
        context.riichi       = player.riichi;
        context.doubleRiichi = player.doubleRiichi;
        context.playerCount  = round.PlayerCount();
        // 見逃しのフリテンは、自分が切ると消える（リーチ後の見逃しは消えない）
        bool furiten = player.riichiFuriten || (discard == nullptr && player.tempFuriten);
        bool anyRon = false, allRon = true, anyTsumo = false;
        for(TileType type : WaitingTypes(hand.ConcealedCounts(), hand.MeldCount())) {
            Tile tile;
            tile.type = type;
            Hand complete = hand;
            complete.concealed.push_back(tile);
            context.tsumo    = false;
            const bool ron   = EvaluateWin(complete, tile, context, round.Rules()).valid;
            context.tsumo    = true;
            const bool tsumo = EvaluateWin(complete, tile, context, round.Rules()).valid;
            check.types.push_back(type);
            check.left.push_back(std::max(0, kCopiesPerType - static_cast<int>(visible[type])));
            check.yaku.push_back(ron);
            anyRon   = anyRon || ron;
            allRon   = allRon && ron;
            anyTsumo = anyTsumo || tsumo;
            furiten  = furiten || player.discardedTypes[type] > 0 || (discard != nullptr && discard->type == type);
        }
        if(check.types.empty()) {
            return check;
        }
        check.limit = !anyTsumo ? WaitLimit::NoWin
                      : furiten ? WaitLimit::Furiten
                      : allRon  ? WaitLimit::None
                      : anyRon  ? WaitLimit::Part
                                : WaitLimit::TsumoOnly;
        return check;
    }

    std::optional<Advice> AdviseSelfTurn(const Round& round, int seat, const std::vector<Action>& legal) {
        Advice advice;
        for(const Action& a : legal) {
            if(a.type == ActionType::Tsumo) {
                advice.kind   = AdviceKind::Win;
                advice.action = a;
                return advice;
            }
        }
        std::vector<DiscardOption> options = EvaluateDiscards(round, seat, legal, true);
        const int                  best    = BestShanten(options);
        if(const Action* kita = PickKita(round, seat, legal, best, ShouldFold(round, seat, best, kAdviserAggression))) {
            advice.kind   = AdviceKind::Kita;
            advice.action = *kita;
            return advice;
        }
        if(options.size() < 2) {
            return std::nullopt;
        }
        // 和了できるテンパイがほかにあれば、役の無いテンパイはすすめない
        if(BestShanten(options) == 0) {
            auto hopeless = [&](const DiscardOption& o) { return o.shanten == 0 && CheckWaits(round, seat, &o.action.tile).limit == WaitLimit::NoWin; };
            if(std::any_of(options.begin(), options.end(), [&](const DiscardOption& o) { return o.shanten == 0 && !hopeless(o); })) {
                std::erase_if(options, hopeless);
            }
        }
        bool               fold   = ShouldFold(round, seat, BestShanten(options), kAdviserAggression);
        if(!fold) {
            // テンパイでも、ロンできないか待ちが残っていないなら、当たりそうな牌を切ってまでは押さない
            const DiscardOption& push = *PickDiscard(options, false);
            fold = push.shanten == 0 && push.danger >= kRiskyDanger && (push.ukeire == 0 || IsWeakWait(CheckWaits(round, seat, &push.action.tile)));
        }
        const DiscardOption& chosen = *PickDiscard(options, fold);
        advice.action  = chosen.action;
        advice.shanten = chosen.shanten;
        advice.left    = chosen.ukeire;
        advice.danger  = chosen.danger;
        if(fold) {
            advice.kind = AdviceKind::Safe;
            return advice;
        }
        if(chosen.shanten > 0) {
            advice.kind = AdviceKind::Step;
            return advice;
        }
        advice.kind    = AdviceKind::Tenpai;
        advice.limit   = CheckWaits(round, seat, &chosen.action.tile).limit;
        if(advice.left > 0 && advice.limit != WaitLimit::Furiten) {
            for(const Action& a : legal) {
                if(a.type == ActionType::Riichi && a.tile == chosen.action.tile) {
                    advice.kind   = AdviceKind::Riichi;
                    advice.action = a;
                }
            }
        }
        return advice;
    }

    std::optional<Advice> AdviseResponse(const Round& round, int seat, const std::vector<Action>& legal) {
        Advice        advice;
        const Action* pass = nullptr;
        for(const Action& a : legal) {
            if(a.type == ActionType::Ron) {
                advice.kind   = AdviceKind::Win;
                advice.action = a;
                return advice;
            }
            pass = a.type == ActionType::Pass ? &a : pass;
        }
        const std::vector<CallOption> options = EvaluateCalls(round, seat, legal);
        if(pass == nullptr || options.empty()) {
            return std::nullopt;
        }
        const Hand& hand    = round.Player(seat).hand;
        const int   current = Shanten(hand.ConcealedCounts(), hand.MeldCount());
        advice.kind         = AdviceKind::Skip;
        advice.action       = *pass;
        advice.shanten      = current;
        if(ShouldFold(round, seat, current, kAdviserAggression)) {
            advice.skip = SkipReason::Danger;
            return advice;
        }
        const CallOption* best     = nullptr;
        bool              progress = false;
        for(const CallOption& option : options) {
            progress = progress || option.shanten < current;
            if(option.shanten < current && option.yakuPath && (best == nullptr || option.shanten < best->shanten)) {
                best = &option;
            }
        }
        if(best == nullptr) {
            advice.skip = progress ? SkipReason::NoYaku : SkipReason::NoProgress;
            return advice;
        }
        // 門前なら、役牌かテンパイになるときだけ鳴く（それ以外はリーチをねらう方が分かりやすい）
        if(hand.IsClosed() && !best->yakuhai && best->shanten > 0) {
            advice.skip = SkipReason::KeepClosed;
            return advice;
        }
        advice.kind    = AdviceKind::Call;
        advice.action  = best->action;
        advice.shanten = best->shanten;
        advice.yakuhai = best->yakuhai;
        return advice;
    }
}    // namespace Mahjong::AI
