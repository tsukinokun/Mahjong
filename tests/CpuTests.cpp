//-------------------------------------------------------------
//! @file    CpuTests.cpp
//! @brief   CPU の思考のテスト
//-------------------------------------------------------------
#include "AI/CpuPlayer.hpp"
#include "Mahjong/Match.hpp"
#include "TestHelpers.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <chrono>
#include <cstdio>

using namespace Mahjong;
using namespace TestHelpers;

TEST(Cpu_DiscardsIsolatedGuestWind) {
    // 親（東家）: 南は客風なので、孤立した 5m より先に切る
    Round round(RuleConfig{}, MakeSetup(StackWall({"123m456p789s45s5m", "", "", ""}, "2z")));
    round.Start();
    AI::CpuPlayer cpu(AI::CpuProfile{}, 1);
    const Action  action = cpu.Decide(round, 0, round.LegalActions(0));
    CHECK(action.type == ActionType::Discard);
    CHECK(action.tile.type == Types::South);
}

TEST(Cpu_FoldsAgainstRiichi) {
    // 席1 がリーチ（宣言牌 西）。手の遠い席2 は現物の西を切る
    std::array<std::string, 4> hands = kTwoWaiting;
    hands[2]                         = "1379m1379p137s35z";
    Round round(RuleConfig{}, MakeSetup(StackWall(hands, "9p3z6m")));
    round.Start();
    round.Submit(Action{ActionType::Discard, 0, round.DrawnTile(), {}});
    PassAll(round);
    const auto legal  = round.LegalActions(1);
    const auto riichi = std::find_if(legal.begin(), legal.end(), [](const Action& a) { return a.type == ActionType::Riichi && a.tile.type == Types::West; });
    CHECK(riichi != legal.end());
    if(riichi == legal.end()) {
        return;
    }
    round.Submit(*riichi);
    PassAll(round);
    CHECK(round.CurrentSeat() == 2);
    CHECK(AI::DangerOf(round, 2, Types::West) == 0);

    AI::CpuPlayer cpu(AI::CpuProfile{"守り", 0.3f, 0.3f, 0.9f}, 1);
    const Action  action = cpu.Decide(round, 2, round.LegalActions(2));
    CHECK(action.type == ActionType::Discard);
    CHECK(action.tile.type == Types::West);
}

TEST(Cpu_TakesWins) {
    Round round(RuleConfig{}, MakeSetup(StackWall(kTwoWaiting, "1s")));
    round.Start();
    round.Submit(Action{ActionType::Discard, 0, round.DrawnTile(), {}});
    AI::CpuPlayer cpu(AI::CpuProfile{}, 1);
    CHECK(cpu.Decide(round, 1, round.LegalActions(1)).type == ActionType::Ron);
}

TEST(Cpu_FullMatches) {
    RuleConfig rules;
    int        wins = 0, calls = 0, riichi = 0, rounds = 0;
    long       decisions = 0;
    double     seconds   = 0.0;
    for(int m = 0; m < 3; ++m) {
        Match                      match(rules, 500 + m);
        std::vector<AI::CpuPlayer> cpus;
        for(int seat = 0; seat < 4; ++seat) {
            cpus.emplace_back(AI::CpuProfile{"CPU", 0.25f * seat, 0.25f * seat, 0.9f}, 900 + m * 4 + seat);
        }
        while(!match.IsFinished() && match.RoundsPlayed() < 60) {
            match.StartNextRound();
            Round& round = match.CurrentRound();
            int    guard = 0;
            while(!round.IsFinished() && ++guard < 5000) {
                for(const Event& e : round.TakeEvents()) {
                    calls += e.type == EventType::Call ? 1 : 0;
                    riichi += e.type == EventType::RiichiAccepted ? 1 : 0;
                }
                for(int seat : round.PendingSeats()) {
                    const auto legal = round.LegalActions(seat);
                    if(legal.empty()) {
                        continue;
                    }
                    const auto start = std::chrono::steady_clock::now();
                    const Action a   = cpus[seat].Decide(round, seat, legal);
                    seconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
                    ++decisions;
                    CHECK(round.Submit(a));
                    if(round.IsFinished()) {
                        break;
                    }
                }
            }
            CHECK(round.IsFinished());
            wins += static_cast<int>(round.Result().wins.size());
            match.FinishRound();
            ++rounds;
        }
        CHECK(match.IsFinished());
    }
    std::printf("    %d rounds, %d wins, %d calls, %d riichi, avg think %.2f ms\n", rounds, wins, calls, riichi,
                decisions > 0 ? seconds * 1000.0 / decisions : 0.0);
    // CPU 同士なら流局より和了の方が多いはず
    CHECK(wins * 2 > rounds);
    CHECK(calls > 0);
    CHECK(riichi > 0);
}
