//-------------------------------------------------------------
//! @file    FurnitureView.cpp
//! @brief   家具の形の実装。対局中もずっと出ているので、1点は 16 個以下の図形で作る
//-------------------------------------------------------------
#include "View/FurnitureView.hpp"

#include "UI/Theme.hpp"

#include <Tsukino/BuiltIn/ECS/Component/MaterialPropertyBlockComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <cmath>
#include <cstdint>
#include <functional>
#include <map>

using namespace Tsukino::EngineIntegration;
using namespace Tsukino::BuiltIn::ECS;
using hlslpp::float3;

namespace Mahjong::View {
    namespace {
        constexpr float         kTau   = 6.28318530718f;
        constexpr std::uint32_t kWood  = 0xC98F62;
        constexpr std::uint32_t kDark  = 0x9A6A4B;
        constexpr std::uint32_t kInk   = 0x5A3A35;
        constexpr std::uint32_t kMilk  = 0xFFFAF0;
        constexpr std::uint32_t kPink  = 0xF7A8B8;
        constexpr std::uint32_t kMint  = 0x9FDCC4;
        constexpr std::uint32_t kLilac = 0xC6B5F0;
        constexpr std::uint32_t kGold  = 0xFFD66B;
        constexpr std::uint32_t kLeaf  = 0x86C08A;
        constexpr std::uint32_t kRed   = 0xE8657E;

        class Builder {
        public:
            Builder(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity root)
                : m_scene(scene), m_root(root) {}

            void Ball(const float3& position, const float3& size, std::uint32_t color, float glow = 0.12f) { Add(PrimitiveShape::Sphere, position, size, color, 0.0f, glow); }
            //! roll = 手前から見た回転（ラジアン）
            void Box(const float3& position, const float3& size, std::uint32_t color, float roll = 0.0f, float glow = 0.12f) {
                Add(PrimitiveShape::Cube, position, size, color, roll, glow);
            }
            std::vector<Tsukino::ECS::Entity> Take() { return std::move(m_parts); }

        private:
            void Add(PrimitiveShape shape, const float3& position, const float3& size, std::uint32_t color, float roll, float glow) {
                auto&      registry = m_scene.GetRegistry();
                const auto e        = CreatePrimitive(m_scene, shape, position, size);
                auto&      t        = registry.GetComponent<TransformComponent>(e);
                t.parent            = m_root;
                t.rotation          = hlslpp::quaternion::rotation_z(roll);
                auto& block          = registry.AddComponent<MaterialPropertyBlockComponent>(e);
                block.baseColor      = UI::Theme::Hex(color);
                block.emissive       = UI::Theme::Hex(color).xyz * glow;
                block.shadingModel   = Tsukino::GraphicsCommon::ShadingModel::Toon;
                block.toonThreshold  = 0.3f;
                block.toonSmoothness = 0.12f;
                block.toonShadeColor = float3(0.80f, 0.64f, 0.66f);
                m_parts.push_back(e);
            }

            Tsukino::ECS::Scene&              m_scene;
            Tsukino::ECS::Entity              m_root;
            std::vector<Tsukino::ECS::Entity> m_parts;
        };

