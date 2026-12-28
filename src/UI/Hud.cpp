//-------------------------------------------------------------
//! @file    Hud.cpp
//! @brief   対局中の表示の実装
//-------------------------------------------------------------
#include "UI/Hud.hpp"

#include "UI/Motion.hpp"
#include "UI/Theme.hpp"

#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/UIRectComponent.hpp>
#include "View/TableLayout.hpp"

#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>

using namespace Tsukino::BuiltIn::ECS;
using namespace Tsukino::EngineIntegration;

namespace Mahjong::UI {
    namespace {
        // 卓の中央（カメラは動かないので画面の位置で持つ）
        const hlslpp::float2 kCenterPos(640.0f, 416.0f);
        constexpr float      kCenterSize = 94.0f;

        // 各席の名札の中心（手前・右・奥・左。席0 がカメラ側で、大きな手牌の左上）
        const hlslpp::float2 kTagPos[kMaxPlayers] = {
            hlslpp::float2(262.0f, 562.0f),
            hlslpp::float2(1118.0f, 412.0f),
            hlslpp::float2(368.0f, 212.0f),
            hlslpp::float2(166.0f, 392.0f),
        };
        const hlslpp::float2 kTagSize(250.0f, 54.0f);
        // 名札ごとの小さな傾き（手で置いたように）
        constexpr float kTagTilt[kMaxPlayers] = {0.8f, -1.2f, -0.6f, 1.4f};

        const char* WindName(int wind) {
            static constexpr const char* kNames[] = {"東", "南", "西", "北"};
            return kNames[wind % 4];
        }

        //! 中央の文字や数字の色に使う濃い色
        hlslpp::float4 PlusColor() { return Theme::Hex(0x2E9C73); }
        hlslpp::float4 MinusColor() { return Theme::Hex(0xD9475F); }

        Motion::IdleStyle TagIdle(int seat, bool active) {
            Motion::IdleStyle style = active ? Motion::Bouncy() : Motion::Gentle();
            style.tiltDeg           = kTagTilt[seat];
            if(active) {
                style.breathe = 0.035f;
                style.floatPx = 3.0f;
            }
            return style;
        }
    }    // namespace

