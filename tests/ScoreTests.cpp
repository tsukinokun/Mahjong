//-------------------------------------------------------------
//! @file    ScoreTests.cpp
//! @brief   役・符・点数のテスト（点数は一般的な点数表の値）
//-------------------------------------------------------------
#include "Mahjong/Score.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>
#include <string>

using namespace Mahjong;

namespace {
    //! 門前の13枚（+副露）と和了牌から手を作る
    Hand MakeHand(std::string_view concealed, std::string_view win, Tile& winTile) {
        Hand hand;
        hand.concealed = ParseTiles(std::string(concealed) + std::string(win));
        winTile        = hand.concealed.back();
        hand.Sort();
        return hand;
    }

    Meld MakeMeld(MeldType type, std::string_view tiles, int from) {
        Meld meld;
        meld.type       = type;
        meld.tiles      = ParseTiles(tiles);
        meld.calledTile = meld.tiles.front();
        meld.fromSeat   = from;
        // 門前の牌と id が重ならないよう「何枚目」を 3 に寄せる
        for(Tile& t : meld.tiles) {
            t.id = static_cast<std::uint8_t>(t.type * 4 + 3);
        }
        return meld;
    }

    bool HasYaku(const WinResult& r, Yaku yaku) {
        return std::any_of(r.yaku.begin(), r.yaku.end(), [yaku](const YakuEntry& e) { return e.yaku == yaku; });
    }

    WinContext Child(bool tsumo) {
        WinContext ctx;
        ctx.tsumo     = tsumo;
        ctx.seatWind  = 1;
        ctx.roundWind = 0;
        return ctx;
    }
}    // namespace

TEST(Score_PinfuTanyaoRon) {
    Tile       win;
    const Hand hand = MakeHand("234567m234p67s55p", "8s", win);
    const auto r    = EvaluateWin(hand, win, Child(false), RuleConfig{});
    CHECK(r.valid);
    CHECK(HasYaku(r, Yaku::Pinfu));
    CHECK(HasYaku(r, Yaku::Tanyao));
    CHECK(r.han == 2);
    CHECK(r.fu == 30);
    CHECK(r.ronPayment == 2000);
}

TEST(Score_PinfuTsumo) {
    Tile       win;
    const Hand hand = MakeHand("234567m234p67s55p", "8s", win);
    const auto r    = EvaluateWin(hand, win, Child(true), RuleConfig{});
    CHECK(r.han == 3);
    CHECK(r.fu == 20);
    CHECK(r.tsumoDealerPayment == 1300);
    CHECK(r.tsumoChildPayment == 700);
    CHECK(r.Total(true, false, 4) == 2700);
}

TEST(Score_ManganWithDora) {
    Tile       win;
    const Hand hand = MakeHand("234567m234p67s55p", "8s", win);
    WinContext ctx  = Child(true);
    ctx.doraIndicators = {MakeType(Suit::Pin, 4)};    // ドラ 5p が2枚
    const auto r       = EvaluateWin(hand, win, ctx, RuleConfig{});
    CHECK(r.dora == 2);
    CHECK(r.han == 5);
    CHECK(r.limit == LimitKind::Mangan);
    CHECK(r.tsumoDealerPayment == 4000);
    CHECK(r.tsumoChildPayment == 2000);
}

TEST(Score_RedFiveCounts) {
    Tile       win;
    const Hand hand = MakeHand("234567m234p67s50p", "8s", win);
    const auto r    = EvaluateWin(hand, win, Child(false), RuleConfig{});
    CHECK(r.aka == 1);
    CHECK(r.han == 3);
    CHECK(r.ronPayment == 3900);
}

TEST(Score_DealerDaisangen) {
    Tile       win;
    const Hand hand = MakeHand("555666777z123m9m", "9m", win);
    WinContext ctx;
    ctx.seatWind = 0;
    const auto r = EvaluateWin(hand, win, ctx, RuleConfig{});
    CHECK(r.yakuman == 1);
    CHECK(HasYaku(r, Yaku::Daisangen));
    CHECK(r.ronPayment == 48000);
}

TEST(Score_ChiitoitsuRiichi) {
    Tile       win;
    const Hand hand = MakeHand("1122m3344p5566s7z", "7z", win);
    WinContext ctx  = Child(false);
    ctx.riichi      = true;
    const auto r    = EvaluateWin(hand, win, ctx, RuleConfig{});
    CHECK(HasYaku(r, Yaku::Chiitoitsu));
    CHECK(r.fu == 25);
    CHECK(r.han == 3);
    CHECK(r.ronPayment == 3200);
}

TEST(Score_OpenHakuTanki) {
    Tile win;
    Hand hand = MakeHand("123m456p789s1s", "1s", win);
    hand.melds.push_back(MakeMeld(MeldType::Pon, "555z", 2));
    const auto r = EvaluateWin(hand, win, Child(false), RuleConfig{});
    CHECK(r.valid);
    CHECK(HasYaku(r, Yaku::Haku));
    CHECK(r.fu == 30);
    CHECK(r.han == 1);
    CHECK(r.ronPayment == 1000);
}

