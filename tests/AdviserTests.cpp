//-------------------------------------------------------------
//! @file    AdviserTests.cpp
//! @brief   人への助言（そうだん）のテスト
//-------------------------------------------------------------
#include "AI/Adviser.hpp"
#include "Character/AdviceLines.hpp"
#include "Character/Characters.hpp"
#include "Mahjong/Match.hpp"
#include "Mahjong/Shanten.hpp"
#include "TestHelpers.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <cstdio>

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
    CHECK(advice && advice->action.tile.type == Types::South && advice->shanten == 0 && advice->left == 8 && advice->limit != AI::WaitLimit::Furiten);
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
    CHECK(advice && advice->kind == AI::AdviceKind::Tenpai && advice->limit == AI::WaitLimit::Furiten);
}

TEST(Adviser_SafeAgainstRiichi) {
    const Round round  = AfterRiichi("1379m1379p137s35z");
    const auto  advice = AI::AdviseSelfTurn(round, 2, round.LegalActions(2));
    CHECK(advice && advice->kind == AI::AdviceKind::Safe && advice->action.tile.type == Types::West && advice->danger == 0);
}

TEST(Adviser_PassedTilesAreSafe) {
    // 席1 のリーチのあと席2 が切って通った牌は、席1 が捨てていなくても安全
    Round      round = AfterRiichi("1379m1379p137s35z");
    const auto type  = ParseTiles("9m").front().type;
    CHECK(AI::HasThreat(round, 2) && !AI::HasThreat(round, 1));
    CHECK(AI::SafetyOf(round, 3, Types::West) == AI::TileSafety::Safe);
    CHECK(AI::SafetyOf(round, 3, type) == AI::TileSafety::Risky);
    for(const Action& a : round.LegalActions(2)) {
        if(a.type == ActionType::Discard && a.tile.type == type) {
            CHECK(round.Submit(a));
            break;
        }
    }
    PassAll(round);
    CHECK(round.Player(1).discardedTypes[type] == 0 && round.Player(1).passedTypes[type] == 1);
    CHECK(AI::SafetyOf(round, 3, type) == AI::TileSafety::Safe);
    CHECK(AI::DangerOf(round, 3, type) > 0);    // CPU の数え方は変えていない
}

