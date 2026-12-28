//-------------------------------------------------------------
//! @file    Action.hpp
//! @brief   プレイヤーの行動と、局の中の出来事
//!
//! 画面・CPU・将来の通信は、どれも Round::LegalActions から選んだ Action を Round::Submit へ渡すだけ。
//! Round は進行に応じて Event を積み、表示側は Round::TakeEvents で受け取って演出する。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Hand.hpp"
#include "Mahjong/Score.hpp"
#include "Mahjong/Tile.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace Mahjong {
    inline constexpr int kMaxPlayers = 4;

    enum class ActionType : std::uint8_t {
        Discard,           // 打牌
        Riichi,            // リーチ宣言して打牌（tile が捨てる牌）
        Tsumo,             // ツモ和了
        Ankan,             // 暗槓（tiles が4枚）
        Kakan,             // 加槓（tile が足す牌）
        KyuushuKyuuhai,    // 九種九牌で流す
        Kita,              // 北抜き（三人打ち。tile が抜く北）
        Ron,               // ロン
        Pon,               // ポン（tiles が手から出す2枚）
        Chi,               // チー（tiles が手から出す2枚）
        Daiminkan,         // 大明槓（tiles が手から出す3枚）
        Pass,              // 鳴き・ロンをしない
    };
    const char* ActionName(ActionType type);

    struct Action {
        ActionType        type = ActionType::Pass;
        int               seat = -1;
        Tile              tile;
        std::vector<Tile> tiles;

        bool SameAs(const Action& other) const;
    };

    enum class EventType : std::uint8_t {
        Deal,              // 配牌（seat, tiles = 13枚）
        Draw,              // ツモ（seat, tile, rinshan）
        Discard,           // 打牌（seat, tile, tsumogiri, riichi = リーチ宣言牌か）
        RiichiAccepted,    // リーチ成立（供託が出た）
        Call,              // 鳴き・カン（seat, fromSeat, meld）
        Kita,              // 北抜き（seat, tile）
        DoraRevealed,      // 新ドラ（tile = 表示牌）
        Win,               // 和了（seat, fromSeat = 放銃者 / ツモは -1, tile）
        ExhaustiveDraw,    // 荒牌流局
        AbortiveDraw,      // 途中流局（理由は RoundResult::abort）
    };

    struct Event {
        EventType         type = EventType::Draw;
        int               seat     = -1;
        int               fromSeat = -1;
        Tile              tile;
        std::vector<Tile> tiles;
        Meld              meld;
        bool              tsumogiri = false;
        bool              riichi    = false;
        bool              rinshan   = false;
    };

    //! 河の1枚
    struct RiverTile {
        Tile tile;
        bool tsumogiri = false;
        bool riichi    = false;    // リーチ宣言牌（横向きに置く）
        bool called    = false;    // 鳴かれて他家へ行った
    };

    enum class RoundEndKind : std::uint8_t { Ron, Tsumo, ExhaustiveDraw, AbortiveDraw };

    //! 途中流局の理由
    enum class AbortReason : std::uint8_t {
        NineTerminals,    // 九種九牌
        FourWinds,        // 四風連打（第一打が4人とも同じ風牌）
        FourRiichi,       // 四家立直
        FourKans,         // 四槓散了（2人以上で合わせて4回のカン）
    };
    const char* AbortName(AbortReason reason);

    struct WinRecord {
        int       seat     = -1;
        int       fromSeat = -1;    // ツモは -1
        Tile      winTile;
        Hand      hand;             // 和了牌を含む
        WinResult result;
        int       received = 0;     // 本場・供託を含めて受け取った点
        int       liable   = -1;    // 責任払いをした席（無ければ -1）
    };

    //-------------------------------------------------------------
    //! @struct  RoundResult
    //! @brief   1局の結果。deltas はリーチ棒の支払いも含めた点の増減
    //-------------------------------------------------------------
    struct RoundResult {
        RoundEndKind                  kind = RoundEndKind::ExhaustiveDraw;
        std::vector<WinRecord>        wins;
        std::array<int, kMaxPlayers>  deltas{};
        std::array<bool, kMaxPlayers> tenpai{};
        std::array<bool, kMaxPlayers> nagashi{};    // 流し満貫になった席
        AbortReason                   abort = AbortReason::NineTerminals;    // kind が AbortiveDraw のとき
        bool                          dealerContinues = false;
        int                           depositsLeft    = 0;    // 次局へ持ち越す供託（本数）
    };
}    // namespace Mahjong
