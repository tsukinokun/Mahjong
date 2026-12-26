//-------------------------------------------------------------
//! @file    ThemeAir.cpp
//! @brief   テーマがそろった部屋の小さな変化の実装
//-------------------------------------------------------------
#include "View/ThemeAir.hpp"

#include "UI/Theme.hpp"

#include <Tsukino/BuiltIn/ECS/Component/MaterialPropertyBlockComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/Engine/ECS/Scene.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

using namespace Tsukino::EngineIntegration;
using namespace Tsukino::BuiltIn::ECS;
using hlslpp::float3;

namespace Mahjong::View {
    namespace {
        constexpr float kLow  = 0.10f;    // 動く高さの範囲
        constexpr float kHigh = 1.45f;
        constexpr float kTau  = 6.28318530718f;

        struct Style {
            std::uint32_t colors[3];
            float3        size;
            float         glow;
            int           count;
            float         speed;    // 1秒に進む割合
        };
        // Theme の順（花びら・あわ・流れ星・ほたる・こんぺいとう・本のほこりの光）
        const Style kStyles[Game::kThemeCount] = {
            {{0xFFC4D0, 0xFFDCE3, 0xF7A8B8}, float3(0.034f, 0.010f, 0.022f), 0.45f, 18, 0.11f},
            {{0xE6F7FF, 0xBFE6F5, 0xFFFFFF}, float3(0.036f, 0.036f, 0.036f), 0.45f, 18, 0.12f},
            {{0xFFE9A8, 0xFFF6D8, 0xD8C8FF}, float3(0.110f, 0.012f, 0.012f), 1.40f, 7, 0.42f},
            {{0xE4FF9A, 0xFFF3A8, 0xE4FF9A}, float3(0.022f, 0.022f, 0.022f), 1.60f, 16, 0.07f},
            {{0xFFB7C5, 0xFFE39A, 0xB5EAD3}, float3(0.026f, 0.026f, 0.026f), 0.55f, 20, 0.13f},
            {{0xFFF1C4, 0xFFE3A0, 0xFFFFFF}, float3(0.014f, 0.014f, 0.014f), 1.10f, 20, 0.05f},
        };
    }    // namespace

    void ThemeAir::Show(Game::Theme theme) {
        if(theme == m_theme) {
            return;
        }
        for(const Piece& piece : m_pieces) {
            m_scene->DestroyEntity(piece.entity);
        }
        m_pieces.clear();
        m_theme = theme;
        if(theme == Game::Theme::None) {
            return;
        }
        const Style& style = kStyles[static_cast<int>(theme)];
        for(int i = 0; i < style.count; ++i) {
            Piece piece;
            const float t = static_cast<float>(i) / static_cast<float>(style.count);
            piece.x      = -1.35f + 2.70f * t;
            piece.z      = 0.75f + 0.70f * std::fmod(static_cast<float>(i) * 0.381966f, 1.0f);
            piece.life   = std::fmod(static_cast<float>(i) * 0.618034f, 1.0f);
            piece.speed  = style.speed * (0.8f + 0.4f * std::fmod(static_cast<float>(i) * 0.27f, 1.0f));
            piece.phase  = kTau * t * 3.0f;
            piece.size   = style.size * (0.75f + 0.5f * std::fmod(static_cast<float>(i) * 0.43f, 1.0f));
            piece.entity = CreatePrimitive(*m_scene, PrimitiveShape::Sphere, float3(0, -1, 0), piece.size);
            auto& block  = m_scene->GetRegistry().AddComponent<MaterialPropertyBlockComponent>(piece.entity);
            const auto color   = UI::Theme::Hex(style.colors[i % 3]);
            block.baseColor    = color;
            block.emissive     = color.xyz * style.glow;
            block.shadingModel = Tsukino::GraphicsCommon::ShadingModel::Toon;
            block.toonShadeColor = float3(0.9f, 0.85f, 0.88f);
            m_pieces.push_back(piece);
        }
    }

    void ThemeAir::Update(float deltaTime) {
        m_time += deltaTime;
        for(Piece& piece : m_pieces) {
            piece.life = std::fmod(piece.life + piece.speed * deltaTime, 1.0f);
            const float t     = piece.life;
            const float edge  = std::clamp(std::min(t, 1.0f - t) * 8.0f, 0.0f, 1.0f);    // 出るときと消えるときは小さく
            float       scale = edge;
            float       turn  = 0.0f;
            float3      at(piece.x, 0, piece.z);
            switch(m_theme) {
                case Game::Theme::Sea:    // 下から上へ、ゆらゆら
                    at = float3(piece.x + std::sin(m_time * 1.3f + piece.phase) * 0.05f, kLow + (kHigh - kLow) * t, piece.z);
                    break;
                case Game::Theme::Sky: {    // 右上から左下へさっと流れて、しばらく休む
                    const float run = std::clamp(t * 4.0f, 0.0f, 1.0f);
                    at    = float3(piece.x + 0.5f - run * 0.9f, 1.42f - run * 0.42f, 1.50f);
                    turn  = 0.44f;
                    scale = std::sin(run * 3.14159f);
                    break;
                }
                case Game::Theme::Forest:    // ほたる。ついたり消えたりしながら漂う
                    at    = float3(piece.x + std::sin(m_time * 0.6f + piece.phase) * 0.16f, 0.62f + std::sin(m_time * 0.45f + piece.phase * 1.7f) * 0.34f, piece.z);
                    scale = std::max(0.0f, std::sin(m_time * 1.6f + piece.phase * 2.3f));
                    break;
                case Game::Theme::Library:    // 光の中のほこり。ゆっくり上がる
                    at = float3(piece.x + std::sin(m_time * 0.4f + piece.phase) * 0.08f, 0.35f + 0.85f * t, piece.z);
                    break;
                default:    // 花びらと、こんぺいとう。上から下へ
                    at   = float3(piece.x + std::sin(m_time * 1.1f + piece.phase) * 0.09f, kHigh - (kHigh - kLow) * t, piece.z);
                    turn = m_time * 1.4f + piece.phase;
                    break;
            }
            auto& transform    = m_scene->GetRegistry().GetComponent<TransformComponent>(piece.entity);
            transform.position = at;
            transform.rotation = hlslpp::quaternion::rotation_z(turn);
            transform.scale    = piece.size * std::max(scale, 0.001f);
            transform.dirty    = true;
        }
    }
}    // namespace Mahjong::View
