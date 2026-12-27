//-------------------------------------------------------------
//! @file    Adviser.cpp
//! @brief   人への助言の実装
//-------------------------------------------------------------
#include "AI/Adviser.hpp"

#include "Mahjong/Shanten.hpp"

#include <algorithm>

namespace Mahjong::AI {
    namespace {
        constexpr float kAdviserAggression = 0.5f;    // 押し引きは真ん中（危ない相手がいたら、テンパイのときだけ押す）

        //! その牌を切った後の待ちに、自分の捨てた種類があるか
        bool FuritenAfter(const PlayerState& player, TileType discard) {
            TileCounts counts = player.hand.ConcealedCounts();
            --counts[discard];
            const auto waits = WaitingTypes(counts, player.hand.MeldCount());
            return std::any_of(waits.begin(), waits.end(), [&](TileType t) { return t == discard || player.discardedTypes[t] > 0; });
        }
    }    // namespace

    TileSafety SafetyOf(const Round& round, int seat, TileType type) {
        const int danger = DangerOf(round, seat, type, true);
        return danger == 0 ? TileSafety::Safe : danger < kRiskyDanger ? TileSafety::Unclear : TileSafety::Risky;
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
        const std::vector<DiscardOption> options = EvaluateDiscards(round, seat, legal, true);
        if(options.size() < 2) {
            return std::nullopt;
        }
        const PlayerState& player = round.Player(seat);
        bool               fold   = ShouldFold(round, seat, BestShanten(options), kAdviserAggression);
        if(!fold) {
            // テンパイでも、ロンできないか待ちが残っていないなら、当たりそうな牌を切ってまでは押さない
            const DiscardOption& push = *PickDiscard(options, false);
            fold = push.shanten == 0 && push.danger >= kRiskyDanger && (push.ukeire == 0 || FuritenAfter(player, push.action.tile.type));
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
        advice.furiten = FuritenAfter(player, chosen.action.tile.type);
        if(advice.left > 0 && !advice.furiten) {
            for(const Action& a : legal) {
                if(a.type == ActionType::Riichi && a.tile == chosen.action.tile) {
                    advice.kind   = AdviceKind::Riichi;
                    advice.action = a;
                }
            }
        }
        return advice;
    }
}    // namespace Mahjong::AI
