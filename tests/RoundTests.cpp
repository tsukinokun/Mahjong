//-------------------------------------------------------------
//! @file    RoundTests.cpp
//! @brief   局・半荘の進行のテスト
//-------------------------------------------------------------
#include "Mahjong/Match.hpp"
#include "Mahjong/Shanten.hpp"
#include "TestHelpers.hpp"

#include <Tsukino/Core/Math/Random.hpp>
#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>
#include <array>
#include <cstdio>
#include <numeric>
#include <optional>
#include <string>

using namespace Mahjong;
using namespace TestHelpers;

TEST(Round_Tenhou) {
    Round round(RuleConfig{}, MakeSetup(StackWall({"123m456p789s1122z", "", "", ""}, "2z")));
    round.Start();
    const auto legal = round.LegalActions(0);
    const Action* tsumo = FindAction(legal, ActionType::Tsumo);
    CHECK(tsumo != nullptr);
    if(tsumo == nullptr) {
        return;
    }
    CHECK(round.Submit(*tsumo));
    CHECK(round.IsFinished());
    const RoundResult& r = round.Result();
    CHECK(r.kind == RoundEndKind::Tsumo);
    CHECK(r.wins.size() == 1 && r.wins[0].result.yakuman >= 1);
    CHECK(r.deltas[0] == 48000);
    CHECK(r.deltas[1] == -16000);
    CHECK(r.dealerContinues);
}

TEST(Round_HeadBump) {
    Round round(RuleConfig{}, MakeSetup(StackWall(kTwoWaiting, "1s")));
    round.Start();
    CHECK(round.Submit(Action{ActionType::Discard, 0, round.DrawnTile(), {}}));
    const auto pending = round.PendingSeats();
    CHECK(std::find(pending.begin(), pending.end(), 1) != pending.end());
    CHECK(std::find(pending.begin(), pending.end(), 2) != pending.end());
    for(int seat : {2, 1}) {
        const auto    legal = round.LegalActions(seat);
        const Action* ron   = FindAction(legal, ActionType::Ron);
        CHECK(ron != nullptr);
        if(ron) {
            round.Submit(*ron);
        }
    }
    PassAll(round);
    CHECK(round.IsFinished());
    const RoundResult& r = round.Result();
    CHECK(r.kind == RoundEndKind::Ron);
    CHECK(r.wins.size() == 1 && r.wins[0].seat == 1);
    CHECK(r.deltas[1] == 1300);
    CHECK(r.deltas[0] == -1300);
    CHECK(r.deltas[2] == 0);
}

TEST(Round_PonAndFuriten) {
    Round round(RuleConfig{}, MakeSetup(StackWall(kTwoWaiting, "1s")));
    round.Start();
    round.Submit(Action{ActionType::Discard, 0, round.DrawnTile(), {}});
    const auto    legal1 = round.LegalActions(1);
    const auto    legal2 = round.LegalActions(2);
    const Action* pass   = FindAction(legal1, ActionType::Pass);
    const Action* pon    = FindAction(legal2, ActionType::Pon);
    CHECK(pass != nullptr && pon != nullptr);
    if(!pass || !pon) {
        return;
    }
    round.Submit(*pass);
    round.Submit(*pon);
    PassAll(round);
    CHECK(!round.IsFinished());
    CHECK(round.CurrentSeat() == 2);
    CHECK(round.Player(1).tempFuriten);
    CHECK(round.Player(2).hand.melds.size() == 1);
    const auto legal = round.LegalActions(2);
    CHECK(!legal.empty());
    CHECK(std::all_of(legal.begin(), legal.end(), [](const Action& a) { return a.type == ActionType::Discard && a.tile.type != MakeType(Suit::Sou, 1); }));
    round.Submit(*FindAction(legal, ActionType::Discard));
    PassAll(round);
    CHECK(round.CurrentSeat() == 3);
}

