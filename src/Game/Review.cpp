//-------------------------------------------------------------
//! @file    Review.cpp
//! @brief   牌譜のふりかえりの実装
//-------------------------------------------------------------
#include "Game/Review.hpp"

#include <algorithm>

namespace Mahjong::Game {
    namespace {
        constexpr int kCloseLeft = 3;    // 有効牌の差がこの枚数までなら、ほぼ同じ

        bool IsCut(ActionType type) { return type == ActionType::Discard || type == ActionType::Riichi; }

        Verdict JudgeCut(const Round& round, const Action& chosen, const AI::Advice& advice, const AI::DiscardOption& mine) {
            if(chosen.tile.type == advice.action.tile.type && chosen.tile.red == advice.action.tile.red) {
                return chosen.type == advice.action.type ? Verdict::Same : Verdict::Close;    // 同じ牌で、リーチするかだけが違う
            }
            if(mine.danger >= AI::kRiskyDanger && mine.danger > advice.danger) {
                return Verdict::Waste;
            }
            if(advice.kind == AI::AdviceKind::Safe) {
                return Verdict::Close;    // 守る場面で、それほど危なくない牌
            }
            if(mine.shanten > advice.shanten) {
                return Verdict::Waste;
            }
            if(mine.shanten == 0 && advice.limit != AI::WaitLimit::NoWin && AI::CheckWaits(round, chosen.seat, &chosen.tile).limit == AI::WaitLimit::NoWin) {
                return Verdict::Waste;    // あがれないテンパイ
            }
            // 5枚に4枚より少なくなければ、ほぼ同じ
            return mine.ukeire + kCloseLeft >= advice.left || mine.ukeire * 5 >= advice.left * 4 ? Verdict::Close : Verdict::Waste;
        }
    }    // namespace

    std::optional<Judgement> Judge(const Round& round, const Action& chosen) {
        const auto legal = round.LegalActions(chosen.seat);
        const bool reply = std::any_of(legal.begin(), legal.end(), [](const Action& a) { return a.type == ActionType::Pass; });
        const auto advice = reply ? AI::AdviseResponse(round, chosen.seat, legal) : AI::AdviseSelfTurn(round, chosen.seat, legal);
        if(!advice) {
            return std::nullopt;
        }
        Judgement judgement;
        judgement.advice = *advice;
        if(advice->kind == AI::AdviceKind::Win) {
            judgement.verdict = chosen.type == advice->action.type ? Verdict::Same : Verdict::Waste;
            return judgement;
        }
        if(reply) {
            const bool called = chosen.type == ActionType::Pon || chosen.type == ActionType::Chi;
            if(!called && chosen.type != ActionType::Pass) {
                return std::nullopt;    // カンは、助言でも扱わない
            }
            if(advice->kind == AI::AdviceKind::Skip) {
                if(!called) {
                    return std::nullopt;    // 鳴かないのがふつうの場面は、数に入れない
                }
                judgement.verdict = advice->skip == AI::SkipReason::KeepClosed ? Verdict::Close : Verdict::Waste;
                return judgement;
            }
            judgement.verdict = chosen.SameAs(advice->action) ? Verdict::Same : called || advice->shanten > 0 ? Verdict::Close : Verdict::Waste;
            return judgement;
        }
        if(advice->kind == AI::AdviceKind::Kita || chosen.type == ActionType::Kita) {
            judgement.verdict = chosen.type == advice->action.type ? Verdict::Same : Verdict::Close;    // 北は、後からでも抜ける
            return judgement;
        }
        if(!IsCut(chosen.type)) {
            return std::nullopt;
        }
        const auto options = AI::EvaluateDiscards(round, chosen.seat, legal, true);
        const auto mine    = std::find_if(options.begin(), options.end(), [&chosen](const AI::DiscardOption& o) { return o.action.tile == chosen.tile; });
        if(mine == options.end()) {
            return std::nullopt;
        }
        judgement.shanten = mine->shanten;
        judgement.left    = mine->ukeire;
        judgement.danger  = mine->danger;
        judgement.verdict = JudgeCut(round, chosen, *advice, *mine);
        return judgement;
    }

    int Review::Count(Verdict verdict) const {
        return static_cast<int>(std::count_if(entries.begin(), entries.end(), [verdict](const ReviewEntry& e) { return e.judgement.verdict == verdict; }));
    }

    int Review::MatchRate() const {
        const int all = static_cast<int>(entries.size());
        return all == 0 ? 0 : (all - Count(Verdict::Waste)) * 100 / all;
    }

    const ReviewEntry* Review::Find(int position) const {
        const auto it = std::find_if(entries.begin(), entries.end(), [position](const ReviewEntry& e) { return e.position == position; });
        return it == entries.end() ? nullptr : &*it;
    }

    std::optional<Review> MakeReview(const Kifu& kifu) {
        if(!CanReplay(kifu)) {
            return std::nullopt;
        }
        Review     review;
        KifuPlayer player(kifu);
        const auto scores = [&player]() {
            std::array<int, kMaxPlayers> now{};
            for(int seat = 0; seat < player.GetMatch().PlayerCount(); ++seat) {
                now[seat] = player.GetMatch().Score(seat);
            }
            return now;
        };
        review.scores.push_back(scores());
        bool more = true;
        for(int round = 0; more; ++round) {
            review.roundNames.push_back(player.GetMatch().RoundName());
            while(const Action* next = player.Next()) {
                if(next->seat == kifu.humanSeat) {
                    if(const auto judgement = Judge(player.CurrentRound(), *next)) {
                        review.entries.push_back({player.Position(), round, *judgement});
                    }
                }
                if(!player.Step()) {
                    return std::nullopt;
                }
            }
            more = player.NextRound();
            review.scores.push_back(scores());
        }
        return review;
    }
}    // namespace Mahjong::Game