        //---- 壁（幅も高さも 0.28 まで）----
        void Wreath(Builder& b) {
            for(int i = 0; i < 10; ++i) {
                const float a = kTau * static_cast<float>(i) / 10.0f;
                const bool  nut = i % 3 == 1;
                b.Ball(float3(std::cos(a) * 0.095f, std::sin(a) * 0.095f, -0.03f), nut ? float3(0.055f, 0.060f, 0.055f) : float3(0.080f, 0.070f, 0.05f), nut ? 0xC4763F : kLeaf);
            }
            b.Ball(float3(-0.028f, -0.10f, -0.065f), float3(0.065f, 0.045f, 0.03f), kRed);
            b.Ball(float3(0.028f, -0.10f, -0.065f), float3(0.065f, 0.045f, 0.03f), kRed);
            b.Ball(float3(0, -0.10f, -0.075f), float3(0.028f, 0.028f, 0.03f), kPink);
        }
        void Abacus(Builder& b) {
            b.Box(float3(0, 0, -0.012f), float3(0.27f, 0.19f, 0.02f), kMilk);
            b.Box(float3(0, 0.095f, -0.03f), float3(0.28f, 0.024f, 0.04f), kDark);
            b.Box(float3(0, -0.095f, -0.03f), float3(0.28f, 0.024f, 0.04f), kDark);
            b.Box(float3(-0.13f, 0, -0.03f), float3(0.024f, 0.19f, 0.04f), kDark);
            b.Box(float3(0.13f, 0, -0.03f), float3(0.024f, 0.19f, 0.04f), kDark);
            b.Box(float3(0, 0.035f, -0.03f), float3(0.25f, 0.012f, 0.03f), kDark);
            const std::uint32_t colors[] = {0x7FA6DC, kPink, kGold};
            for(int i = 0; i < 9; ++i) {
                const int   col = i % 3;
                const float y   = i < 3 ? 0.063f : i < 6 ? (col == 1 ? 0.005f : -0.015f) : -0.060f;
                b.Ball(float3(-0.075f + 0.075f * static_cast<float>(col), y, -0.035f), float3(0.062f, 0.038f, 0.035f), colors[col]);
            }
        }
        void Clock(Builder& b) {
            b.Ball(float3(0, 0, -0.015f), float3(0.25f, 0.25f, 0.05f), kPink);
            b.Ball(float3(0, 0, -0.030f), float3(0.20f, 0.20f, 0.04f), kMilk, 0.25f);
            for(int i = 0; i < 4; ++i) {
                const float a = kTau * static_cast<float>(i) / 4.0f;
                b.Ball(float3(std::cos(a) * 0.076f, std::sin(a) * 0.076f, -0.045f), float3(0.018f, 0.018f, 0.012f), kInk);
            }
            b.Box(float3(-0.018f, 0.014f, -0.055f), float3(0.050f, 0.012f, 0.008f), kInk, -0.65f);
            b.Box(float3(0.022f, 0.025f, -0.055f), float3(0.068f, 0.009f, 0.008f), kInk, 0.85f);
            b.Ball(float3(0, 0, -0.058f), float3(0.02f, 0.02f, 0.012f), kRed);
            b.Ball(float3(-0.075f, 0.115f, -0.015f), float3(0.075f, 0.075f, 0.04f), kPink);    // 動物の耳
            b.Ball(float3(0.075f, 0.115f, -0.015f), float3(0.075f, 0.075f, 0.04f), kPink);
        }
        void Garland(Builder& b) {
            const std::uint32_t colors[] = {kPink, kGold, kMint, kLilac, kPink};
            for(int i = 0; i < 5; ++i) {
                const float x = -0.15f + 0.075f * static_cast<float>(i);
                const float y = 0.02f + x * x * 3.2f;
                b.Box(float3(x, y - 0.012f, -0.018f), float3(0.068f, 0.068f, 0.012f), colors[i], kTau / 8.0f);
                b.Ball(float3(x, y + 0.034f, -0.026f), float3(0.026f, 0.026f, 0.02f), kMilk);
            }
            b.Ball(float3(-0.038f, -0.085f, -0.02f), float3(0.046f, 0.046f, 0.02f), kGold);
            b.Ball(float3(0.038f, -0.085f, -0.02f), float3(0.046f, 0.046f, 0.02f), kPink);
        }

