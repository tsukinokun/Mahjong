//-------------------------------------------------------------
//! @file    SanmaTests.cpp
//! @brief   三人打ち（北抜き・点数・CPU・記録）のテスト
//-------------------------------------------------------------
#include "AI/Adviser.hpp"
#include "AI/CpuPlayer.hpp"
#include "Game/Records.hpp"
#include "Mahjong/Match.hpp"
#include "TestHelpers.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <set>

using namespace Mahjong;
using namespace TestHelpers;

namespace {
    Round MakeRound(const std::array<std::string, 4>& hands, const std::string& draws, const std::string& kan = "", int honba = 0) {
        RoundSetup setup = MakeSetup(StackWall(hands, draws, 3, kan));
        setup.scores     = {35000, 35000, 35000, 0};
        setup.honba      = honba;
        Round round(RuleConfig::ThreePlayers(), setup);
        round.Start();
        return round;
    }

    bool Do(Round& round, int seat, ActionType type) {
        const auto    legal  = round.LegalActions(seat);
        const Action* action = FindAction(legal, type);
        return action != nullptr && round.Submit(*action);
    }

    bool HasYaku(const WinResult& result, Yaku yaku) {
        return std::any_of(result.yaku.begin(), result.yaku.end(), [yaku](const YakuEntry& e) { return e.yaku == yaku; });
    }

    // 席1が北の単騎（一気通貫つき）
    const std::array<std::string, 4> kNorthWait = {"4z19m1199p1188s55z", "123456789p123s4z", "", ""};
}    // namespace

TEST(Sanma_WallReplacementDraws) {
    // カン4回と北抜き4回の後も、同じ牌を2度引かず、ドラ表示牌にも当たらない
    Wall                   wall(RuleConfig::ThreePlayers(), 5);
    std::set<std::uint8_t> seen;
    for(const Tile& t : wall.DoraIndicators()) {
        seen.insert(t.id);
    }
    for(const Tile& t : wall.UraIndicators()) {
        seen.insert(t.id);
    }
    for(int i = 0; i < 4; ++i) {
        CHECK(seen.insert(wall.DrawRinshan(false).id).second);
        CHECK(wall.CanKan());
        CHECK(seen.insert(wall.DrawRinshan(true).id).second);
        wall.RevealNextDora();
    }
    CHECK(!wall.CanKan());
    CHECK(wall.KanCount() == 4);
    int live = 0;
    while(wall.LiveRemaining() > 0) {
        CHECK(seen.insert(wall.Draw().id).second);
        ++live;
    }
    CHECK(live == 108 - Wall::kDeadWallSize - 8);
    CHECK(!wall.DrawRinshan(false).IsValid());
}

TEST(Sanma_KitaDrawsAgain) {
    Round     round = MakeRound({"4z123456p123s55s7z", "", "", ""}, "9s", "7z");
    const int live  = round.GetWall().LiveRemaining();
    round.TakeEvents();
    CHECK(Do(round, 0, ActionType::Kita));
    PassAll(round);
    const auto events = round.TakeEvents();
    CHECK(events.size() == 2);
    CHECK(events.front().type == EventType::Kita && events.front().tile.type == Types::North);
    CHECK(events.back().type == EventType::Draw && events.back().rinshan && events.back().tile.type == MakeType(Suit::Honor, 7));
    const Hand& hand = round.Player(0).hand;
    CHECK(hand.kita.size() == 1 && hand.concealed.size() == 14 && hand.IsClosed());
    CHECK(round.CurrentSeat() == 0);
    CHECK(round.GetWall().LiveRemaining() == live - 1);
    CHECK(round.GetWall().DoraIndicators().size() == 1);    // カンと違って、新しいドラは出ない
    CHECK(round.GetWall().KanCount() == 0);
    CHECK(FindAction(round.LegalActions(0), ActionType::Kita) == nullptr);
    const TileCounts visible = round.VisibleCounts(1);
    CHECK(visible[Types::North] >= 1);
    CHECK(visible[MakeType(Suit::Man, 2)] == 4 && visible[MakeType(Suit::Man, 8)] == 4 && visible[MakeType(Suit::Man, 1)] < 5);
}

