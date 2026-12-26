//-------------------------------------------------------------
//! @file    SouvenirTests.cpp
//! @brief   おみやげとお願いのテスト
//-------------------------------------------------------------
#include "Character/Characters.hpp"
#include "Game/Clubhouse.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>
#include <filesystem>
#include <map>
#include <set>

using namespace Mahjong;
using namespace Mahjong::Game;

namespace {
    int At(const Materials& m, Material kind) { return m[static_cast<int>(kind)]; }

    RoundResult WinBy(int seat, int from, std::vector<Yaku> yaku) {
        WinRecord w;
        w.seat     = seat;
        w.fromSeat = from;
        for(Yaku y : yaku) {
            w.result.yaku.push_back({y, 1});
            w.result.yakuman += IsYakuman(y) ? 1 : 0;
        }
        RoundResult r;
        r.kind = from < 0 ? RoundEndKind::Tsumo : RoundEndKind::Ron;
        r.wins.push_back(w);
        return r;
    }

    std::size_t Letters(const std::string& text) {
        return static_cast<std::size_t>(std::count_if(text.begin(), text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
    }
}    // namespace

TEST(Souvenir_EveryYakuGivesSomething) {
    std::set<Material> seen;
    for(int i = 0; i < static_cast<int>(Yaku::Count); ++i) {
        const Yaku yaku = static_cast<Yaku>(i);
        CHECK(SouvenirCount(yaku) > 0);
        CHECK(MaterialOf(yaku) != Material::Count);
        seen.insert(MaterialOf(yaku));
    }
    CHECK(seen.size() == kMaterialCount);    // どの材料も、役から手に入る
}

TEST(Souvenir_AtMostThreeKinds) {
    WinResult win;
    for(Yaku y : {Yaku::Riichi, Yaku::Tanyao, Yaku::Haku, Yaku::Sanshoku, Yaku::Honitsu, Yaku::Chanta}) {
        win.yaku.push_back({y, 1});
    }
    const Materials m = SouvenirOf(win);
    CHECK(std::count_if(m.begin(), m.end(), [](int n) { return n > 0; }) == kSouvenirKinds);
    CHECK(At(m, Material::Glass) == 4);    // 数の多いものが残る
    CHECK(At(m, Material::Ribbon) == 3);
    CHECK(At(m, Material::Button) == 3);
}

TEST(Souvenir_TallyCountsOnlyMine) {
    MatchTally tally;
    tally.AddRound(WinBy(0, 2, {Yaku::Tanyao, Yaku::Haku}), 0);
    tally.AddRound(WinBy(1, 0, {Yaku::Honitsu}), 0);
    tally.AddRound(WinBy(3, 2, {Yaku::Kokushi}), 0);
    tally.AddRound(RoundResult{}, 0);
    CHECK(At(tally.Earned(), Material::Yarn) == 1);
    CHECK(At(tally.Earned(), Material::Nut) == 2);
    CHECK(At(tally.Earned(), Material::Glass) == 0);
    CHECK(tally.Keepsakes().empty());
    CHECK(tally.DealIns() == 1);
    tally.AddRound(WinBy(0, -1, {Yaku::Kokushi}), 0);
    CHECK(tally.Keepsakes().contains(YakuName(Yaku::Kokushi)));
    tally.Finish(4);
    CHECK(At(tally.Earned(), Material::Yarn) == 2);    // 最下位でも1つ
    CHECK(RankYarn(1) == 3 && RankYarn(2) == 2 && RankYarn(3) == 1);
}

TEST(Request_ListIsConsistent) {
    std::set<std::string>      ids;
    std::map<std::string, int> from;
    std::set<int>              levels;
    for(const Request& r : AllRequests()) {
        ids.insert(r.id);
        ++from[r.from];
        levels.insert(r.level);
        CHECK(Letters(r.goal) <= 12);
        CHECK(Letters(r.line) <= 18);
        CHECK(!r.met(MatchTally{}));    // 何もしていないうちは、かなわない
    }
    CHECK(ids.size() == AllRequests().size() && ids.size() == 40);
    CHECK((levels == std::set<int>{1, 2, 3}));
    for(const auto& info : Character::AllCharacters()) {
        CHECK(from[info.id] >= 3);
    }
    CHECK(FindRequest(kFirstRequest) != nullptr);
}

TEST(Request_AnyoneOrMine) {
    MatchTally tally;
    tally.AddRound(WinBy(2, 1, {Yaku::Chiitoitsu}), 0);
    tally.AddRound(WinBy(2, 1, {Yaku::Tanyao}), 0);
    CHECK(FindRequest("Chiitoitsu")->met(tally));    // だれかの和了でよい
    CHECK(!FindRequest("Tanyao")->met(tally));       // 自分の和了が要る
    CHECK(!FindRequest("NoDealIn")->met(tally));     // 半荘が終わるまでは決まらない
    tally.Finish(3);
    CHECK(FindRequest("NoDealIn")->met(tally));
    CHECK(!FindRequest("TopTwo")->met(tally));
}

TEST(Request_NextIsFromSomeoneElse) {
    std::set<std::string> seen;
    std::string           now = kFirstRequest;
    for(std::uint64_t seed = 0; seed < 400; ++seed) {
        const Request& next = NextRequest(now, seed);
        CHECK(next.from != FindRequest(now)->from);
        now = next.id;
        seen.insert(now);
    }
    CHECK(seen.size() == AllRequests().size());
}

TEST(Request_RoomAndComeback) {
    MatchTally tally;
    tally.SetRoom({0, 3, 0, 2, 0, 0});
    CHECK(!FindRequest("RoomSea")->met(tally));    // 1局は打つ
    RoundResult lose = WinBy(1, 0, {Yaku::Tanyao});
    lose.deltas      = {-8000, 8000, 0, 0};
    tally.AddRound(lose, 0);
    CHECK(tally.LowestRank() == 4);
    CHECK(FindRequest("RoomSea")->met(tally) && !FindRequest("RoomForest")->met(tally));
    CHECK(!FindRequest("Comeback")->met(tally));
    tally.Finish(2, 31000);
    CHECK(FindRequest("Comeback")->met(tally) && FindRequest("Points30")->met(tally));

    // 家具を持っていないテーマのお願いは出ない
    for(std::uint64_t seed = 0; seed < 300; ++seed) {
        Clubhouse  club;
        MatchTally done;
        done.Finish(3);
        club.Receive(done, seed);
        CHECK(club.CurrentRequest().room == Theme::None);
    }
}

TEST(Request_AwayCharactersDoNotAsk) {
    const std::set<std::string> away = {"Kohaku", "Ame"};
    std::set<std::string>       asked;
    Clubhouse                   club;
    for(std::uint64_t seed = 0; seed < 400; ++seed) {
        MatchTally done;
        done.Finish(3);
        club.Receive(done, seed, away);
        asked.insert(club.CurrentRequest().from);
    }
    CHECK(!asked.contains("Kohaku") && !asked.contains("Ame"));
    CHECK(asked.size() == Character::AllCharacters().size() - away.size());
}

TEST(Clubhouse_ReceivesSouvenirs) {
    const std::string path = (std::filesystem::temp_directory_path() / "MahjongSouvenirTest" / "Clubhouse.ini").string();
    Clubhouse         club;
    const int         nuts = club.Count(Material::Nut);
    MatchTally        tally;
    RoundResult       round = WinBy(0, 1, {Yaku::Haku, Yaku::Daisangen});
    Meld              pon;
    pon.fromSeat = 1;
    round.wins[0].hand.melds.push_back(pon);
    tally.AddRound(round, 0);
    tally.Finish(1);
    const Request&    request = club.CurrentRequest();    // はじめは「鳴いて和了る」
    const MatchReward reward  = club.Receive(tally, 5);
    CHECK(reward.requestMet);
    CHECK(At(reward.materials, Material::Nut) == 2 + 6 + request.RewardCount());
    CHECK(club.Count(Material::Nut) == nuts + At(reward.materials, Material::Nut));
    CHECK(club.CurrentRequest().id != request.id);
    CHECK(club.Save(path));
    const Clubhouse again = Clubhouse::Load(path);
    CHECK(again.CurrentRequest().id == club.CurrentRequest().id);
    CHECK(again.Keepsakes() == club.Keepsakes() && again.Keepsakes().size() == 1);
    CHECK(again.Count(Material::Nut) == club.Count(Material::Nut));
    std::filesystem::remove_all(std::filesystem::path(path).parent_path());
}