        //---- 棚（幅 0.28、高さ 0.28 まで）----
        void Bonito(Builder& b) {
            b.Box(float3(0, 0.055f, 0), float3(0.22f, 0.11f, 0.15f), kWood);
            b.Box(float3(0, 0.116f, 0), float3(0.235f, 0.016f, 0.165f), kDark);
            b.Ball(float3(0, 0.05f, -0.077f), float3(0.03f, 0.03f, 0.02f), kGold);
            b.Ball(float3(0.01f, 0.152f, 0), float3(0.19f, 0.065f, 0.075f), 0xA65F45);    // かつおぶし
            b.Box(float3(-0.095f, 0.158f, 0), float3(0.045f, 0.045f, 0.02f), 0xA65F45, kTau / 8.0f);
            b.Ball(float3(-0.05f, 0.200f, -0.01f), float3(0.055f, 0.014f, 0.04f), 0xF0B79A);
            b.Ball(float3(0.03f, 0.212f, 0.01f), float3(0.060f, 0.014f, 0.04f), 0xF0B79A);
        }
        void Trophy(Builder& b) {
            b.Box(float3(0, 0.022f, 0), float3(0.13f, 0.044f, 0.10f), kDark);
            b.Box(float3(0, 0.065f, 0), float3(0.028f, 0.06f, 0.028f), 0xF2B93F);
            b.Ball(float3(-0.072f, 0.165f, 0), float3(0.075f, 0.085f, 0.025f), 0xF2B93F);
            b.Ball(float3(0.072f, 0.165f, 0), float3(0.075f, 0.085f, 0.025f), 0xF2B93F);
            b.Ball(float3(0, 0.150f, 0), float3(0.145f, 0.155f, 0.125f), kGold, 0.25f);
            b.Ball(float3(0, 0.215f, 0), float3(0.150f, 0.028f, 0.130f), 0xFFE9A8, 0.25f);
            b.Ball(float3(0, 0.140f, -0.060f), float3(0.050f, 0.038f, 0.015f), kDark);    // 肉球
            for(int i = 0; i < 3; ++i) {
                b.Ball(float3(-0.024f + 0.024f * static_cast<float>(i), i == 1 ? 0.176f : 0.169f, -0.058f), float3(0.018f, 0.020f, 0.012f), kDark);
            }
        }
        void Honey(Builder& b) {
            b.Ball(float3(0, 0.090f, 0), float3(0.19f, 0.18f, 0.18f), 0xF2B04A);
            b.Ball(float3(0, 0.168f, 0), float3(0.150f, 0.045f, 0.140f), kDark);
            b.Ball(float3(0, 0.186f, 0), float3(0.125f, 0.040f, 0.115f), 0xFFCB4F, 0.3f);
            b.Ball(float3(-0.045f, 0.150f, -0.068f), float3(0.035f, 0.075f, 0.02f), 0xFFCB4F, 0.3f);    // たれたはちみつ
            b.Box(float3(0.055f, 0.225f, 0), float3(0.014f, 0.12f, 0.014f), kWood, -0.5f);
            b.Ball(float3(0, 0.085f, -0.082f), float3(0.095f, 0.070f, 0.02f), kMilk);
            b.Ball(float3(0, 0.085f, -0.094f), float3(0.036f, 0.034f, 0.01f), kRed);
        }
        void TeaSet(Builder& b) {
            b.Ball(float3(0, 0.008f, 0), float3(0.29f, 0.018f, 0.18f), kWood);
            b.Ball(float3(-0.045f, 0.080f, 0), float3(0.145f, 0.130f, 0.130f), kMint);
            b.Ball(float3(-0.045f, 0.144f, 0), float3(0.085f, 0.030f, 0.080f), kMilk);
            b.Ball(float3(-0.045f, 0.168f, 0), float3(0.026f, 0.026f, 0.026f), kRed);
            b.Box(float3(0.035f, 0.095f, 0), float3(0.070f, 0.020f, 0.022f), kMint, 0.6f);
            b.Ball(float3(-0.118f, 0.085f, 0), float3(0.055f, 0.080f, 0.020f), kMint);
            b.Ball(float3(0.090f, 0.043f, -0.02f), float3(0.080f, 0.065f, 0.075f), kMilk);
            b.Ball(float3(0.090f, 0.069f, -0.02f), float3(0.062f, 0.018f, 0.058f), 0xB5794A);
            b.Ball(float3(-0.045f, 0.085f, -0.062f), float3(0.034f, 0.034f, 0.012f), kPink);
        }