TEST(Sanma_KitaThenTsumo) {
    // 抜いた後の牌で和了ると嶺上開花。親の最初の手番でも天和にはならない。北は1翻
    Round round = MakeRound({"4z123456p123789s", "", "", ""}, "7z", "7z", 1);
    CHECK(Do(round, 0, ActionType::Kita));
    PassAll(round);
    CHECK(Do(round, 0, ActionType::Tsumo));
    CHECK(round.IsFinished());
    if(!round.IsFinished()) {
        return;
    }
    const RoundResult& result = round.Result();
    const WinResult&   win    = result.wins.front().result;
    CHECK(win.nuki == 1);
    CHECK(HasYaku(win, Yaku::Rinshan) && HasYaku(win, Yaku::MenzenTsumo) && !HasYaku(win, Yaku::Tenhou));
    // ツモ損: 2人だけが払う。積み棒は1人100点
    CHECK(result.deltas[1] == -(win.tsumoChildPayment + 100));
    CHECK(result.deltas[2] == result.deltas[1]);
    CHECK(result.deltas[0] == win.Total(true, true, 3) + 200);
}

TEST(Sanma_RonOnKita) {
    Round round = MakeRound(kNorthWait, "6z");
    CHECK(Do(round, 0, ActionType::Kita));
    CHECK(round.PendingSeats() == std::vector<int>{1});
    CHECK(FindAction(round.LegalActions(1), ActionType::Pon) == nullptr);
    CHECK(Do(round, 1, ActionType::Ron));
    CHECK(round.IsFinished());
    if(!round.IsFinished()) {
        return;
    }
    const RoundResult& result = round.Result();
    CHECK(result.kind == RoundEndKind::Ron && result.wins.front().fromSeat == 0);
    CHECK(HasYaku(result.wins.front().result, Yaku::Ittsu) && !HasYaku(result.wins.front().result, Yaku::Chankan));
    CHECK(result.wins.front().result.nuki == 0);
    CHECK(round.Player(0).hand.kita.empty());
    CHECK(result.deltas[0] == -result.deltas[1] && result.deltas[2] == 0);
}

TEST(Sanma_PassOnKitaIsFuriten) {
    Round round = MakeRound(kNorthWait, "6z");
    CHECK(Do(round, 0, ActionType::Kita));
    CHECK(Do(round, 1, ActionType::Pass));
    CHECK(round.Player(1).tempFuriten);
    CHECK(round.CurrentSeat() == 0 && round.Player(0).hand.concealed.size() == 14);
}

TEST(Sanma_KitaAfterRiichi) {
    // リーチ後は、手の中の北は抜けず、ツモった北だけ抜ける。抜くと一発は消える
    Round round = MakeRound({"123456789p12s44z", "", "", ""}, "9m5z6z7z");
    const auto legal = round.LegalActions(0);
    const auto riichi = std::find_if(legal.begin(), legal.end(), [](const Action& a) { return a.type == ActionType::Riichi && a.tile.type == MakeType(Suit::Man, 9); });
    CHECK(riichi != legal.end());
    if(riichi == legal.end()) {
        return;
    }
    round.Submit(*riichi);
    PassAll(round);
    for(int i = 0; i < 2; ++i) {
        CHECK(round.Submit(Action{ActionType::Discard, round.CurrentSeat(), round.DrawnTile(), {}}));
        PassAll(round);
    }
    CHECK(round.CurrentSeat() == 0 && round.Player(0).riichi && round.Player(0).ippatsu);
    CHECK(FindAction(round.LegalActions(0), ActionType::Kita) == nullptr);

    Round drawn = MakeRound({"123456789p12s44z", "", "", ""}, "9m5z6z4z");
    drawn.Submit(*riichi);
    PassAll(drawn);
    for(int i = 0; i < 2; ++i) {
        CHECK(drawn.Submit(Action{ActionType::Discard, drawn.CurrentSeat(), drawn.DrawnTile(), {}}));
        PassAll(drawn);
    }
    const auto advice = AI::AdviseSelfTurn(drawn, 0, drawn.LegalActions(0));
    CHECK(advice && advice->kind == AI::AdviceKind::Kita);
    CHECK(Do(drawn, 0, ActionType::Kita));
    PassAll(drawn);
    CHECK(!drawn.Player(0).ippatsu && drawn.Player(0).riichi);
}

TEST(Sanma_KitaCountsAsDora) {
    Hand hand;
    hand.concealed = ParseTiles("123456789p12355s");
    hand.kita      = ParseTiles("44z");
    WinContext context;
    context.playerCount    = 3;
    context.seatWind       = 1;
    context.doraIndicators = {Types::East};
    const WinResult plain  = EvaluateWin(hand, hand.concealed.front(), context, RuleConfig::ThreePlayers());
    CHECK(plain.valid && plain.nuki == 2 && plain.dora == 0);
    context.doraIndicators = {Types::West};    // 北がドラなら重なる
    const WinResult doubled = EvaluateWin(hand, hand.concealed.front(), context, RuleConfig::ThreePlayers());
    CHECK(doubled.nuki == 2 && doubled.dora == 2 && doubled.han == plain.han + 2);
    // 抜いた北だけでは役にならない
    hand.concealed = ParseTiles("123456p123789s55z");
    CHECK(!EvaluateWin(hand, hand.concealed.front(), context, RuleConfig::ThreePlayers()).valid);
}

