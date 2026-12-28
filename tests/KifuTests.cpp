//-------------------------------------------------------------
//! @file    KifuTests.cpp
//! @brief   牌譜の記録・読み書き・打ち直しと、ふりかえりのテスト
//-------------------------------------------------------------
#include "Game/MatchDriver.hpp"
#include "Game/Review.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <cstdio>
#include <filesystem>
#include <fstream>

using namespace Mahjong;

namespace {
    class QuietPresenter : public Game::IMatchPresenter {
    public:
        void  BeginRound(const Match&, const Round&) override {}
        float Present(const Match&, const Round&, const Event&) override { return 0.0f; }
        float PresentRoundEnd(const Match&, const Round&, int) override { return 0.0f; }
        void  PresentMatchEnd(const Match&) override {}
    };

    //! 人の席もまかせて1対局打ち、牌譜にする
    Game::Kifu PlayOne(const RuleConfig& rules, std::uint64_t seed) {
        QuietPresenter    presenter;
        const auto        styles = AI::DefaultProfiles();
        Game::MatchDriver driver(rules, seed, 0, {styles[3], styles[0], styles[1], styles[2]}, presenter);
        for(int i = 0; !driver.IsFinished() && i < 400000; ++i) {
            driver.Update(1.0f);
            if(driver.IsWaitingForConfirm()) {
                driver.Confirm();
            }
            if(driver.IsWaitingForHuman()) {
                CHECK(driver.SubmitHuman(driver.SuggestForHuman()));
            }
        }
        CHECK(driver.IsFinished());
        Game::Kifu kifu;
        kifu.rules   = rules;
        kifu.seed    = seed;
        kifu.cast    = {3, 0, 1, 2};
        kifu.date    = "2026-12-28 21:05";
        kifu.actions = driver.Actions();
        for(const Standing& s : driver.GetMatch().Standings()) {
            kifu.points[s.seat] = s.points;
            kifu.rank           = s.seat == 0 ? s.rank : kifu.rank;
        }
        return kifu;
    }

    RuleConfig Short(RuleConfig rules) {
        rules.roundWindCount = 1;
        return rules;
    }

    //! 書いて読み直しても、同じ点で打ち直せる
    void CheckRoundTrip(const RuleConfig& rules, std::uint64_t seed) {
        const Game::Kifu kifu = PlayOne(rules, seed);
        const auto       read = Game::ReadKifu(Game::WriteKifu(kifu));
        CHECK(read.has_value());
        CHECK(read && read->actions.size() == kifu.actions.size() && read->points == kifu.points && read->date == kifu.date && read->cast == kifu.cast);
        CHECK(read && Game::WriteKifu(*read) == Game::WriteKifu(kifu));
        CHECK(read && Game::CanReplay(*read));
        std::printf("    %d actions, %d bytes\n", static_cast<int>(kifu.actions.size()), static_cast<int>(Game::WriteKifu(kifu).size()));
    }

    //! 手牌・河・点・残りの牌をつなげた文字（同じ形になったかをくらべる）
    std::string Picture(const Round& round) {
        std::string text = std::to_string(round.GetWall().LiveRemaining());
        for(int seat = 0; seat < round.PlayerCount(); ++seat) {
            text += "|" + ToNotation(round.Player(seat).hand.concealed) + "/" + std::to_string(round.Player(seat).hand.MeldCount()) + "/" + std::to_string(round.Score(seat));
            for(const RiverTile& r : round.Player(seat).river) {
                text += ToNotation(r.tile);
            }
        }
        return text;
    }
}    // namespace

TEST(Kifu_FourPlayers) { CheckRoundTrip(RuleConfig{}, 11); }
TEST(Kifu_ThreePlayers) { CheckRoundTrip(RuleConfig::ThreePlayers(), 12); }
TEST(Kifu_SpecialRules) {
    RuleConfig rules  = Short(RuleConfig{});
    rules.doubleRon   = true;
    rules.extraWind   = true;
    rules.initialDora = 2;
    rules.startingBonus = {-4000, 4000, 0, 0};
    CheckRoundTrip(rules, 13);
    rules.initialDora = 1;
    rules.wareme      = true;
    CheckRoundTrip(rules, 14);
    rules.singleRound = true;
    CheckRoundTrip(rules, 15);
}

TEST(Kifu_SameShapeFromTheMiddle) {
    const Game::Kifu         kifu = PlayOne(Short(RuleConfig{}), 21);
    std::vector<std::string> pictures;
    Game::KifuPlayer         first(kifu);
    do {
        while(first.Step()) {
            pictures.push_back(Picture(first.CurrentRound()));
        }
    } while(first.NextRound());
    CHECK(pictures.size() == kifu.actions.size());
    // 途中までで作り直して、そこから進めても同じ
    Game::KifuPlayer second(kifu);
    int              same = 0;
    do {
        while(second.Step()) {
            same += Picture(second.CurrentRound()) == pictures[static_cast<std::size_t>(second.Position() - 1)] ? 1 : 0;
        }
    } while(second.Position() < static_cast<int>(kifu.actions.size()) / 2 && second.NextRound());
    CHECK(same == second.Position() && same > 0);
}

