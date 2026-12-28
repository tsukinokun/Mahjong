//-------------------------------------------------------------
//! @file    MatchDriver.cpp
//! @brief   半荘を演出に合わせて進める実装
//-------------------------------------------------------------
#include "Game/MatchDriver.hpp"

#include <algorithm>

namespace Mahjong::Game {
    namespace {
        constexpr float kSelfThinkTime     = 0.45f;    // CPU が自分の番で考えているように見せる間
        constexpr float kResponseThinkTime = 0.15f;
    }    // namespace

    MatchDriver::MatchDriver(const RuleConfig& rules, std::uint64_t seed, int humanSeat, const std::vector<AI::CpuProfile>& profiles, IMatchPresenter& presenter)
        : m_match(rules, seed)
        , m_humanSeat(humanSeat)
        , m_presenter(presenter) {
        m_tally.SetStart(rules.startingBonus);
        m_tally.SetTable(rules.playerCount, rules.startingPoints);
        m_tally.SetFormat(rules.singleRound, rules.IsSpecial());
        for(int seat = 0; seat < rules.playerCount; ++seat) {
            // 人の席の CPU は、おまかせ（SuggestForHuman）のときだけ使う
            m_cpus.emplace_back(profiles.at(seat), seed * 131 + static_cast<std::uint64_t>(seat));
            m_names.push_back(profiles.at(seat).name);
        }
    }

    bool MatchDriver::PresentNextEvent() {
        Round& round = m_match.CurrentRound();
        if(m_events.empty()) {
            for(Event& e : round.TakeEvents()) {
                m_events.push_back(std::move(e));
            }
        }
        if(m_events.empty()) {
            return false;
        }
        const Event e = m_events.front();
        m_events.pop_front();
        m_wait = m_presenter.Present(m_match, round, e) / m_speed;
        return true;
    }

    bool MatchDriver::IsWaitingForHuman() const {
        if(m_state != State::Playing || m_humanSeat < 0 || m_wait > 0.0f || !m_events.empty()) {
            return false;
        }
        const Round* round = m_match.CurrentRoundPtr();
        // 行動した直後は、出来事がまだ Round に残っている（演出はこれから）
        if(round == nullptr || round->IsFinished() || round->HasEvents()) {
            return false;
        }
        const auto pending = round->PendingSeats();
        return std::find(pending.begin(), pending.end(), m_humanSeat) != pending.end();
    }

    std::vector<Action> MatchDriver::HumanLegalActions() const {
        if(!IsWaitingForHuman()) {
            return {};
        }
        return m_match.CurrentRoundPtr()->LegalActions(m_humanSeat);
    }

    Action MatchDriver::SuggestForHuman() {
        const Round* round = m_match.CurrentRoundPtr();
        const auto   legal = HumanLegalActions();
        if(round == nullptr || legal.empty()) {
            return Action{};
        }
        return m_cpus[m_humanSeat].Decide(*round, m_humanSeat, legal);
    }

    bool MatchDriver::SubmitHuman(const Action& action) {
        if(!IsWaitingForHuman() || action.seat != m_humanSeat) {
            return false;
        }
        return Submit(action);
    }

    bool MatchDriver::Submit(const Action& action) {
        if(!m_match.CurrentRound().Submit(action)) {
            return false;
        }
        m_actions.push_back(action);
        return true;
    }

    void MatchDriver::Update(float deltaTime) {
        if(m_state == State::Finished) {
            return;
        }
        if(m_wait > 0.0f) {
            m_wait -= deltaTime;
            if(m_wait > 0.0f) {
                return;
            }
        }

        switch(m_state) {
            case State::NeedRound:
                m_match.StartNextRound();
                m_events.clear();
                m_presenter.BeginRound(m_match, m_match.CurrentRound());
                m_state = State::Playing;
                return;

            case State::Playing: {
                if(PresentNextEvent()) {
                    return;
                }
                Round& round = m_match.CurrentRound();
                if(round.IsFinished()) {
                    m_tally.AddRound(round.Result(), m_humanSeat, m_humanSeat >= 0 && round.Player(m_humanSeat).riichi);
                    m_page      = 0;
                    m_wait      = m_presenter.PresentRoundEnd(m_match, round, m_page) / m_speed;
                    m_state     = State::RoundEnd;
                    m_confirmed = false;
                    return;
                }
                // CPU の番。少し間を置いてから選ぶ
                std::vector<int> cpuSeats;
                for(int seat : round.PendingSeats()) {
                    if(seat != m_humanSeat) {
                        cpuSeats.push_back(seat);
                    }
                }
                if(cpuSeats.empty()) {
                    return;    // 人の操作待ち
                }
                // 打牌への返事の間は、打った人（CurrentSeat）は待っていない
                const bool  selfTurn  = cpuSeats.size() == 1 && cpuSeats.front() == round.CurrentSeat();
                const float thinkTime = (selfTurn ? kSelfThinkTime : kResponseThinkTime) / m_speed;
                m_think += deltaTime;
                if(m_think < thinkTime) {
                    return;
                }
                m_think = 0.0f;
                for(int seat : cpuSeats) {
                    const auto legal = round.LegalActions(seat);
                    if(legal.empty()) {
                        continue;
                    }
                    Submit(m_cpus[seat].Decide(round, seat, legal));
                    if(round.IsFinished()) {
                        break;
                    }
                }
                return;
            }

            case State::RoundEnd:
                if(IsWaitingForConfirm()) {
                    return;
                }
                if(m_page + 1 < static_cast<int>(m_match.CurrentRound().Result().wins.size())) {
                    ++m_page;
                    m_wait      = m_presenter.PresentRoundEnd(m_match, m_match.CurrentRound(), m_page) / m_speed;
                    m_confirmed = false;
                    return;
                }
                m_match.FinishRound();
                if(m_match.IsFinished()) {
                    for(const Standing& s : m_match.Standings()) {
                        m_tally.SetFinalRank(s.seat, s.rank);
                        if(s.seat == m_humanSeat) {
                            m_tally.Finish(s.rank, s.points);
                        }
                    }
                    m_presenter.PresentMatchEnd(m_match);
                    m_state = State::Finished;
                } else {
                    m_state = State::NeedRound;
                }
                return;

            default: return;
        }
    }
}    // namespace Mahjong::Game
