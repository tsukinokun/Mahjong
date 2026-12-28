//-------------------------------------------------------------
//! @file    Souvenir.hpp
//! @brief   対局のおみやげ（和了った役 → 材料）と、お客さんのお願い
//!
//! 対局を見て数えるだけで、牌・点数・CPU の手には一切かかわらない。エンジンには依存しない。
//-------------------------------------------------------------
#pragma once
#include "Game/Furniture.hpp"
#include "Mahjong/Action.hpp"
#include "Mahjong/RuleConfig.hpp"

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
            int               dora  = 0;        // 赤・裏・抜いた北も含む
            LimitKind         limit = LimitKind::None;
            std::vector<Yaku> yaku;
            int               points = 0;    // 和了の点（本場・供託は含まない）
            int               fromSeat = -1;    // 放銃した席（ツモは -1）
            std::string       tiles;         // 手牌。最後の1枚が和了牌、副露は空白で区切る（例: 123m0p 5p 777z）
        };

        //! 対局する部屋に飾ってある、テーマごとの家具の数
        void SetRoom(const std::array<int, kThemeCount>& themes) { m_room = themes; }
        int  RoomOf(Theme theme) const { return m_room[static_cast<int>(theme)]; }

        //! 席ごとの持ち点の差（挑戦状）。途中の順位を数えるために使う
        void SetStart(const std::array<int, 4>& bonus);
        //! 人数と、始めの持ち点。呼ばなければ四人打ち
        void SetTable(int playerCount, int startingPoints) { m_players = playerCount, m_startingPoints = startingPoints; }
        int  PlayerCount() const { return m_players; }
        //! 一局戦か（順位の記録やおみやげを付けない）、点が大きく動く特別ルールか
        void SetFormat(bool singleRound, bool special) { m_single = singleRound, m_special = special; }
        bool IsSingleRound() const { return m_single; }
        bool IsSpecial() const { return m_special; }
        //! 始めの持ち点から増えた点（減っていれば負）
        int  Gain() const { return m_points - m_startingPoints; }
        //! 1局の結果を足す。seat は人の席、riichi はその人がリーチしたか
        void AddRound(const RoundResult& result, int seat, bool riichi = false);
        //! 半荘が終わった。順位のおみやげを足す。points は最後の持ち点
        void Finish(int rank, int points = 0);
        //! 席ごとの最後の順位（1〜4。終わるまで 0）
        void SetFinalRank(int seat, int rank) { m_finalRanks[seat] = rank; }
        int  FinalRank(int seat) const { return m_finalRanks[seat]; }

        const Materials&             Earned() const { return m_earned; }
        const std::set<std::string>& Keepsakes() const { return m_keepsakes; }    // 和了った役満の名前
        const std::vector<Win>&      Wins() const { return m_wins; }
        int                          DealIns() const { return m_dealIns; }
        int                          Rank() const { return m_rank; }    // 終わるまで 0
        int                          Points() const { return m_points; }
        int                          Rounds() const { return m_rounds; }
        int                          Riichis() const { return m_riichis; }
        //! 局が終わるたびの順位の、いちばん下（まだ1局も終わっていなければ 0）
        int                          LowestRank() const { return m_lowestRank; }

        //! 条件に合う和了の数
        int CountWins(const std::function<bool(const Win&)>& match) const;

    private:
        Materials             m_earned{};
        std::set<std::string> m_keepsakes;
        std::vector<Win>      m_wins;
        int                   m_dealIns = 0;
        int                   m_rank    = 0;
        int                   m_points  = 0;
        int                   m_rounds  = 0;
        int                   m_riichis = 0;
        int                   m_lowestRank = 0;
        int                   m_players    = 4;
        bool                  m_single     = false;
        bool                  m_special    = false;
        int                   m_startingPoints = RuleConfig{}.startingPoints;
        std::array<int, kMaxPlayers>  m_gains{};    // 席ごとの点の増減の合計（途中の順位を見るため）
        std::array<int, kMaxPlayers>  m_finalRanks{};
        std::array<int, kThemeCount>  m_room{};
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
        Theme                                  room = Theme::None;    // 部屋のお願いなら、そのテーマ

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
    //! 部屋のお願いで飾る家具の数
    inline constexpr int kRoomRequestNeeds = 3;
    //! 次のお願い。いまと同じもの・同じ子は続けて出さない。canAsk が false のものも出さない
    const Request& NextRequest(const std::string& current, std::uint64_t seed, const std::function<bool(const Request&)>& canAsk = nullptr);
}    // namespace Mahjong::Game
