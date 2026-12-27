//-------------------------------------------------------------
//! @file    Adviser.hpp
//! @brief   人への助言（「そうだん」）。どの牌を切るとよいか、鳴くとよいかと、その理由を出す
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
        Win,       //!< 和了できる（ツモ・ロン）
        Riichi,    //!< 切ってリーチできる
        Tenpai,    //!< 切るとテンパイ（リーチはしない）
        Step,      //!< 手が一番進みやすい
        Safe,      //!< 危ない相手がいるので、安全な牌を切る
        Call,      //!< 鳴く（ポン・チー）
        Skip,      //!< 鳴かない（理由は skip）
        Kita,      //!< 北を抜く（三人打ち）
        Count,
    };

    //! 鳴かない理由
    enum class SkipReason {
        Danger,        //!< 危ない相手がいて、手が遠い
        NoProgress,    //!< 鳴いても手が進まない
        NoYaku,        //!< 鳴くと役が見込めない
        KeepClosed,    //!< 鳴かずにリーチをねらえる
    };

    //! 待ちで和了できるかの制限
    enum class WaitLimit {
        None,         //!< どの待ちでもロンできる
        Part,         //!< 役が付かない待ちがある
        TsumoOnly,    //!< 役が無く、ツモでだけ和了できる（門前なら、リーチすればロンもできる）
        Furiten,      //!< フリテン。ツモでだけ和了できる
        NoWin,        //!< 役が無く、ツモでも和了できない
    };

    //! テンパイの待ちと、和了できるかどうか（海底などの偶然の役は数えない）
    struct WaitCheck {
        std::vector<TileType> types;
        std::vector<int>      left;              // 見えていない枚数
        std::vector<bool>     yaku;              // ロンで役が付くか（フリテンは見ない）
        WaitLimit             limit = WaitLimit::None;
        bool operator==(const WaitCheck&) const = default;
    };
    //! 今の手（13枚）の待ち。discard があれば、それを切った後の待ち。テンパイでなければ types が空
    WaitCheck CheckWaits(const Round& round, int seat, const Tile* discard);

    struct Advice {
        AdviceKind kind    = AdviceKind::Step;
        Action     action;             // すすめる行動。打牌かリーチなら tile が切る牌
        int        shanten = 0;        // 切った後の向聴数
        int        left    = 0;        // 有効牌（テンパイなら待ち）の残り枚数。Safe では使わない
        int        danger  = 0;        // 切る牌の危険度（DangerOf の値）
        WaitLimit  limit   = WaitLimit::None;             // テンパイのとき、和了できるかの制限
        SkipReason skip    = SkipReason::NoProgress;      // Skip の理由
        bool       yakuhai = false;                       // Call で、役牌の役が付くか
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
    //! ほかの人の捨て牌に、鳴くか・ロンするかの助言。選ぶ場面でなければ無し
    std::optional<Advice> AdviseResponse(const Round& round, int seat, const std::vector<Action>& legal);
}    // namespace Mahjong::AI
