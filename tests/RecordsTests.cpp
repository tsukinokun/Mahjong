//-------------------------------------------------------------
//! @file    RecordsTests.cpp
//! @brief   対局の記録・役の図鑑・実績のテスト
//-------------------------------------------------------------
#include "AI/CpuPlayer.hpp"
#include "Character/Characters.hpp"
#include "Game/Achievements.hpp"
#include "Game/Challenge.hpp"
#include "Mahjong/Match.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

using namespace Mahjong;
using namespace Mahjong::Game;

namespace {
    std::string TestPath() { return (std::filesystem::temp_directory_path() / "MahjongRecordsTest" / "Records.ini").string(); }

    std::size_t Letters(const std::string& text) {
        return static_cast<std::size_t>(std::count_if(text.begin(), text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
    }

    //! CPU だけで半荘を打ち、席0の記録を取る
    MatchTally PlayMatch(std::uint64_t seed, int& points) {
        RuleConfig rules;
        rules.roundWindCount = 1;
        Match                      match(rules, seed);
        std::vector<AI::CpuPlayer> cpus;
        const auto                 profiles = AI::DefaultProfiles();
        for(int seat = 0; seat < 4; ++seat) {
            cpus.emplace_back(profiles[seat], seed * 10 + static_cast<std::uint64_t>(seat));
        }
        MatchTally tally;
        while(!match.IsFinished()) {
            match.StartNextRound();
            Round& round = match.CurrentRound();
            while(!round.IsFinished()) {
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
            tally.AddRound(round.Result(), 0, round.Player(0).riichi);
            match.FinishRound();
        }
        for(const Standing& s : match.Standings()) {
            if(s.seat == 0) {
                tally.Finish(s.rank, s.points);
                points = s.points;
            }
        }
        return tally;
    }
}    // namespace

TEST(Records_EveryYakuHasAHint) {
    std::set<std::string> hints;
    for(int i = 0; i < kYakuCount; ++i) {
        const std::string hint = YakuHint(static_cast<Yaku>(i));
        CHECK(!hint.empty() && Letters(hint) <= 24);
        hints.insert(hint);
    }
    CHECK(kYakuCount == 42 && hints.size() == 42);
}

TEST(Records_CountRealMatches) {
    Records records;
    int     wins = 0, dealIns = 0, rounds = 0, top = 0, best = 0;
    for(std::uint64_t seed = 1; seed <= 3; ++seed) {
        int              points = 0;
        const MatchTally tally  = PlayMatch(seed, points);
        records.Add(tally, seed % 2 == 0);
        rounds += tally.Rounds();
        dealIns += tally.DealIns();
        top = std::max(top, points);
        for(const auto& win : tally.Wins()) {
            if(!win.mine) {
                CHECK(win.points == 0 && win.tiles.empty());
                continue;
            }
            ++wins;
            best = std::max(best, win.points);
            CHECK(win.points >= 1000);
            // 書いた手牌は、読み直しても14枚いじょう
            std::string together;
            std::copy_if(win.tiles.begin(), win.tiles.end(), std::back_inserter(together), [](char c) { return c != ' '; });
            const std::size_t count = ParseTiles(together).size();
            CHECK(count >= 14 && count <= 18);
        }
    }
    CHECK(records.matches == 3 && records.requests == 1);
    CHECK(records.ranks[0] + records.ranks[1] + records.ranks[2] + records.ranks[3] == 3);
    CHECK(wins > 0 && records.wins == wins && records.dealIns == dealIns && records.rounds == rounds);
    CHECK(records.topPoints == top && records.bestPoints == best && !records.bestTiles.empty());
    CHECK(records.FoundYaku() > 0);
    CHECK(records.AverageRank() >= 1.0 && records.AverageRank() <= 4.0);

    const std::string path = TestPath();
    records.claimed        = {"Win1", "Match1"};
    CHECK(records.Save(path));
    const Records again = Records::Load(path);
    CHECK(again.yakuWins == records.yakuWins && again.ranks == records.ranks && again.claimed == records.claimed);
    CHECK(again.matches == records.matches && again.riichis == records.riichis && again.bestTiles == records.bestTiles);
    CHECK(again.bestPoints == records.bestPoints && again.topPoints == records.topPoints && again.safeMatches == records.safeMatches);
    std::filesystem::remove_all(std::filesystem::path(path).parent_path());
}

TEST(Records_StreakAndBrokenFile) {
    Records records;
    for(int rank : {1, 1, 2, 1}) {
        MatchTally tally;
        tally.Finish(rank, 30000);
        records.Add(tally, false);
    }
    CHECK(records.bestStreak == 2 && records.topStreak == 1 && records.safeMatches == 4);

    CHECK(Records::Load("no/such/file.ini").matches == 0);
    const std::string path = TestPath();
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    std::ofstream(path) << "wins=abc\nmatches=-3\nYaku.99=4\nYaku.4=7\nranks=1 2\nおかしな行\nrounds=12\n";
    const Records broken = Records::Load(path);
    CHECK(broken.wins == 0 && broken.matches == 0 && broken.rounds == 12 && broken.ranks[0] == 0);
    CHECK(broken.yakuWins[static_cast<int>(Yaku::Tanyao)] == 7 && broken.FoundYaku() == 1);
    std::filesystem::remove_all(std::filesystem::path(path).parent_path());

    records.Adopt({"国士無双"});
    CHECK(records.yakuWins[static_cast<int>(Yaku::Kokushi)] == 1);
}

TEST(Achievements_ListIsWellFormed) {
    std::set<std::string> ids, names;
    const Records         empty;
    const Clubhouse       club;
    const FriendshipBook  friends;
    for(const Achievement& a : AllAchievements()) {
        ids.insert(a.id);
        names.insert(a.name);
        CHECK(Letters(a.name) <= 10 && Letters(a.goal) <= 16);
        CHECK(a.count > 0 && a.target > 0);
        CHECK(!a.IsMet({empty, club, friends}));    // 始めたばかりでは、まだ届かない
    }
    CHECK(ids.size() == 48 && names.size() == 48);
}

TEST(Achievements_AllCanBeReached) {
    Records records;
    records.yakuWins.fill(5);
    records.matches = records.wins = records.riichis = 200;
    records.ranks                                    = {100, 40, 40, 20};
    records.bestStreak                               = 3;
    records.openWins = records.tsumoWins = records.manganWins = records.hanemanWins = records.baimanWins = 20;
    records.safeMatches = records.requests = 30;
    records.topPoints                      = 60000;
    Clubhouse club;
    for(int i = 0; i < kMaterialCount; ++i) {
        club.Add(static_cast<Material>(i), 900);
    }
    for(const Furniture& f : AllFurniture()) {
        CHECK(f.prize || club.Make(f.id));    // 挑戦状の賞品が無くても、すべての実績に届く
    }
    // テーマを一度そろえて片づける（トゲマルが来る。飾りは次で入れ替える）
    for(const char* id : {"MoonWall", "Planet", "SkyPaper", "NightFloor"}) {
        for(int i = 0; i < kSpotCount; ++i) {
            if(club.At(static_cast<Spot>(i)).empty() && club.Put(static_cast<Spot>(i), id)) {
                break;
            }
        }
    }
    CHECK(club.FinishedThemes().size() == 1);
    for(int i = 0; i < kSpotCount; ++i) {
        club.Put(static_cast<Spot>(i), "");
    }
    const char* spots[] = {"Wreath", "Abacus", "Honey", "Trophy", "Cushions", "YarnBasket", "KnitRug", "WoolCloth"};
    for(const char* id : spots) {
        for(int i = 0; i < kSpotCount; ++i) {
            if(club.At(static_cast<Spot>(i)).empty() && club.Put(static_cast<Spot>(i), id)) {
                break;
            }
        }
    }
    FriendshipBook friends;
    for(const auto& c : Character::AllCharacters()) {
        friends.Add(c.id, 500);
        for(int episode = 0; episode < kMaxFriendLevel; ++episode) {
            friends.MarkRead(c.id, episode);
        }
    }
    CHECK(CountClaimable({records, club, friends}) == 43);    // 残りは挑戦状の5つ
    const auto before30 = MetAchievements({records, club, friends});
    for(const Challenge& c : AllChallenges()) {
        records.cleared.insert(c.id);
    }
    CHECK(CountClaimable({records, club, friends}) == 48);
    const auto after30 = MetAchievements({records, club, friends});
    CHECK(before30.size() == 43 && after30.size() == 48 && !before30.contains("Host1") && after30.contains("Host1") && after30.contains("Challenge30"));

    const Achievement& first  = AllAchievements().front();
    const int          before = club.Count(first.reward);
    CHECK(Claim(first, records, club, friends));
    CHECK(club.Count(first.reward) == before + first.count);
    CHECK(!Claim(first, records, club, friends));    // 二度はもらえない
    CHECK(club.Count(first.reward) == before + first.count);
    CHECK(CountClaimable({records, club, friends}) == 47);
    CHECK(MetAchievements({records, club, friends}).size() == 48);    // 受け取った後も、届いたまま
}
