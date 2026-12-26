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

    //-------------------------------------------------------------
    // ふわふわの部品（Tools/gen_ui.py の画像を使う）
    //
    // 位置はすべて「中心」で書く（拡大・回転が中心から起きるように）。
    // 部品は 3 段になっている:
    //   node  … 動かさない置き場。位置と表示の切り替え（SetVisible）はここ
    //   body  … 塗り（色を付ける）。待機の動き・ぽよん・ボタンの手ごたえはここ
    //   line  … 輪郭線・影・つや（body の子。色は付けない）
    // 文字や小物は body の子にすると一緒に動く。
    //-------------------------------------------------------------
    enum class Skin { Panel, Pill, Circle, Bubble, Cloud, Star, Heart, Paw, BubbleRight };

    struct Soft {
        Tsukino::ECS::Entity node{entt::null};
        Tsukino::ECS::Entity body{entt::null};
        Tsukino::ECS::Entity line{entt::null};
    };

    struct SoftButton {
        Soft                 soft;
        Tsukino::ECS::Entity label{entt::null};
    };

    //! 描くものを持たない置き場（子をまとめて動かす・隠すため）
    Tsukino::ECS::Entity MakeNode(Tsukino::ECS::Scene& scene, const hlslpp::float2& center, Tsukino::ECS::Entity parent = entt::null);

    Soft MakeSoft(Tsukino::ECS::Scene& scene, Skin skin, const hlslpp::float2& center, const hlslpp::float2& size, const hlslpp::float4& color,
                  Tsukino::ECS::Entity parent = entt::null, int sortOrder = 10, bool clickable = false);
    void SetSoftSize(Tsukino::ECS::Scene& scene, const Soft& soft, const hlslpp::float2& size);
    void SetSoftColor(Tsukino::ECS::Scene& scene, const Soft& soft, const hlslpp::float4& color);

    //! こげ茶の文字にミルク色の縁取り。center は親の中心から
    Tsukino::ECS::Entity MakeLabel(Tsukino::ECS::Scene& scene, const std::string& text, const hlslpp::float2& center, const hlslpp::float2& boxSize,
                                   float scale, Tsukino::ECS::Entity parent = entt::null, int sortOrder = 12);
    //! 縁取りの色と太さ（0 で縁取りなし）
    void SetOutline(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity text, const hlslpp::float4& color, float width);

    //! 押すと縮み、離すと弾むふわふわのボタン（押されたかは Clicked(scene, button.soft.body)）
    SoftButton MakeSoftButton(Tsukino::ECS::Scene& scene, Skin skin, const std::string& text, const hlslpp::float2& center, const hlslpp::float2& size,
                              const hlslpp::float4& color, Tsukino::ECS::Entity parent = entt::null, int sortOrder = 20, float textScale = 0.72f);

    //! 塗りだけの小物（Sparkle・Dot）。クリックは通す
    Tsukino::ECS::Entity MakeDecor(Tsukino::ECS::Scene& scene, const std::string& name, const hlslpp::float2& center, const hlslpp::float2& size,
                                   const hlslpp::float4& color, Tsukino::ECS::Entity parent = entt::null, int sortOrder = 9);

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