    void Hud::Initialize(Tsukino::ECS::Scene& scene, int playerCount) {
        m_scene       = &scene;
        m_playerCount = playerCount;
        auto& registry = scene.GetRegistry();

        //--- 卓の中央: 局名と残り枚数 ---
        m_center = MakeSoft(scene, Skin::Circle, kCenterPos, hlslpp::float2(kCenterSize, kCenterSize * 1.06f), Theme::Milk(), entt::null, 6);
        {
            // 残り枚数の丸いゲージ（白い板の後ろから、ゲージの分だけはみ出して見える）
            const hlslpp::float2 ring(kCenterSize + 18.0f, kCenterSize + 18.0f);
            auto                 track = CreateUIPanel(scene, hlslpp::float2(0, -2), ring, Theme::Hex(0xEADFCB), m_center.body, 4, false);
            m_gauge                    = CreateUIPanel(scene, hlslpp::float2(0, -2), ring, Theme::Mint(), m_center.body, 5, false);
            for(auto e : {track, m_gauge}) {
                registry.GetComponent<UIRectComponent>(e).pivot = hlslpp::float2(0.5f, 0.5f);
                auto& sprite                                    = registry.GetComponent<SpriteComponent>(e);
                sprite.textureHandle                            = LoadAsset(scene, "Assets/Textures/UI/Disc.png");
                sprite.raycastTarget                            = false;
            }
            auto& gauge          = registry.GetComponent<SpriteComponent>(m_gauge);
            gauge.fillMode       = SpriteFillMode::Radial;
            gauge.fillAmount     = 1.0f;
            gauge.fillClockwise  = true;
            gauge.fillStartAngle = 0.0f;
        }
        m_roundText = MakeLabel(scene, "", hlslpp::float2(0, -20), hlslpp::float2(kCenterSize, 30), 0.46f, m_center.body, 9);
        m_wallText  = MakeLabel(scene, "", hlslpp::float2(0, 10), hlslpp::float2(kCenterSize, 40), 0.82f, m_center.body, 9);
        Motion::Idle(registry, m_center.body, Motion::Gentle(), 501);

        //--- 左上: 本場・供託・ドラ ---
        m_info = MakeSoft(scene, Skin::Panel, hlslpp::float2(160, 78), hlslpp::float2(292, 130), Theme::Cream(), entt::null, 6);
        {
            const Soft honba = MakeSoft(scene, Skin::Pill, hlslpp::float2(-70, -34), hlslpp::float2(116, 40), Theme::Hiyoko(), m_info.body, 8);
            m_honbaText      = MakeLabel(scene, "", hlslpp::float2(0, -2), hlslpp::float2(112, 38), 0.44f, honba.body, 10);
            const Soft depo  = MakeSoft(scene, Skin::Pill, hlslpp::float2(62, -34), hlslpp::float2(128, 40), Theme::Mint(), m_info.body, 8);
            m_depositText    = MakeLabel(scene, "", hlslpp::float2(0, -2), hlslpp::float2(124, 38), 0.44f, depo.body, 10);
            MakeLabel(scene, "ドラ", hlslpp::float2(-108, 18), hlslpp::float2(56, 36), 0.48f, m_info.body, 10);
            for(int i = 0; i < kMaxDora; ++i) {
                m_dora[i] = MakeTileChip(scene, Tile{}, hlslpp::float2(-50.0f + 44.0f * static_cast<float>(i), 18.0f), 48.0f, m_info.body, 9);
                SetVisible(scene, m_dora[i].soft.node, false);
            }
        }
        Motion::IdleStyle infoIdle = Motion::Gentle();
        infoIdle.tiltDeg           = -1.0f;
        Motion::Idle(registry, m_info.body, infoIdle, 502);

        //--- 各席の名札 ---
        for(int seat = 0; seat < playerCount; ++seat) {
            SeatTag& t = m_seats[seat];
            t.tag      = MakeSoft(scene, Skin::Pill, kTagPos[View::SideOf(seat, playerCount)], kTagSize, Theme::SeatColor(seat), entt::null, 10);
            t.wind     = MakeSoft(scene, Skin::Circle, hlslpp::float2(-122, -2), hlslpp::float2(56, 60), Theme::Milk(), t.tag.body, 13);
            t.windText = MakeLabel(scene, "", hlslpp::float2(0, -3), hlslpp::float2(56, 56), 0.62f, t.wind.body, 15);
            t.nameText = MakeLabel(scene, "", hlslpp::float2(-26, -2), hlslpp::float2(118, 40), 0.5f, t.tag.body, 15);
            t.scoreText = MakeLabel(scene, "", hlslpp::float2(70, -2), hlslpp::float2(96, 40), 0.58f, t.tag.body, 15);
            t.score.Bind(scene, t.scoreText);

            t.star = MakeSoft(scene, Skin::Star, hlslpp::float2(118, -26), hlslpp::float2(38, 40), Theme::Hiyoko(), t.tag.body, 16);
            Motion::IdleStyle starIdle = Motion::Bouncy();
            starIdle.swayDeg           = 8.0f;
            Motion::Idle(registry, t.star.body, starIdle, 600 + seat);
            SetVisible(scene, t.star.node, false);

            t.turnMark   = MakeNode(scene, hlslpp::float2(0, 0), t.tag.body);
            const auto a = MakeDecor(scene, "Sparkle", hlslpp::float2(-150, -24), hlslpp::float2(26, 26), Theme::Hiyoko(), t.turnMark, 17);
            const auto b = MakeDecor(scene, "Sparkle", hlslpp::float2(146, 22), hlslpp::float2(20, 20), Theme::Milk(), t.turnMark, 17);
            Motion::Twinkle(registry, a, 700 + seat);
            Motion::Twinkle(registry, b, 710 + seat);
            SetVisible(scene, t.turnMark, false);

            // 割れ目の印
            t.wareme = MakeSoft(scene, Skin::Pill, hlslpp::float2(-58, 30), hlslpp::float2(84, 30), Theme::Ichigo(), t.tag.body, 18);
            MakeLabel(scene, "割れ目", hlslpp::float2(0, -2), hlslpp::float2(84, 28), 0.36f, t.wareme.body, 20);
            Motion::Idle(registry, t.wareme.body, starIdle, 620 + seat);
            SetVisible(scene, t.wareme.node, false);

            t.delta = MakeLabel(scene, "", seat == 0 ? hlslpp::float2(40, -50) : hlslpp::float2(0, 50), hlslpp::float2(200, 44), 0.7f, t.tag.node, 18);
            SetOutline(scene, t.delta, Theme::Milk(), 4.0f);
            Motion::Hide(registry, t.delta);

            Motion::Idle(registry, t.tag.body, TagIdle(seat, false), 800 + seat);
        }
    }

