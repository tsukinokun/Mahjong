//-------------------------------------------------------------
//! @file    Souvenir.hpp
//! @brief   対局のおみやげ（和了った役 → 材料）と、お客さんのお願い
//!
//! 対局を見て数えるだけで、牌・点数・CPU の手には一切かかわらない。エンジンには依存しない。
//-------------------------------------------------------------
#pragma once
#include "Game/Furniture.hpp"
#include "Mahjong/Action.hpp"

#include <cstdint>
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace Mahjong::Game {
    inline constexpr int kSouvenirKinds = 3;    // 1回の和了でもらえる材料の種類

    //! その役でもらえる材料
    Material MaterialOf(Yaku yaku);
    //! その役でもらえる数。よく出る役は1個、出にくい役は2〜4個、役満は6個
    int SouvenirCount(Yaku yaku);
    //! 1回の和了のおみやげ（役ごとの材料を足したもの）
    Materials SouvenirOf(const WinResult& result);
    //! 半荘を打ち終えた順位のおみやげ（毛糸の数）
    int RankYarn(int rank);

    //-------------------------------------------------------------
    //! @class   MatchTally
    //! @brief   半荘のあいだの、おみやげとお願いのための記録
    //-------------------------------------------------------------
    class MatchTally {
    public:
        struct Win {
            bool              mine  = false;
            bool              tsumo = false;
            bool              open  = false;    // 鳴いているか
            int               dora  = 0;        // 赤・裏も含む
            LimitKind         limit = LimitKind::None;
            std::vector<Yaku> yaku;
        };

        //! 1局の結果を足す。seat は人の席
        void AddRound(const RoundResult& result, int seat);
        //! 半荘が終わった。順位のおみやげを足す
        void Finish(int rank);

        const Materials&             Earned() const { return m_earned; }
        const std::set<std::string>& Keepsakes() const { return m_keepsakes; }    // 和了った役満の名前
        const std::vector<Win>&      Wins() const { return m_wins; }
        int                          DealIns() const { return m_dealIns; }
        int                          Rank() const { return m_rank; }    // 終わるまで 0

        //! 条件に合う和了の数
        int CountWins(const std::function<bool(const Win&)>& match) const;

    private:
        Materials             m_earned{};
        std::set<std::string> m_keepsakes;
        std::vector<Win>      m_wins;
        int                   m_dealIns = 0;
        int                   m_rank    = 0;
    };

    //-------------------------------------------------------------
    //! @struct  Request
    //! @brief   お客さんのお願い。半荘ごとに1つ
    //-------------------------------------------------------------
    struct Request {
        std::string                            id;
        std::string                            from;     // 頼んだ子の id
        std::string                            goal;     // すること（12文字まで）
        std::string                            line;     // その子の言葉（18文字まで）
        int                                    level  = 1;    // 1〜3
        Material                               reward = Material::Yarn;
        std::function<bool(const MatchTally&)> met;

        int RewardCount() const { return level * 2 + 1; }
    };

    //-------------------------------------------------------------
    //! @struct  MatchReward
    //! @brief   半荘の終わりにもらうもの（和了・順位・お願いのお礼を合わせた数）
    //-------------------------------------------------------------
    struct MatchReward {
        Materials materials{};
        bool      requestMet = false;
    };
    MatchReward SettleMatch(const MatchTally& tally, const Request& request);

    const std::vector<Request>& AllRequests();
    //! 無ければ nullptr
    const Request* FindRequest(const std::string& id);
    //! 始めたばかりの部屋に出ているお願い
    inline constexpr const char* kFirstRequest = "OpenWin";
    //! 次のお願い。いまと同じもの・同じ子は続けて出さない
    const Request& NextRequest(const std::string& current, std::uint64_t seed);
}    // namespace Mahjong::Game
