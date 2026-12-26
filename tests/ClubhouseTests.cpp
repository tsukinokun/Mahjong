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
            club.Add(static_cast<Material>(i), 999);
        }
        return club;
    }
}    // namespace

TEST(Furniture_ListIsConsistent) {
    CHECK(AllFurniture().size() == 72);
    std::set<std::string> ids;
    std::set<Place>       places;
    Materials             used{};
    for(const Furniture& f : AllFurniture()) {
        ids.insert(f.id);
        places.insert(f.place);
        const int total = std::accumulate(f.cost.begin(), f.cost.end(), 0);
        CHECK(f.prize ? total == 0 : total >= 4 && total <= 9);    // 賞品は材料では作れない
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
    CHECK(places.size() == 7);
    CHECK(std::all_of(used.begin(), used.end(), [](int n) { return n > 0; }));    // 使い道の無い材料は無い
    for(const auto& info : Character::AllCharacters()) {
        CHECK(std::count_if(AllFurniture().begin(), AllFurniture().end(), [&](const Furniture& f) { return f.likedBy == info.id && !f.prize; }) == 2);
        CHECK(std::count_if(AllFurniture().begin(), AllFurniture().end(), [&](const Furniture& f) { return f.likedBy == info.id && f.prize; }) == 1);
    }
}

TEST(Theme_EveryThemeCanBeFinished) {
    for(int t = 0; t < kThemeCount; ++t) {
        const Theme theme = static_cast<Theme>(t);
        Clubhouse   club  = RichClub();
        club.Add(Material::Yarn, 900);
        int papers = 0;
        for(const Furniture& f : AllFurniture()) {
            if(f.theme != theme || f.prize) {    // 賞品が無くても、どのテーマもそろえられる
                continue;
            }
            papers += f.place == Place::Wallpaper || f.place == Place::Flooring ? 1 : 0;
            CHECK(club.Make(f.id));
            CHECK(club.CurrentTheme() == Theme::None || club.CurrentTheme() == theme);
            for(int i = 0; i < kSpotCount; ++i) {
                if(club.At(static_cast<Spot>(i)).empty() && club.Put(static_cast<Spot>(i), f.id)) {
                    break;
                }
            }
        }
        CHECK(papers == 2);    // 壁紙と床が1つずつ
        CHECK(club.ThemeCount(theme) >= kThemeNeeds && club.CurrentTheme() == theme);
        CHECK(club.FinishedThemes().contains(theme) && club.FinishedThemes().size() == 1);
        for(int i = 0; i < kSpotCount; ++i) {
            club.Put(static_cast<Spot>(i), "");
        }
        CHECK(club.CurrentTheme() == Theme::None && club.FinishedThemes().contains(theme));    // 片づけても、そろえたことは残る
    }
}

TEST(Theme_RoomRequestIsPossible) {    // 部屋のお願いは、いちどに飾れる数がそろってから
    const Request* request = FindRequest("RoomJapanese");
    CHECK(request != nullptr && request->room == Theme::Japanese);
    Clubhouse club   = RichClub();
    int       shelves = 0;
    for(const Furniture& f : AllFurniture()) {
        if(f.theme == Theme::Japanese && f.place == Place::Shelf && !f.prize) {
            CHECK(club.Make(f.id));
            ++shelves;
        }
    }
    CHECK(shelves >= 3 && !club.CanAsk(*request));    // たなは2か所しかない
    CHECK(club.Make("WashiPaper") && club.CanAsk(*request));
}

TEST(Theme_PapersCount) {    // 札に同じテーマの名前が付くので、壁紙と床も数に入る
    Clubhouse club = RichClub();
    for(const char* id : {"MoonWall", "Planet", "SkyPaper", "NightFloor"}) {
        CHECK(club.Make(id));
    }
    CHECK(club.Put(Spot::WallLeft, "MoonWall") && club.Put(Spot::ShelfLeft, "Planet") && club.Put(Spot::Wallpaper, "SkyPaper"));
    CHECK(club.ThemeCount(Theme::Sky) == 3 && club.CurrentTheme() == Theme::None);
    CHECK(club.Put(Spot::Flooring, "NightFloor") && club.CurrentTheme() == Theme::Sky);
    CHECK(club.FinishedThemes().contains(Theme::Sky));
}

TEST(Clubhouse_LayoutsAreKept) {
    Clubhouse club = RichClub();
    CHECK(club.Make("Clock") && club.Make("Honey") && club.Make("SkyPaper"));
    CHECK(!club.HasLayout(0) && !club.UseLayout(0));
    CHECK(club.Put(Spot::WallLeft, "Clock") && club.Put(Spot::Wallpaper, "SkyPaper"));
    club.SaveLayout(1);
    CHECK(club.Put(Spot::WallLeft, "") && club.Put(Spot::Wallpaper, "") && club.Put(Spot::ShelfLeft, "Honey"));
    CHECK(club.LayoutSize(1) == 2);
    CHECK(club.Save(ClubPath()));
    Clubhouse again = Clubhouse::Load(ClubPath());
    CHECK(again.LayoutSize(0) == 0 && again.LayoutSize(1) == 2 && again.At(Spot::ShelfLeft) == "Honey");
    CHECK(again.UseLayout(1));
    CHECK(again.At(Spot::WallLeft) == "Clock" && again.At(Spot::Wallpaper) == "SkyPaper" && again.At(Spot::ShelfLeft).empty());
    {    // 持っていない家具・場所の合わない家具は、控えに読み込まない
        std::ofstream file(ClubPath(), std::ios::trunc);
        file << "Own=Clock\nLayout.0.WallLeft=Clock\nLayout.0.ShelfLeft=Clock\nLayout.0.ShelfRight=Honey\nLayout.9.WallLeft=Clock\nTheme=Sky\nTheme=Nowhere\n";
    }
    const Clubhouse broken = Clubhouse::Load(ClubPath());
    CHECK(broken.LayoutSize(0) == 1 && broken.FinishedThemes().size() == 1);
    std::filesystem::remove_all(std::filesystem::path(ClubPath()).parent_path());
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
        CHECK(!f.prize || !club.Make(f.id));
        CHECK(f.prize ? club.Win(f.id) : !club.Win(f.id) && club.Make(f.id));
        CHECK(!club.Win(f.id));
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
