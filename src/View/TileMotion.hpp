//-------------------------------------------------------------
//! @file    TileMotion.hpp
//! @brief   牌（など）を目標の位置・向きへなめらかに動かす
//-------------------------------------------------------------
#pragma once
#include "View/TableLayout.hpp"

#include <Tsukino/Core/ECS/System/ISystem.hpp>
#include <Tsukino/Engine/ECS/Scene.hpp>

namespace Mahjong::View {
    //! 動きの途中の状態。TileMotionSystem が毎フレーム TransformComponent を書き換える
    struct TileMotionComponent {
        Pose  from;
        Pose  to;
        float delay    = 0.0f;    // 動き出すまでの秒数
        float elapsed  = 0.0f;
        float duration = 0.0f;
        float arc      = 0.0f;    // 途中で持ち上げる高さ（m）
        bool  active   = false;
    };

    class TileMotionSystem : public Tsukino::ECS::ISystem {
    public:
        void Update(Tsukino::ECS::Registry& registry, float deltaTime) override;
    };

    //! 今の位置から target へ動かす（duration が 0 ならすぐ置く）
    void MoveTo(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, const Pose& target, float duration, float delay = 0.0f, float arc = 0.0f);
    //! 動いている途中の物を、すべて終わりの位置へすぐ置く
    void FinishMotions(Tsukino::ECS::Scene& scene);
}    // namespace Mahjong::View