    void Hud::SetNames(const std::vector<std::string>& names) {
        for(int seat = 0; seat < m_playerCount && seat < static_cast<int>(names.size()); ++seat) {
            SetText(*m_scene, m_seats[seat].nameText, names[seat]);
        }
    }

    void Hud::SetOwnFace(const std::string& characterId) {
        static const char* kMoods[] = {"Calm", "Happy", "Sad"};
        const auto node = MakeNode(*m_scene, hlslpp::float2(62, 548));
        m_face          = MakeNode(*m_scene, hlslpp::float2(0, 0), node);
        for(int i = 0; i < 3; ++i) {
            m_faces[i] = MakeNode(*m_scene, hlslpp::float2(0, 0), m_face);
            MakeDecor(*m_scene, "Face_" + characterId + "_" + kMoods[i], hlslpp::float2(0, 0), hlslpp::float2(92, 92), hlslpp::float4(1, 1, 1, 1), m_faces[i], 19);
        }
        Motion::IdleStyle idle = Motion::Bouncy();
        idle.tiltDeg           = -4.0f;
        Motion::Idle(m_scene->GetRegistry(), m_face, idle, 860);
        SwitchFace(Face::Normal);
    }

    void Hud::SwitchFace(Face face) {
        for(int i = 0; i < 3; ++i) {
            SetVisible(*m_scene, m_faces[i], i == static_cast<int>(face));
        }
        Motion::Bump(m_scene->GetRegistry(), m_face, 0.18f);
    }

    void Hud::ShowOwnFace(Face face, float seconds) {
        if(m_face == entt::null) {
            return;
        }
        m_faceLeft = seconds;
        SwitchFace(face);
    }

    void Hud::SetActive(int seat, bool active) {
        SeatTag& t = m_seats[seat];
        if(t.active == active) {
            return;
        }
        t.active       = active;
        auto& registry = m_scene->GetRegistry();
        Motion::Idle(registry, t.tag.body, TagIdle(seat, active), 800 + seat);
        SetVisible(*m_scene, t.turnMark, active);
        if(active) {
            Motion::Bump(registry, t.tag.body, 0.12f);
        }
    }

