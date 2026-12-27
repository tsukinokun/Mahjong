//-------------------------------------------------------------
//! @file    MatchDriverTests.cpp
//! @brief   人が画面の操作だけで半荘を打ち切れるかのテスト
//-------------------------------------------------------------
#include "Game/HumanChoices.hpp"
#include "Game/MatchDriver.hpp"
#include "TestHelpers.hpp"

#include <Tsukino/Core/Math/Random.hpp>
#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <cstdio>

using namespace Mahjong;
using namespace TestHelpers;

namespace {
    //! 待たずに進める演出
    class InstantPresenter : public Game::IMatchPresenter {
    public:
        void  BeginRound(const Match&, const Round&) override {}
        float Present(const Match&, const Round&, const Event&) override { return 0.0f; }
        float PresentRoundEnd(const Match&, const Round&) override { return 0.0f; }
        void  PresentMatchEnd(const Match&) override { ++ends; }
        int   ends = 0;
    };

    //! 人の席は、画面に出る牌とボタンだけを乱数で押す
    void PlayByButtons(std::uint64_t seed, int players = 4) {
        RuleConfig rules     = players == 3 ? RuleConfig::ThreePlayers() : RuleConfig{};
        rules.roundWindCount = 1;
        InstantPresenter            presenter;
        const auto                  styles = AI::DefaultProfiles();
        Game::MatchDriver           driver(rules, seed, 0, {styles[0], styles[1], styles[2], styles[3]}, presenter);
        Tsukino::Core::Math::Random random(seed);
        int refused = 0, stuck = 0, passes = 0, calls = 0, riichis = 0, kitas = 0, updates = 0;
        while(!driver.IsFinished() && ++updates < 200000) {
            driver.Update(1.0f);
            if(driver.IsWaitingForConfirm()) {
                driver.Confirm();
            }
            if(!driver.IsWaitingForHuman()) {
                continue;
            }
            const auto choices = Game::MakeHumanChoices(driver.HumanLegalActions(), 0);
            const int  count   = static_cast<int>(choices.buttons.size());
            CHECK(count + static_cast<int>(choices.discards.size()) > 0);
            CHECK(count <= Game::kMaxHumanButtons);
            Action action;
            // 鳴くかどうかの場面ではボタンだけ、自分の番ではときどきボタンを押す
            if(count > 0 && (choices.discards.empty() || random.NextInt(0, 1) == 0)) {
                action = choices.buttons[random.NextInt(0, count - 1)];
                if(action.type == ActionType::Riichi) {
                    action = choices.riichi[random.NextInt(0, static_cast<int>(choices.riichi.size()) - 1)];
                    ++riichis;
                }
            } else {
                action = choices.discards[random.NextInt(0, static_cast<int>(choices.discards.size()) - 1)];
            }
            passes += action.type == ActionType::Pass ? 1 : 0;
            kitas += action.type == ActionType::Kita ? 1 : 0;
            calls += action.type == ActionType::Pon || action.type == ActionType::Chi ? 1 : 0;
            if(!driver.SubmitHuman(action)) {
                ++refused;
                break;    // 画面では同じボタンが出直して、先へ進めない
            }
            // 受け付けた直後に、同じ場面をもう一度聞かれない
            stuck += driver.IsWaitingForHuman() && action.type == ActionType::Pass ? 1 : 0;
        }
        CHECK(refused == 0);
        CHECK(stuck == 0);
        CHECK(driver.IsFinished());
        CHECK(presenter.ends == 1);
        CHECK(passes > 0);
        int sum = 0;
        for(const Standing& s : driver.GetMatch().Standings()) {
            sum += s.points;
        }
        CHECK(sum == players * rules.startingPoints);
        CHECK((kitas > 0) == (players == 3));
        std::printf("    seed %d: %d passes, %d calls, %d riichi\n", static_cast<int>(seed), passes, calls, riichis);
    }
}    // namespace

// 1つずつ別のテストにして、同時に走らせられるようにする
TEST(HumanPlay_ButtonsAlwaysWork1) { PlayByButtons(1); }
TEST(HumanPlay_ButtonsAlwaysWork2) { PlayByButtons(2); }
TEST(HumanPlay_ButtonsAlwaysWork3) { PlayByButtons(3); }
TEST(HumanPlay_ButtonsAlwaysWork4) { PlayByButtons(4); }
TEST(HumanPlay_ThreePlayers1) { PlayByButtons(1, 3); }
TEST(HumanPlay_ThreePlayers2) { PlayByButtons(2, 3); }

TEST(HumanChoices_ManyCallsKeepSkip) {
    // 赤の有無で、チー5通り・ポン・ロンなどが一度に並ぶ手。スキップは必ず最後に残る
    std::vector<Action> legal;
    for(int i = 0; i < 20; ++i) {
        legal.push_back(Action{ActionType::Chi, 1, {}, {}});
    }
    legal.push_back(Action{ActionType::Pass, 1, {}, {}});
    const auto choices = Game::MakeHumanChoices(legal, 1);
    CHECK(static_cast<int>(choices.buttons.size()) == Game::kMaxHumanButtons);
    CHECK(choices.buttons.back().type == ActionType::Pass);
}

TEST(HumanChoices_BusiestHandFits) {
    // 6p に対して 45・4赤5・57・赤57・78 のチー、ポン、カン。234m の形でロンも付く
    Round round(RuleConfig{}, MakeSetup(StackWall({"", "4055666778p234m", "", ""}, "6p")));
    round.Start();
    CHECK(round.Submit(Action{ActionType::Discard, 0, round.DrawnTile(), {}}));
    const auto legal   = round.LegalActions(1);
    const auto choices = Game::MakeHumanChoices(legal, 1);
    std::printf("    %d buttons\n", static_cast<int>(choices.buttons.size()));
    CHECK(choices.buttons.size() == legal.size());    // 1つも切り捨てない
    CHECK(static_cast<int>(choices.buttons.size()) >= 8);
    CHECK(choices.buttons.back().type == ActionType::Pass);
    for(const Action& a : choices.buttons) {
        CHECK(choices.ButtonOf(a) >= 0 && choices.buttons[choices.ButtonOf(a)].SameAs(a));
    }
}
