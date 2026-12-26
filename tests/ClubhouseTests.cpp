//-------------------------------------------------------------
//! @file    ClubhouseTests.cpp
//! @brief   「もふもふ荘」の材料・家具・飾り付けのテスト
//-------------------------------------------------------------
#include "Character/Characters.hpp"
#include "Game/Clubhouse.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <numeric>
#include <set>
#include <sstream>

using namespace Mahjong;
using namespace Mahjong::Game;

namespace {
    std::string ClubPath() { return (std::filesystem::temp_directory_path() / "MahjongClubhouseTest" / "Clubhouse.ini").string(); }

    Clubhouse RichClub() {
        Clubhouse club;
        for(int i = 0; i < kMaterialCount; ++i) {
            club.Add(static_cast<Material>(i), 99);
        }
        return club;
    }
}    // namespace

TEST(Furniture_ListIsConsistent) {
    CHECK(AllFurniture().size() == 18);
    std::set<std::string> ids;
    std::set<Place>       places;
    Materials             used{};
    for(const Furniture& f : AllFurniture()) {
        ids.insert(f.id);
        places.insert(f.place);
        const int total = std::accumulate(f.cost.begin(), f.cost.end(), 0);
        CHECK(total >= 4 && total <= 7);
        CHECK(std::all_of(f.cost.begin(), f.cost.end(), [](int n) { return n >= 0; }));
        CHECK(std::count_if(f.cost.begin(), f.cost.end(), [](int n) { return n > 0; }) <= 3);    // 札に並ぶのは3つまで
        CHECK(std::count_if(f.name.begin(), f.name.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }) <= 9);
        // 大好きな子のひとことは、2行・各12文字まで
        CHECK(f.praise.empty() == f.likedBy.empty());
        std::istringstream rows(f.praise);
        std::string        row;
        int                rowCount = 0;
        while(std::getline(rows, row)) {
            ++rowCount;
            CHECK(!row.empty() && std::count_if(row.begin(), row.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }) <= 12);
        }
        CHECK(rowCount <= 2);
        for(int i = 0; i < kMaterialCount; ++i) {
            used[i] += f.cost[i];
        }
    }
    CHECK(ids.size() == AllFurniture().size());
    CHECK(places.size() == 5);
    CHECK(std::all_of(used.begin(), used.end(), [](int n) { return n > 0; }));    // 使い道の無い材料は無い
    for(const auto& info : Character::AllCharacters()) {
        CHECK(std::count_if(AllFurniture().begin(), AllFurniture().end(), [&](const Furniture& f) { return f.likedBy == info.id; }) == 2);
    }
}

TEST(Clubhouse_WelcomeGiftMakesSomething) {
    Clubhouse club;
    CHECK(club.Make("Wreath"));
    CHECK(club.Make("YarnBasket"));
}

TEST(Clubhouse_MakeSpendsMaterials) {
    Clubhouse club;
    CHECK(!club.Make("StarLamp"));    // 星のかけらが無い
    CHECK(!club.Make("NoSuchThing"));
    CHECK(!club.Owns("StarLamp") && club.Count(Material::Yarn) == 5);
    club.Add(Material::Star, 4);
    club.Add(Material::Glass, 1);
    CHECK(club.Make("StarLamp"));
    CHECK(club.Owns("StarLamp") && club.Count(Material::Star) == 0 && club.Count(Material::Glass) == 0);
    club.Add(Material::Star, 9);
    club.Add(Material::Glass, 9);
    CHECK(!club.Make("StarLamp"));    // 2つは作れない
    CHECK(club.Count(Material::Star) == 9);
}

TEST(Clubhouse_PutChecksPlaceAndMoves) {
    Clubhouse club = RichClub();
    CHECK(!club.Put(Spot::WallLeft, "Clock"));    // まだ持っていない
    CHECK(club.Make("Clock") && club.Make("Honey"));
    CHECK(!club.Put(Spot::ShelfLeft, "Clock"));
    CHECK(club.Put(Spot::WallLeft, "Clock"));
    CHECK(club.Put(Spot::WallRight, "Clock"));
    CHECK(club.At(Spot::WallLeft).empty() && club.At(Spot::WallRight) == "Clock");
    CHECK(!club.HasFavoriteOf("Shion"));
    CHECK(club.Put(Spot::ShelfRight, "Honey") && club.HasFavoriteOf("Shion"));
    CHECK(club.Put(Spot::ShelfRight, "") && !club.HasFavoriteOf("Shion"));
    CHECK(!club.HasFavoriteOf(""));
}

TEST(Clubhouse_AllFurnitureFitsSomewhere) {
    Clubhouse club = RichClub();
    for(const Furniture& f : AllFurniture()) {
        CHECK(club.Make(f.id));
        bool put = false;
        for(int i = 0; i < kSpotCount && !put; ++i) {
            put = club.Put(static_cast<Spot>(i), f.id);
        }
        CHECK(put);
    }
}

TEST(Clubhouse_SaveAndLoad) {
    std::filesystem::remove_all(std::filesystem::path(ClubPath()).parent_path());
    CHECK(Clubhouse::Load(ClubPath()).Count(Material::Yarn) == 5);    // 記録が無ければ始めたばかり
    Clubhouse club = RichClub();
    CHECK(club.Make("Clock") && club.Make("KnitRug") && club.Put(Spot::WallRight, "Clock"));
    CHECK(club.Save(ClubPath()));
    const Clubhouse loaded = Clubhouse::Load(ClubPath());
    for(int i = 0; i < kMaterialCount; ++i) {
        CHECK(loaded.Count(static_cast<Material>(i)) == club.Count(static_cast<Material>(i)));
    }
    CHECK(loaded.Owns("Clock") && loaded.Owns("KnitRug") && !loaded.Owns("Honey"));
    CHECK(loaded.At(Spot::WallRight) == "Clock" && loaded.At(Spot::Rug).empty());

    {    // こわれた行・知らない名前・持っていない家具は飛ばす
        std::ofstream file(ClubPath(), std::ios::trunc);
        file << "???\nMaterial.Yarn=-5\nMaterial.Nut=abc\nOwn=Dragon\nSpot.WallLeft=Clock\nMaterial.Star=7\n";
    }
    const Clubhouse broken = Clubhouse::Load(ClubPath());
    CHECK(broken.Count(Material::Yarn) == 0 && broken.Count(Material::Nut) == 4 && broken.Count(Material::Star) == 7);
    CHECK(!broken.Owns("Dragon") && broken.At(Spot::WallLeft).empty());
    std::filesystem::remove_all(std::filesystem::path(ClubPath()).parent_path());
}
