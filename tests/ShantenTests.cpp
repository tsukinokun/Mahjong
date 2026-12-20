//-------------------------------------------------------------
//! @file    ShantenTests.cpp
//! @brief   向聴数・待ち・和了分解のテスト
//-------------------------------------------------------------
#include "Mahjong/Agari.hpp"
#include "Mahjong/Shanten.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

using namespace Mahjong;

TEST(Shanten_Regular) {
    CHECK(Shanten(ParseCounts("123m456p789s1112z"), 0) == 0);
    CHECK(Shanten(ParseCounts("123m456p789s11122z"), 0) == -1);
    CHECK(Shanten(ParseCounts("123m456p789s1234z"), 0) == 2);
    CHECK(Shanten(ParseCounts("19m19p19s1234567z"), 0) == 0);    // 国士13面
    CHECK(Shanten(ParseCounts("1122m3344p5566s7z"), 0) == 0);    // 七対子
    // 副露あり: 4枚 + 副露3つ
    CHECK(RegularShanten(ParseCounts("1234m"), 3) == 0);
}

TEST(Shanten_Waits) {
    const auto chuuren = WaitingTypes(ParseCounts("1112345678999m"), 0);
    CHECK(chuuren.size() == 9);
    const auto kokushi = WaitingTypes(ParseCounts("19m19p19s1234567z"), 0);
    CHECK(kokushi.size() == 13);
    const auto ryanmen = WaitingTypes(ParseCounts("123m456p789s11z45s"), 0);
    CHECK(ryanmen.size() == 2);
}

TEST(Shanten_Ukeire) {
    const TileCounts hand = ParseCounts("1112345678999m");
    const Ukeire     u    = CalcUkeire(hand, 0, hand);
    CHECK(u.types.size() == 9);
    CHECK(u.count == 1 + 3 * 7 + 1);
}

TEST(Agari_MultipleDecompositions) {
    const auto shapes = DecomposeAgari(ParseCounts("111222333m456p55s"), {});
    CHECK(shapes.size() == 2);
    const auto seven = DecomposeAgari(ParseCounts("112233m556677p99s"), {});
    // 七対子 + 二盃口形
    CHECK(seven.size() == 2);
    CHECK(DecomposeAgari(ParseCounts("123m456p789s1123z"), {}).empty());
}
