//-------------------------------------------------------------
//! @file    AdviserTests.cpp
//! @brief   人への助言（そうだん）のテスト
//-------------------------------------------------------------
#include "AI/Adviser.hpp"
#include "Character/AdviceLines.hpp"
#include "Character/Characters.hpp"
#include "Mahjong/Match.hpp"
#include "TestHelpers.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

using namespace Mahjong;
using namespace TestHelpers;

namespace {
    Round Start(const std::string& hand, const std::string& draws, const std::string& other = "") {
        Round round(RuleConfig{}, MakeSetup(StackWall({hand, other, "", ""}, draws)));
        round.Start();
        return round;
    }

    //! 席1 が西を切ってリーチした直後の、席2 の番
    Round AfterRiichi(const std::string& hand2) {
        std::array<std::string, 4> hands = kTwoWaiting;
        hands[2]                         = hand2;
        Round round(RuleConfig{}, MakeSetup(StackWall(hands, "9p3z6m")));
        round.Start();
        round.Submit(Action{ActionType::Discard, 0, round.DrawnTile(), {}});
        PassAll(round);
        for(const Action& a : round.LegalActions(1)) {
            if(a.type == ActionType::Riichi && a.tile.type == Types::West) {
                round.Submit(a);
                break;
            }
        }
        PassAll(round);
        return round;
    }
}    // namespace

TEST(Adviser_Riichi) {
    // 南を切ると 3s・6s 待ち
    const Round round  = Start("123m456p789s45s5m5m", "2z");
    const auto  advice = AI::AdviseSelfTurn(round, 0, round.LegalActions(0));
    CHECK(advice.has_value());
    CHECK(advice && advice->kind == AI::AdviceKind::Riichi && advice->action.type == ActionType::Riichi);
    CHECK(advice && advice->action.tile.type == Types::South && advice->shanten == 0 && advice->left == 8 && !advice->furiten);
}

TEST(Adviser_Win) {
    const Round round  = Start("123m456p789s45s5m5m", "3s");
    const auto  advice = AI::AdviseSelfTurn(round, 0, round.LegalActions(0));
    CHECK(advice && advice->kind == AI::AdviceKind::Win && advice->action.type == ActionType::Tsumo);
}

TEST(Adviser_FuritenIsNotRiichi) {
    // 6s を捨てたあとで 3s・6s 待ちになる: リーチはすすめず、フリテンと伝える
    Round round = Start("123m456p789s4s6s55m", "2z1z1z1z5s");
    for(const Action& a : round.LegalActions(0)) {
        if(a.type == ActionType::Discard && a.tile.type == ParseTiles("6s").front().type) {
            CHECK(round.Submit(a));
            break;
        }
    }
    int guard = 0;
    while(round.CurrentSeat() != 0 && !round.IsFinished() && ++guard < 20) {    // ほかの3人はツモ切り
        PassAll(round);
        if(round.CurrentSeat() != 0) {
            CHECK(round.Submit(Action{ActionType::Discard, round.CurrentSeat(), round.DrawnTile(), {}}));
            PassAll(round);
        }
    }
    CHECK(round.CurrentSeat() == 0 && round.DrawnTile().type == ParseTiles("5s").front().type);
    const auto advice = AI::AdviseSelfTurn(round, 0, round.LegalActions(0));
    CHECK(advice && advice->kind == AI::AdviceKind::Tenpai && advice->furiten);
}

TEST(Adviser_SafeAgainstRiichi) {
    const Round round  = AfterRiichi("1379m1379p137s35z");
    const auto  advice = AI::AdviseSelfTurn(round, 2, round.LegalActions(2));
    CHECK(advice && advice->kind == AI::AdviceKind::Safe && advice->action.tile.type == Types::West && advice->danger == 0);
}

TEST(Adviser_DoesNotPeek) {
    // 自分の手と見えている牌が同じなら、相手の手が違っても同じ助言になる
    // （席1〜3 の配牌を入れ替える。山とドラ表示牌はそのまま）
    const auto wall    = StackWall({"2468m2468p2468s7z", "123m456p789s555z1s", "111222333z44z9m9p", ""}, "3m");
    auto       swapped = wall;
    std::swap_ranges(swapped.begin() + 4, swapped.begin() + 8, swapped.begin() + 8);
    Round a(RuleConfig{}, MakeSetup(wall));
    Round b(RuleConfig{}, MakeSetup(swapped));
    a.Start();
    b.Start();
    const auto  x = AI::AdviseSelfTurn(a, 0, a.LegalActions(0));
    const auto  y = AI::AdviseSelfTurn(b, 0, b.LegalActions(0));
    CHECK(a.Player(1).hand.ConcealedCounts() != b.Player(1).hand.ConcealedCounts());
    CHECK(x && y && x->kind == y->kind && x->left == y->left && x->action.tile.type == y->action.tile.type);
}

TEST(Adviser_AlwaysLegalThroughMatch) {
    Match                      match(RuleConfig{}, 77);
    std::vector<AI::CpuPlayer> cpus;
    for(int seat = 0; seat < 4; ++seat) {
        cpus.emplace_back(AI::CpuProfile{}, 40 + seat);
    }
    std::array<int, static_cast<int>(AI::AdviceKind::Count)> kinds{};
    while(!match.IsFinished() && match.RoundsPlayed() < 30) {
        match.StartNextRound();
        Round& round = match.CurrentRound();
        int    guard = 0;
        while(!round.IsFinished() && ++guard < 5000) {
            round.TakeEvents();
            for(int seat : round.PendingSeats()) {
                const auto legal = round.LegalActions(seat);
                if(const auto advice = AI::AdviseSelfTurn(round, seat, legal)) {
                    ++kinds[static_cast<int>(advice->kind)];
                    CHECK(advice->kind != AI::AdviceKind::Tenpai || advice->danger < AI::kRiskyDanger || !advice->furiten);
                    CHECK(std::any_of(legal.begin(), legal.end(), [&](const Action& a) { return a.SameAs(advice->action); }));
                }
                round.Submit(cpus[seat].Decide(round, seat, legal));
            }
        }
        match.FinishRound();
    }
    for(int count : kinds) {
        CHECK(count > 0);
    }
}

TEST(Adviser_EveryoneHasLines) {
    auto length = [](const std::string& text) { return std::count_if(text.begin(), text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }); };
    for(const auto& c : Character::AllCharacters()) {
        for(int k = 0; k < static_cast<int>(AI::AdviceKind::Count); ++k) {
            const auto& lines = Character::AdviceOpeners(c.id, static_cast<AI::AdviceKind>(k));
            CHECK(!lines.empty());
            for(const auto& line : lines) {
                CHECK(length(line) > 0 && length(line) <= 12 && line.find('\n') == std::string::npos);
            }
        }
    }
}