        //---- 床（高さ 0.5〜0.8。対局の画面では卓に隠れて 0.35 より上だけが見える）----
        void Perch(Builder& b) {
            b.Ball(float3(0, 0.02f, 0), float3(0.26f, 0.05f, 0.22f), kDark);
            b.Box(float3(0, 0.32f, 0), float3(0.045f, 0.62f, 0.045f), kWood);
            b.Box(float3(-0.065f, 0.47f, 0), float3(0.17f, 0.026f, 0.03f), kWood, -0.35f);
            b.Box(float3(0.065f, 0.56f, 0), float3(0.17f, 0.026f, 0.03f), kWood, 0.35f);
            b.Ball(float3(-0.135f, 0.50f, 0), float3(0.075f, 0.045f, 0.03f), kLeaf);
            b.Ball(float3(0.150f, 0.60f, 0), float3(0.080f, 0.048f, 0.03f), kLeaf);
            b.Ball(float3(0.0f, 0.66f, 0), float3(0.090f, 0.065f, 0.05f), kLeaf);
            b.Ball(float3(0.05f, 0.605f, -0.01f), float3(0.080f, 0.075f, 0.075f), kMilk, 0.25f);    // ことりの人形
            b.Ball(float3(0.05f, 0.605f, -0.05f), float3(0.018f, 0.012f, 0.02f), 0xF2A33C);
            b.Ball(float3(0.032f, 0.617f, -0.044f), float3(0.010f, 0.012f, 0.008f), kInk);
            b.Ball(float3(0.068f, 0.617f, -0.044f), float3(0.010f, 0.012f, 0.008f), kInk);
            b.Ball(float3(-0.06f, 0.435f, -0.02f), float3(0.042f, 0.048f, 0.042f), 0xC4763F);
        }
        void YarnBasket(Builder& b) {
            b.Box(float3(0, 0.15f, 0), float3(0.20f, 0.30f, 0.18f), kWood);    // 台
            b.Box(float3(0, 0.305f, 0), float3(0.27f, 0.022f, 0.24f), kDark);
            b.Ball(float3(0, 0.375f, 0), float3(0.27f, 0.13f, 0.23f), 0xE2B884);
            b.Ball(float3(0, 0.415f, 0), float3(0.285f, 0.045f, 0.245f), 0xC99A66);
            b.Ball(float3(-0.070f, 0.455f, -0.01f), float3(0.115f, 0.115f, 0.115f), kPink);
            b.Ball(float3(0.060f, 0.450f, -0.03f), float3(0.110f, 0.110f, 0.110f), kMint);
            b.Ball(float3(0.005f, 0.525f, 0.01f), float3(0.120f, 0.120f, 0.120f), kGold);
            b.Ball(float3(0.090f, 0.500f, 0.04f), float3(0.095f, 0.095f, 0.095f), kLilac);
            b.Box(float3(-0.05f, 0.56f, 0.02f), float3(0.012f, 0.22f, 0.012f), kMilk, 0.45f);
            b.Box(float3(0.07f, 0.57f, 0.02f), float3(0.012f, 0.22f, 0.012f), kMilk, -0.40f);
            b.Ball(float3(-0.098f, 0.655f, 0.02f), float3(0.030f, 0.030f, 0.030f), kRed);
            b.Ball(float3(0.113f, 0.668f, 0.02f), float3(0.030f, 0.030f, 0.030f), kRed);
        }
        void IceMachine(Builder& b) {
            b.Box(float3(0, 0.16f, 0), float3(0.24f, 0.32f, 0.20f), 0xBFE3F2);
            b.Box(float3(0, 0.33f, 0), float3(0.27f, 0.025f, 0.23f), 0x5B79A8);
            b.Box(float3(0.095f, 0.49f, 0.04f), float3(0.035f, 0.32f, 0.05f), 0x5B79A8);
            b.Box(float3(0, 0.65f, 0.01f), float3(0.24f, 0.05f, 0.13f), 0x5B79A8);
            b.Ball(float3(0, 0.72f, 0.01f), float3(0.14f, 0.030f, 0.12f), kRed);
            b.Ball(float3(0.055f, 0.745f, 0.01f), float3(0.034f, 0.045f, 0.034f), kMilk);
            b.Ball(float3(-0.02f, 0.585f, 0), float3(0.105f, 0.095f, 0.10f), 0xE6F7FF, 0.3f);
            b.Ball(float3(-0.02f, 0.375f, -0.02f), float3(0.135f, 0.075f, 0.12f), 0x7FA6DC);     // 器
            b.Ball(float3(-0.02f, 0.440f, -0.02f), float3(0.125f, 0.125f, 0.11f), kMilk, 0.35f);
            b.Ball(float3(-0.02f, 0.478f, -0.025f), float3(0.095f, 0.065f, 0.09f), kPink, 0.2f);
            b.Ball(float3(-0.02f, 0.18f, -0.10f), float3(0.12f, 0.12f, 0.02f), kMilk);
            b.Ball(float3(-0.02f, 0.18f, -0.112f), float3(0.055f, 0.055f, 0.01f), 0x7FA6DC);
        }
        void Cushions(Builder& b) {
            const std::uint32_t colors[] = {kLilac, kPink, kGold, kMint, 0xFFC9A3};
            const float         shift[]  = {0.0f, 0.018f, -0.015f, 0.012f, -0.006f};
            for(int i = 0; i < 5; ++i) {
                const float size = 0.31f - 0.018f * static_cast<float>(i);
                b.Ball(float3(shift[i], 0.055f + 0.098f * static_cast<float>(i), 0), float3(size, 0.125f, size * 0.85f), colors[i]);
            }
            b.Ball(float3(0, 0.555f, 0), float3(0.145f, 0.100f, 0.13f), kMilk, 0.25f);    // ひつじのぬいぐるみ
            b.Ball(float3(0, 0.560f, -0.060f), float3(0.070f, 0.062f, 0.045f), 0xF3CFA6);
            b.Ball(float3(-0.015f, 0.565f, -0.082f), float3(0.014f, 0.004f, 0.006f), kInk);
            b.Ball(float3(0.015f, 0.565f, -0.082f), float3(0.014f, 0.004f, 0.006f), kInk);
            b.Ball(float3(-0.045f, 0.590f, -0.03f), float3(0.050f, 0.045f, 0.045f), kMilk, 0.25f);
            b.Ball(float3(0.045f, 0.590f, -0.03f), float3(0.050f, 0.045f, 0.045f), kMilk, 0.25f);
        }
        void StarLamp(Builder& b) {
            b.Ball(float3(0, 0.02f, 0), float3(0.22f, 0.045f, 0.20f), kDark);
            b.Box(float3(0, 0.28f, 0), float3(0.024f, 0.52f, 0.024f), kWood);
            // 真ん中の丸に、角を外へ向けた5つのひし形を付けて星の形にする
            for(int i = 0; i < 5; ++i) {
                const float a = kTau * (0.25f + static_cast<float>(i) / 5.0f);
                b.Box(float3(std::cos(a) * 0.070f, 0.62f + std::sin(a) * 0.070f, 0), float3(0.082f, 0.082f, 0.036f), kGold, a + kTau / 8.0f, 0.7f);
            }
            b.Ball(float3(0, 0.62f, 0), float3(0.165f, 0.165f, 0.050f), kGold, 0.7f);
            b.Ball(float3(-0.028f, 0.632f, -0.030f), float3(0.014f, 0.018f, 0.01f), kInk);
            b.Ball(float3(0.028f, 0.632f, -0.030f), float3(0.014f, 0.018f, 0.01f), kInk);
            b.Ball(float3(-0.050f, 0.606f, -0.028f), float3(0.024f, 0.014f, 0.01f), kPink);
            b.Ball(float3(0.050f, 0.606f, -0.028f), float3(0.024f, 0.014f, 0.01f), kPink);
            b.Ball(float3(0.090f, 0.470f, 0), float3(0.040f, 0.040f, 0.030f), 0xFFE9A8, 1.0f);
        }
        void Plant(Builder& b) {
            b.Ball(float3(0, 0.10f, 0), float3(0.22f, 0.21f, 0.20f), kPink);
            b.Ball(float3(0, 0.190f, 0), float3(0.19f, 0.045f, 0.17f), kDark);
            b.Box(float3(0, 0.34f, 0), float3(0.028f, 0.32f, 0.028f), kWood);
            b.Ball(float3(-0.075f, 0.46f, 0), float3(0.145f, 0.085f, 0.06f), kLeaf);
            b.Ball(float3(0.080f, 0.50f, 0), float3(0.150f, 0.085f, 0.06f), 0x9CCF94);
            b.Ball(float3(-0.060f, 0.57f, 0.01f), float3(0.130f, 0.085f, 0.06f), 0x9CCF94);
            b.Ball(float3(0.050f, 0.62f, 0), float3(0.120f, 0.085f, 0.06f), kLeaf);
            b.Ball(float3(-0.005f, 0.69f, 0), float3(0.085f, 0.115f, 0.06f), 0x9CCF94);
            b.Ball(float3(-0.09f, 0.60f, -0.03f), float3(0.034f, 0.034f, 0.03f), kRed);
            b.Ball(float3(0.09f, 0.535f, -0.035f), float3(0.034f, 0.034f, 0.03f), kRed);
        }

