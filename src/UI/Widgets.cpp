//-------------------------------------------------------------
//! @file    Widgets.cpp
//! @brief   いくつかの画面で使う部品の実装
//-------------------------------------------------------------
#include "UI/Widgets.hpp"

#include "UI/Motion.hpp"
#include "UI/Theme.hpp"

#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/UIMotionComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/UIRectComponent.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>

using namespace Tsukino::BuiltIn::ECS;
using namespace Tsukino::EngineIntegration;

namespace Mahjong::UI {
    namespace {
        // src/View/TileFactory.cpp のアトラスの並びと揃える
        constexpr float kAtlasSize = 1024.0f;
        constexpr int   kColumns   = 8;
        constexpr float kCellW     = 128.0f;
        constexpr float kCellH     = 172.0f;
        constexpr float kInset     = 2.0f;
        constexpr float kAspect    = kCellW / kCellH;

        hlslpp::float4 FaceUv(const Tile& tile) {
            const int   cell = tile.red ? 34 + static_cast<int>(SuitOf(tile.type)) : static_cast<int>(tile.type);
            const float x    = static_cast<float>(cell % kColumns) * kCellW;
            const float y    = static_cast<float>(cell / kColumns) * kCellH;
            return hlslpp::float4((x + kInset) / kAtlasSize, (y + kInset) / kAtlasSize, (x + kCellW - kInset) / kAtlasSize,
                                  (y + kCellH - kInset) / kAtlasSize);
        }
    }    // namespace

    float TileChipWidth(float height) { return height * kAspect; }

    TileChip MakeTileChip(Tsukino::ECS::Scene& scene, const Tile& tile, const hlslpp::float2& center, float height, Tsukino::ECS::Entity parent,
                          int sortOrder, bool sideways) {
        auto&                registry = scene.GetRegistry();
        const float          width    = TileChipWidth(height);
        const hlslpp::float2 face(width, height);
        // 白い板は絵より一回り大きく（縁取りと影の分）
        const hlslpp::float2 board = sideways ? hlslpp::float2(height + 10.0f, width + 12.0f) : hlslpp::float2(width + 10.0f, height + 12.0f);
        TileChip             chip;
        chip.soft = MakeSoft(scene, Skin::Panel, center, board, Theme::Hex(0xFBF6EA), parent, sortOrder);
        chip.face = CreateUIPanel(scene, hlslpp::float2(0, -2), face, hlslpp::float4(1, 1, 1, 1), chip.soft.body, sortOrder + 2, false);
        auto& rect  = registry.GetComponent<UIRectComponent>(chip.face);
        rect.pivot  = hlslpp::float2(0.5f, 0.5f);
        auto& sprite         = registry.GetComponent<SpriteComponent>(chip.face);
        sprite.textureHandle = LoadAsset(scene, "Assets/Textures/Tiles/TileAtlas.png");
        sprite.raycastTarget = false;
        if(sideways) {
            auto& motion    = registry.AddComponent<UIMotionComponent>(chip.face);
            motion.rotation = -1.5707963f;
        }
        SetTileChip(scene, chip, tile);
        return chip;
    }

    void SetTileChip(Tsukino::ECS::Scene& scene, const TileChip& chip, const Tile& tile) {
        scene.GetRegistry().GetComponent<SpriteComponent>(chip.face).uvRect = FaceUv(tile);
    }

    void SetTileChipSideways(Tsukino::ECS::Scene& scene, const TileChip& chip, float height, bool sideways) {
        auto&       registry = scene.GetRegistry();
        const float width    = TileChipWidth(height);
        SetSoftSize(scene, chip.soft, sideways ? hlslpp::float2(height + 10.0f, width + 12.0f) : hlslpp::float2(width + 10.0f, height + 12.0f));
        auto& motion    = registry.HasComponent<UIMotionComponent>(chip.face) ? registry.GetComponent<UIMotionComponent>(chip.face)
                                                                              : registry.AddComponent<UIMotionComponent>(chip.face);
        motion.rotation = sideways ? -1.5707963f : 0.0f;
    }

