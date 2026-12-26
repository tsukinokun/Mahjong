//-------------------------------------------------------------
//! @file    ToonPaint.hpp
//! @brief   部屋や家具の色塗り（キャラと同じトゥーン調）
//-------------------------------------------------------------
#pragma once
#include <Tsukino/Core/ECS/Entity/Entity.hpp>

#include <hlsl++.h>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::View {
    //! 見た目の色（sRGB, 0〜1）で塗る。影は黒く沈ませない
    void PaintToon(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, float r, float g, float b);
    //! 部屋を照らす太陽を置く。影の範囲を部屋の大きさに合わせる（既定は150m先までで、影が粗くなってちらつく）
    void AddRoomLight(Tsukino::ECS::Scene& scene, const hlslpp::float3& direction);
    //! 床と奥の壁を置く
    void BuildBackdrop(Tsukino::ECS::Scene& scene);
    //! 台の向こうにキャラが立つ舞台（カメラ・光・部屋・手を置く台）。選択画面とおはなしで使う
    void BuildCounterStage(Tsukino::ECS::Scene& scene);
}    // namespace Mahjong::View
