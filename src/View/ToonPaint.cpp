//-------------------------------------------------------------
//! @file    ToonPaint.cpp
//! @brief   部屋や家具の色塗りの実装
//-------------------------------------------------------------
#include "View/ToonPaint.hpp"

#include <Tsukino/BuiltIn/ECS/Component/DirectionalLightComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/MaterialPropertyBlockComponent.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <cmath>

using namespace Tsukino::EngineIntegration;

namespace Mahjong::View {
    void PaintToon(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, float r, float g, float b) {
        auto& block          = scene.GetRegistry().AddComponent<Tsukino::BuiltIn::ECS::MaterialPropertyBlockComponent>(entity);
        block.baseColor      = hlslpp::float4(std::pow(r, 2.2f), std::pow(g, 2.2f), std::pow(b, 2.2f), 1);
        block.shadingModel   = Tsukino::GraphicsCommon::ShadingModel::Toon;
        block.toonThreshold  = 0.2f;
        block.toonSmoothness = 0.15f;
        block.toonShadeColor = hlslpp::float3(0.72f, 0.60f, 0.66f);
    }

    void AddRoomLight(Tsukino::ECS::Scene& scene, const hlslpp::float3& direction) {
        const auto light    = AddDirectionalLight(scene, direction, 3.0f);
        auto&      shadow   = scene.GetRegistry().GetComponent<Tsukino::BuiltIn::ECS::DirectionalLightComponent>(light).shadow;
        shadow.distance     = 6.0f;    // 奥の壁まで
        shadow.splitStart   = 0.8f;    // 卓の手前の縁あたり
        shadow.casterMargin = 5.0f;
    }

    void BuildBackdrop(Tsukino::ECS::Scene& scene) {
        // 色は UI のクリームに合わせて淡く
        PaintToon(scene, CreatePrimitive(scene, PrimitiveShape::Plane, hlslpp::float3(0, 0, 0), hlslpp::float3(16, 1, 16)), 0.93f, 0.80f, 0.76f);
        PaintToon(scene, CreatePrimitive(scene, PrimitiveShape::Cube, hlslpp::float3(0, 1.5f, 3.0f), hlslpp::float3(16, 3, 0.1f)), 0.98f, 0.88f, 0.80f);
        PaintToon(scene, CreatePrimitive(scene, PrimitiveShape::Cube, hlslpp::float3(0, 0.08f, 2.93f), hlslpp::float3(16, 0.16f, 0.06f)), 0.99f, 0.96f, 0.90f);
    }

    void BuildCounterStage(Tsukino::ECS::Scene& scene) {
        constexpr float kTop = 0.72f;    // 台の高さ（卓と同じ）
        AddCamera(scene, hlslpp::float3(0, 0.95f, -1.10f), hlslpp::float3(0, 0.765f, 0));
        AddRoomLight(scene, hlslpp::float3(0.3f, -1.0f, 0.75f));
        BuildBackdrop(scene);
        // 木の縁とミントの布
        PaintToon(scene, CreatePrimitive(scene, PrimitiveShape::Cube, hlslpp::float3(0, kTop - 0.25f, -0.28f), hlslpp::float3(4.0f, 0.50f, 0.32f)), 0.86f, 0.64f, 0.48f);
        PaintToon(scene, CreatePrimitive(scene, PrimitiveShape::Cube, hlslpp::float3(0, kTop - 0.245f, -0.30f), hlslpp::float3(3.9f, 0.50f, 0.29f)), 0.62f, 0.86f, 0.77f);
    }
}    // namespace Mahjong::View