        //---- 敷物（部屋の丸い敷物の上に重ねる）と卓の布（牌の見やすさを変えないよう、縁だけに飾る）----
        void KnitRug(Builder& b) {
            b.Ball(float3(0, 0, 0), float3(3.42f, 0.036f, 3.42f), 0xF6C9A8);
            b.Ball(float3(0, 0, 0), float3(3.10f, 0.044f, 3.10f), 0xFFF1DC);
            b.Ball(float3(0, 0, 0), float3(2.78f, 0.052f, 2.78f), 0xEFA7A0);
            b.Ball(float3(0, 0, 0), float3(2.40f, 0.060f, 2.40f), 0xFFF1DC);
            b.Ball(float3(0, 0, 0), float3(2.00f, 0.068f, 2.00f), 0xF6C9A8);
        }
        void FlowerRug(Builder& b) {
            for(int i = 0; i < 8; ++i) {
                const float a = kTau * (static_cast<float>(i) + 0.5f) / 8.0f;
                b.Ball(float3(std::cos(a) * 1.30f, 0, std::sin(a) * 1.30f), float3(1.15f, 0.050f, 1.15f), i % 2 == 0 ? 0xF9BFCB : 0xFFD9C2);
            }
            b.Ball(float3(0, 0, 0), float3(2.70f, 0.060f, 2.70f), 0xFFF0B8);
        }
        void Trim(Builder& b, std::uint32_t cloth, std::uint32_t dot) {
            b.Box(float3(0, 0.0005f, 0), float3(0.90f, 0.001f, 0.90f), cloth, 0.0f, 0.0f);
            for(int i = 0; i < 12; ++i) {
                const int   side = i / 3;
                const float t    = -0.28f + 0.28f * static_cast<float>(i % 3);
                const float edge = side % 2 == 0 ? 0.428f : -0.428f;
                b.Ball(side < 2 ? float3(t, 0.0015f, edge) : float3(edge, 0.0015f, t), float3(0.026f, 0.003f, 0.026f), dot, 0.4f);
            }
        }
        void WoolCloth(Builder& b) { Trim(b, 0xC98C98, kMilk); }
        void NightCloth(Builder& b) { Trim(b, 0x75609E, kGold); }
    }    // namespace

