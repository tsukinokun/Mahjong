//-------------------------------------------------------------
//! @file    ClubVisitors.cpp
//! @brief   遊びに来た子たちの実装
//-------------------------------------------------------------
#include "Scenes/ClubVisitors.hpp"

#include "UI/Theme.hpp"
#include "View/ClubRoom.hpp"

#include <Tsukino/BuiltIn/ECS/Camera/CameraUtility.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/Engine/ECS/Scene.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <ctime>

using hlslpp::float2;
using hlslpp::float3;

namespace Mahjong::Scenes {
    namespace {
        constexpr float kPi       = 3.14159265358979f;
        constexpr float kHeadTop  = 0.30f;    // 居場所から頭の上まで
        constexpr float kRestTime = 100000.0f;
        // 居場所（体の真ん中）。卓の奥に4つ、卓の左右に1つずつ。家具と印に重ならないところ
        const std::array<float3, 6> kPlaces = {float3(-0.37f, 0.33f, 1.20f), float3(-0.125f, 0.43f, 1.02f), float3(0.125f, 0.33f, 1.20f),
                                               float3(0.37f, 0.43f, 1.02f), float3(-0.86f, 0.20f, 0.42f), float3(0.86f, 0.20f, 0.42f)};
    }    // namespace

    void ClubVisitors::Initialize(Tsukino::ECS::Scene& scene, const Game::Clubhouse& club, const std::set<std::string>& away) {
        m_away   = away;
        m_random = Tsukino::Core::Math::Random(static_cast<std::uint64_t>(std::time(nullptr)), 31);
        for(const auto& info : Character::AllCharacters()) {
            m_visitors.push_back(std::make_unique<Visitor>());
            m_visitors.back()->info = &info;
            m_visitors.back()->mascot.Initialize(scene, info, info.accent);
        }
        m_leftBubble.Initialize(scene, float2(0, 0), UI::SpeechBubble::Anchor::Left, UI::Theme::Milk(), entt::null, 12, 6300);
        m_rightBubble.Initialize(scene, float2(0, 0), UI::SpeechBubble::Anchor::Right, UI::Theme::Milk(), entt::null, 12, 6301);
        m_random.Shuffle(m_visitors);    // 来たがる子が居場所より多いときは、部屋に入るたびに顔ぶれが替わる
        std::vector<Visitor*> arrived;
        Settle(club, arrived);
    }

    void ClubVisitors::SendHome(Visitor& visitor) {
        visitor.place = -1;
        visitor.mascot.PutAway();
        if(m_waiting == &visitor) {
            m_waiting = nullptr;
        }
        Hush();
    }

    void ClubVisitors::Settle(const Game::Clubhouse& club, std::vector<Visitor*>& arrived) {
        // 先に帰る子の居場所を空ける
        for(auto& v : m_visitors) {
            if(v->place >= 0 && !club.HasFavoriteOf(v->info->id)) {
                SendHome(*v);
            }
        }
        for(auto& v : m_visitors) {
            const auto spots = club.FavoriteSpots(v->info->id);
            const bool wanted = v->wants;
            v->wants          = !spots.empty() && !m_away.contains(v->info->id);
            if(!v->wants) {
                continue;
            }
            const auto placed = [](const auto& other) { return other->place >= 0; };
            if(v->place < 0 && std::count_if(m_visitors.begin(), m_visitors.end(), placed) == static_cast<std::ptrdiff_t>(kPlaces.size())) {
                if(wanted) {
                    continue;    // 居場所が空くのを待っている
                }
                // いま好きな家具を飾ってもらった子に、先にいただれかが場所をゆずる
                for(auto& other : m_visitors) {
                    if(other->place >= 0 && std::find(arrived.begin(), arrived.end(), other.get()) == arrived.end()) {
                        SendHome(*other);
                        break;
                    }
                }
                if(std::count_if(m_visitors.begin(), m_visitors.end(), placed) == static_cast<std::ptrdiff_t>(kPlaces.size())) {
                    continue;
                }
            }
            v->lines = v->info->lines.at(Character::Cue::Relax);
            for(const Game::Spot spot : spots) {
                v->lines.push_back(Game::FindFurniture(club.At(spot))->praise);
            }
            const float3 favorite = View::ClubRoom::MarkPosition(spots.front());
            if(v->place < 0) {
                // 大好きな家具にいちばん近い、空いた居場所
                float best = 1.0e9f;
                for(int i = 0; i < static_cast<int>(kPlaces.size()); ++i) {
                    const bool  used     = std::any_of(m_visitors.begin(), m_visitors.end(), [i](const auto& other) { return other->place == i; });
                    const float distance = float(hlslpp::length(kPlaces[i] - favorite));
                    if(!used && distance < best) {
                        best     = distance;
                        v->place = i;
                    }
                }
                arrived.push_back(v.get());
                v->mascot.React(View::Mood::Relaxed, kRestTime);
            }
            // 画面のほうを向き、顔だけ少し家具のほうへ
            const float3 at   = kPlaces[v->place];
            const float  side = float(favorite.x) - float(at.x);
            v->mascot.PlaceAt(at, kPi + float(at.x) * 0.45f);
            v->mascot.LookAngle(std::clamp(-side * 0.5f, -0.35f, 0.35f));
        }
    }

