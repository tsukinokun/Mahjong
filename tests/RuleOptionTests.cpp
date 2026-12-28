//-------------------------------------------------------------
//! @file    RuleOptionTests.cpp
//! @brief   途中流局・流し満貫・責任払い・割れ目・延長・一局戦のテスト
//-------------------------------------------------------------
#include "Game/Records.hpp"
#include "Mahjong/Match.hpp"
#include "TestHelpers.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>
#include <numeric>

using namespace Mahjong;
using namespace TestHelpers;

namespace {
    Round MakeRound(const std::array<std::string, 4>& hands, const std::string& draws, const RuleConfig& rules = {}, const std::string& kan = "", int wareme = -1, int honba = 0) {
        RoundSetup setup = MakeSetup(StackWall(hands, draws, 4, kan));
        setup.wareme     = wareme;
        setup.honba      = honba;
        Round round(rules, setup);
        round.Start();
        return round;
    }
    bool Do(Round& round, int seat, ActionType type) {
        const auto    legal  = round.LegalActions(seat);
        const Action* action = FindAction(legal, type);
        return action != nullptr && round.Submit(*action);
    }
    //! その種類の牌を切る
    bool Cut(Round& round, int seat, const std::string& tile, ActionType type = ActionType::Discard) {
        const TileType want = ParseTiles(tile).front().type;
        for(const Action& a : round.LegalActions(seat)) {
            if(a.type == type && a.tile.type == want) {
                return round.Submit(a);
            }
        }
        return false;
    }
    int Sum(const RoundResult& r) { return std::accumulate(r.deltas.begin(), r.deltas.end(), 0); }

    const std::string kFar = "147m369p147s1234z";    // 何にもならない手

    //! 和了も鳴きもせず、全員がツモ切りで流す
    void DrawOut(Round& round) {
        for(int guard = 0; !round.IsFinished() && guard < 300; ++guard) {
            const int seat = round.CurrentSeat();
            round.Submit(Action{ActionType::Discard, seat, round.DrawnTile(), {}});
            PassAll(round);
        }
    }
}    // namespace

TEST(Abort_FourWinds) {
    Round round = MakeRound({kFar, kFar, kFar, kFar}, "2s2s8p8p");
    for(int seat = 0; seat < 4; ++seat) {
        CHECK(!round.IsFinished());
        CHECK(Cut(round, seat, "3z"));
        PassAll(round);
    }
    CHECK(round.IsFinished());
    CHECK(round.Result().kind == RoundEndKind::AbortiveDraw && round.Result().abort == AbortReason::FourWinds);
    CHECK(round.Result().dealerContinues && Sum(round.Result()) == 0);

    RuleConfig off;
    off.abortiveDraws = false;
    Round without = MakeRound({kFar, kFar, kFar, kFar}, "2s2s8p8p", off);
    for(int seat = 0; seat < 4; ++seat) {
        CHECK(Cut(without, seat, "3z"));
        PassAll(without);
    }
    CHECK(!without.IsFinished());
}

TEST(Abort_FourRiichi) {
    // 全員が、1枚切るとテンパイする手。だれの宣言牌も当たらない
    Round round = MakeRound({"123m456m789m11p23s", "123p456p789p22s67s", "123s456s789s33p78m", "234m234p567s99m68p"}, "4z4z4z3z");
    const char* cut[] = {"4z", "4z", "4z", "3z"};
    for(int seat = 0; seat < 4; ++seat) {
        CHECK(Cut(round, seat, cut[seat], ActionType::Riichi));
        PassAll(round);
    }
    CHECK(round.IsFinished());
    CHECK(round.Result().abort == AbortReason::FourRiichi && round.Result().depositsLeft == 4);
    CHECK(round.Result().deltas[3] == -1000);
}

TEST(Abort_FourKans) {
    // 席0 が3回、席1 が1回カンして、その打牌が通ると流れる
    Round round = MakeRound({"1111m2222p3333s6z", "4444m369p147s567z", "", ""}, "7z7z", {}, "9m9p9s9m");
    for(int i = 0; i < 3; ++i) {
        CHECK(Do(round, 0, ActionType::Ankan));
    }
    CHECK(Cut(round, 0, "9s"));
    PassAll(round);
    CHECK(!round.IsFinished());
    CHECK(Do(round, 1, ActionType::Ankan));
    CHECK(Cut(round, 1, "5z"));
    PassAll(round);
    CHECK(round.IsFinished() && round.Result().abort == AbortReason::FourKans);
}

