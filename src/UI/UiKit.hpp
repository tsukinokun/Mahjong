//-------------------------------------------------------------
//! @file    UiKit.hpp
//! @brief   画面 UI の小さな道具（ボタン・表示の切り替え・色）
//-------------------------------------------------------------
#pragma once
#include <Tsukino/Core/ECS/Entity/Entity.hpp>

#include <hlsl++.h>

#include <string>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::UI {
    //! 見た目の色（sRGB, 0〜1）を UI に渡す linear の色へ
    hlslpp::float4 Srgb(float r, float g, float b, float a = 1.0f);

    struct Button {
        Tsukino::ECS::Entity panel{entt::null};
        Tsukino::ECS::Entity label{entt::null};
    };

    //! 文字の入った押せる四角
    Button MakeButton(Tsukino::ECS::Scene& scene, const std::string& text, const hlslpp::float2& topLeft, const hlslpp::float2& size,
                      const hlslpp::float4& color, Tsukino::ECS::Entity parent = entt::null, int sortOrder = 20, float textScale = 0.6f);

    //! 子も含めて見せる／隠す（隠すとクリックも届かない）
    void SetVisible(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity root, bool visible);
    bool IsVisible(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity root);
    void SetText(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity text, const std::string& value);
    void SetTextColor(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity text, const hlslpp::float4& color);
    void SetPanelColor(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity panel, const hlslpp::float4& color);
    //! 左上の位置（親があれば親の左上から）
    void SetPosition(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, const hlslpp::float2& topLeft);
    void SetSize(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, const hlslpp::float2& size);

    //! このフレームに押されたか（隠れているときは false）
    bool Clicked(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity panel);
    bool Hovered(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity panel);
}    // namespace Mahjong::UI
