//-------------------------------------------------------------
//! @file    TileMotion.cpp
//! @brief   牌の移動の実装
//-------------------------------------------------------------
#include "View/TileMotion.hpp"

#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>

#include <algorithm>
#include <cmath>

using Tsukino::BuiltIn::ECS::TransformComponent;

namespace Mahjong::View {
    namespace {
        float EaseInOut(float t) { return t * t * (3.0f - 2.0f * t); }

        void Apply(TransformComponent& transform, const Pose& pose) {
            transform.position = pose.position;
            transform.rotation = pose.rotation;
            transform.scale    = hlslpp::float3(pose.scale, pose.scale, pose.scale);
            transform.dirty    = true;
        }
    }    // namespace

    void TileMotionSystem::Update(Tsukino::ECS::Registry& registry, float deltaTime) {
        for(auto entity : registry.View<TransformComponent, TileMotionComponent>()) {
            auto& motion = registry.GetComponent<TileMotionComponent>(entity);
            if(!motion.active) {
                continue;
            }
            if(motion.delay > 0.0f) {
                motion.delay -= deltaTime;
                continue;
            }
            motion.elapsed += deltaTime;
            const float t = motion.duration > 0.0f ? std::min(motion.elapsed / motion.duration, 1.0f) : 1.0f;
            const float s = EaseInOut(t);

            Pose pose;
            pose.position = motion.from.position + (motion.to.position - motion.from.position) * s;
            pose.position += hlslpp::float3(0.0f, motion.arc * std::sin(3.14159265f * s), 0.0f);
            pose.rotation = Nlerp(motion.from.rotation, motion.to.rotation, s);
            pose.scale    = motion.from.scale + (motion.to.scale - motion.from.scale) * s;
            Apply(registry.GetComponent<TransformComponent>(entity), pose);
            if(t >= 1.0f) {
                motion.active = false;
            }
        }
    }

    void MoveTo(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, const Pose& target, float duration, float delay, float arc) {
        auto& registry  = scene.GetRegistry();
        auto& transform = registry.GetComponent<TransformComponent>(entity);
        if(!registry.HasComponent<TileMotionComponent>(entity)) {
            registry.AddComponent<TileMotionComponent>(entity);
        }
        auto& motion = registry.GetComponent<TileMotionComponent>(entity);
        if(duration <= 0.0f && delay <= 0.0f) {
            motion.active = false;
            Apply(transform, target);
            return;
        }
        motion.from     = Pose{transform.position, transform.rotation, float(transform.scale.x)};
        motion.to       = target;
        motion.delay    = delay;
        motion.elapsed  = 0.0f;
        motion.duration = duration;
        motion.arc      = arc;
        motion.active   = true;
    }

    void FinishMotions(Tsukino::ECS::Scene& scene) {
        auto& registry = scene.GetRegistry();
        for(auto entity : registry.View<TransformComponent, TileMotionComponent>()) {
            auto& motion = registry.GetComponent<TileMotionComponent>(entity);
            if(motion.active) {
                motion.active = false;
                Apply(registry.GetComponent<TransformComponent>(entity), motion.to);
            }
        }
    }
}    // namespace Mahjong::View
