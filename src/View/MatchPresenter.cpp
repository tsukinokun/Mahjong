//-------------------------------------------------------------
//! @file    MatchPresenter.cpp
//! @brief   半荘の演出の実装
//-------------------------------------------------------------
#include "View/MatchPresenter.hpp"

#include "View/TileMotion.hpp"

#include "Game/ResultText.hpp"
#include "UI/Theme.hpp"

#include <Tsukino/Core/Log.hpp>

#include <algorithm>

namespace Mahjong::View {
    namespace {
        constexpr float kRoundEndWaitHuman = 1.0f;    // その後は「次へ」を待つ
        constexpr std::uint32_t kSeatScarf[] = {0xF7A8B8, 0x9FDCC4, 0xFFD66B, 0xC6B5F0};    // UI::Theme::SeatColor と同じ色
        constexpr float kTellSeconds       = 2.2f;
        constexpr float kDrawWait          = 2.2f;    // 流局のとき、結果画面の前にキャラの反応を見せる
        constexpr float kRoundEndWaitCpu   = 6.5f;    // 結果の演出を最後まで見せる
    }    // namespace

    void MatchPresenter::Initialize(Tsukino::ECS::Scene& scene, int playerCount, int humanSeat) {
        m_scene     = &scene;
        m_humanSeat = humanSeat;
        m_table.Initialize(scene, playerCount);
        m_hud.Initialize(scene, playerCount);
        m_result.Initialize(scene, &m_sounds);
        m_callout.Initialize(scene, playerCount);
        m_sounds.Load(scene);
        for(int seat = 0; seat < playerCount; ++seat) {
            m_seats.push_back(std::make_unique<SeatPresenter>(seat));
            m_names.push_back("席" + std::to_string(seat));
        }
    }

    void MatchPresenter::Update(float deltaTime) {
        m_table.Update(deltaTime);
        m_hud.Update(deltaTime);
        m_result.Update(deltaTime);
        for(auto& mascot : m_mascots) {
            if(mascot) {
                mascot->Update(deltaTime);
            }
        }
        for(std::size_t i = 0; i < m_speeches.size();) {
            Character::Speech& speech = m_speeches[i];
            speech.delay -= deltaTime;
            if(speech.delay > 0.0f) {
                ++i;
                continue;
            }
            const float seconds = UI::SpeechBubble::ReadingSeconds(speech.text);
            m_bubbles[speech.seat].Show(speech.text, seconds);
            if(m_mascots[speech.seat]) {
                m_mascots[speech.seat]->Talk(std::min(seconds - 0.6f, 1.6f));
            }
            std::string line = speech.text;
            std::replace(line.begin(), line.end(), '\n', ' ');
            Tsukino::Core::Log::Info("Speech: " + m_names[speech.seat] + " " + line);
            m_speeches.erase(m_speeches.begin() + static_cast<std::ptrdiff_t>(i));
        }
    }

    void MatchPresenter::Say(const std::vector<Character::Speech>& speeches) {
        if(!m_replay) {
            m_speeches.insert(m_speeches.end(), speeches.begin(), speeches.end());
        }
    }

    void MatchPresenter::Settle(const Match& match, const Round& round) {
        FinishMotions(*m_scene);
        for(auto& mascot : m_mascots) {
            if(mascot) {
                mascot->ResetMood();
            }
        }
        m_hud.SkipMotion();
        m_hud.Refresh(match, round, round.IsFinished() ? -1 : round.CurrentSeat());
    }

    void MatchPresenter::Advise(const std::string& text) {
        if(m_humanSeat < 0 || m_humanSeat >= static_cast<int>(m_bubbles.size())) {
            return;
        }
        std::erase_if(m_speeches, [this](const Character::Speech& s) { return s.seat == m_humanSeat; });
        if(text.empty()) {
            m_bubbles[m_humanSeat].Hide();
        } else {
            m_bubbles[m_humanSeat].Show(text, 0.0f);
        }
    }

    void MatchPresenter::ClearSpeeches() {
        m_speeches.clear();
        for(auto& bubble : m_bubbles) {
            bubble.Hide();
        }
    }

