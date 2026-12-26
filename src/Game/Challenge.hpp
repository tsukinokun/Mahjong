//-------------------------------------------------------------
//! @file    Challenge.hpp
//! @brief   挑戦状。もふもふ荘の子から届く、決まりと勝つ条件の付いた対局
//!
//! 変えるのは、長さ・赤ドラ・喰いタン・持ち点の差だけ。牌の配られ方と CPU の打ち方は変えない。
//! 「挑戦ポイント」は麻雀の点とは別に数えるだけで、点数計算にはかかわらない。エンジンには依存しない。
//-------------------------------------------------------------
#pragma once
#include "Game/Achievements.hpp"
#include "Mahjong/RuleConfig.hpp"

#include <array>
#include <functional>
#include <string>
#include <vector>

namespace Mahjong::Game {
    inline constexpr int kChallengesPerHost = 3;
    inline constexpr int kChallengeSeat     = 0;    // 挑戦する人の席。出した子は席1（下家）

    struct Challenge {
        std::string id;             // 例: Minato1
        std::string host;           // 挑戦状を出した子の id
        int         number = 1;     // その子の何枚目か（1〜3）
        std::string title;          // 10文字まで
        std::string line;           // 前口上（2行、各14文字まで）
        std::string goal;           // 勝つ条件（16文字まで）
        std::string note;           // 挑戦ポイントの数え方（22文字まで。無ければ空）
        bool        tonpuu   = false;
        int         redFives = 1;       // 各色の赤5の数
        bool        openTanyao = true;
        int         handicap = 0;       // 相手より少なく始める点（1人あたり 1/3 ずつ相手へ）
        int         target   = 1;       // value がここに届けば達成
        std::function<int(const MatchTally&)>  value;     // いまの数
        std::function<bool(const MatchTally&)> failed;    // もう達成できない（無ければ最後まで分からない）
        Material    reward = Material::Yarn;
        std::string prize;          // 賞品の家具（無ければ空）

        int  RewardCount() const { return number * 2 + 3; }
        bool IsMet(const MatchTally& tally) const { return value(tally) >= target; }
        //! この挑戦の決まり（遊ぶ人の設定は使わない）
        RuleConfig Rules() const;
        //! 決まりの短い説明。例: 東風戦・赤ドラなし・-9000点から
        std::string RuleText() const;
    };

    const std::vector<Challenge>& AllChallenges();
    //! 無ければ nullptr
    const Challenge* FindChallenge(const std::string& id);
    //! その子が挑戦状を出すときの相手3匹（出した子が先頭。残りは、はじめからいる子）
    const std::array<std::string, 3>& ChallengeRivals(const std::string& host);

    //! 要る仲良しレベル（1枚目は 1、2枚目は 2、3枚目は 4）
    int ChallengeLevel(int number);
    //! ひらいているか（出した子が来ていて、仲良しレベルが足り、前の1枚を達成している）
    bool IsChallengeOpen(const Challenge& challenge, const Progress& progress);

    struct ChallengeResult {
        bool met   = false;
        bool first = false;    // はじめての達成（お礼と賞品をもらった）
    };
    //! 打ち終えた挑戦を記録に入れる。お礼と賞品は、はじめて達成したときだけ
    ChallengeResult SettleChallenge(const Challenge& challenge, const MatchTally& tally, Records& records, Clubhouse& club);
}    // namespace Mahjong::Game
