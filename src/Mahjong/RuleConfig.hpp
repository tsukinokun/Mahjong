//-------------------------------------------------------------
//! @file    RuleConfig.hpp
//! @brief   ルール設定。人数（4/3）と細則をここに集める
//-------------------------------------------------------------
#pragma once
#include <array>

namespace Mahjong {
    //-------------------------------------------------------------
    //! @struct  RuleConfig
    //! @brief   対局のルール。既定値は一般的な四人打ち半荘戦
    //-------------------------------------------------------------
    struct RuleConfig {
        int  playerCount           = 4;        // 4 または 3（三人打ちは萬子 2〜8 を抜き、チーが無く、北を抜ける）
        int  redFivesPerSuit       = 1;        // 赤5の枚数（各色）。0 で赤なし
        bool openTanyao            = true;     // 喰いタン
        bool doubleRon             = false;    // false = 頭ハネ。true なら、ロンした全員が和了る（積み棒と供託は打った人に近い人だけ）
        int  roundWindCount        = 2;        // 1 = 東風戦、2 = 半荘戦
        int  startingPoints        = 25000;    // 持ち点
        std::array<int, 4> startingBonus = {0, 0, 0, 0};    // 席ごとの持ち点の増減（合わせて 0 にする。挑戦状の差）
        int  returnPoints          = 30000;    // 返し（オカの計算に使う）
        std::array<int, 4> uma     = {20, 10, -10, -20};    // 順位ごとのウマ（千点単位）
        bool bustEnds              = true;     // 飛び（0点未満で終了）
        bool abortiveNineTerminals = true;     // 九種九牌
        bool abortiveDraws         = true;     // 四風連打・四家立直・四槓散了（三人打ちは四槓散了だけ）
        bool nagashiMangan         = true;     // 流し満貫
        bool yakumanLiability      = true;     // 大三元・大四喜の責任払い
        bool extraWind             = false;    // だれも返しの点に届かなければ、もう1場だけ続ける（半荘戦の西入）
        bool singleRound           = false;    // 一局戦（途中流局だけは打ち直す）
        int  initialDora           = 1;        // 始めにめくるドラ表示牌の数（2 = Wドラ）
        bool wareme                = false;    // 割れ目（局ごとに1人、和了の支払いと受け取りが2倍になる）
        int  notenPenaltyTotal     = 3000;     // 流局時のノーテン罰符の合計
        int  riichiDeposit         = 1000;     // リーチ棒
        int  honbaRonBonus         = 300;      // 積み棒1本あたり（ロンの合計。ツモはほかの全員で等分）
        bool kazoeYakuman          = true;     // 13翻以上を役満とする
        bool doubleYakuman         = false;    // 純正九蓮・国士13面・四暗刻単騎・大四喜を2倍役満にするか

        //! 点の動きが大きくなる特別ルールか（持ち点の最高記録には入れない）
        bool IsSpecial() const { return initialDora > 1 || wareme; }

        //! 三人打ちの標準のルール（35000点持ち40000点返し、ツモ損あり、積み棒は1人100点ずつ）
        static RuleConfig ThreePlayers() {
            RuleConfig rules;
            rules.playerCount       = 3;
            rules.startingPoints    = 35000;
            rules.returnPoints      = 40000;
            rules.uma               = {15, 0, -15, 0};
            rules.notenPenaltyTotal = 2000;
            rules.honbaRonBonus     = 200;
            return rules;
        }
    };
}    // namespace Mahjong