TEST(Sanma_CpuDecidesKita) {
    // 浮いた北は抜く。聴牌の雀頭になっている北は残す
    Round          loose = MakeRound({"4z123456p123s55s7z", "", "", ""}, "9s");
    AI::CpuPlayer  cpu(AI::CpuProfile{}, 1);
    CHECK(cpu.Decide(loose, 0, loose.LegalActions(0)).type == ActionType::Kita);
    Round head = MakeRound({"123456p123s78s44z", "", "", ""}, "1m");
    CHECK(cpu.Decide(head, 0, head.LegalActions(0)).type != ActionType::Kita);
    // 四人打ちには北抜きが無い
    Round four(RuleConfig{}, MakeSetup(StackWall({"4z123456p123s55s7z", "", "", ""}, "9s")));
    four.Start();
    CHECK(FindAction(four.LegalActions(0), ActionType::Kita) == nullptr);
}

TEST(Sanma_CpuMatches) {
    RuleConfig rules     = RuleConfig::ThreePlayers();
    rules.roundWindCount = 1;
    int kita = 0, chi = 0, wins = 0, uneven = 0;
    for(std::uint64_t seed = 1; seed <= 6; ++seed) {
        Match                      match(rules, seed);
        std::vector<AI::CpuPlayer> cpus;
        for(int seat = 0; seat < 3; ++seat) {
            cpus.emplace_back(AI::DefaultProfiles()[seat + 2], seed * 7 + static_cast<std::uint64_t>(seat));
        }
        Game::MatchTally tally;
        tally.SetTable(3, rules.startingPoints);
        while(!match.IsFinished()) {
            match.StartNextRound();
            Round& round = match.CurrentRound();
            for(int guard = 0; !round.IsFinished() && guard < 3000; ++guard) {
                for(int seat : round.PendingSeats()) {
                    CHECK(round.Submit(cpus[seat].Decide(round, seat, round.LegalActions(seat))));
                    if(round.IsFinished()) {
                        break;
                    }
                }
                for(const Event& e : round.TakeEvents()) {
                    kita += e.type == EventType::Kita ? 1 : 0;
                    chi += e.type == EventType::Call && e.meld.type == MeldType::Chi ? 1 : 0;
                }
            }
            CHECK(round.IsFinished());
            wins += static_cast<int>(round.Result().wins.size());
            tally.AddRound(round.Result(), 0);
            match.FinishRound();
            for(int seat = 0; seat < 3; ++seat) {
                uneven += match.Score(seat) % 100 != 0 ? 1 : 0;
            }
        }
        const auto standings = match.Standings();
        double     total     = 0.0;
        for(const Standing& s : standings) {
            total += s.score;
        }
        CHECK(standings.size() == 3 && total > -0.001 && total < 0.001);
        CHECK(tally.LowestRank() >= 1 && tally.LowestRank() <= 3);
    }
    std::printf("    %d kita, %d wins\n", kita, wins);
    CHECK(kita > 20 && wins > 5 && chi == 0 && uneven == 0);
}

TEST(Sanma_RecordsAreSeparate) {
    Game::MatchTally tally;
    tally.SetTable(3, 35000);
    tally.Finish(1, 52000);
    CHECK(tally.Gain() == 17000);
    Game::Records records;
    records.ranks     = {2, 0, 0, 1};
    records.topStreak = 2;
    records.topPoints = 41000;
    records.Add(tally, false);
    CHECK(records.matches == 1 && records.SanmaMatches() == 1 && records.Tops() == 3);
    CHECK(records.ranks[0] == 2 && records.topStreak == 2 && records.topPoints == 41000);
    const std::string path = (std::filesystem::temp_directory_path() / "MahjongSanmaTest" / "Records.ini").string();
    CHECK(records.Save(path));
    const Game::Records loaded = Game::Records::Load(path);
    CHECK(loaded.sanmaRanks == records.sanmaRanks && loaded.ranks == records.ranks);
    std::filesystem::remove_all(std::filesystem::path(path).parent_path());
}

TEST(Sanma_RankRequests) {
    // 「ビリにならない」は、人数に合わせて変わる
    const Game::Request* notLast = Game::FindRequest("NotLast");
    Game::MatchTally     three, four;
    three.SetTable(3, 35000);
    three.Finish(3, 20000);
    four.Finish(3, 20000);
    CHECK(notLast != nullptr && !notLast->met(three) && notLast->met(four));
}
