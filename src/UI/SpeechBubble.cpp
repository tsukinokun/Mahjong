//-------------------------------------------------------------
//! @file    SpeechBubble.cpp
//! @brief   セリフの吹き出しの実装
//-------------------------------------------------------------
#include "UI/SpeechBubble.hpp"

#include "UI/Motion.hpp"
#include "UI/Theme.hpp"

#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>

namespace Mahjong::UI {
    namespace {
        constexpr float kTextScale = 0.54f;
        constexpr float kCharWidth = 17.5f;
        constexpr float kPadding   = 58.0f;

        struct TextShape {
            int rows    = 1;
            int longest = 0;
            int total   = 0;
        };

        TextShape Measure(const std::string& text) {
            TextShape shape;
            int       current = 0;
            for(const char c : text) {
                if(c == '\n') {
                    ++shape.rows;
                    current = 0;
                } else if((static_cast<unsigned char>(c) & 0xC0) != 0x80) {    // UTF-8 の文字の先頭だけ数える
                    ++shape.total;
                    shape.longest = std::max(shape.longest, ++current);
                }
            }
            return shape;
        }
    }    // namespace

    float SpeechBubble::ReadingSeconds(const std::string& text) { return 1.5f + 0.06f * static_cast<float>(Measure(text).total); }

    void SpeechBubble::Initialize(Tsukino::ECS::Scene& scene, const hlslpp::float2& edge, Anchor anchor, const hlslpp::float4& color,
                                  Tsukino::ECS::Entity parent, int sortOrder, std::uint32_t seed) {
        m_scene  = &scene;
        m_edge   = edge;
        m_anchor = anchor;
        m_bubble = MakeSoft(scene, anchor == Anchor::Right ? Skin::BubbleRight : Skin::Bubble, edge, hlslpp::float2(160, 100), color, parent, sortOrder);
        m_text   = MakeLabel(scene, "", hlslpp::float2(0, 0), hlslpp::float2(300, 60), kTextScale, m_bubble.body, sortOrder + 3);
        Motion::IdleStyle idle = Motion::Bouncy();
        idle.tiltDeg           = anchor == Anchor::Right ? 1.5f : -1.5f;
        Motion::Idle(scene.GetRegistry(), m_bubble.body, idle, seed);
        Motion::Hide(scene.GetRegistry(), m_bubble.body);
    }

    void SpeechBubble::Show(const std::string& text, float holdSeconds) {
        const TextShape shape  = Measure(text);
        const float     width  = std::max(120.0f, kCharWidth * static_cast<float>(shape.longest) + kPadding);
        const float     height = shape.rows > 1 ? 112.0f : 90.0f;
        const float     sign   = m_anchor == Anchor::Right ? -1.0f : 1.0f;
        SetPosition(*m_scene, m_bubble.node, m_edge + hlslpp::float2(sign * width * 0.5f, 0.0f));
        SetSoftSize(*m_scene, m_bubble, hlslpp::float2(width, height));
        SetText(*m_scene, m_text, text);
        SetSize(*m_scene, m_text, hlslpp::float2(width - 16.0f, height));
        SetPosition(*m_scene, m_text, hlslpp::float2(0.0f, -height * 0.115f));    // しっぽの分だけ上へ

        auto& registry = m_scene->GetRegistry();
        Motion::PopIn(registry, m_bubble.body);
        if(holdSeconds > 0.0f) {
            Motion::PopOut(registry, m_bubble.body, holdSeconds);
        }
    }

    void SpeechBubble::Hide() { Motion::Hide(m_scene->GetRegistry(), m_bubble.body); }

    void SpeechBubble::SetColor(const hlslpp::float4& color) { SetSoftColor(*m_scene, m_bubble, color); }
}    // namespace Mahjong::UI
