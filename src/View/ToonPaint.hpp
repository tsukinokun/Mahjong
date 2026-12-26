//-------------------------------------------------------------
//! @file    ToonPaint.hpp
//! @brief   部屋や家具の色塗り（キャラと同じトゥーン調）
//-------------------------------------------------------------
#pragma once
#include <Tsukino/Core/ECS/Entity/Entity.hpp>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::View {
    //! 見た目の色（sRGB, 0〜1）で塗る。影は黒く沈ませない
    void PaintToon(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, float r, float g, float b);
    //! 床と奥の壁を置く
    void BuildBackdrop(Tsukino::ECS::Scene& scene);
    //! 台の向こうにキャラが立つ舞台（カメラ・光・部屋・手を置く台）。選択画面とおはなしで使う
    void BuildCounterStage(Tsukino::ECS::Scene& scene);
}    // namespace Mahjong::View