TEST(Kifu_RefusesBroken) {
    const Game::Kifu  kifu = PlayOne(Short(RuleConfig{}), 22);
    const std::string text = Game::WriteKifu(kifu);
    CHECK(!Game::ReadKifu(""));
    CHECK(!Game::ReadKifu("kifu 99\n" + text.substr(text.find('\n') + 1)));
    CHECK(!Game::ReadKifu(text.substr(0, text.size() / 2)));    // 途中で切れている
    CHECK(!Game::ReadKifu("rules a b c\n"));
    Game::Kifu points = kifu;
    points.points[0] += 100;
    CHECK(Game::ReadKifu(Game::WriteKifu(points)) && !Game::CanReplay(points));
    Game::Kifu cut = kifu;
    cut.actions.pop_back();
    CHECK(!Game::CanReplay(cut));
    Game::Kifu more = kifu;
    more.actions.push_back(more.actions.back());
    CHECK(!Game::CanReplay(more));
    Game::Kifu seed = kifu;
    seed.seed += 1;
    CHECK(!Game::CanReplay(seed) && !Game::MakeReview(seed));
}

TEST(Kifu_KeepsNewestAndFavorites) {
    const std::string folder = "Saved/KifuTest";
    std::filesystem::remove_all(folder);
    RuleConfig rules  = Short(RuleConfig{});
    rules.singleRound = true;
    Game::Kifu kifu   = PlayOne(rules, 31);
    CHECK(Game::ListKifu(folder).empty());
    CHECK(!Game::StoreKifu(kifu, folder).empty());
    auto first = Game::ListKifu(folder);
    CHECK(first.size() == 1 && Game::SetFavorite(first[0], true, folder));
    for(int i = 0; i < Game::kKifuRecent + 5; ++i) {
        char date[24];
        std::snprintf(date, sizeof(date), "2027-01-01 10:%02d", i);
        kifu.date = date;
        CHECK(!Game::StoreKifu(kifu, folder).empty());
    }
    {
        std::ofstream broken(folder + "/20270101-9999-00.txt");
        broken << "kifu 1\nこわれている";
    }
    const auto all = Game::ListKifu(folder);
    CHECK(static_cast<int>(all.size()) == Game::kKifuRecent + 1);    // お気に入りは、古くても残る。読めない物は出ない
    CHECK(!all.empty() && all.front().kifu.date == "2027-01-01 10:34" && all.back().kifu.favorite && all.back().kifu.date == "2026-12-28 21:05");
    std::filesystem::remove_all(folder);
}

namespace {
    void CheckReview(const RuleConfig& rules, std::uint64_t seed) {
        const Game::Kifu kifu   = PlayOne(rules, seed);
        const auto       review = Game::MakeReview(kifu);
        CHECK(review.has_value());
        if(!review) {
            return;
        }
        CHECK(!review->entries.empty() && review->scores.size() == review->roundNames.size() + 1);
        CHECK(review->Count(Game::Verdict::Same) + review->Count(Game::Verdict::Close) + review->Count(Game::Verdict::Waste) == static_cast<int>(review->entries.size()));
        for(int seat = 0; seat < rules.playerCount; ++seat) {
            CHECK(review->scores.back()[seat] == kifu.points[seat] || review->scores.back()[seat] <= kifu.points[seat]);    // 残った供託の分だけ違うことがある
        }
        for(const auto& e : review->entries) {
            CHECK(kifu.actions[static_cast<std::size_t>(e.position)].seat == 0);
            CHECK(review->Find(e.position) == &e);
        }
        // CPU は助言と近い考え方で打つので、ほとんど同じになるはず
        CHECK(review->MatchRate() >= 50);
        std::printf("    same %d, close %d, waste %d, rate %d%%\n", review->Count(Game::Verdict::Same), review->Count(Game::Verdict::Close), review->Count(Game::Verdict::Waste),
                    review->MatchRate());
    }
}    // namespace
TEST(Review_FourPlayers) { CheckReview(RuleConfig{}, 41); }
TEST(Review_ThreePlayers) { CheckReview(RuleConfig::ThreePlayers(), 42); }

TEST(Review_AdviceItselfIsSame) {
    // おすすめどおりに選べば「同じ」、わざと手を崩せば「もったいない」になる
    const Game::Kifu kifu = PlayOne(Short(RuleConfig{}), 43);
    Game::KifuPlayer player(kifu);
    int              checked = 0, wasted = 0;
    do {
        while(const Action* next = player.Next()) {
            const Round& round = player.CurrentRound();
            if(next->seat == 0 && round.CurrentSeat() == 0) {
                if(const auto advice = AI::AdviseSelfTurn(round, 0, round.LegalActions(0))) {
                    const auto same = Game::Judge(round, advice->action);
                    CHECK(same && same->verdict == Game::Verdict::Same);
                    ++checked;
                    if(advice->kind == AI::AdviceKind::Step) {
                        const auto legal = round.LegalActions(0);
                        for(const auto& o : AI::EvaluateDiscards(round, 0, legal, true)) {
                            if(o.shanten > advice->shanten) {
                                const auto bad = Game::Judge(round, o.action);
                                CHECK(bad && bad->verdict == Game::Verdict::Waste);
                                ++wasted;
                            }
                        }
                    }
                }
            }
            CHECK(player.Step());
        }
    } while(player.NextRound());
    CHECK(checked > 20 && wasted > 20);
}
