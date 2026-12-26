//-------------------------------------------------------------
//! @file    ChallengeTests.cpp
//! @brief   挑戦状のテスト
//-------------------------------------------------------------
#include "AI/CpuPlayer.hpp"
#include "Character/Characters.hpp"
#include "Game/Challenge.hpp"
#include "Mahjong/Match.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>
#include <filesystem>
#include <numeric>
#include <set>
#include <sstream>

using namespace Mahjong;
using namespace Mahjong::Game;

namespace {
    int Letters(const std::string& text) {
        return static_cast<int>(std::count_if(text.begin(), text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
    }

    //! CPU だけで打ち切る。score には局ごとの点を渡す
    template <class OnRound>
    void PlayOut(Match& match, std::uint64_t seed, OnRound&& onRound) {
        const auto                 profiles = AI::DefaultProfiles();
        std::vector<AI::CpuPlayer> cpus;
        for(int seat = 0; seat < 4; ++seat) {
            cpus.emplace_back(profiles[seat], seed + static_cast<std::uint64_t>(seat));
        }
        while(!match.IsFinished()) {
            match.StartNextRound();
            Round& round = match.CurrentRound();
            while(!round.IsFinished()) {
                round.TakeEvents();
                for(int seat : round.PendingSeats()) {
                    const auto legal = round.LegalActions(seat);
                    if(!legal.empty()) {
                        round.Submit(cpus[seat].Decide(round, seat, legal));
                    }
                    if(round.IsFinished()) {
                        break;
                    }
                }
            }
            match.FinishRound();
            onRound(round);
        }
    }

    RoundResult WinOf(int seat, int from, LimitKind limit, std::vector<Yaku> yaku) {
        RoundResult result;
        WinRecord   win;
        win.seat         = seat;
        win.fromSeat     = from;
        win.result.limit = limit;
        for(Yaku y : yaku) {
            win.result.yaku.push_back({y, 1});
        }
        result.wins.push_back(win);
        return result;
    }
}    // namespace

TEST(Challenge_ListIsConsistent) {
    const auto&           all = AllChallenges();
    std::set<std::string> ids, prizes, titles;
    CHECK(all.size() == 30);
    for(std::size_t i = 0; i < all.size(); ++i) {
        const Challenge& c = all[i];
        ids.insert(c.id);
        titles.insert(c.title);
        CHECK(c.host == Character::AllCharacters()[i / 3].id);
        CHECK(c.number == static_cast<int>(i % 3) + 1 && c.id == c.host + std::to_string(c.number));
        CHECK(FindChallenge(c.id) == &c);
        CHECK(Letters(c.title) <= 10 && Letters(c.goal) <= 16 && Letters(c.note) <= 22 && Letters(c.RuleText()) <= 22);
        std::istringstream rows(c.line);
        std::string        row;
        int                rowCount = 0;
        while(std::getline(rows, row)) {
            ++rowCount;
            CHECK(Letters(row) <= 14);
        }
        CHECK(rowCount == 2);
        CHECK(c.redFives >= 0 && c.redFives <= 4 && c.handicap >= 0 && c.handicap % 300 == 0);
        CHECK(c.number != 3 || !c.prize.empty());
        if(!c.prize.empty()) {
            const Furniture* f = FindFurniture(c.prize);
            CHECK(f != nullptr && f->prize && (f->likedBy.empty() || f->likedBy == c.host));
            CHECK(prizes.insert(c.prize).second);
        }
        CHECK(!c.IsMet(MatchTally{}));    // 始まる前から達成していない
        CHECK(!c.failed || !c.failed(MatchTally{}));
    }
    CHECK(ids.size() == 30 && titles.size() == 30);
    // 賞品の家具は、すべてどれかの挑戦状で手に入る
    for(const Furniture& f : AllFurniture()) {
        CHECK(f.prize == prizes.contains(f.id));
    }
}

TEST(Challenge_RivalsAreAlwaysHere) {
    const auto& all = Character::AllCharacters();
    for(const auto& host : all) {
        const auto& rivals = ChallengeRivals(host.id);
        CHECK(rivals[0] == host.id);
        CHECK(std::set<std::string>(rivals.begin(), rivals.end()).size() == 3);
        for(int i = 1; i < 3; ++i) {    // あとから来る子は、まだいないかもしれない
            CHECK(std::any_of(all.begin(), all.begin() + 6, [&](const auto& c) { return c.id == rivals[i]; }));
        }
    }
}

TEST(Challenge_RulesOnlyChangeTheAllowedParts) {
    for(const Challenge& c : AllChallenges()) {
        const RuleConfig rules = c.Rules(), base;
        CHECK(std::accumulate(rules.startingBonus.begin(), rules.startingBonus.end(), 0) == 0);
        CHECK(rules.playerCount == base.playerCount && rules.startingPoints == base.startingPoints && rules.returnPoints == base.returnPoints && rules.uma == base.uma);
        CHECK(rules.doubleRon == base.doubleRon && rules.bustEnds == base.bustEnds && rules.kazoeYakuman == base.kazoeYakuman);
        CHECK(rules.startingPoints + rules.startingBonus[0] >= 10000);
    }
}

TEST(Match_StartingBonusKeepsTheTotal) {
    RuleConfig rules;
    rules.roundWindCount = 1;
    rules.startingBonus  = {-9000, 3000, 3000, 3000};
    Match match(rules, 77);
    CHECK(match.Score(0) == 16000 && match.Score(3) == 28000);
    auto total = [&] { return match.Score(0) + match.Score(1) + match.Score(2) + match.Score(3) + match.Deposits() * rules.riichiDeposit; };
    PlayOut(match, 77, [&](const Round&) { CHECK(total() == 100000); });
    double sum = 0.0;
    for(const Standing& s : match.Standings()) {
        sum += s.score;
    }
    CHECK(sum > -0.001 && sum < 0.001);
}

TEST(Match_StartingBonusKeepsTheTiles) {    // 持ち点の差は、牌の配られ方を変えない
    RuleConfig plain, handicap;
    handicap.startingBonus = {-9000, 3000, 3000, 3000};
    for(std::uint64_t seed = 1; seed <= 5; ++seed) {
        Match a(plain, seed), b(handicap, seed);
        a.StartNextRound();
        b.StartNextRound();
        for(int seat = 0; seat < 4; ++seat) {
            CHECK(a.CurrentRound().Player(seat).hand.ConcealedCounts() == b.CurrentRound().Player(seat).hand.ConcealedCounts());
        }
    }
}

TEST(Challenge_Conditions) {
    MatchTally tally;
    tally.AddRound(WinOf(0, 1, LimitKind::Mangan, {Yaku::Tanyao, Yaku::Pinfu}), 0, true);
    tally.AddRound(WinOf(1, 2, LimitKind::Haneman, {Yaku::Haku}), 0);    // ほかの人の和了は数えない
    CHECK(FindChallenge("Minato1")->IsMet(tally));
    CHECK(FindChallenge("Luka2")->IsMet(tally) && !FindChallenge("Shion3")->IsMet(tally) && !FindChallenge("Moko3")->IsMet(tally));
    CHECK(FindChallenge("Shion3")->value(tally) == 1 && FindChallenge("Rin3")->value(tally) == 2);
    CHECK(FindChallenge("Tsumugi2")->value(tally) == 4 && FindChallenge("Tsumugi3")->value(tally) == 2 && FindChallenge("Haru2")->value(tally) == 0);
    CHECK(!FindChallenge("Shion1")->IsMet(tally) && !FindChallenge("Shion1")->failed(tally));    // 終わるまで分からない
    MatchTally dealt = tally;
    dealt.AddRound(WinOf(1, 0, LimitKind::None, {Yaku::Haku}), 0);
    CHECK(FindChallenge("Shion1")->failed(dealt) && !FindChallenge("Rin1")->failed(dealt));

    tally.Finish(2, 31000);
    const int ranks[] = {2, 1, 3, 4};
    for(int seat = 0; seat < 4; ++seat) {
        tally.SetFinalRank(seat, ranks[seat]);
    }
    CHECK(FindChallenge("Shion1")->IsMet(tally) && FindChallenge("Kohaku3")->IsMet(tally) && FindChallenge("Luka1")->IsMet(tally));
    CHECK(!FindChallenge("Minato2")->IsMet(tally) && !FindChallenge("Minato3")->IsMet(tally) && !FindChallenge("Togemaru3")->IsMet(tally));    // 席1が1位
}

TEST(Challenge_OpensStepByStep) {
    Records        records;
    Clubhouse      club;
    FriendshipBook friends;
    const Progress progress{records, club, friends};
    const auto     open = [&](const char* id) { return IsChallengeOpen(*FindChallenge(id), progress); };
    CHECK(open("Minato1") && !open("Minato2") && !open("Kohaku1"));    // まだ来ていない子の挑戦状は出ない
    friends.Add("Minato", 200);
    CHECK(!open("Minato2"));
    records.cleared.insert("Minato1");
    CHECK(open("Minato2") && !open("Minato3"));
    records.cleared.insert("Minato2");
    CHECK(open("Minato3"));
    records.cleared.insert("Shion1");
    CHECK(!open("Shion2"));    // 仲良しレベルが足りない
}

TEST(Challenge_RewardOnlyOnce) {
    Records    records;
    Clubhouse  club;
    MatchTally tally;
    tally.Finish(1, 40000);
    const Challenge& c     = *FindChallenge("Minato3");
    const int        had   = club.Count(c.reward);
    const auto       first = SettleChallenge(c, tally, records, club);
    CHECK(first.met && first.first && club.Owns(c.prize) && club.Count(c.reward) == had + c.RewardCount());
    const auto again = SettleChallenge(c, tally, records, club);
    CHECK(again.met && !again.first && club.Count(c.reward) == had + c.RewardCount());
    MatchTally lost;
    lost.Finish(4, 1000);
    CHECK(!SettleChallenge(*FindChallenge("Rin2"), lost, records, club).met && records.cleared.size() == 1);

    // お願いは、挑戦状では進まない
    const std::string request = club.CurrentRequest().id;
    club.ReceiveChallenge(tally);
    CHECK(club.CurrentRequest().id == request);

    const std::string path = (std::filesystem::temp_directory_path() / "MahjongChallengeTest" / "Records.ini").string();
    CHECK(records.Save(path) && Records::Load(path).cleared == records.cleared);
}
