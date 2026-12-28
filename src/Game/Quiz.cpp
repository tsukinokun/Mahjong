//-------------------------------------------------------------
//! @file    Quiz.cpp
//! @brief   「なに切る？」の問題作りの実装
//-------------------------------------------------------------
#include "Game/Quiz.hpp"

#include "AI/CpuPlayer.hpp"
#include "Mahjong/Match.hpp"
#include "Mahjong/Shanten.hpp"

#include <algorithm>
#include <optional>

namespace Mahjong::Game {
    namespace {
        constexpr int kMaxRounds = 2000;    // 問題が見つからなくても、ここでやめる

        //! 問題にできる手なら作る
        std::optional<QuizQuestion> TryMake(const Round& round, int seat, const std::vector<Action>& legal) {
            const PlayerState& player = round.Player(seat);
            const int          turn   = static_cast<int>(player.river.size()) + 1;
            if(!player.hand.melds.empty() || turn > 10 || AI::HasThreat(round, seat) || !round.DrawnTile().IsValid() ||
               std::any_of(legal.begin(), legal.end(), [](const Action& a) { return a.type != ActionType::Discard; })) {
                return std::nullopt;
            }
            QuizQuestion q;
            q.hand      = player.hand.concealed;
            q.indicator = round.GetWall().DoraIndicators().front();
            q.seatWind  = round.SeatWind(seat);
            q.turn      = turn;
            std::sort(q.hand.begin(), q.hand.end(), [](const Tile& a, const Tile& b) { return a.id < b.id; });
            const auto drawn = std::find(q.hand.begin(), q.hand.end(), round.DrawnTile());
            if(q.hand.size() != 14 || drawn == q.hand.end()) {
                return std::nullopt;
            }
            std::rotate(drawn, drawn + 1, q.hand.end());
            // 遠すぎる手やテンパイの手は、くわしく数える前に外す（14枚の向聴数は、いちばんよい牌を切った後と同じ）
            const int now = Shanten(CountTypes(q.hand), 0);
            if(now < 1 || now > 2) {
                return std::nullopt;
            }
            q.options              = CompareCuts(q.hand, q.indicator);
            const QuizOption& best = q.Best();
            const QuizOption& next = q.options[1];
            // 迷うところがあり、答えがはっきりしているものだけ（赤と赤でない5を選び分ける問題にはしない）
            const bool clear = next.shanten == best.shanten && next.left > 0 && next.left * 4 <= best.left * 3;
            if(!clear || !IsSuited(best.type) ||
               std::any_of(q.hand.begin(), q.hand.end(), [&best](const Tile& t) { return t.type == best.type && t.red; })) {
                return std::nullopt;
            }
            // 対局中の助言と、答えが食いちがわないようにする
            const auto  options = AI::EvaluateDiscards(round, seat, legal, true);
            const auto* picked  = AI::PickDiscard(options, false);
            return picked != nullptr && picked->action.tile.type == best.type ? std::optional<QuizQuestion>(std::move(q)) : std::nullopt;
        }

        //! 東1局を1つ打ち、minTurn 巡目からあとで始めに見つかった問題を返す（どの席の手でもよい）
        std::optional<QuizQuestion> PlayForQuestion(std::uint64_t seed, int minTurn) {
            const RuleConfig           rules;
            Match                      match(rules, seed);
            std::vector<AI::CpuPlayer> cpus;
            const auto                 styles = AI::DefaultProfiles();
            for(int i = 0; i < rules.playerCount; ++i) {
                cpus.emplace_back(styles[static_cast<std::size_t>(i)], seed * 31 + static_cast<std::uint64_t>(i));
            }
            match.StartNextRound();
            Round& round = match.CurrentRound();
            while(!round.IsFinished() && round.GetWall().LiveRemaining() > 30) {
                for(int i : round.PendingSeats()) {
                    const auto legal = round.LegalActions(i);
                    if(legal.empty()) {
                        continue;
                    }
                    if(round.CurrentSeat() == i && round.DrawnTile().IsValid() && static_cast<int>(round.Player(i).river.size()) + 1 >= minTurn) {
                        if(auto question = TryMake(round, i, legal)) {
                            return question;
                        }
                    }
                    round.Submit(cpus[static_cast<std::size_t>(i)].Decide(round, i, legal));
                    if(round.IsFinished()) {
                        break;
                    }
                }
            }
            return std::nullopt;
        }
    }    // namespace

    const QuizOption* QuizQuestion::Find(TileType type) const {
        const auto it = std::find_if(options.begin(), options.end(), [type](const QuizOption& o) { return o.type == type; });
        return it == options.end() ? nullptr : &*it;
    }

    int QuizQuestion::Points(TileType chosen) const {
        const QuizOption* option = Find(chosen);
        if(option == nullptr) {
            return 0;
        }
        return option->type == Best().type ? kQuizBest : option->shanten == Best().shanten ? kQuizClose : 0;
    }

    std::vector<QuizOption> CompareCuts(const std::vector<Tile>& hand, const Tile& indicator) {
        const TileCounts counts  = CountTypes(hand);
        TileCounts       visible = counts;
        if(indicator.IsValid()) {
            ++visible[indicator.type];
        }
        std::vector<QuizOption> options;
        for(int type = 0; type < kTileTypeCount; ++type) {
            if(counts[type] == 0) {
                continue;
            }
            TileCounts after = counts;
            --after[type];
            QuizOption option;
            option.type    = static_cast<TileType>(type);
            option.shanten = Shanten(after, 0);
            options.push_back(option);
        }
        const int best = std::min_element(options.begin(), options.end(), [](const QuizOption& a, const QuizOption& b) { return a.shanten < b.shanten; })->shanten;
        for(QuizOption& option : options) {
            if(option.shanten != best) {
                continue;
            }
            TileCounts after = counts;
            --after[option.type];
            const Ukeire waits = CalcUkeire(after, 0, visible);
            option.left  = waits.count;
            option.types = waits.types;
            std::erase_if(option.types, [&visible](TileType t) { return visible[t] >= kCopiesPerType; });
        }
        std::stable_sort(options.begin(), options.end(), [](const QuizOption& a, const QuizOption& b) { return a.shanten != b.shanten ? a.shanten < b.shanten : a.left > b.left; });
        return options;
    }

    std::optional<QuizQuestion> NextQuestion(std::uint64_t seed, int& cursor) {
        while(cursor < kMaxRounds) {
            const int n = cursor++;
            if(auto question = PlayForQuestion(seed * 100003 + static_cast<std::uint64_t>(n), 2 + n % 5)) {
                return question;
            }
        }
        return std::nullopt;
    }

    std::vector<QuizQuestion> MakeQuiz(std::uint64_t seed, int count) {
        std::vector<QuizQuestion> questions;
        int                       cursor = 0;
        while(static_cast<int>(questions.size()) < count) {
            auto question = NextQuestion(seed, cursor);
            if(!question) {
                break;
            }
            questions.push_back(std::move(*question));
        }
        return questions;
    }
}    // namespace Mahjong::Game