TEST(Score_NoYakuIsInvalid) {
    Tile win;
    Hand hand = MakeHand("456p789s234s1z", "1z", win);
    hand.melds.push_back(MakeMeld(MeldType::Chi, "123m", 0));
    const auto r = EvaluateWin(hand, win, Child(false), RuleConfig{});
    CHECK(!r.valid);
}

TEST(Score_RiichiConcealedTripletFu) {
    Tile       win;
    const Hand hand = MakeHand("111m23p567p789s99s", "4p", win);
    WinContext ctx  = Child(false);
    ctx.riichi      = true;
    const auto r    = EvaluateWin(hand, win, ctx, RuleConfig{});
    CHECK(r.han == 1);
    CHECK(r.fu == 40);
    CHECK(r.ronPayment == 1300);
}

TEST(Score_ToitoiSanankouShanponRon) {
    Tile       win;
    const Hand hand = MakeHand("222m333p444s55s77s", "7s", win);
    const auto r    = EvaluateWin(hand, win, Child(false), RuleConfig{});
    CHECK(HasYaku(r, Yaku::Toitoi));
    CHECK(HasYaku(r, Yaku::Sanankou));
    CHECK(!HasYaku(r, Yaku::Suuankou));
    CHECK(r.limit == LimitKind::Mangan);
    CHECK(r.ronPayment == 8000);
}

TEST(Score_SuuankouTsumo) {
    Tile       win;
    const Hand hand = MakeHand("222m333p444s55s77s", "7s", win);
    const auto r    = EvaluateWin(hand, win, Child(true), RuleConfig{});
    CHECK(HasYaku(r, Yaku::Suuankou));
    CHECK(r.tsumoDealerPayment == 16000);
    CHECK(r.tsumoChildPayment == 8000);
}

TEST(Score_RyanpeikouBeatsChiitoitsu) {
    Tile       win;
    const Hand hand = MakeHand("112233m556677p9s", "9s", win);
    const auto r    = EvaluateWin(hand, win, Child(false), RuleConfig{});
    CHECK(HasYaku(r, Yaku::Ryanpeikou));
    CHECK(!HasYaku(r, Yaku::Chiitoitsu));
    CHECK(r.ronPayment == 5200);
}

TEST(Score_Chuuren) {
    Tile       win;
    const Hand hand = MakeHand("1112345678999m", "5m", win);
    const auto r    = EvaluateWin(hand, win, Child(true), RuleConfig{});
    CHECK(HasYaku(r, Yaku::Chuuren));
    CHECK(r.yakuman == 1);
    RuleConfig doubleRules;
    doubleRules.doubleYakuman = true;
    CHECK(EvaluateWin(hand, win, Child(true), doubleRules).yakuman == 2);
}

TEST(Score_OpenSanshokuIsOneHan) {
    Tile win;
    Hand hand = MakeHand("123p123s45m99s", "6m", win);
    hand.melds.push_back(MakeMeld(MeldType::Chi, "123m", 0));
    const auto r = EvaluateWin(hand, win, Child(false), RuleConfig{});
    CHECK(HasYaku(r, Yaku::Sanshoku));
    CHECK(r.han == 1);
    CHECK(r.fu == 30);
    CHECK(r.ronPayment == 1000);
}

TEST(Score_Junchan) {
    Tile       win;
    const Hand hand = MakeHand("123m789m123p789s1s", "1s", win);
    const auto r    = EvaluateWin(hand, win, Child(false), RuleConfig{});
    CHECK(HasYaku(r, Yaku::Junchan));
    CHECK(!HasYaku(r, Yaku::Chanta));
    CHECK(r.han == 3);
    CHECK(r.ronPayment == 5200);
}

TEST(Score_OpenHonitsuIttsuChun) {
    Tile win;
    Hand hand = MakeHand("123m456m789m1m", "1m", win);
    hand.melds.push_back(MakeMeld(MeldType::Pon, "777z", 3));
    const auto r = EvaluateWin(hand, win, Child(false), RuleConfig{});
    CHECK(HasYaku(r, Yaku::Honitsu));
    CHECK(HasYaku(r, Yaku::Ittsu));
    CHECK(HasYaku(r, Yaku::Chun));
    CHECK(r.han == 4);
    CHECK(r.fu == 30);
    CHECK(r.ronPayment == 7700);
}

TEST(Score_Kokushi) {
    Tile       win;
    const Hand hand = MakeHand("19m19p19s1234566z", "7z", win);
    const auto r    = EvaluateWin(hand, win, Child(false), RuleConfig{});
    CHECK(HasYaku(r, Yaku::Kokushi));
    CHECK(r.ronPayment == 32000);
}