    void ClubVisitors::Refresh(const Game::Clubhouse& club, const std::set<std::string>& away) {
        m_away = away;
        std::vector<Visitor*> arrived;
        Settle(club, arrived);
        for(Visitor* v : arrived) {
            v->mascot.React(View::Mood::Happy, 2.2f);
            m_waiting = v;
            m_line    = v->lines.back();
            m_next    = 0.5f;
            Tsukino::Core::Log::Info("Club: " + v->info->id + " came");
        }
    }

    void ClubVisitors::Hush() {
        m_leftBubble.Hide();
        m_rightBubble.Hide();
    }

    void ClubVisitors::Update(float deltaTime, const Tsukino::BuiltIn::ECS::CameraComponent& camera) {
        for(auto& v : m_visitors) {
            if(v->place >= 0 && v->mascot.CurrentMood() == View::Mood::Neutral) {
                v->mascot.React(View::Mood::Relaxed, kRestTime);
            }
            v->mascot.Update(deltaTime);
        }
        m_next -= deltaTime;
        if(m_next > 0.0f) {
            return;
        }
        if(m_waiting == nullptr) {
            std::vector<Visitor*> here;
            for(auto& v : m_visitors) {
                if(v->place >= 0) {
                    here.push_back(v.get());
                }
            }
            if(here.empty()) {
                m_next = 1.0f;
                return;
            }
            m_random.Shuffle(here);
            m_waiting = here.front();
            std::vector<std::string> lines = m_waiting->lines;
            std::erase(lines, m_waiting->last);    // 続けて同じことは言わない
            m_random.Shuffle(lines);
            m_line = lines.front();
        }
        Visitor&   v = *m_waiting;
        m_waiting    = nullptr;
        v.last       = m_line;
        float2     at;
        const bool seen  = Tsukino::BuiltIn::ECS::CameraUtility::WorldToScreenPoint(camera, kPlaces[v.place] + float3(0, kHeadTop, 0), float2(1280, 720), at);
        const float hold = UI::SpeechBubble::ReadingSeconds(m_line) + 0.8f;
        m_next           = hold + 3.5f;
        if(!seen) {
            return;
        }
        Hush();
        const bool left   = float(at.x) < 640.0f;
        auto&      bubble = left ? m_leftBubble : m_rightBubble;
        // 上の帯（材料の数）にかからない高さで出す
        bubble.SetEdge(float2(float(at.x) + (left ? -20.0f : 20.0f), std::max(float(at.y) - 58.0f, 128.0f)));
        bubble.Show(m_line, hold);
        v.mascot.Talk(std::min(hold, 1.6f));
        Tsukino::Core::Log::Info("Club: " + v.info->id + " speaks");
    }
}    // namespace Mahjong::Scenes