    std::vector<Tsukino::ECS::Entity> BuildFurniture(Tsukino::ECS::Scene& scene, const std::string& id, Tsukino::ECS::Entity root) {
        static const std::map<std::string, std::function<void(Builder&)>> kMakers = {
            {"Wreath", Wreath},   {"Abacus", Abacus},         {"Clock", Clock},           {"Garland", Garland},   {"Bonito", Bonito},     {"Trophy", Trophy},
            {"Honey", Honey},     {"TeaSet", TeaSet},         {"Perch", Perch},           {"YarnBasket", YarnBasket}, {"IceMachine", IceMachine},
            {"Cushions", Cushions}, {"StarLamp", StarLamp},   {"Plant", Plant},           {"KnitRug", KnitRug},   {"FlowerRug", FlowerRug},
            {"WoolCloth", WoolCloth}, {"NightCloth", NightCloth},
        };
        Builder    builder(scene, root);
        const auto it = kMakers.find(id);
        if(it != kMakers.end()) {
            it->second(builder);
        }
        return builder.Take();
    }

    void BuildKeepsake(Tsukino::ECS::Scene& scene, Yaku yakuman, Tsukino::ECS::Entity root) {
        Builder b(scene, root);
        // 金の台の上に、役にちなんだ小さな飾りを置く
        b.Box(float3(0, 0.008f, 0), float3(0.054f, 0.016f, 0.040f), kGold, 0.0f, 0.3f);
        auto stack = [&](std::uint32_t low, std::uint32_t middle, std::uint32_t top) {
            b.Ball(float3(0, 0.030f, 0), float3(0.038f, 0.032f, 0.036f), low, 0.3f);
            b.Ball(float3(0, 0.054f, 0), float3(0.031f, 0.027f, 0.030f), middle, 0.3f);
            b.Ball(float3(0, 0.074f, 0), float3(0.024f, 0.022f, 0.024f), top, 0.3f);
        };
        auto four = [&](std::uint32_t color, float size) {
            for(int i = 0; i < 4; ++i) {
                b.Ball(float3(i % 2 == 0 ? -0.014f : 0.014f, 0.030f + (i < 2 ? 0.0f : size * 0.85f), 0), float3(size, size, size), color, 0.3f);
            }
        };
        switch(yakuman) {
            case Yaku::Kokushi:    // 冠
                b.Box(float3(0, 0.032f, 0), float3(0.050f, 0.030f, 0.026f), kRed, 0.0f, 0.3f);
                for(int i = -1; i <= 1; ++i) {
                    b.Ball(float3(0.018f * static_cast<float>(i), i == 0 ? 0.062f : 0.053f, 0), float3(0.018f, 0.024f, 0.018f), kGold, 0.5f);
                }
                break;
            case Yaku::Suuankou: four(kInk, 0.027f); break;                  // 黒真珠
            case Yaku::Daisangen: stack(kMilk, kLeaf, kRed); break;          // 白・發・中
            case Yaku::Tsuuiisou: b.Box(float3(0, 0.045f, 0), float3(0.032f, 0.056f, 0.022f), kInk, 0.0f, 0.3f), b.Box(float3(0, 0.045f, -0.012f), float3(0.018f, 0.036f, 0.004f), kGold, 0.0f, 0.4f); break;
            case Yaku::Ryuuiisou: b.Ball(float3(0, 0.044f, 0), float3(0.052f, 0.052f, 0.048f), 0x4FAF6E, 0.35f), b.Ball(float3(-0.010f, 0.056f, -0.020f), float3(0.012f, 0.010f, 0.008f), kMilk, 0.6f); break;
            case Yaku::Chinroutou: stack(0x7FA6DC, kMilk, kRed); break;
            case Yaku::Shousuushii: four(0x7FA6DC, 0.022f); break;
            case Yaku::Daisuushii: four(0x7FA6DC, 0.029f), b.Ball(float3(0, 0.074f, 0), float3(0.020f, 0.020f, 0.020f), kGold, 0.5f); break;
            case Yaku::Chuuren:    // 灯籠
                b.Ball(float3(0, 0.044f, 0), float3(0.048f, 0.042f, 0.042f), kRed, 0.5f);
                b.Box(float3(0, 0.066f, 0), float3(0.028f, 0.008f, 0.026f), kGold, 0.0f, 0.4f), b.Box(float3(0, 0.024f, 0), float3(0.028f, 0.008f, 0.026f), kGold, 0.0f, 0.4f);
                break;
            case Yaku::Suukantsu:
                for(int i = 0; i < 4; ++i) {
                    b.Box(float3(0, 0.025f + 0.017f * static_cast<float>(i), 0), float3(0.042f - 0.006f * static_cast<float>(i), 0.015f, 0.030f), i % 2 == 0 ? kLilac : kMint, 0.0f, 0.3f);
                }
                break;
            case Yaku::Tenhou:    // お日さま
                for(int i = 0; i < 3; ++i) {
                    b.Box(float3(0, 0.048f, 0.002f), float3(0.042f, 0.042f, 0.010f), kGold, kTau / 12.0f * static_cast<float>(i), 0.6f);
                }
                b.Ball(float3(0, 0.048f, -0.004f), float3(0.036f, 0.036f, 0.018f), 0xF59A6B, 0.6f);
                break;
            default:    // 地和：若葉
                b.Ball(float3(0, 0.026f, 0), float3(0.044f, 0.022f, 0.036f), kDark);
                b.Box(float3(0, 0.045f, 0), float3(0.006f, 0.030f, 0.006f), kLeaf);
                b.Ball(float3(-0.013f, 0.062f, 0), float3(0.028f, 0.018f, 0.012f), kLeaf, 0.3f), b.Ball(float3(0.013f, 0.066f, 0), float3(0.028f, 0.018f, 0.012f), kLeaf, 0.3f);
                break;
        }
    }
}    // namespace Mahjong::View
