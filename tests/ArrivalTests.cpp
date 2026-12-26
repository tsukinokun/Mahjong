//-------------------------------------------------------------
//! @file    ArrivalTests.cpp
//! @brief   あとからやって来る子たちの条件のテスト
//-------------------------------------------------------------
#include "Character/Characters.hpp"
#include "Game/Arrivals.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>

using namespace Mahjong;
using namespace Mahjong::Game;

TEST(Arrival_FirstSixAreAlwaysHere) {
    const Records        records;
    const Clubhouse      club;
    const FriendshipBook friends;
    const Progress       progress{records, club, friends};
    const auto&          all = Character::AllCharacters();
    CHECK(all.size() == 10 && AllArrivals().size() == 4);
    for(std::size_t i = 0; i < all.size(); ++i) {
        CHECK(HasArrived(all[i].id, progress) == (i < 6));    // 保存した顔ぶれの番号が変わらないよう、新しい子は末尾
        CHECK((FindArrival(all[i].id) == nullptr) == (i < 6));
    }
    CHECK(AwayCharacters(progress).size() == 4);
}

TEST(Arrival_EachConditionBringsOne) {
    Records        records;
    Clubhouse      club;
    FriendshipBook friends;
    const Progress progress{records, club, friends};
    for(int i = 0; i < 14; ++i) {
        records.yakuWins[i] = 3;
    }
    CHECK(!HasArrived("Kohaku", progress));
    records.yakuWins[20] = 1;
    CHECK(HasArrived("Kohaku", progress) && AwayCharacters(progress).size() == 3);

    friends.Add("Luka", 60);
    CHECK(!HasArrived("Ame", progress));
    friends.Add("Moko", 60);
    CHECK(HasArrived("Ame", progress) && AwayCharacters(progress).size() == 2);

    for(int i = 0; i < kMaterialCount; ++i) {
        club.Add(static_cast<Material>(i), 999);
    }
    for(const char* id : {"MoonWall", "Planet", "SkyPaper", "NightFloor"}) {
        CHECK(club.Make(id));
        for(int i = 0; i < kSpotCount; ++i) {
            if(club.At(static_cast<Spot>(i)).empty() && club.Put(static_cast<Spot>(i), id)) {
                break;
            }
        }
    }
    CHECK(HasArrived("Togemaru", progress) && !HasArrived("Rin", progress));
    club.Put(Spot::WallLeft, "");
    CHECK(club.CurrentTheme() == Theme::None && HasArrived("Togemaru", progress));    // 片づけても帰らない

    int made = 4;
    for(const Furniture& f : AllFurniture()) {
        if(made < 20 && !club.Owns(f.id) && !f.prize) {
            CHECK(!HasArrived("Rin", progress));
            CHECK(club.Make(f.id));
            ++made;
        }
    }
    CHECK(HasArrived("Rin", progress) && AwayCharacters(progress).empty());
}