    Tsukino::ECS::Entity MakeLine(Tsukino::ECS::Scene& scene, const hlslpp::float2& from, const hlslpp::float2& to, float width, const hlslpp::float4& color,
                                  Tsukino::ECS::Entity parent, int sortOrder) {
        auto&       registry = scene.GetRegistry();
        const float dx = float(to.x) - float(from.x), dy = float(to.y) - float(from.y);
        const auto  line = CreateUIPanel(scene, (from + to) * 0.5f, hlslpp::float2(std::sqrt(dx * dx + dy * dy), width), color, parent, sortOrder, false);
        registry.GetComponent<UIRectComponent>(line).pivot          = hlslpp::float2(0.5f, 0.5f);
        registry.GetComponent<SpriteComponent>(line).raycastTarget  = false;
        registry.AddComponent<UIMotionComponent>(line).rotation     = std::atan2(dy, dx);
        return line;
    }

    //-------------------------------------------------------------
    // CountUp
    //-------------------------------------------------------------
    void CountUp::Bind(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity text, std::string prefix, std::string suffix) {
        m_scene  = &scene;
        m_text   = text;
        m_prefix = std::move(prefix);
        m_suffix = std::move(suffix);
        Write();
    }

    void CountUp::Set(int target, bool instant) {
        m_target = target;
        if(instant) {
            m_shown = static_cast<float>(target);
            Write();
            return;
        }
        // 差が大きくても 0.9 秒ほどで数え終わるように
        m_speed = std::max(std::abs(static_cast<float>(target) - m_shown) / 0.9f, 1.0f);
    }

    bool CountUp::Update(float deltaTime) {
        if(!Counting()) {
            return false;
        }
        const float target = static_cast<float>(m_target);
        const float step   = m_speed * deltaTime;
        m_shown            = std::abs(target - m_shown) <= step ? target : m_shown + (target > m_shown ? step : -step);
        Write();
        return !Counting();
    }

    void CountUp::Write() {
        if(m_scene == nullptr) {
            return;
        }
        // 点数は 100 点単位なので、数えている間も 100 点ごとに見せる（細かい端数がちらつかないように）
        const int value = Counting() ? static_cast<int>(std::lround(m_shown / 100.0f)) * 100 : m_target;
        if(value != m_written) {
            m_written = value;
            SetText(*m_scene, m_text, m_prefix + std::to_string(value) + m_suffix);
        }
    }

    //-------------------------------------------------------------
    // SparkleBurst
    //-------------------------------------------------------------
    void SparkleBurst::Initialize(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity parent, int count, int sortOrder) {
        m_scene = &scene;
        const hlslpp::float4 colors[] = {Theme::Hiyoko(), Theme::Sakura(), Theme::Mint(), Theme::Lavender()};
        for(int i = 0; i < count; ++i) {
            const float size  = 22.0f + static_cast<float>((i * 7) % 4) * 6.0f;
            const auto  piece = MakeDecor(scene, i % 3 == 2 ? "Dot" : "Sparkle", hlslpp::float2(0, 0), hlslpp::float2(size, size), colors[i % 4], parent,
                                          sortOrder);
            Motion::Hide(scene.GetRegistry(), piece);
            m_pieces.push_back(piece);
        }
    }

    void SparkleBurst::Play(float radius, float delay) {
        if(m_scene == nullptr) {
            return;
        }
        ++m_round;
        auto&     registry = m_scene->GetRegistry();
        const int count    = static_cast<int>(m_pieces.size());
        for(int i = 0; i < count; ++i) {
            // 等間隔にならないよう、角度と距離を少しずつずらす
            const float wobble = std::sin(static_cast<float>(i * 7 + m_round * 3)) * 0.35f;
            const float angle  = (static_cast<float>(i) + wobble) / static_cast<float>(count) * 6.2831853f;
            const float dist   = radius * (0.7f + 0.3f * std::fabs(std::cos(static_cast<float>(i * 5 + m_round))));
            Motion::FlyAway(registry, m_pieces[i], std::cos(angle) * dist, std::sin(angle) * dist, 0.8f, delay + 0.02f * static_cast<float>(i % 3));
        }
    }

    std::string Signed(int value) { return (value > 0 ? "+" : "") + std::to_string(value); }
}    // namespace Mahjong::UI
