//-------------------------------------------------------------
//! @file    Round.hpp
//! @brief   1局の進行
//!
//! 使い方:
//!   Round round(rules, setup); round.Start();
//!   while(!round.IsFinished()) {
//!       for(Event e : round.TakeEvents()) { 演出 }
//!       for(int seat : round.PendingSeats()) { round.Submit(選んだ行動); }   // LegalActions(seat) から選ぶ
//!   }
//! 打牌の後は、鳴き・ロンができる全員の返事がそろってから優先順位（ロン > ポン・カン > チー）で解決する。
//! 三人打ちの北抜きは、加槓と同じくロンできる（槍槓の役は付かない）。一発や第一巡は消えるが、門前は崩れない。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Action.hpp"
#include "Mahjong/RuleConfig.hpp"
#include "Mahjong/Wall.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace Mahjong {
    //! 局を始めるのに要ること（半荘の進行から渡す）
    struct RoundSetup {
        int                          roundWind   = 0;    // 0=東場 1=南場
        int                          roundNumber = 1;    // 何局目（1〜人数）
        int                          dealer      = 0;    // 親の席
        int                          honba       = 0;
        int                          deposits    = 0;    // 持ち越しの供託（本数）
        std::array<int, kMaxPlayers> scores{};
        std::uint64_t                seed = 0;
        int                          wareme = -1;        // 割れ目の席（-1 = 無し）
        std::vector<Tile>            presetTiles;        // 空でなければ山をこの並びにする（テスト・リプレイ用）
    };

    //! 1人分の局の状態
    struct PlayerState {
        Hand                   hand;
        std::vector<RiverTile> river;
        TileCounts             discardedTypes{};    // 自分が捨てた種類（鳴かれた物も含む。フリテン判定用）
        TileCounts             passedTypes{};       // リーチ後に、ほかの人が切ってロンしなかった種類（もうロンできない）
        bool                   riichi          = false;
        bool                   doubleRiichi    = false;
        bool                   ippatsu         = false;
        bool                   tempFuriten     = false;    // 見逃し（自分の次の打牌まで）
        bool                   riichiFuriten   = false;    // リーチ後の見逃し（局の終わりまで）
        int                    liableDragons   = -1;       // 三元牌の3つめを鳴かせた席（大三元の責任払い）
        int                    liableWinds     = -1;       // 風牌の4つめを鳴かせた席（大四喜の責任払い）
        bool                   hasDiscarded    = false;    // 1枚目を捨てたか（ダブリー・天和・地和・九種九牌の判定）
    };

    class Round {
    public:
        Round(const RuleConfig& rules, const RoundSetup& setup);

        //! 配牌して親の最初のツモまで進める
        void Start();

        //! 今、行動を選ぶ必要がある席
        std::vector<int>    PendingSeats() const;
        //! その席が今選べる行動
        std::vector<Action> LegalActions(int seat) const;
        //! 行動を渡す。選べない行動なら何もせず false
        bool                Submit(const Action& action);

        //! 溜まった出来事を受け取る（受け取った分は消える）
        std::vector<Event> TakeEvents();
        //! 受け取られていない出来事があるか
        bool               HasEvents() const { return !m_events.empty(); }

        bool               IsFinished() const { return m_phase == Phase::Finished; }
        const RoundResult& Result() const { return m_result; }

        // ---- 状態の参照（表示・CPU用） ----
        int                PlayerCount() const { return m_rules.playerCount; }
        const PlayerState& Player(int seat) const { return m_players[seat]; }
        const Wall&        GetWall() const { return m_wall; }
        const RoundSetup&  Setup() const { return m_setup; }
        const RuleConfig&  Rules() const { return m_rules; }
        int                CurrentSeat() const { return m_current; }
        Tile               DrawnTile() const { return m_drawn; }
        int                SeatWind(int seat) const { return (seat - m_setup.dealer + PlayerCount()) % PlayerCount(); }
        int                Score(int seat) const { return m_scores[seat]; }
        int                Deposits() const { return m_deposits; }
        //! 見えている牌の数（河・副露・ドラ表示・自分の手牌）。CPU の有効牌の数え上げ用
        TileCounts         VisibleCounts(int seat) const;

    private:
        enum class Phase : std::uint8_t { SelfTurn, Responses, Finished };

        int  Next(int seat) const { return (seat + 1) % PlayerCount(); }
        void Emit(Event e) { m_events.push_back(std::move(e)); }

        enum class Draw : std::uint8_t { Wall, Kan, Kita };    // 山から、カンの後、北抜きの後
        enum class Asking : std::uint8_t { Discard, Kakan, Kita };    // 何への返事を待っているか

        void DrawFor(int seat, Draw from);
        void BeginResponses(Asking asking);
        void ResolveResponses();
        void AfterDiscardPassed();
        void AcceptPendingRiichi();
        void RevealDora();
        void ClearIppatsu();

        bool IsFirstTurn(int seat) const;
        bool IsFuriten(int seat) const;
        //! その牌で和了できるか（役があるか、フリテンでないか）
        bool CanWin(int seat, const Tile& tile, bool tsumo, bool chankan) const;
        WinContext MakeContext(int seat, bool tsumo, bool chankan) const;

        std::vector<Action> SelfActions(int seat) const;
        std::vector<Action> ResponseActions(int seat) const;

        void ApplySelfAction(const Action& action);
        void FinishWins(const std::vector<int>& winners, bool tsumo, int fromSeat, const Tile& tile, bool chankan);
        void FinishExhaustiveDraw();
        void FinishAbortiveDraw(AbortReason reason);
        //! 打牌が通ったあとの途中流局になるか
        std::optional<AbortReason> CheckAbort() const;
        //! 和了の点を動かし、和了した人が受け取る点を返す。liable に責任払いの席を入れる
        int  PayWin(const WinResult& result, int seat, bool tsumo, int fromSeat, int honba, int& liable);
        void Finish(RoundEndKind kind, bool dealerContinues);

        RuleConfig               m_rules;
        RoundSetup               m_setup;
        Wall                     m_wall;
        std::vector<PlayerState> m_players;
        std::array<int, kMaxPlayers> m_scores{};
        int                      m_deposits = 0;

        Phase m_phase   = Phase::SelfTurn;
        int   m_current = 0;
        Tile  m_drawn;
        bool  m_afterCall   = false;    // 鳴いた直後の打牌（ツモ和了・カン不可、喰い替え禁止）
        bool  m_rinshanTurn = false;    // 嶺上牌を引いた手番
        bool  m_anyCall     = false;    // この局で誰かが鳴いたか（暗槓を含む）
        std::vector<TileType> m_kuikaeForbidden;
        int   m_pendingRiichiSeat = -1;

        // 打牌・加槓・北抜きへの返事
        int                                         m_discarder = -1;
        Tile                                        m_respondTile;
        Asking                                      m_asking = Asking::Discard;
        Meld                                        m_pendingKakan;
        std::vector<int>                            m_waitingSeats;
        std::array<std::optional<Action>, kMaxPlayers> m_responses;

        std::vector<Event> m_events;
        RoundResult        m_result;
    };
}    // namespace Mahjong