TEST(Adviser_SafeTilesNeverDealIn) {
    // 「安全」とした牌を切って、危ない相手にロンされることはない
    int safe = 0;
    for(int m = 0; m < 1; ++m) {
        Match                      match(RuleConfig{}, 900 + m);
        std::vector<AI::CpuPlayer> cpus;
        for(int seat = 0; seat < 4; ++seat) {
            cpus.emplace_back(AI::CpuProfile{"CPU", 0.9f, 0.6f, 0.9f}, 60 + m * 4 + seat);
        }
        while(!match.IsFinished() && match.RoundsPlayed() < 30) {
            match.StartNextRound();
            Round& round = match.CurrentRound();
            int    guard = 0;
            while(!round.IsFinished() && ++guard < 5000) {
                round.TakeEvents();
                for(int seat : round.PendingSeats()) {
                    const auto   legal  = round.LegalActions(seat);
                    const Action action = cpus[seat].Decide(round, seat, legal);
                    if(action.type == ActionType::Discard && AI::HasThreat(round, seat)) {
                        // ほかの人の手を直接見て、本当に当たらないかを確かめる
                        for(int type = 0; type < kTileTypeCount; ++type) {
                            const auto t = static_cast<TileType>(type);
                            if(AI::SafetyOf(round, seat, t) != AI::TileSafety::Safe) {
                                continue;
                            }
                            for(int other = 0; other < 4; ++other) {
                                const PlayerState& p = round.Player(other);
                                if(other == seat || (!p.riichi && p.hand.MeldCount() < 3)) {
                                    continue;
                                }
                                const auto waits   = WaitingTypes(p.hand.ConcealedCounts(), p.hand.MeldCount());
                                const bool furiten = std::any_of(waits.begin(), waits.end(), [&](TileType w) { return p.discardedTypes[w] > 0; });
                                const bool waiting = std::find(waits.begin(), waits.end(), t) != waits.end();
                                CHECK(!waiting || furiten || p.riichiFuriten);
                                ++safe;
                            }
                        }
                    }
                    round.Submit(action);
                }
            }
            match.FinishRound();
        }
    }
    CHECK(safe > 300);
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

namespace {
    //! 席0 が first を切った直後の局。席1 は hand1
    Round AfterDiscard(const std::string& hand1, const std::string& first) {
        Round round(RuleConfig{}, MakeSetup(StackWall({"", hand1, "", ""}, first)));
        round.Start();
        round.Submit(Action{ActionType::Discard, 0, round.DrawnTile(), {}});
        return round;
    }

    std::optional<AI::Advice> AskResponse(const Round& round) { return AI::AdviseResponse(round, 1, round.LegalActions(1)); }

    //! 席1 に最初の鳴き（type）をさせる
    void Call(Round& round, ActionType type) {
        const auto legal = round.LegalActions(1);
        if(const Action* a = FindAction(legal, type)) {
            const Action call = *a;
            round.Submit(call);
            PassAll(round);
        }
    }
}    // namespace

TEST(Adviser_Ron) {
    const auto advice = AskResponse(AfterDiscard("123m456p789s555z1s", "1s"));
    CHECK(advice && advice->kind == AI::AdviceKind::Win && advice->action.type == ActionType::Ron);
}

TEST(Adviser_CallsYakuhai) {
    const auto advice = AskResponse(AfterDiscard("55z123m45p79s99p18p", "5z"));
    CHECK(advice && advice->kind == AI::AdviceKind::Call && advice->action.type == ActionType::Pon && advice->yakuhai);
}

TEST(Adviser_SkipReasons) {
    const auto noYaku = AskResponse(AfterDiscard("1199m1199p1199s2z", "1m"));    // 七対子の1向聴。ポンしても進まない
    CHECK(noYaku && noYaku->kind == AI::AdviceKind::Skip && noYaku->action.type == ActionType::Pass);
    const auto lost = AskResponse(AfterDiscard("12m456p789s1155z9p", "3m"));    // チーすると進むが、役が無くなる
    CHECK(lost && lost->kind == AI::AdviceKind::Skip && lost->skip == AI::SkipReason::NoYaku);
    const auto keep = AskResponse(AfterDiscard("34m6m88m24p68p24s68s", "2m"));    // 断幺九は見えるが、まだ遠い
    CHECK(keep && keep->kind == AI::AdviceKind::Skip && keep->skip == AI::SkipReason::KeepClosed);
}

TEST(WaitCheck_Limits) {
    {    // 門前で役なし（両面だが雀頭が役牌で平和にならない）: ツモかリーチ
        const Round round = Start("123m456p789s45s55z", "2z");
        const Tile  drawn = round.DrawnTile();
        const auto  after = AI::CheckWaits(round, 0, &drawn);
        CHECK(after.types.size() == 2 && after.limit == AI::WaitLimit::TsumoOnly && after.left[0] + after.left[1] == 8);
    }
    {    // 平和: どちらもロンできる
        const Round round = Start("123m456p789s45s55m", "2z");
        const Tile  drawn = round.DrawnTile();
        CHECK(AI::CheckWaits(round, 0, &drawn).limit == AI::WaitLimit::None);
        CHECK(AI::CheckWaits(round, 0, nullptr).types.empty());    // 14枚のままでは数えない
    }
    {    // 片方だけ断幺九
        const Round round = Start("222m456p678s23s55m", "2z");
        const Tile  drawn = round.DrawnTile();
        const auto  check = AI::CheckWaits(round, 0, &drawn);
        CHECK(check.types.size() == 2 && check.limit == AI::WaitLimit::Part && !check.yaku[0] && check.yaku[1]);
    }
    {    // 1m を鳴いて役が無くなったテンパイ: あがれない
        Round round = AfterDiscard("12m456p789s1155p9m", "3m");
        Call(round, ActionType::Chi);
        CHECK(round.CurrentSeat() == 1);
        const Tile nine  = round.Player(1).hand.FindType(ParseTiles("9m").front().type);
        const auto check = AI::CheckWaits(round, 1, &nine);
        CHECK(check.types.size() == 2 && check.limit == AI::WaitLimit::NoWin && !check.yaku[0] && !check.yaku[1]);
    }
}

TEST(WaitCheck_MatchesLegalRon) {
    // 「ロンできる」と出した待ちが切られたら、必ずロンが選べる。できないと出したら、選べない（河底だけは別）
    int checked = 0;
    for(int m = 0; m < 3; ++m) {
        Match                      match(RuleConfig{}, 321 + m);
        std::vector<AI::CpuPlayer> cpus;
        for(int seat = 0; seat < 4; ++seat) {
            cpus.emplace_back(AI::CpuProfile{"CPU", 0.9f, 0.9f, 0.4f}, 80 + seat);
        }
        while(!match.IsFinished() && match.RoundsPlayed() < 30) {
            match.StartNextRound();
            Round& round = match.CurrentRound();
            int    guard = 0;
            while(!round.IsFinished() && ++guard < 5000) {
                for(const Event& e : round.TakeEvents()) {
                    if(e.type != EventType::Discard || round.IsFinished() || round.GetWall().LiveRemaining() == 0) {
                        continue;
                    }
                    for(int seat = 0; seat < 4; ++seat) {
                        if(seat == e.seat || round.CurrentSeat() != e.seat) {
                            continue;    // もう次の人へ進んでいる
                        }
                        const auto check = AI::CheckWaits(round, seat, nullptr);
                        const auto it    = std::find(check.types.begin(), check.types.end(), e.tile.type);
                        if(it == check.types.end()) {
                            continue;
                        }
                        const bool can   = check.yaku[it - check.types.begin()] && check.limit != AI::WaitLimit::Furiten;
                        const auto legal = round.LegalActions(seat);
                        CHECK((FindAction(legal, ActionType::Ron) != nullptr) == can);
                        ++checked;
                    }
                }
                for(int seat : round.PendingSeats()) {
                    round.Submit(cpus[seat].Decide(round, seat, round.LegalActions(seat)));
                }
            }
            match.FinishRound();
        }
    }
    std::printf("    %d waits checked\n", checked);
    CHECK(checked > 5);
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
                const bool self  = round.CurrentSeat() == seat;
                if(const auto advice = self ? AI::AdviseSelfTurn(round, seat, legal) : AI::AdviseResponse(round, seat, legal)) {
                    ++kinds[static_cast<int>(advice->kind)];
                    CHECK(advice->kind != AI::AdviceKind::Tenpai || advice->danger < AI::kRiskyDanger ||
                          (advice->limit != AI::WaitLimit::Furiten && advice->limit != AI::WaitLimit::NoWin));
                    CHECK(std::any_of(legal.begin(), legal.end(), [&](const Action& a) { return a.SameAs(advice->action); }));
                }
                round.Submit(cpus[seat].Decide(round, seat, legal));
            }
        }
        match.FinishRound();
    }
    for(int kind = 0; kind < static_cast<int>(kinds.size()); ++kind) {
        CHECK((kinds[kind] > 0) == (kind != static_cast<int>(AI::AdviceKind::Kita)));    // 北抜きは三人打ちだけ（SanmaTests）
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