TEST(Round_RiichiDeposit) {
    Round round(RuleConfig{}, MakeSetup(StackWall(kTwoWaiting, "9p3z")));
    round.Start();
    round.Submit(Action{ActionType::Discard, 0, round.DrawnTile(), {}});
    PassAll(round);
    CHECK(round.CurrentSeat() == 1);
    const auto legal = round.LegalActions(1);
    auto it = std::find_if(legal.begin(), legal.end(), [](const Action& a) { return a.type == ActionType::Riichi && a.tile.type == Types::West; });
    CHECK(it != legal.end());
    if(it == legal.end()) {
        return;
    }
    round.Submit(*it);
    PassAll(round);
    CHECK(round.Player(1).riichi);
    CHECK(round.Score(1) == 24000);
    CHECK(round.Deposits() == 1);
    // リーチ後はツモ切りしかできない
    if(round.CurrentSeat() == 2) {
        round.Submit(Action{ActionType::Discard, 2, round.DrawnTile(), {}});
    }
}

TEST(Round_ExhaustiveDrawPayments) {
    for(std::uint64_t seed = 1; seed <= 10; ++seed) {
        RoundSetup setup;
        setup.scores.fill(25000);
        setup.seed = seed;
        Round round(RuleConfig{}, setup);
        round.Start();
        int guard = 0;
        while(!round.IsFinished() && ++guard < 1000) {
            const int seat = round.CurrentSeat();
            round.Submit(Action{ActionType::Discard, seat, round.DrawnTile(), {}});
            PassAll(round);
        }
        CHECK(round.IsFinished());
        const RoundResult& r = round.Result();
        CHECK(r.kind == RoundEndKind::ExhaustiveDraw);
        CHECK(std::accumulate(r.deltas.begin(), r.deltas.end(), 0) == 0);
        const int tenpai = static_cast<int>(std::count(r.tenpai.begin(), r.tenpai.end(), true));
        for(int s = 0; s < 4; ++s) {
            if(tenpai == 0 || tenpai == 4) {
                CHECK(r.deltas[s] == 0);
            } else {
                CHECK(r.deltas[s] == (r.tenpai[s] ? 3000 / tenpai : -3000 / (4 - tenpai)));
            }
        }
    }
}

namespace {
    //! 向聴数を一番下げる打牌（同じなら乱数）。CPU ができるまでのテスト用
    std::optional<Action> ChooseGreedyDiscard(const Round& round, const std::vector<Action>& legal, Tsukino::Core::Math::Random& random) {
        const int  seat = legal.front().seat;
        const Hand& hand = round.Player(seat).hand;
        int                 best = 99;
        std::vector<Action> bestActions;
        for(const Action& a : legal) {
            if(a.type != ActionType::Discard) {
                continue;
            }
            TileCounts c = hand.ConcealedCounts();
            --c[a.tile.type];
            const int s = Shanten(c, hand.MeldCount());
            if(s < best) {
                best = s;
                bestActions.clear();
            }
            if(s == best) {
                bestActions.push_back(a);
            }
        }
        if(bestActions.empty()) {
            return std::nullopt;
        }
        return bestActions[random.NextIndex(static_cast<std::uint32_t>(bestActions.size()))];
    }

    //! でたらめ寄りに打つ相手（和了できれば和了し、打牌は向聴数を下げる）
    Action ChooseRandom(const Round& round, const std::vector<Action>& legal, Tsukino::Core::Math::Random& random) {
        for(ActionType win : {ActionType::Tsumo, ActionType::Ron}) {
            if(const Action* a = FindAction(legal, win)) {
                return *a;
            }
        }
        if(const Action* riichi = FindAction(legal, ActionType::Riichi); riichi && random.NextFloat() < 0.5f) {
            return *riichi;
        }
        if(const Action* pass = FindAction(legal, ActionType::Pass); pass && random.NextFloat() < 0.7f) {
            return *pass;
        }
        if(FindAction(legal, ActionType::Discard) && random.NextFloat() < 0.9f) {
            if(auto discard = ChooseGreedyDiscard(round, legal, random)) {
                return *discard;
            }
        }
        std::vector<Action> pool;
        for(const Action& a : legal) {
            if(a.type != ActionType::KyuushuKyuuhai && a.type != ActionType::Riichi) {
                pool.push_back(a);
            }
        }
        if(pool.empty()) {
            pool = legal;
        }
        return pool[random.NextIndex(static_cast<std::uint32_t>(pool.size()))];
    }