    void MatchPresenter::SetCharacters(const std::vector<Character::CharacterInfo>& characters, std::uint64_t seed) {
        // 吹き出しの端の位置。右の席だけ右端をそろえ、しっぽも右に付ける
        const hlslpp::float2 kEdges[] = {hlslpp::float2(40, 466), hlslpp::float2(1085, 175), hlslpp::float2(712, 90), hlslpp::float2(215, 235)};
        const int count = static_cast<int>(characters.size());
        m_dialogue.SetCast(characters, m_humanSeat, seed);
        m_bubbles.resize(characters.size());
        for(int seat = 0; seat < static_cast<int>(characters.size()); ++seat) {
            m_bubbles[seat].Initialize(*m_scene, kEdges[SideOf(seat, count)], seat == 1 ? UI::SpeechBubble::Anchor::Right : UI::SpeechBubble::Anchor::Left, UI::Theme::Milk(),
                                       entt::null, 34, 1300 + static_cast<std::uint32_t>(seat));
        }
        m_tellKinds.clear();
        for(const auto& info : characters) {
            m_tellKinds.push_back(Character::TellOf(info.species));
        }
        m_mascots.clear();
        if(!characters.empty()) {
            m_hud.SetOwnFace(characters[0].id);
        }
        for(int seat = 0; seat < static_cast<int>(characters.size()); ++seat) {
            m_mascots.push_back(seat == 0 ? nullptr : std::make_unique<Mascot>());
            if(m_mascots.back()) {
                m_mascots.back()->Initialize(*m_scene, characters[seat], kSeatScarf[seat]);
                m_mascots.back()->SitAt(SideOf(seat, count));
            }
        }
    }

    void MatchPresenter::EnableTells(std::uint64_t seed, const std::vector<bool>& relaxed, bool always) {
        m_tells = true;
        m_tellDice.Reset(seed, relaxed);
        m_tellDice.SetAlways(always);
    }

    void MatchPresenter::MaybeTell(int seat, const Round& round) {
        if(!m_tells || seat == m_humanSeat || !m_mascots[seat] || !m_tellDice.RollAfterDiscard(round, seat)) {
            return;
        }
        m_mascots[seat]->ShowTell(m_tellKinds[seat], kTellSeconds);
        // くせを優先して、その子のひとりごとはやめる
        std::erase_if(m_speeches, [seat](const Character::Speech& s) { return s.seat == seat; });
        m_bubbles[seat].Hide();
        Tsukino::Core::Log::Info("Tell: " + m_names[seat]);
    }

    void MatchPresenter::ReactCharacters(const Event& e, const Round& round) {
        for(int seat = 0; seat < static_cast<int>(m_mascots.size()); ++seat) {
            Mascot* mascot = m_mascots[seat].get();
            // 手前の席は体が見えないので、名札の横の顔で表す
            auto react = [&](Mood mood, float seconds) {
                if(mascot != nullptr) {
                    mascot->React(mood, seconds);
                } else if(mood == Mood::Happy || mood == Mood::Sad) {
                    m_hud.ShowOwnFace(mood == Mood::Happy ? UI::Hud::Face::Happy : UI::Hud::Face::Sad, seconds);
                }
            };
            auto look = [&](int target) {
                if(mascot != nullptr) {
                    mascot->LookToward(SideOf(target, round.PlayerCount()));
                }
            };
            const bool self = seat == e.seat;
            switch(e.type) {
                case EventType::Draw:
                    look(e.seat);
                    if(self) {
                        react(Mood::Thinking, 1.2f);
                    }
                    break;
                case EventType::Discard:
                    if(self) {
                        if(mascot != nullptr) {
                            mascot->PlayDiscard();
                        }
                        react(e.riichi ? Mood::Excited : Mood::Neutral, 1.6f);
                    } else if(e.riichi) {
                        look(e.seat);
                        react(Mood::Surprised, 1.1f);
                    }
                    break;
                case EventType::Call:
                    look(self ? e.fromSeat : e.seat);
                    if(self) {
                        react(Mood::Excited, 1.2f);
                    }
                    break;
                case EventType::Kita:
                    look(e.seat);
                    if(self) {
                        react(Mood::Excited, 0.8f);
                    }
                    break;
                case EventType::Win: {
                    const bool paid = !self && (seat == e.fromSeat || e.fromSeat < 0);
                    // 喜ぶ・落ち込む顔は、見ている人（手前の席）に向ける
                    look(self || paid ? 0 : e.seat);
                    react(self ? Mood::Happy : paid ? Mood::Sad : Mood::Surprised, 6.0f);
                    break;
                }
                case EventType::ExhaustiveDraw: react(round.Result().tenpai[seat] || round.Result().nagashi[seat] ? Mood::Happy : Mood::Sad, 3.0f); break;
                case EventType::AbortiveDraw: react(Mood::Surprised, 2.0f); break;
                default: break;
            }
        }
    }

    void MatchPresenter::SetNames(const std::vector<std::string>& names) {
        m_names       = names;
        m_resultNames = names;
        if(m_humanSeat >= 0) {
            m_resultNames[m_humanSeat] += "（あなた）";
        }
        m_hud.SetNames(names);
    }

    void MatchPresenter::BeginRound(const Match& match, const Round& round) {
        m_table.BeginRound(round);
        for(auto& seat : m_seats) {
            seat->BeginRound(round);
        }
        for(auto& mascot : m_mascots) {
            if(mascot) {
                mascot->ResetMood();
                mascot->LookToward(SideOf(round.Setup().dealer, round.PlayerCount()));
            }
        }
        m_result.Hide();
        ClearSpeeches();
        if(m_quiet) {
            return;
        }
        Say(m_dialogue.OnRoundStart(match));
        m_hud.Refresh(match, round, round.Setup().dealer);
    }

