//-------------------------------------------------------------
//! @file    AutoPlay.cpp
//! @brief   画面なしの自動対戦の実装
//-------------------------------------------------------------
#include "Game/AutoPlay.hpp"

#include "AI/CpuPlayer.hpp"
#include "Game/ResultText.hpp"
#include "Mahjong/Match.hpp"

#include <Tsukino/Core/Log.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace Mahjong::Game {
    int RunAutoPlay(std::uint64_t seed, int matches, int playerCount) {
        using Tsukino::Core::Log;
        RuleConfig rules;
        rules.playerCount = playerCount;
        if(playerCount == 3) {
            rules.startingPoints = 35000;
            rules.returnPoints   = 40000;
            rules.uma            = {15, 0, -15, 0};
        }

        int    failures = 0, totalRounds = 0, totalWins = 0;
        long   decisions = 0;
        double thinkSeconds = 0.0, slowest = 0.0;

        for(int m = 0; m < matches; ++m) {
            const std::uint64_t matchSeed = seed + static_cast<std::uint64_t>(m);
            Match               match(rules, matchSeed);

            std::vector<AI::CpuPlayer> cpus;
            std::vector<AI::CpuProfile> profiles = AI::DefaultProfiles();
            profiles.insert(profiles.begin(), AI::CpuProfile{"自家CPU", 0.5f, 0.5f, 0.9f});
            for(int seat = 0; seat < playerCount; ++seat) {
                cpus.emplace_back(profiles[seat], matchSeed * 31 + seat);
            }
            Log::Info("AutoPlay: match " + std::to_string(m + 1) + " seed=" + std::to_string(matchSeed));

            while(!match.IsFinished()) {
                if(match.RoundsPlayed() > 100) {
                    Log::Error("AutoPlay: too many rounds");
                    ++failures;
                    break;
                }
                const std::string name = match.RoundName();
                match.StartNextRound();
                Round& round = match.CurrentRound();
                int    guard = 0;
                while(!round.IsFinished()) {
                    if(++guard > 5000) {
                        Log::Error("AutoPlay: round did not finish");
                        ++failures;
                        break;
                    }
                    for(int seat : round.PendingSeats()) {
                        const auto legal = round.LegalActions(seat);
                        if(legal.empty()) {
                            continue;
                        }
                        const auto   start  = std::chrono::steady_clock::now();
                        const Action action = cpus[seat].Decide(round, seat, legal);
                        const double sec    = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
                        thinkSeconds += sec;
                        slowest = std::max(slowest, sec);
                        ++decisions;
                        if(!round.Submit(action)) {
                            Log::Error("AutoPlay: rejected action " + std::string(ActionName(action.type)) + " seat " + std::to_string(seat));
                            ++failures;
                        }
                        if(round.IsFinished()) {
                            break;
                        }
                    }
                    round.TakeEvents();
                    if(failures > 0) {
                        break;
                    }
                }
                if(failures > 0) {
                    break;
                }
                totalWins += static_cast<int>(round.Result().wins.size());
                Log::Info("  " + name + ": " + DescribeRound(round));
                match.FinishRound();
                ++totalRounds;

                int sum = match.Deposits() * rules.riichiDeposit;
                std::string scores;
                for(int seat = 0; seat < playerCount; ++seat) {
                    sum += match.Score(seat);
                    scores += " " + std::to_string(match.Score(seat));
                }
                Log::Info("    点数:" + scores + (match.Deposits() > 0 ? " 供託" + std::to_string(match.Deposits()) : ""));
                if(sum != playerCount * rules.startingPoints) {
                    Log::Error("AutoPlay: point total changed: " + std::to_string(sum));
                    ++failures;
                }
            }
            if(failures > 0) {
                break;
            }
            for(const Standing& s : match.Standings()) {
                char score[32];
                std::snprintf(score, sizeof(score), "%+.1f", s.score);
                Log::Info("  " + std::to_string(s.rank) + "位 席" + std::to_string(s.seat) + " " + cpus[s.seat].Profile().name + " " +
                          std::to_string(s.points) + "点 (" + score + ")");
            }
        }

        char stats[160];
        std::snprintf(stats, sizeof(stats), "AutoPlay: %d rounds, %d wins, %ld decisions, avg %.2f ms, max %.1f ms", totalRounds, totalWins, decisions,
                      decisions > 0 ? thinkSeconds * 1000.0 / decisions : 0.0, slowest * 1000.0);
        Log::Info(stats);
        Log::Info(failures == 0 ? "AutoPlay: OK" : "AutoPlay: FAILED (" + std::to_string(failures) + ")");
        return failures == 0 ? 0 : 1;
    }
}    // namespace Mahjong::Game