TEST(Abort_FourKansByOneContinues) {
    Round round = MakeRound({"1111m2222p3333s5z", "", "", ""}, "7s", {}, "7s7s7s9m");
    for(int i = 0; i < 4; ++i) {
        CHECK(Do(round, 0, ActionType::Ankan));
    }
    CHECK(Cut(round, 0, "9m"));
    PassAll(round);
    CHECK(!round.IsFinished());
}

TEST(Nagashi_Mangan) {
    int found = 0;
    for(int dealerOwn = 0; dealerOwn < 2; ++dealerOwn) {
        const int winner = dealerOwn == 0 ? 1 : 0;
        // winner の席のツモだけ、すべて幺九牌にする（全員ツモ切り）
        std::vector<Tile> yaochu, rest, wall;
        for(int type = 0; type < kTileTypeCount; ++type) {
            for(int copy = 0; copy < kCopiesPerType; ++copy) {
                const Tile tile = MakeTile(static_cast<std::uint8_t>(type * 4 + copy), false);
                (IsYaochu(tile.type) && yaochu.size() < 18 ? yaochu : rest).push_back(tile);
            }
        }
        for(int i = 0; i < 136; ++i) {
            const bool mine = i >= 52 && i < 122 && (i - 52) % 4 == winner;
            auto&      from = mine ? yaochu : rest;
            wall.push_back(from.back());
            from.pop_back();
        }
        Round round(RuleConfig{}, MakeSetup(wall));
        round.Start();
        DrawOut(round);
        const RoundResult& r = round.Result();
        CHECK(r.kind == RoundEndKind::ExhaustiveDraw);
        CHECK(r.nagashi[winner]);
        found += r.nagashi[winner] ? 1 : 0;
        if(std::count(r.nagashi.begin(), r.nagashi.end(), true) == 1) {
            CHECK(r.deltas[winner] == (winner == 0 ? 12000 : 8000));
            CHECK(r.deltas[2] == (winner == 0 ? -4000 : -2000));
        }
        CHECK(Sum(r) == 0);
    }
    CHECK(found == 2);
}

namespace {
    //! 席0 が白・發・中を続けて席1 に鳴かせ、席1 は 5s 単騎になる。tail はその後のツモ（席2 から）
    Round FeedDragons(const std::string& tail, int honba) {
        Round round = MakeRound({"567z147m258p369s1z", "556677z123m19p56s", "", ""}, "9s9s9s8m8m8m8m" + tail, {}, "", -1, honba);
        const char* const dragons[] = {"5z", "6z", "7z"};
        const char* const cuts[]    = {"9p", "1p", "6s"};
        for(int i = 0; i < 3; ++i) {
            CHECK(round.CurrentSeat() == 0);
            CHECK(Cut(round, 0, dragons[i]));
            CHECK(Do(round, 1, ActionType::Pon));
            CHECK(round.Player(1).liableDragons == (i == 2 ? 0 : -1));
            CHECK(Cut(round, 1, cuts[i]));
            PassAll(round);
            while(i < 2 && round.CurrentSeat() != 0) {
                round.Submit(Action{ActionType::Discard, round.CurrentSeat(), round.DrawnTile(), {}});
                PassAll(round);
            }
        }
        return round;
    }
    //! from がロンされる（-1 なら席1 のツモ）
    RoundResult PlayDaisangen(int from, int honba) {
        Round round = FeedDragons(from < 0 ? "2s2s2s5s" : from == 0 ? "2s2s5s" : "5s", honba);
        for(int guard = 0; !round.IsFinished() && guard < 8; ++guard) {
            const int seat = round.CurrentSeat();
            if(Do(round, seat, ActionType::Tsumo)) {
                break;
            }
            round.Submit(Action{ActionType::Discard, seat, round.DrawnTile(), {}});
            if(!Do(round, 1, ActionType::Ron)) {
                PassAll(round);
            }
        }
        CHECK(round.IsFinished());
        return round.Result();
    }
}    // namespace

