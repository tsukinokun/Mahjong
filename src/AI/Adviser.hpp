//-------------------------------------------------------------
//! @file    Adviser.hpp
//! @brief   人への助言（「そうだん」）。自分の番に、どの牌を切るとよいかと、その理由を出す
//!
//! CPU と同じ打牌の評価を使う。自分の手と見えている牌だけで決め、相手の手や山は見ない。
//! キャラクターによって中身は変わらない（話し方だけ変わる。Character/AdviceLines.hpp）。
//-------------------------------------------------------------
#pragma once
#include "AI/CpuPlayer.hpp"

#include <optional>
#include <vector>

namespace Mahjong::AI {
    enum class AdviceKind {
        Win,       //!< ツモ和了できる
        Riichi,    //!< 切ってリーチできる
        Tenpai,    //!< 切るとテンパイ（リーチはしない）
        Step,      //!< 手が一番進みやすい
        Safe,      //!< 危ない相手がいるので、安全な牌を切る
        Count,
    };

    struct Advice {
        AdviceKind kind    = AdviceKind::Step;
        Action     action;             // すすめる行動。打牌かリーチなら tile が切る牌
        int        shanten = 0;        // 切った後の向聴数
        int        left    = 0;        // 有効牌（テンパイなら待ち）の残り枚数。Safe では使わない
        int        danger  = 0;        // 切る牌の危険度（DangerOf の値）
        bool       furiten = false;    // テンパイだが、待ちを自分で捨てていてロンできない
    };

    inline constexpr int kRiskyDanger = 5;    // これ以上なら「あぶないかも」と伝える

    enum class TileSafety {
        Safe,       //!< 危ない相手には当たらない（現物と、リーチの後に通った牌）
        Unclear,    //!< どちらとも言えない（筋・見えている枚数の多い字牌など）
        Risky,      //!< 当たるかもしれない
    };
    //! その牌を切る危なさ。HasThreat が true のときに使う
    TileSafety SafetyOf(const Round& round, int seat, TileType type);

    //! 自分の番の助言。切る牌を選ぶ場面でなければ（ツモ切りしかできないときも）無し
    std::optional<Advice> AdviseSelfTurn(const Round& round, int seat, const std::vector<Action>& legal);
}    // namespace Mahjong::AI