    float MatchPresenter::Present(const Match& match, const Round& round, const Event& e) {
        float wait = 0.0f;
        if(e.seat >= 0 && e.seat < static_cast<int>(m_seats.size())) {
            wait = m_seats[e.seat]->Present(e, round, m_table);
        } else {
            wait = m_table.Animate(e, round);
        }
        if(m_quiet) {
            return 0.0f;
        }
        ReactCharacters(e, round);
        wait = std::max(wait, PlaySoundAndCallout(e));
        if(e.type == EventType::ExhaustiveDraw) {
            for(int seat = 0; seat < round.PlayerCount(); ++seat) {
                if(round.Result().nagashi[seat]) {
                    m_callout.Show(seat, "流し満貫", UI::CalloutKind::Win);
                }
            }
        }
        // 掛け声・和了・流局では、前の話を切り上げる
        if(e.riichi || e.type == EventType::Call || e.type == EventType::Win || e.type == EventType::ExhaustiveDraw) {
            ClearSpeeches();
        }
        Say(m_dialogue.OnEvent(e, round));
        if(e.type == EventType::Discard && !e.riichi) {
            MaybeTell(e.seat, round);
        }
        m_hud.Refresh(match, round, e.seat);
        return wait;
    }

    float MatchPresenter::PlaySoundAndCallout(const Event& e) {
        switch(e.type) {
            case EventType::Draw:
                if(e.seat == m_humanSeat) {
                    m_sounds.Play(Sfx::TileDraw, 0.6f);
                }
                return 0.0f;
            case EventType::Discard:
                m_sounds.Play(Sfx::TileDiscard, 0.8f);
                if(e.riichi) {
                    Tsukino::Core::Log::Info("Callout: " + m_names[e.seat] + " リーチ");
                    m_sounds.Play(Sfx::Riichi, 0.7f);
                    m_callout.Show(e.seat, "リーチ", UI::CalloutKind::Riichi);
                    return 0.7f;    // 宣言を見せる間
                }
                return 0.0f;
            case EventType::Call: {
                const char* name = e.meld.type == MeldType::Chi ? "チー" : e.meld.type == MeldType::Pon ? "ポン" : "カン";
                Tsukino::Core::Log::Info("Callout: " + m_names[e.seat] + " " + name);
                m_sounds.Play(Sfx::Call, 0.7f);
                m_callout.Show(e.seat, name, UI::CalloutKind::Call);
                return 0.6f;
            }
            case EventType::Kita:
                Tsukino::Core::Log::Info("Callout: " + m_names[e.seat] + " 北抜き");
                m_sounds.Play(Sfx::Call, 0.5f);
                m_callout.Show(e.seat, "北抜き", UI::CalloutKind::Call);
                return 0.5f;
            case EventType::Win:
                Tsukino::Core::Log::Info("Callout: " + m_names[e.seat] + (e.fromSeat >= 0 ? " ロン" : " ツモ"));
                m_sounds.Play(Sfx::Win, 0.8f);
                m_callout.Show(e.seat, e.fromSeat >= 0 ? "ロン" : "ツモ", UI::CalloutKind::Win);
                return 2.1f;    // 放銃した人のひとことまで見せる
            case EventType::ExhaustiveDraw:
            case EventType::AbortiveDraw: m_sounds.Play(Sfx::RoundDraw, 0.7f); return kDrawWait;
            default: return 0.0f;
        }
    }

    float MatchPresenter::PresentRoundEnd(const Match& match, const Round& round, int page) {
        if(page == 0) {
            Tsukino::Core::Log::Info(match.RoundName() + ": " + Game::DescribeRound(round));
        }
        ClearSpeeches();
        m_result.ShowRound(match, round, m_resultNames, m_humanSeat >= 0, m_dialogue.WinnerQuote(round, page), page);
        if(page < static_cast<int>(round.Result().wins.size())) {
            const WinRecord& w = round.Result().wins[static_cast<std::size_t>(page)];
            if(w.seat == m_humanSeat && !m_replay) {
                m_result.ShowSouvenir(Game::SouvenirOf(w.result), w.result.yakuman > 0 ? "役満の記念品も！" : "おみやげ");
            }
        }
        m_hud.Refresh(match, round, -1);
        return m_humanSeat >= 0 ? kRoundEndWaitHuman : kRoundEndWaitCpu;
    }

    void MatchPresenter::PresentMatchEnd(const Match& match) {
        std::string text = "終局";
        for(const Standing& s : match.Standings()) {
            text += " / " + std::to_string(s.rank) + "位 " + m_names[s.seat] + " " + std::to_string(s.points);
        }
        Tsukino::Core::Log::Info(text);
        m_result.ShowStandings(match, m_resultNames, m_dialogue.ChampionQuote(match));
    }
}    // namespace Mahjong::View