TEST(Liability_Payments) {
    const RoundResult tsumo = PlayDaisangen(-1, 1);
    CHECK(tsumo.kind == RoundEndKind::Tsumo && !tsumo.wins.empty() && tsumo.wins[0].liable == 0);
    CHECK(tsumo.deltas[0] == -32300 && tsumo.deltas[1] == 32300 && tsumo.deltas[2] == 0);
    const RoundResult ron = PlayDaisangen(2, 1);
    CHECK(ron.kind == RoundEndKind::Ron && !ron.wins.empty() && ron.wins[0].fromSeat != 0);
    CHECK(ron.deltas[0] == -16300 && ron.deltas[1] == 32300 && ron.deltas[ron.wins[0].fromSeat] == -16000);
    const RoundResult self = PlayDaisangen(0, 0);
    CHECK(self.wins.size() == 1 && self.wins[0].fromSeat == 0 && self.deltas[0] == -32000 && self.deltas[1] == 32000);
}

TEST(Wareme_DoublesPayments) {
    // 席1 の 1300点の和了（Round_HeadBump と同じ手）
    auto play = [](int wareme, int honba) {
        Round round = MakeRound(kTwoWaiting, "1s", {}, "", wareme, honba);
        round.Submit(Action{ActionType::Discard, 0, round.DrawnTile(), {}});
        Do(round, 2, ActionType::Pass);
        Do(round, 1, ActionType::Ron);
        return round.Result();
    };
    CHECK(play(-1, 1).deltas[1] == 1600);
    CHECK(play(0, 1).deltas[1] == 2900);
    CHECK(play(1, 1).deltas[1] == 2900);
    CHECK(play(3, 1).deltas[1] == 1600);
    CHECK(Sum(play(0, 1)) == 0);
}

TEST(DoubleRon_BothWin) {
    RuleConfig rules;
    rules.doubleRon = true;
    Round round = MakeRound(kTwoWaiting, "1s", rules, "", -1, 1);
    round.Submit(Action{ActionType::Discard, 0, round.DrawnTile(), {}});
    CHECK(Do(round, 1, ActionType::Ron));
    CHECK(Do(round, 2, ActionType::Ron));
    PassAll(round);
    const RoundResult& r = round.Result();
    CHECK(r.wins.size() == 2 && r.wins[0].seat == 1 && r.wins[1].seat == 2);
    CHECK(r.deltas[1] == r.wins[0].result.ronPayment + 300 && r.deltas[2] == r.wins[1].result.ronPayment);
    CHECK(Sum(r) == 0);
}

TEST(DoubleDora_TwoIndicators) {
    RuleConfig rules;
    rules.initialDora = 2;
    CHECK(Wall(rules, 3).DoraIndicators().size() == 2 && Wall(rules, 3).UraIndicators().size() == 2);
    CHECK(Wall(RuleConfig{}, 3).DoraIndicators().size() == 1);
    CHECK(MakeRound({"", "", "", ""}, "", rules).GetWall().DoraIndicators().size() == 2);
}

namespace {
    //! 全員ツモ切りで半荘を回し、打った局の数を返す
    int PlayOut(Match& match) {
        while(!match.IsFinished() && match.RoundsPlayed() < 60) {
            match.StartNextRound();
            DrawOut(match.CurrentRound());
            match.FinishRound();
        }
        return match.RoundsPlayed();
    }
}    // namespace

TEST(Match_ExtraWind) {
    RuleConfig rules;
    rules.roundWindCount = 1;
    rules.nagashiMangan  = false;
    rules.returnPoints   = 90000;    // だれも届かない
    Match plain(rules, 11);
    PlayOut(plain);
    CHECK(plain.IsFinished() && plain.RoundWind() <= 1);
    rules.extraWind = true;
    Match extended(rules, 11);
    PlayOut(extended);
    CHECK(extended.IsFinished() && extended.RoundWind() == 2);    // 南場も打ち切って終わる
    CHECK(extended.RoundsPlayed() >= plain.RoundsPlayed() + 4);
    rules.returnPoints = 25000;    // だれかは届いているので延びない
    Match reached(rules, 11);
    PlayOut(reached);
    CHECK(reached.IsFinished() && reached.RoundWind() <= 1);
}

TEST(Match_SingleRound) {
    RuleConfig rules;
    rules.singleRound = true;
    Match match(rules, 4);
    CHECK(PlayOut(match) == 1);
    CHECK(match.IsFinished());

    Game::MatchTally tally;
    tally.SetFormat(true, false);
    tally.AddRound(match.CurrentRound().Result(), 0);
    tally.Finish(1, 40000);
    Game::Records records;
    records.Add(tally, false);
    CHECK(records.matches == 0 && records.Tops() == 0 && records.topPoints == 0 && records.safeMatches == 0 && records.rounds == 1);
    CHECK(tally.Earned() == Game::Materials{});
}
