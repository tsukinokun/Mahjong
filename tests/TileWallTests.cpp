//-------------------------------------------------------------
//! @file    TileWallTests.cpp
//! @brief   牌・山のテスト
//-------------------------------------------------------------
#include "Mahjong/Wall.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>

using namespace Mahjong;

TEST(Tile_ParseAndNotation) {
    const auto tiles = ParseTiles("123m0p9s7z");
    CHECK(tiles.size() == 6);
    CHECK(tiles[3].type == MakeType(Suit::Pin, 5));
    CHECK(tiles[3].red);
    CHECK(ToNotation(tiles) == "1m2m3m0p9s7z");
    CHECK(ToJapanese(Types::Red) == "中");
}

TEST(Tile_DoraFromIndicator) {
    CHECK(DoraFromIndicator(MakeType(Suit::Man, 9), 4) == MakeType(Suit::Man, 1));
    CHECK(DoraFromIndicator(MakeType(Suit::Sou, 3), 4) == MakeType(Suit::Sou, 4));
    CHECK(DoraFromIndicator(Types::North, 4) == Types::East);
    CHECK(DoraFromIndicator(Types::Red, 4) == Types::White);
    CHECK(DoraFromIndicator(MakeType(Suit::Man, 1), 3) == MakeType(Suit::Man, 9));
}

TEST(Wall_FourPlayer) {
    RuleConfig rules;
    Wall       wall(rules, 12345);
    CHECK(wall.AllTiles().size() == 136);
    CHECK(wall.LiveRemaining() == 136 - 14);
    const auto& all = wall.AllTiles();
    CHECK(std::count_if(all.begin(), all.end(), [](const Tile& t) { return t.red; }) == 3);
    CHECK(wall.DoraIndicators().size() == 1);

    const Tile first = wall.Draw();
    CHECK(first.IsValid());
    CHECK(wall.LiveRemaining() == 121);
    CHECK(wall.DrawRinshan().IsValid());
    CHECK(wall.LiveRemaining() == 120);
    wall.RevealNextDora();
    CHECK(wall.DoraIndicators().size() == 2);
}

TEST(Wall_SameSeedSameOrder) {
    RuleConfig rules;
    Wall       a(rules, 7), b(rules, 7), c(rules, 8);
    CHECK(a.AllTiles() == b.AllTiles());
    CHECK(a.AllTiles() != c.AllTiles());
}

TEST(Wall_ThreePlayer) {
    RuleConfig rules;
    rules.playerCount = 3;
    Wall wall(rules, 1);
    CHECK(wall.AllTiles().size() == 108);
    for(const Tile& t : wall.AllTiles()) {
        CHECK(!(SuitOf(t.type) == Suit::Man && !IsTerminal(t.type)));
    }
}