    void PlayMatches(int playerCount, int startingPoints, int matches) {
        RuleConfig rules     = playerCount == 3 ? RuleConfig::ThreePlayers() : RuleConfig{};
        rules.startingPoints = startingPoints;
        rules.returnPoints   = startingPoints;
        int totalWins = 0, totalRounds = 0;
        for(int m = 0; m < matches; ++m) {
            Match                         match(rules, 1000 + m);
            Tsukino::Core::Math::Random   random(77 + m);
            int                           rounds = 0;
            while(!match.IsFinished() && rounds < 60) {
                match.StartNextRound();
                Round& round   = match.CurrentRound();
                int    guard   = 0;
                bool   rejected = false;
                while(!round.IsFinished() && ++guard < 5000) {
                    round.TakeEvents();
                    const auto pending = round.PendingSeats();
                    for(int seat : pending) {
                        const auto legal = round.LegalActions(seat);
                        if(legal.empty()) {
                            continue;
                        }
                        rejected = rejected || !round.Submit(ChooseRandom(round, legal, random));
                        if(round.IsFinished()) {
                            break;
                        }
                    }
                }
                CHECK(!rejected);
                CHECK(round.IsFinished());
                totalWins += static_cast<int>(round.Result().wins.size());
                match.FinishRound();
                ++rounds;
                int sum = match.Deposits() * rules.riichiDeposit;
                for(int s = 0; s < playerCount; ++s) {
                    sum += match.Score(s);
                }
                CHECK(sum == playerCount * startingPoints);
            }
            totalRounds += rounds;
            CHECK(match.IsFinished());
            if(playerCount == 4) {
                const auto   standings = match.Standings();
                double       total     = 0.0;
                for(const Standing& s : standings) {
                    total += s.score;
                }
                CHECK(total > -0.001 && total < 0.001);
                CHECK(standings.front().points >= standings.back().points);
            }
        }
        std::printf("    %d-player: %d matches, %d rounds, %d wins\n", playerCount, matches, totalRounds, totalWins);
        CHECK(totalWins > 0);
    }
}    // namespace

TEST(Match_RandomPlayersFourPlayer) { PlayMatches(4, 25000, 8); }

TEST(Match_RandomPlayersThreePlayer) { PlayMatches(3, 35000, 3); }

TEST(Round_PassWithoutTile) {
    // 画面の「スキップ」は、牌を入れずに見送りを送る。1回で受け付けて、次の人へ進む
    Round round(RuleConfig{}, MakeSetup(StackWall({"", "55z123m45p79s99p18p", "", ""}, "5z")));
    round.Start();
    CHECK(round.Submit(Action{ActionType::Discard, 0, round.DrawnTile(), {}}));
    CHECK(FindAction(round.LegalActions(1), ActionType::Pon) != nullptr);
    CHECK(!round.Submit(Action{ActionType::Pass, 2, {}, {}}));    // 選ぶ番でない人の見送りは断る
    CHECK(round.Submit(Action{ActionType::Pass, 1, {}, {}}));
    CHECK(round.LegalActions(1).empty() || FindAction(round.LegalActions(1), ActionType::Discard) != nullptr);
    CHECK(round.CurrentSeat() == 1 && round.Player(1).hand.MeldCount() == 0);
}

TEST(Round_PassedTileWithoutYakuIsFuriten) {
    // 席1（南家）は 西・白のシャンポン待ち。西は役が無くてロンできないが、見送ると同じ巡目は白でもロンできない
    Round round(RuleConfig{}, MakeSetup(StackWall({"", "123m456p789s3355z", "", ""}, "8p8p3z5z8p8p5z")));
    round.Start();
    auto discardDrawn = [&](int seat) {
        CHECK(round.CurrentSeat() == seat);
        CHECK(round.Submit(Action{ActionType::Discard, seat, round.DrawnTile(), {}}));
    };
    discardDrawn(0);
    PassAll(round);
    discardDrawn(1);
    PassAll(round);
    CHECK(!round.Player(1).tempFuriten);
    discardDrawn(2);    // 西
    CHECK(FindAction(round.LegalActions(1), ActionType::Ron) == nullptr);
    PassAll(round);
    CHECK(round.Player(1).tempFuriten);
    discardDrawn(3);    // 白
    CHECK(FindAction(round.LegalActions(1), ActionType::Ron) == nullptr);
    PassAll(round);
    discardDrawn(0);
    PassAll(round);
    discardDrawn(1);    // 自分が打つと、フリテンは終わる
    PassAll(round);
    CHECK(!round.Player(1).tempFuriten);
    discardDrawn(2);    // 白
    CHECK(FindAction(round.LegalActions(1), ActionType::Ron) != nullptr);
}
