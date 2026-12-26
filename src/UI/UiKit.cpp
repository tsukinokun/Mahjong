//-------------------------------------------------------------
//! @file    UiKit.cpp
//! @brief   画面 UI の小さな道具の実装
//-------------------------------------------------------------
#include "UI/UiKit.hpp"

#include "UI/Theme.hpp"

#include <Tsukino/BuiltIn/ECS/Component/UIButtonFeedbackComponent.hpp>

#include <algorithm>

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

    namespace {
        //! 画像1組の情報。border は 9 スライスの帯（左・上・右・下。画像のピクセル）。すべて 0 なら伸ばして1枚で描く
        struct SkinInfo {
            const char*    name;
            hlslpp::float4 border;
            hlslpp::float2 texture;    // 画像の大きさ
        };

        // Tools/gen_ui.py の大きさと帯の幅に揃える。並びは Skin と同じ
        const hlslpp::float4 kNoSlice(0, 0, 0, 0);
        const SkinInfo       kSkins[] = {
            {"Panel", hlslpp::float4(40, 40, 40, 52), hlslpp::float2(128, 136)},
            {"Pill", hlslpp::float4(56, 54, 56, 58), hlslpp::float2(160, 112)},
            {"Circle", kNoSlice, hlslpp::float2(128, 136)},
            {"Bubble", hlslpp::float4(72, 42, 42, 80), hlslpp::float2(160, 176)},
            {"Cloud", kNoSlice, hlslpp::float2(320, 150)},
            {"Star", kNoSlice, hlslpp::float2(112, 120)},
            {"Heart", kNoSlice, hlslpp::float2(112, 116)},
            {"Paw", kNoSlice, hlslpp::float2(112, 116)},
            {"BubbleRight", hlslpp::float4(42, 42, 72, 80), hlslpp::float2(160, 176)},
        };

        std::string TexturePath(const std::string& file) { return "Assets/Textures/UI/" + file + ".png"; }

        void Center(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity) {
            scene.GetRegistry().GetComponent<UIRectComponent>(entity).pivot = hlslpp::float2(0.5f, 0.5f);
        }

        //! 画像より小さく描くときは、帯も真ん中も同じ割合で縮める。
        //! 帯だけが残って真ん中がつぶれると、そこだけ強く縮小されて横線のにじみになる
        float SliceScale(const hlslpp::float2& texture, const hlslpp::float2& size) {
            return std::min({1.0f, float(size.x) / float(texture.x), float(size.y) / float(texture.y)});
        }

        void ApplySlice(SpriteComponent& sprite, const SkinInfo& info, const hlslpp::float2& size) {
            sprite.sliceBorder = info.border;
            sprite.sliceScale  = SliceScale(info.texture, size);
        }
    }    // namespace

    Tsukino::ECS::Entity MakeNode(Tsukino::ECS::Scene& scene, const hlslpp::float2& center, Tsukino::ECS::Entity parent) {
        auto  entity       = scene.CreateEntity();
        auto& transform    = scene.GetRegistry().AddComponent<TransformComponent>(entity);
        transform.position = hlslpp::float3(float(center.x), float(center.y), 0.0f);
        transform.parent   = parent;
        transform.dirty    = true;
        return entity;
    }

    Soft MakeSoft(Tsukino::ECS::Scene& scene, Skin skin, const hlslpp::float2& center, const hlslpp::float2& size, const hlslpp::float4& color,
                  Tsukino::ECS::Entity parent, int sortOrder, bool clickable) {
        auto&           registry = scene.GetRegistry();
        const SkinInfo& info     = kSkins[static_cast<int>(skin)];
        Soft            soft;
        soft.node = MakeNode(scene, center, parent);

        soft.body = CreateUIPanel(scene, hlslpp::float2(0, 0), size, color, soft.node, sortOrder, clickable);
        Center(scene, soft.body);
        auto& body         = registry.GetComponent<SpriteComponent>(soft.body);
        body.textureHandle = LoadAsset(scene, TexturePath(std::string(info.name) + "_Base"));
        body.raycastTarget = clickable;
        ApplySlice(body, info, size);

        soft.line = CreateUIPanel(scene, hlslpp::float2(0, 0), size, hlslpp::float4(1, 1, 1, 1), soft.body, sortOrder + 1, false);
        Center(scene, soft.line);
        auto& line         = registry.GetComponent<SpriteComponent>(soft.line);
        line.textureHandle = LoadAsset(scene, TexturePath(std::string(info.name) + "_Line"));
        line.raycastTarget = false;
        ApplySlice(line, info, size);
        return soft;
    }

    void SetSoftSize(Tsukino::ECS::Scene& scene, const Soft& soft, const hlslpp::float2& size) {
        auto& registry = scene.GetRegistry();
        for(auto entity : {soft.body, soft.line}) {
            registry.GetComponent<UIRectComponent>(entity).size = size;
            auto& sprite = registry.GetComponent<SpriteComponent>(entity);
            for(const SkinInfo& info : kSkins) {    // 帯の幅から画像を見分ける
                if(float(info.border.x) == float(sprite.sliceBorder.x) && float(info.border.y) == float(sprite.sliceBorder.y) &&
                   float(info.border.z) == float(sprite.sliceBorder.z) && float(info.border.w) == float(sprite.sliceBorder.w)) {
                    sprite.sliceScale = SliceScale(info.texture, size);
                    break;
                }
            }
        }
    }

    void SetSoftColor(Tsukino::ECS::Scene& scene, const Soft& soft, const hlslpp::float4& color) { SetPanelColor(scene, soft.body, color); }

    Tsukino::ECS::Entity MakeLabel(Tsukino::ECS::Scene& scene, const std::string& text, const hlslpp::float2& center, const hlslpp::float2& boxSize,
                                   float scale, Tsukino::ECS::Entity parent, int sortOrder) {
        auto label = CreateUIText(scene, text, center, Theme::Choco(), parent, sortOrder, boxSize, scale);
        Center(scene, label);
        SetOutline(scene, label, Theme::Milk(), 3.0f);
        // この画面の文字はどれもゆれている札の上に乗るので、1文字ずつ画素にそろえると跳ねて見える
        scene.GetRegistry().GetComponent<FontComponent>(label).pixelSnap = false;
        return label;
    }

    void SetOutline(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity text, const hlslpp::float4& color, float width) {
        auto& font        = scene.GetRegistry().GetComponent<FontComponent>(text);
        font.outlineColor = color;
        font.outlineWidth = width;
    }

    SoftButton MakeSoftButton(Tsukino::ECS::Scene& scene, Skin skin, const std::string& text, const hlslpp::float2& center, const hlslpp::float2& size,
                              const hlslpp::float4& color, Tsukino::ECS::Entity parent, int sortOrder, float textScale) {
        SoftButton button;
        button.soft  = MakeSoft(scene, skin, center, size, color, parent, sortOrder, true);
        button.label = MakeLabel(scene, text, hlslpp::float2(0, -2), size, textScale, button.soft.body, sortOrder + 2);
        auto& feedback        = scene.GetRegistry().AddComponent<UIButtonFeedbackComponent>(button.soft.body);
        feedback.hoverScale   = 1.07f;
        feedback.pressScale   = 0.9f;
        feedback.clickPunch   = 0.18f;
        feedback.punchSeconds = 0.4f;
        return button;
    }

    Tsukino::ECS::Entity MakeDecor(Tsukino::ECS::Scene& scene, const std::string& name, const hlslpp::float2& center, const hlslpp::float2& size,
                                   const hlslpp::float4& color, Tsukino::ECS::Entity parent, int sortOrder) {
        auto decor = CreateUIPanel(scene, center, size, color, parent, sortOrder, false);
        Center(scene, decor);
        auto& sprite         = scene.GetRegistry().GetComponent<SpriteComponent>(decor);
        sprite.textureHandle = LoadAsset(scene, TexturePath(name));
        sprite.raycastTarget = false;
        return decor;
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