    void Hud::Refresh(const Match& match, const Round& round, int activeSeat) {
        auto& registry = m_scene->GetRegistry();
        (void)match;

        //--- 中央 ---
        static constexpr const char* kWinds[] = {"東", "南", "西", "北"};
        const RoundSetup&            setup    = round.Setup();
        const std::string            name     = std::string(kWinds[setup.roundWind % 4]) + std::to_string(setup.roundNumber) + "局";
        if(name != m_roundName) {
            m_roundName = name;
            SetText(*m_scene, m_roundText, name);
            if(!m_first) {
                Motion::Bump(registry, m_center.body, 0.25f);
            }
        }
        const int wall = round.GetWall().LiveRemaining();
        if(wall != m_wall) {
            m_wall = wall;
            SetText(*m_scene, m_wallText, std::to_string(wall));
            // 最初の残りの枚数
            const float full   = m_playerCount == 4 ? 70.0f : 55.0f;
            auto&       gauge  = registry.GetComponent<SpriteComponent>(m_gauge);
            gauge.fillAmount   = std::clamp(static_cast<float>(wall) / full, 0.0f, 1.0f);
            gauge.tintColor    = wall > 20 ? Theme::Mint() : wall > 8 ? Theme::Hiyoko() : Theme::Ichigo();
            if(wall <= 8 && wall > 0) {
                Motion::Wiggle(registry, m_center.body, 5.0f);
            }
        }

        //--- 左上 ---
        SetText(*m_scene, m_honbaText, std::to_string(setup.honba) + "本場");
        SetText(*m_scene, m_depositText, "供託 " + std::to_string(round.Deposits()));
        const auto& indicators = round.GetWall().DoraIndicators();
        const auto  firstId    = indicators.empty() ? std::uint8_t{0xFF} : indicators.front().id;
        if(firstId != m_doraFirstId || static_cast<int>(indicators.size()) < m_doraShown) {
            // 局が変わった: いったん全部隠す
            m_doraFirstId = firstId;
            for(int i = 0; i < kMaxDora; ++i) {
                SetVisible(*m_scene, m_dora[i].soft.node, false);
            }
            m_doraShown = 0;
        }
        for(int i = m_doraShown; i < static_cast<int>(indicators.size()) && i < kMaxDora; ++i) {
            SetTileChip(*m_scene, m_dora[i], indicators[i]);
            SetVisible(*m_scene, m_dora[i].soft.node, true);
            Motion::PopIn(registry, m_dora[i].soft.body, 0.1f * static_cast<float>(i - m_doraShown));
        }
        m_doraShown = std::min(static_cast<int>(indicators.size()), kMaxDora);

        //--- 各席 ---
        for(int seat = 0; seat < m_playerCount; ++seat) {
            SeatTag&  t    = m_seats[seat];
            const int wind = round.SeatWind(seat);
            if(wind != t.windIndex) {
                t.windIndex = wind;
                SetText(*m_scene, t.windText, WindName(wind));
                SetSoftColor(*m_scene, t.wind, wind == 0 ? Theme::Hex(0xFFE9A8) : Theme::Milk());    // 親は少し黄色く
                if(!m_first) {
                    Motion::Wiggle(registry, t.wind.body, 12.0f);
                }
            }

            SetVisible(*m_scene, t.wareme.node, seat == setup.wareme);

            const int score = round.Score(seat);
            if(m_first) {
                t.score.Set(score, true);
                t.lastScore = score;
            } else if(score != t.lastScore) {
                const int delta = score - t.lastScore;
                t.lastScore     = score;
                t.score.Set(score);
                SetText(*m_scene, t.delta, Signed(delta));
                SetTextColor(*m_scene, t.delta, delta > 0 ? PlusColor() : MinusColor());
                Motion::RiseAndFade(registry, t.delta, 26.0f, 1.6f);
                Motion::Bump(registry, t.tag.body, 0.1f);
            }

            const bool riichi = round.Player(seat).riichi;
            if(riichi != t.riichi) {
                t.riichi = riichi;
                SetVisible(*m_scene, t.star.node, riichi);
                if(riichi) {
                    Motion::PopIn(registry, t.star.body);
                }
            }
            SetActive(seat, seat == activeSeat);
        }
        m_first = false;
    }

    void Hud::Update(float deltaTime) {
        if(m_faceLeft > 0.0f && (m_faceLeft -= deltaTime) <= 0.0f) {
            SwitchFace(Face::Normal);
        }
        for(int seat = 0; seat < m_playerCount; ++seat) {
            if(m_seats[seat].score.Update(deltaTime)) {
                Motion::Bump(m_scene->GetRegistry(), m_seats[seat].tag.body, 0.06f);
            }
        }
    }
}    // namespace Mahjong::UI
