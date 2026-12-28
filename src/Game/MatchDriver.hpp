//-------------------------------------------------------------
//! @file    MatchDriver.hpp
//! @brief   半荘を、演出に合わせて少しずつ進める
//!
//! 毎フレーム Update を呼ぶ。出来事を1つずつ演出へ渡し、演出の長さだけ待ってから次へ進む。
//! 演出がすべて終わってから、CPU（と人）に行動を選ばせる。エンジンには依存しない。
//-------------------------------------------------------------
#pragma once
#include "AI/CpuPlayer.hpp"
#include "Game/Souvenir.hpp"
#include "Mahjong/Match.hpp"

#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Mahjong::Game {
    //! 演出側が実装する
    class IMatchPresenter {
    public:
        virtual ~IMatchPresenter() = default;
        virtual void  BeginRound(const Match& match, const Round& round)   = 0;
        //! 出来事を演出し、待つ秒数を返す
        virtual float Present(const Match& match, const Round& round, const Event& e) = 0;
        //! 局の結果を見せ、待つ秒数を返す。page は何人目の和了か（ダブロンのとき 1 以上もある）
        virtual float PresentRoundEnd(const Match& match, const Round& round, int page) = 0;
        virtual void  PresentMatchEnd(const Match& match)                   = 0;
    };

    class MatchDriver {
    public:
        //! humanSeat = 人が操作する席（-1 なら全員 CPU）
        //! profiles は席の順（人の席の分も要る）
        MatchDriver(const RuleConfig& rules, std::uint64_t seed, int humanSeat, const std::vector<AI::CpuProfile>& profiles, IMatchPresenter& presenter);

        void Update(float deltaTime);

        bool IsFinished() const { return m_state == State::Finished; }
        const Match& GetMatch() const { return m_match; }
        //! 終わった局までの、人のおみやげとお願いの記録（観戦では使わない）
        const MatchTally& Tally() const { return m_tally; }
        //! 対局する部屋の、テーマごとの家具の数（部屋のお願いに使う）
        void SetRoom(const std::array<int, kThemeCount>& themes) { m_tally.SetRoom(themes); }
        //! 演出の速さ（1 = 通常）
        void SetSpeed(float speed) { m_speed = speed; }

        // ---- 人の操作 ----
        int  HumanSeat() const { return m_humanSeat; }
        //! 人の番で、演出も終わっているか
        bool IsWaitingForHuman() const;
        std::vector<Action> HumanLegalActions() const;
        //! 人の行動を渡す。選べない行動なら false
        bool SubmitHuman(const Action& action);
        //! 人の席で CPU ならどうするか（おまかせ・確かめる用）
        Action SuggestForHuman();
        //! 受け付けた行動（人も CPU も、受け付けた順）。牌譜に残す
        const std::vector<Action>& Actions() const { return m_actions; }
        //! 局の結果を見せたあと、人が「次へ」を押すのを待っているか
        bool IsWaitingForConfirm() const { return m_state == State::RoundEnd && m_humanSeat >= 0 && !m_confirmed; }
        void Confirm() { m_confirmed = true; }

        //! 席の人の名前（人は「あなた」、CPU は CpuProfile の名前）
        const std::string& PlayerName(int seat) const { return m_names[seat]; }

    private:
        enum class State { NeedRound, Playing, RoundEnd, Finished };

        bool PresentNextEvent();
        bool Submit(const Action& action);

        Match                      m_match;
        MatchTally                 m_tally;
        int                        m_humanSeat;
        IMatchPresenter&           m_presenter;
        std::vector<AI::CpuPlayer> m_cpus;
        std::deque<Event>          m_events;
        std::vector<std::string>   m_names;
        std::vector<Action>        m_actions;
        bool                       m_confirmed = false;
        int                        m_page      = 0;    // 見せている和了
        State                      m_state     = State::NeedRound;
        float                      m_wait      = 0.0f;
        float                      m_think     = 0.0f;
        float                      m_speed     = 1.0f;
    };
}    // namespace Mahjong::Game
