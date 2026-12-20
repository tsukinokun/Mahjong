//-------------------------------------------------------------
//! @file    Callout.cpp
//! @brief   掛け声の表示の実装
//-------------------------------------------------------------
#include "UI/Callout.hpp"

#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/UIRectComponent.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UITweenUtility.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

using namespace Tsukino::BuiltIn::ECS;

namespace Mahjong::UI {
    namespace {
        // 掛け声の中心（画面の UI 座標）。席0 が手前
        const hlslpp::float2 kCenter[kMaxPlayers] = {
            hlslpp::float2(640.0f, 480.0f),
            hlslpp::float2(1010.0f, 330.0f),
            hlslpp::float2(640.0f, 190.0f),
            hlslpp::float2(270.0f, 330.0f),
        };
        const hlslpp::float2 kBox(360.0f, 110.0f);
        constexpr std::uint32_t kTagPop  = 0x4341'0001;
        constexpr std::uint32_t kTagFade = 0x4341'0002;
    }    // namespace

    void Callout::Initialize(Tsukino::ECS::Scene& scene, int playerCount) {
        m_scene = &scene;
        for(int seat = 0; seat < playerCount; ++seat) {
            auto text = Tsukino::EngineIntegration::CreateUIText(scene, "", kCenter[seat], hlslpp::float4(1, 1, 1, 1), entt::null, 25, kBox, 1.6f);
            auto& registry = scene.GetRegistry();
            // 真ん中を基準にして、拡大しても中心が動かないようにする
            registry.GetComponent<UIRectComponent>(text).pivot = hlslpp::float2(0.5f, 0.5f);
            auto& font        = registry.GetComponent<FontComponent>(text);
            font.outlineColor = hlslpp::float4(0.02f, 0.02f, 0.02f, 1.0f);
            font.outlineWidth = 4.0f;
            m_texts[seat]     = text;
        }
    }

    void Callout::Show(int seat, const std::string& text, const hlslpp::float4& color) {
        if(seat < 0 || seat >= kMaxPlayers || m_texts[seat] == Tsukino::ECS::Entity{entt::null}) {
            return;
        }
        auto& registry = m_scene->GetRegistry();
        auto& font     = registry.GetComponent<FontComponent>(m_texts[seat]);
        font.text      = text;
        font.color     = color;

        UITween pop;
        pop.property = UITweenProperty::Scale;
        pop.from     = 0.4f;
        pop.to       = 1.0f;
        pop.duration = 0.3f;
        pop.ease     = Tsukino::Core::Math::Easing::EaseType::OutBack;
        pop.tag      = kTagPop;
        UITweenUtility::Play(registry, m_texts[seat], pop);

        UITween fade;
        fade.property  = UITweenProperty::Alpha;
        fade.from      = 1.0f;
        fade.to        = 0.0f;
        fade.delay     = 0.9f;
        fade.duration  = 0.35f;
        fade.holdAtEnd = true;
        fade.tag       = kTagFade;
        UITweenUtility::Play(registry, m_texts[seat], fade);
    }
}    // namespace Mahjong::UI
