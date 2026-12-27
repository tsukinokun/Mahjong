//-------------------------------------------------------------
//! @file    Score.hpp
//! @brief   和了の評価（役・符・翻・点数）
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Agari.hpp"
#include "Mahjong/Hand.hpp"
#include "Mahjong/RuleConfig.hpp"
#include "Mahjong/Yaku.hpp"

#include <cstdint>
#include <vector>

namespace Mahjong {
    enum class LimitKind : std::uint8_t { None, Mangan, Haneman, Baiman, Sanbaiman, KazoeYakuman, Yakuman };
    const char* LimitName(LimitKind limit);

    //-------------------------------------------------------------
    //! @struct  WinResult
    //! @brief   和了1回の評価結果。支払いは本場・供託を含まない
    //-------------------------------------------------------------
    struct WinResult {
        bool                   valid = false;    // 役があり和了として成り立つか
        AgariForm              form  = AgariForm::Regular;
        WaitKind               wait  = WaitKind::Tanki;
        std::vector<YakuEntry> yaku;
        int                    yakuman = 0;      // 役満の倍数
        int                    han     = 0;      // ドラを含む翻
        int                    fu      = 0;
        int                    dora = 0, aka = 0, ura = 0;
        int                    nuki = 0;         // 抜いた北の枚数（1枚で1翻）
        int                    basePoints = 0;   // 基本点（符 * 2^(翻+2)、満貫以上は上限の値）
        LimitKind              limit      = LimitKind::None;

        int ronPayment         = 0;    // ロン: 放銃者が払う
        int tsumoDealerPayment = 0;    // 子のツモ: 親が払う
        int tsumoChildPayment  = 0;    // ツモ: 子が1人あたり払う（親のツモなら全員）

        //! 和了者が受け取る合計（本場・供託を除く）
        int Total(bool tsumo, bool dealer, int playerCount) const;
    };

    //! 和了を評価する。hand.concealed は和了牌を含む（ツモ・ロンとも）
    WinResult EvaluateWin(const Hand& hand, const Tile& winTile, const WinContext& context, const RuleConfig& rules);

    //! 符を数える（評価の途中で使う。テスト用に公開）
    int CalcFu(const AgariShape& shape, const WaitChoice& wait, const Hand& hand, const WinContext& context, bool pinfu);

    //! 100点単位に切り上げる
    constexpr int RoundUp100(int points) { return (points + 99) / 100 * 100; }
}    // namespace Mahjong
