//-------------------------------------------------------------
//! @file    UiKit.cpp
//! @brief   画面 UI の小さな道具の実装
//-------------------------------------------------------------
#include "UI/UiKit.hpp"

#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/UICanvasGroupComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/UIRectComponent.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <cmath>

using namespace Tsukino::BuiltIn::ECS;
using namespace Tsukino::EngineIntegration;

namespace Mahjong::UI {
    hlslpp::float4 Srgb(float r, float g, float b, float a) { return hlslpp::float4(std::pow(r, 2.2f), std::pow(g, 2.2f), std::pow(b, 2.2f), a); }

    Button MakeButton(Tsukino::ECS::Scene& scene, const std::string& text, const hlslpp::float2& topLeft, const hlslpp::float2& size,
                      const hlslpp::float4& color, Tsukino::ECS::Entity parent, int sortOrder, float textScale) {
        Button button;
        button.panel = CreateUIPanel(scene, topLeft, size, color, parent, sortOrder, true);
        button.label = CreateUIText(scene, text, hlslpp::float2(0, 0), hlslpp::float4(1, 1, 1, 1), button.panel, sortOrder + 1, size, textScale);
        return button;
    }

    void SetVisible(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity root, bool visible) {
        auto& registry = scene.GetRegistry();
        if(!registry.HasComponent<UICanvasGroupComponent>(root)) {
            registry.AddComponent<UICanvasGroupComponent>(root);
        }
        registry.GetComponent<UICanvasGroupComponent>(root).alpha = visible ? 1.0f : 0.0f;
    }

    bool IsVisible(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity root) {
        auto& registry = scene.GetRegistry();
        return !registry.HasComponent<UICanvasGroupComponent>(root) || registry.GetComponent<UICanvasGroupComponent>(root).alpha > 0.0f;
    }

    void SetText(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity text, const std::string& value) {
        auto& font = scene.GetRegistry().GetComponent<FontComponent>(text);
        if(font.text != value) {
            font.text = value;
        }
    }

    void SetTextColor(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity text, const hlslpp::float4& color) {
        scene.GetRegistry().GetComponent<FontComponent>(text).color = color;
    }

    void SetPanelColor(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity panel, const hlslpp::float4& color) {
        scene.GetRegistry().GetComponent<SpriteComponent>(panel).tintColor = color;
    }

    void SetPosition(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, const hlslpp::float2& topLeft) {
        auto& transform    = scene.GetRegistry().GetComponent<TransformComponent>(entity);
        transform.position = hlslpp::float3(float(topLeft.x), float(topLeft.y), 0.0f);
        transform.dirty    = true;
    }

    void SetSize(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, const hlslpp::float2& size) {
        scene.GetRegistry().GetComponent<UIRectComponent>(entity).size = size;
    }

    bool Clicked(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity panel) {
        auto& registry = scene.GetRegistry();
        return registry.HasComponent<PointerTargetComponent>(panel) && registry.GetComponent<PointerTargetComponent>(panel).clicked;
    }

    bool Hovered(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity panel) {
        auto& registry = scene.GetRegistry();
        return registry.HasComponent<PointerTargetComponent>(panel) && registry.GetComponent<PointerTargetComponent>(panel).hovered;
    }
}    // namespace Mahjong::UI
