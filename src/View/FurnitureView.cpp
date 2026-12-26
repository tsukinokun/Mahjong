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

        //==== あとから増えた家具 ====
        // 棒を丸く並べた輪（枠・ラグの縁など）
        void Ring(Builder& b, const float3& center, float radius, int count, const float3& size, std::uint32_t color, float glow = 0.12f) {
            for(int i = 0; i < count; ++i) {
                const float a = kTau * static_cast<float>(i) / static_cast<float>(count);
                b.Ball(center + float3(std::cos(a) * radius, std::sin(a) * radius, 0), size, color, glow);
            }
        }
        //---- 壁 ----
        void Kakejiku(Builder& b) {
            b.Box(float3(0, 0, -0.010f), float3(0.17f, 0.27f, 0.012f), 0xB7C9A8);
            b.Box(float3(0, 0, -0.018f), float3(0.125f, 0.19f, 0.010f), kMilk, 0.0f, 0.3f);
            b.Box(float3(0, 0.138f, -0.018f), float3(0.20f, 0.018f, 0.022f), kDark);
            b.Box(float3(0, -0.138f, -0.018f), float3(0.20f, 0.020f, 0.024f), kDark);
            b.Ball(float3(0.026f, 0.050f, -0.026f), float3(0.044f, 0.044f, 0.008f), kRed, 0.3f);    // お日さまと山
            b.Box(float3(-0.020f, -0.040f, -0.025f), float3(0.058f, 0.058f, 0.006f), 0x7FA6DC, kTau / 8.0f);
            b.Ball(float3(-0.020f, -0.006f, -0.030f), float3(0.030f, 0.022f, 0.006f), kMilk, 0.4f);
            b.Box(float3(0, -0.072f, -0.028f), float3(0.125f, 0.044f, 0.008f), kLeaf);
        }
        void MoonWall(Builder& b) {
            for(int i = 0; i < 9; ++i) {    // 太さの変わる丸を弧に並べた三日月
                const float t = static_cast<float>(i) / 8.0f;
                const float a = 1.05f + t * 4.2f;
                const float w = 0.030f + 0.050f * std::sin(t * 3.14159f);
                b.Ball(float3(0.015f + std::cos(a) * 0.092f, std::sin(a) * 0.092f, -0.025f), float3(w, w, 0.035f), kGold, 0.55f);
            }
            b.Ball(float3(-0.076f, 0.012f, -0.046f), float3(0.012f, 0.014f, 0.008f), kInk);
            b.Ball(float3(-0.060f, -0.012f, -0.046f), float3(0.020f, 0.012f, 0.008f), kPink);
            for(int i = 0; i < 2; ++i) {
                b.Box(float3(0.050f + 0.045f * static_cast<float>(i), 0.030f - 0.050f * static_cast<float>(i), -0.03f), float3(0.030f, 0.030f, 0.014f), 0xFFE9A8, kTau / 8.0f, 0.8f);
            }
        }
        void StarWindow(Builder& b) {
            b.Box(float3(0, 0, -0.010f), float3(0.24f, 0.24f, 0.012f), 0x4A4E86, 0.0f, 0.35f);
            for(int i = 0; i < 4; ++i) {
                const bool up = i < 2;
                b.Box(up ? float3(0, i == 0 ? 0.125f : -0.125f, -0.025f) : float3(i == 2 ? 0.125f : -0.125f, 0, -0.025f), up ? float3(0.275f, 0.026f, 0.035f) : float3(0.026f, 0.275f, 0.035f), kMilk);
            }
            b.Box(float3(0, 0, -0.022f), float3(0.012f, 0.24f, 0.018f), kMilk);
            b.Box(float3(0, 0, -0.022f), float3(0.24f, 0.012f, 0.018f), kMilk);
            const float3 stars[] = {float3(-0.065f, 0.070f, -0.020f), float3(0.050f, 0.045f, -0.020f), float3(0.085f, 0.090f, -0.020f), float3(-0.080f, -0.040f, -0.020f), float3(0.070f, -0.075f, -0.020f)};
            for(int i = 0; i < 5; ++i) {
                const float size = i % 2 == 0 ? 0.026f : 0.018f;
                b.Box(stars[i], float3(size, size, 0.006f), 0xFFE9A8, kTau / 8.0f, 1.0f);
            }
            b.Ball(float3(-0.045f, -0.075f, -0.020f), float3(0.040f, 0.040f, 0.008f), kGold, 0.9f);
        }
        void Donut(Builder& b) {
            b.Ball(float3(0, 0, -0.020f), float3(0.275f, 0.275f, 0.060f), 0xE2A868);
            b.Ball(float3(0, 0.004f, -0.030f), float3(0.240f, 0.236f, 0.058f), kPink, 0.2f);
            b.Ball(float3(0, 0, -0.052f), float3(0.098f, 0.098f, 0.024f), 0xE2A868);
            b.Ball(float3(0, 0, -0.060f), float3(0.066f, 0.066f, 0.016f), kDark);
            const std::uint32_t colors[] = {kMilk, kGold, 0x7FC4EA, kMint};
            for(int i = 0; i < 9; ++i) {    // 色とりどりのつぶ
                const float a = kTau * static_cast<float>(i) / 9.0f;
                const float r = i % 2 == 0 ? 0.084f : 0.070f;
                b.Box(float3(std::cos(a) * r, std::sin(a) * r, -0.054f), float3(0.026f, 0.009f, 0.008f), colors[i % 4], a * 2.3f, 0.4f);
            }
        }
        void BookWall(Builder& b) {
            b.Box(float3(0, 0, -0.010f), float3(0.27f, 0.23f, 0.015f), kDark);
            b.Box(float3(0, -0.108f, -0.040f), float3(0.285f, 0.018f, 0.070f), kWood);
            b.Box(float3(0, 0.004f, -0.040f), float3(0.285f, 0.016f, 0.070f), kWood);
            b.Box(float3(0, 0.116f, -0.040f), float3(0.285f, 0.018f, 0.070f), kWood);
            const std::uint32_t colors[] = {kRed, 0x7FA6DC, kGold, kMint, kLilac, 0x7FA6DC, kPink, kGold, kLeaf, kRed};
            for(int i = 0; i < 10; ++i) {
                const int   row = i / 5, col = i % 5;
                const float h   = 0.074f + 0.012f * static_cast<float>((i * 3) % 3);
                b.Box(float3(-0.100f + 0.045f * static_cast<float>(col), (row == 0 ? 0.013f : -0.098f) + h * 0.5f, -0.045f), float3(0.034f, h, 0.05f), colors[i], col == 4 ? 0.18f : 0.0f);
            }
        }
        void FishWall(Builder& b) {
            b.Ball(float3(-0.020f, 0.030f, -0.030f), float3(0.170f, 0.115f, 0.045f), 0x7FB8E8);
            b.Box(float3(0.082f, 0.030f, -0.028f), float3(0.062f, 0.062f, 0.018f), 0x5B8FD0, kTau / 8.0f);
            b.Ball(float3(-0.070f, 0.048f, -0.054f), float3(0.028f, 0.030f, 0.010f), kMilk, 0.5f);
            b.Ball(float3(-0.074f, 0.048f, -0.060f), float3(0.014f, 0.016f, 0.008f), kInk);
            b.Ball(float3(-0.052f, 0.014f, -0.052f), float3(0.026f, 0.014f, 0.010f), kPink);
            b.Ball(float3(0.004f, 0.024f, -0.054f), float3(0.042f, 0.030f, 0.012f), 0x5B8FD0);
            b.Ball(float3(-0.010f, 0.092f, -0.028f), float3(0.070f, 0.038f, 0.018f), 0x5B8FD0);
            b.Ball(float3(0.050f, -0.085f, -0.026f), float3(0.085f, 0.055f, 0.030f), 0xFFC38A);    // 小さな子
            b.Box(float3(0.100f, -0.085f, -0.024f), float3(0.030f, 0.030f, 0.012f), 0xF2A05A, kTau / 8.0f);
            b.Ball(float3(0.024f, -0.076f, -0.042f), float3(0.011f, 0.012f, 0.006f), kInk);
            b.Ball(float3(-0.115f, 0.100f, -0.022f), float3(0.024f, 0.024f, 0.016f), 0xE6F7FF, 0.5f);
            b.Ball(float3(-0.095f, 0.130f, -0.022f), float3(0.016f, 0.016f, 0.012f), 0xE6F7FF, 0.5f);
            b.Ball(float3(-0.040f, -0.070f, -0.022f), float3(0.018f, 0.018f, 0.012f), 0xE6F7FF, 0.5f);
        }
        void Wheel(Builder& b) {
            Ring(b, float3(0, 0, -0.022f), 0.088f, 10, float3(0.066f, 0.066f, 0.026f), kWood);
            for(int i = 0; i < 4; ++i) {    // 持ち手まで通した棒
                b.Box(float3(0, 0, -0.034f), float3(0.285f, 0.020f, 0.020f), 0xE2B884, kTau * static_cast<float>(i) / 8.0f);
            }
            b.Ball(float3(0, 0, -0.046f), float3(0.066f, 0.066f, 0.030f), kDark);
            b.Ball(float3(0, 0, -0.062f), float3(0.034f, 0.034f, 0.014f), kGold, 0.3f);
        }

        //---- 棚 ----
        void Bonsai(Builder& b) {
            b.Box(float3(0, 0.030f, 0), float3(0.19f, 0.045f, 0.12f), 0x5B79A8);
            b.Ball(float3(0, 0.056f, 0), float3(0.17f, 0.030f, 0.10f), kDark);
            b.Box(float3(-0.010f, 0.095f, 0), float3(0.026f, 0.085f, 0.026f), kWood, 0.35f);
            b.Box(float3(0.004f, 0.150f, 0), float3(0.022f, 0.080f, 0.022f), kWood, -0.55f);
            b.Ball(float3(-0.070f, 0.140f, 0), float3(0.110f, 0.050f, 0.080f), kLeaf);
            b.Ball(float3(0.070f, 0.175f, 0), float3(0.120f, 0.052f, 0.085f), 0x6FAE78);
            b.Ball(float3(-0.010f, 0.225f, 0), float3(0.120f, 0.058f, 0.085f), kLeaf);
            b.Ball(float3(0.055f, 0.066f, -0.030f), float3(0.030f, 0.022f, 0.024f), kMilk);
        }
        void Planet(Builder& b) {
            b.Ball(float3(0, 0.014f, 0), float3(0.13f, 0.028f, 0.11f), kDark);
            b.Box(float3(0, 0.050f, 0), float3(0.016f, 0.060f, 0.016f), kGold);
            b.Ball(float3(0, 0.155f, 0), float3(0.155f, 0.155f, 0.150f), 0xB79CF0, 0.3f);
            b.Ball(float3(0, 0.155f, 0), float3(0.160f, 0.040f, 0.155f), 0xD8C8FF, 0.3f);
            b.Box(float3(0, 0.155f, -0.030f), float3(0.285f, 0.012f, 0.10f), kGold, 0.30f, 0.5f);
            b.Ball(float3(-0.026f, 0.185f, -0.070f), float3(0.014f, 0.018f, 0.01f), kInk);
            b.Ball(float3(0.026f, 0.185f, -0.070f), float3(0.014f, 0.018f, 0.01f), kInk);
            b.Ball(float3(0.110f, 0.245f, 0), float3(0.030f, 0.030f, 0.030f), 0xFFE9A8, 0.9f);
        }
        void Cake(Builder& b) {
            b.Ball(float3(0, 0.010f, 0), float3(0.27f, 0.020f, 0.22f), 0xBFE3F2);
            b.Ball(float3(0, 0.055f, 0), float3(0.215f, 0.080f, 0.185f), 0xF6D79A);
            b.Ball(float3(0, 0.085f, 0), float3(0.220f, 0.050f, 0.190f), kRed);
            b.Ball(float3(0, 0.120f, 0), float3(0.215f, 0.080f, 0.185f), kMilk, 0.35f);
            for(int i = 0; i < 5; ++i) {
                const float a = kTau * (static_cast<float>(i) + 0.75f) / 5.0f;
                b.Ball(float3(std::cos(a) * 0.070f, 0.158f, std::sin(a) * 0.058f), float3(0.050f, 0.036f, 0.050f), kPink, 0.3f);
            }
            b.Ball(float3(0, 0.185f, 0), float3(0.064f, 0.070f, 0.064f), kRed, 0.25f);
            b.Ball(float3(0, 0.220f, 0), float3(0.040f, 0.014f, 0.036f), kLeaf);
        }
        void CandyJar(Builder& b) {
            const std::uint32_t colors[] = {kPink, kGold, kMint, kLilac, kRed, 0x7FA6DC, kGold, kPink, kMint};
            for(int i = 0; i < 9; ++i) {    // びんの形に積んだあめ
                const int row = i / 3;
                b.Ball(float3(-0.050f + 0.050f * static_cast<float>(i % 3), 0.045f + 0.052f * static_cast<float>(row), row % 2 == 0 ? -0.020f : 0.010f), float3(0.064f, 0.060f, 0.064f), colors[i], 0.35f);
            }
            b.Ball(float3(0, 0.012f, 0), float3(0.195f, 0.024f, 0.16f), 0xBFE3F2);
            b.Ball(float3(0, 0.190f, 0), float3(0.180f, 0.030f, 0.15f), 0xBFE3F2);
            b.Ball(float3(0, 0.212f, 0), float3(0.150f, 0.040f, 0.13f), kPink);
            b.Ball(float3(0, 0.244f, 0), float3(0.042f, 0.042f, 0.042f), kMilk, 0.3f);
        }
        void Globe(Builder& b) {
            b.Ball(float3(0, 0.014f, 0), float3(0.15f, 0.028f, 0.12f), kDark);
            b.Box(float3(0, 0.040f, 0), float3(0.022f, 0.045f, 0.022f), kWood);
            b.Ball(float3(0, 0.150f, 0), float3(0.175f, 0.175f, 0.165f), 0x86C5EA, 0.2f);
            b.Ball(float3(-0.030f, 0.180f, -0.055f), float3(0.080f, 0.060f, 0.050f), kLeaf);
            b.Ball(float3(0.036f, 0.125f, -0.058f), float3(0.062f, 0.080f, 0.044f), kLeaf);
            b.Ball(float3(-0.045f, 0.115f, -0.058f), float3(0.034f, 0.028f, 0.030f), kLeaf);
            for(int i = 0; i < 5; ++i) {    // 金の弓
                const float a = -1.35f + 0.68f * static_cast<float>(i);
                b.Ball(float3(std::cos(a) * 0.108f, 0.150f + std::sin(a) * 0.108f, 0), float3(0.030f, 0.074f, 0.022f), kGold, 0.3f);
            }
        }
        void Books(Builder& b) {
            b.Box(float3(0.004f, 0.022f, 0), float3(0.235f, 0.040f, 0.16f), kRed);
            b.Box(float3(0.012f, 0.022f, -0.004f), float3(0.230f, 0.026f, 0.16f), kMilk);
            b.Box(float3(-0.010f, 0.064f, 0), float3(0.205f, 0.040f, 0.15f), 0x7FA6DC);
            b.Box(float3(-0.002f, 0.064f, -0.004f), float3(0.200f, 0.026f, 0.15f), kMilk);
            b.Box(float3(0.012f, 0.104f, 0), float3(0.185f, 0.036f, 0.14f), kGold);
            b.Box(float3(0.020f, 0.104f, -0.004f), float3(0.180f, 0.022f, 0.14f), kMilk);
            b.Ball(float3(0, 0.165f, 0), float3(0.100f, 0.090f, 0.085f), kDark);    // ふくろうの置物
            b.Ball(float3(-0.020f, 0.182f, -0.038f), float3(0.036f, 0.038f, 0.016f), kMilk, 0.3f);
            b.Ball(float3(0.020f, 0.182f, -0.038f), float3(0.036f, 0.038f, 0.016f), kMilk, 0.3f);
            b.Ball(float3(-0.020f, 0.182f, -0.047f), float3(0.014f, 0.016f, 0.008f), kInk);
            b.Ball(float3(0.020f, 0.182f, -0.047f), float3(0.014f, 0.016f, 0.008f), kInk);
            b.Ball(float3(0, 0.166f, -0.046f), float3(0.012f, 0.016f, 0.012f), 0xF2A33C);
            b.Box(float3(-0.034f, 0.210f, 0), float3(0.028f, 0.028f, 0.020f), kDark, kTau / 8.0f);
            b.Box(float3(0.034f, 0.210f, 0), float3(0.028f, 0.028f, 0.020f), kDark, kTau / 8.0f);
        }
        void Shell(Builder& b) {
            const std::uint32_t colors[] = {kPink, 0xFFD3DB, kPink, 0xFFD3DB, kPink, 0xFFD3DB, kPink};
            for(int i = 0; i < 7; ++i) {    // 扇のように開いた貝
                const float a = 0.42f + 0.385f * static_cast<float>(i);
                b.Ball(float3(std::cos(a) * 0.070f, 0.050f + std::sin(a) * 0.080f, 0.030f), float3(0.062f + 0.05f * std::fabs(std::cos(a)), 0.062f + 0.075f * std::sin(a), 0.045f), colors[i]);
            }
            b.Ball(float3(0, 0.026f, -0.010f), float3(0.215f, 0.052f, 0.150f), 0xFFD3DB);
            b.Ball(float3(0, 0.040f, -0.018f), float3(0.170f, 0.036f, 0.110f), kMilk, 0.3f);
            b.Ball(float3(0, 0.080f, -0.030f), float3(0.062f, 0.062f, 0.062f), 0xFFFFFF, 0.6f);    // 真珠
        }
        void SailShip(Builder& b) {
            b.Ball(float3(-0.070f, 0.018f, -0.015f), float3(0.150f, 0.050f, 0.120f), 0x7FC4EA, 0.2f);    // 波
            b.Ball(float3(0.075f, 0.018f, -0.015f), float3(0.150f, 0.050f, 0.120f), 0x7FC4EA, 0.2f);
            b.Ball(float3(0, 0.020f, -0.050f), float3(0.120f, 0.040f, 0.070f), 0xBFE6F5, 0.25f);
            b.Box(float3(0, 0.052f, 0), float3(0.165f, 0.036f, 0.070f), kWood);    // 船体
            b.Box(float3(-0.092f, 0.066f, 0), float3(0.044f, 0.030f, 0.060f), kWood, -0.55f);
            b.Box(float3(0.092f, 0.066f, 0), float3(0.044f, 0.030f, 0.060f), kWood, 0.55f);
            b.Box(float3(0, 0.074f, 0), float3(0.180f, 0.010f, 0.074f), kMilk);
            b.Box(float3(0, 0.165f, 0), float3(0.011f, 0.190f, 0.011f), kDark);
            b.Box(float3(-0.044f, 0.150f, -0.004f), float3(0.074f, 0.120f, 0.010f), kMilk, 0.06f, 0.35f);
            b.Box(float3(0.044f, 0.138f, -0.004f), float3(0.070f, 0.094f, 0.010f), kPink, -0.06f, 0.25f);
            b.Ball(float3(-0.044f, 0.150f, -0.012f), float3(0.036f, 0.036f, 0.008f), kRed, 0.25f);
            b.Box(float3(0.022f, 0.250f, 0), float3(0.044f, 0.024f, 0.006f), kRed, -0.1f);
        }

        //---- 床 ----
        void Andon(Builder& b) {
            b.Box(float3(0, 0.03f, 0), float3(0.24f, 0.06f, 0.22f), kInk);
            for(int i = 0; i < 4; ++i) {
                b.Box(float3(i % 2 == 0 ? -0.095f : 0.095f, 0.34f, i < 2 ? -0.085f : 0.085f), float3(0.018f, 0.60f, 0.018f), kInk);
            }
            b.Box(float3(0, 0.46f, 0), float3(0.175f, 0.32f, 0.155f), 0xFFE7B0, 0.0f, 0.75f);
            b.Box(float3(0, 0.46f, -0.082f), float3(0.19f, 0.012f, 0.012f), kInk);
            b.Box(float3(0, 0.46f, -0.082f), float3(0.012f, 0.32f, 0.012f), kInk);
            b.Box(float3(0, 0.645f, 0), float3(0.225f, 0.024f, 0.205f), kInk);
            b.Box(float3(0, 0.285f, 0), float3(0.205f, 0.020f, 0.185f), kInk);
            b.Ball(float3(0.045f, 0.54f, -0.080f), float3(0.040f, 0.040f, 0.008f), kPink, 0.6f);
            b.Ball(float3(-0.045f, 0.38f, -0.080f), float3(0.034f, 0.034f, 0.008f), kPink, 0.6f);
        }
        void Telescope(Builder& b) {
            b.Box(float3(-0.065f, 0.22f, 0), float3(0.022f, 0.46f, 0.022f), kWood, -0.26f);
            b.Box(float3(0.065f, 0.22f, 0), float3(0.022f, 0.46f, 0.022f), kWood, 0.26f);
            b.Box(float3(0, 0.22f, 0.05f), float3(0.022f, 0.45f, 0.022f), kDark);
            b.Ball(float3(0, 0.46f, 0), float3(0.060f, 0.060f, 0.060f), kGold);
            const float tilt = 0.62f;
            b.Box(float3(0, 0.53f, -0.01f), float3(0.26f, 0.080f, 0.080f), 0x5B6FB0, tilt);
            b.Box(float3(0.115f, 0.612f, -0.01f), float3(0.050f, 0.106f, 0.100f), kGold, tilt);
            b.Box(float3(-0.110f, 0.452f, -0.01f), float3(0.050f, 0.058f, 0.058f), kGold, tilt);
            b.Ball(float3(0.138f, 0.628f, -0.01f), float3(0.070f, 0.070f, 0.080f), 0xDDF3FF, 0.6f);
            b.Box(float3(-0.010f, 0.522f, -0.053f), float3(0.034f, 0.034f, 0.008f), 0xFFE9A8, tilt + kTau / 8.0f, 0.8f);
        }
        void Mushroom(Builder& b) {
            b.Ball(float3(0, 0.02f, 0), float3(0.28f, 0.05f, 0.24f), kLeaf);
            b.Ball(float3(0, 0.20f, 0), float3(0.150f, 0.40f, 0.140f), kMilk);
            b.Ball(float3(0, 0.43f, 0), float3(0.320f, 0.20f, 0.270f), kRed);
            b.Ball(float3(0, 0.375f, 0), float3(0.270f, 0.060f, 0.230f), 0xFFE3D0);
            b.Ball(float3(-0.075f, 0.475f, -0.095f), float3(0.062f, 0.050f, 0.030f), kMilk, 0.3f);
            b.Ball(float3(0.050f, 0.455f, -0.115f), float3(0.054f, 0.046f, 0.028f), kMilk, 0.3f);
            b.Ball(float3(0.015f, 0.515f, -0.060f), float3(0.050f, 0.032f, 0.040f), kMilk, 0.3f);
            b.Ball(float3(0.115f, 0.480f, -0.055f), float3(0.036f, 0.040f, 0.030f), kMilk, 0.3f);
            b.Ball(float3(-0.022f, 0.25f, -0.066f), float3(0.014f, 0.018f, 0.01f), kInk);
            b.Ball(float3(0.022f, 0.25f, -0.066f), float3(0.014f, 0.018f, 0.01f), kInk);
            b.Ball(float3(0.125f, 0.085f, -0.05f), float3(0.046f, 0.12f, 0.046f), kMilk);    // 小さなきのこ
            b.Ball(float3(0.125f, 0.155f, -0.05f), float3(0.100f, 0.066f, 0.090f), 0xF2A05A);
        }
        void SoftCream(Builder& b) {
            b.Ball(float3(0, 0.02f, 0), float3(0.24f, 0.05f, 0.22f), kPink);
            const std::uint32_t cone[] = {0xD9A05F, 0xE6B676};
            for(int i = 0; i < 5; ++i) {    // 下がすぼまったコーン
                const float w = 0.075f + 0.034f * static_cast<float>(i);
                b.Ball(float3(0, 0.095f + 0.062f * static_cast<float>(i), 0), float3(w, 0.085f, w * 0.92f), cone[i % 2]);
            }
            b.Ball(float3(0, 0.405f, 0), float3(0.255f, 0.115f, 0.225f), kMilk, 0.35f);
            b.Ball(float3(0.008f, 0.475f, 0), float3(0.205f, 0.105f, 0.185f), 0xFFD3DB, 0.3f);
            b.Ball(float3(-0.006f, 0.540f, 0), float3(0.150f, 0.095f, 0.135f), kMilk, 0.35f);
            b.Ball(float3(0.004f, 0.600f, 0), float3(0.092f, 0.085f, 0.085f), 0xFFD3DB, 0.3f);
            b.Ball(float3(0.016f, 0.650f, 0), float3(0.040f, 0.060f, 0.040f), kMilk, 0.35f);
            b.Box(float3(0.085f, 0.555f, 0.03f), float3(0.030f, 0.17f, 0.030f), kDark, -0.45f);
            b.Ball(float3(-0.065f, 0.500f, -0.085f), float3(0.040f, 0.040f, 0.030f), kRed, 0.25f);
        }
        void ReadingLamp(Builder& b) {
            b.Ball(float3(0, 0.02f, 0), float3(0.20f, 0.045f, 0.18f), kInk);
            b.Box(float3(-0.045f, 0.32f, 0), float3(0.020f, 0.60f, 0.020f), kGold);
            b.Box(float3(0.010f, 0.655f, 0), float3(0.15f, 0.018f, 0.018f), kGold, 0.50f);
            b.Ball(float3(0.070f, 0.640f, 0), float3(0.180f, 0.110f, 0.160f), 0x6FB79C);    // かさ
            b.Ball(float3(0.070f, 0.595f, 0), float3(0.165f, 0.045f, 0.145f), 0xFFE7B0, 1.0f);
            b.Ball(float3(0.070f, 0.575f, 0), float3(0.060f, 0.060f, 0.060f), 0xFFF3CF, 1.3f);
            b.Box(float3(0.020f, 0.30f, 0), float3(0.22f, 0.020f, 0.18f), kWood);    // 小さな台と、ひらいた本
            b.Box(float3(-0.010f, 0.330f, -0.02f), float3(0.085f, 0.016f, 0.10f), kMilk, 0.22f, 0.3f);
            b.Box(float3(0.070f, 0.330f, -0.02f), float3(0.085f, 0.016f, 0.10f), kMilk, -0.22f, 0.3f);
            b.Box(float3(0.030f, 0.316f, -0.02f), float3(0.180f, 0.010f, 0.115f), kRed);
            b.Box(float3(0.100f, 0.48f, -0.02f), float3(0.004f, 0.13f, 0.004f), kGold);
            b.Ball(float3(0.100f, 0.415f, -0.02f), float3(0.020f, 0.020f, 0.020f), kRed);
        }
        void Lighthouse(Builder& b) {
            b.Ball(float3(0, 0.03f, 0), float3(0.29f, 0.09f, 0.25f), 0xA9B4C6);
            for(int i = 0; i < 5; ++i) {    // 紅白の、上へ細くなる塔
                const float w = 0.165f - 0.014f * static_cast<float>(i);
                b.Box(float3(0, 0.100f + 0.084f * static_cast<float>(i), 0), float3(w, 0.085f, w), i % 2 == 0 ? kMilk : kRed, 0.0f, i % 2 == 0 ? 0.3f : 0.12f);
            }
            b.Box(float3(0, 0.488f, 0), float3(0.170f, 0.018f, 0.170f), 0x5B79A8);
            b.Box(float3(0, 0.545f, 0), float3(0.092f, 0.096f, 0.092f), 0xFFE9A8, 0.0f, 1.2f);
            b.Ball(float3(0, 0.598f, 0), float3(0.140f, 0.085f, 0.140f), kRed);
            b.Ball(float3(0, 0.645f, 0), float3(0.026f, 0.036f, 0.026f), kGold);
            b.Box(float3(0, 0.105f, -0.080f), float3(0.050f, 0.080f, 0.02f), 0x5B79A8);
            b.Ball(float3(0, 0.300f, -0.068f), float3(0.032f, 0.036f, 0.014f), 0x5B79A8);
            b.Ball(float3(-0.105f, 0.075f, -0.07f), float3(0.050f, 0.030f, 0.030f), kMilk, 0.3f);
        }

        //---- 敷物と卓の布 ----
        void TatamiRug(Builder& b) {
            b.Box(float3(0, 0.010f, 0), float3(2.86f, 0.026f, 2.86f), 0x6E8A5A);
            for(int i = 0; i < 4; ++i) {    // 縁のある畳を4枚
                const float x = i % 2 == 0 ? -0.70f : 0.70f, z = i < 2 ? -0.70f : 0.70f;
                b.Box(float3(x, 0.014f, z), float3(1.32f, 0.030f, 1.32f), i == 0 || i == 3 ? 0xD5DDA2 : 0xC6D292);
            }
        }
        void MoonRug(Builder& b) {
            b.Ball(float3(0, 0, 0), float3(3.42f, 0.040f, 3.42f), 0x5E62A6);
            b.Ball(float3(0, 0, 0), float3(3.02f, 0.050f, 3.02f), 0xFFE39A);
            b.Ball(float3(0.10f, 0, 0.10f), float3(2.66f, 0.060f, 2.66f), 0xFFF1C4);
            for(int i = 0; i < 6; ++i) {
                const float a = kTau * (static_cast<float>(i) + 0.4f) / 6.0f;
                b.Ball(float3(std::cos(a) * 1.02f, 0.012f, std::sin(a) * 1.02f), float3(0.26f, 0.046f, 0.26f), 0xF2CF7A);
            }
        }
        void CookieRug(Builder& b) {
            b.Ball(float3(0, 0, 0), float3(3.36f, 0.042f, 3.36f), 0xC98F52);
            b.Ball(float3(0, 0, 0), float3(3.14f, 0.056f, 3.14f), 0xE8BC7E);
            for(int i = 0; i < 9; ++i) {
                const float a = kTau * static_cast<float>(i) / 9.0f;
                const float r = i % 2 == 0 ? 1.24f : 0.98f;
                b.Ball(float3(std::cos(a) * r, 0.014f, std::sin(a) * r), float3(0.22f, 0.052f, 0.22f), 0x7A4B35);
            }
        }
        void PaperRug(Builder& b) {
            b.Box(float3(0, 0.006f, 0), float3(2.90f, 0.020f, 2.60f), 0x9C4F5C);
            b.Box(float3(0, 0.010f, 0), float3(2.66f, 0.024f, 2.36f), 0xFFF3DA);
            b.Box(float3(0, 0.014f, 0), float3(2.36f, 0.026f, 2.06f), 0xC97A82);
            for(int i = 0; i < 10; ++i) {    // 両わきの房
                b.Box(float3(i < 5 ? -1.50f : 1.50f, 0.006f, -1.0f + 0.5f * static_cast<float>(i % 5)), float3(0.13f, 0.014f, 0.10f), kGold);
            }
        }
        void WaveRug(Builder& b) {
            const std::uint32_t colors[] = {0x5FA8D8, 0x8CCBEA, 0xBFE6F5, 0x8CCBEA};
            for(int i = 0; i < 4; ++i) {
                const float size = 3.42f - 0.30f * static_cast<float>(i);
                b.Ball(float3(0, 0, 0), float3(size, 0.036f + 0.010f * static_cast<float>(i), size), colors[i]);
            }
            for(int i = 0; i < 12; ++i) {    // 波がしら
                const float a = kTau * static_cast<float>(i) / 12.0f;
                b.Ball(float3(std::cos(a) * 1.58f, 0.010f, std::sin(a) * 1.58f), float3(0.34f, 0.040f, 0.34f), 0xF2FBFF);
            }
        }
        void LeafCloth(Builder& b) { Trim(b, 0x5E8F62, 0xFFE9A8); }
        void BerryCloth(Builder& b) { Trim(b, 0xD9798A, 0xFFF3CF); }
        void CheckCloth(Builder& b) { Trim(b, 0x9A6A4B, kMint); }
        void SeaCloth(Builder& b) { Trim(b, 0x4F8DBE, kMilk); }

        //---- 壁紙（原点は壁の面。x は ±1.6、y は腰板の上 0.56〜1.45 くらいまで見える）----
        void WashiPaper(Builder& b) {
            for(int i = 0; i < 9; ++i) {
                b.Box(float3(-1.6f + 0.4f * static_cast<float>(i), 1.05f, -0.004f), float3(0.018f, 0.98f, 0.010f), kWood);
            }
            for(int i = 0; i < 3; ++i) {
                b.Box(float3(0, 0.72f + 0.30f * static_cast<float>(i), -0.004f), float3(3.4f, 0.014f, 0.010f), kWood);
            }
        }
        void SeaPaper(Builder& b) {
            for(int i = 0; i < 15; ++i) {
                const float size = 0.05f + 0.035f * static_cast<float>((i * 7) % 4);
                b.Ball(float3(-1.55f + 0.222f * static_cast<float>(i), 0.68f + 0.17f * static_cast<float>((i * 3) % 5), 0), float3(size, size, 0.012f), i % 3 == 0 ? 0xF2FBFF : 0xC9EBF7, 0.25f);
            }
        }
        void SkyPaper(Builder& b) {
            for(int i = 0; i < 16; ++i) {
                const float size = 0.018f + 0.010f * static_cast<float>((i * 5) % 3);
                b.Box(float3(-1.56f + 0.208f * static_cast<float>(i), 0.66f + 0.155f * static_cast<float>((i * 3 + i / 5) % 5), 0), float3(size, size, 0.008f), 0xFFE9A8, kTau / 8.0f, 0.9f);
            }
        }
        void ForestPaper(Builder& b) {
            for(int i = 0; i < 8; ++i) {
                const float x = -1.54f + 0.44f * static_cast<float>(i);
                const float h = 0.42f + 0.10f * static_cast<float>((i * 3) % 4);
                b.Box(float3(x, 0.62f + h * 0.25f, -0.002f), float3(0.035f, h * 0.6f, 0.008f), 0xB79A78);
                b.Ball(float3(x, 0.60f + h, 0), float3(0.28f, h, 0.010f), i % 2 == 0 ? 0xA6CF9C : 0x93C28E);
            }
        }
        void SweetsPaper(Builder& b) {
            for(int i = 0; i < 11; ++i) {
                b.Box(float3(-1.6f + 0.32f * static_cast<float>(i), 1.05f, -0.001f), float3(0.15f, 1.0f, 0.004f), 0xFFF6F2, 0.0f, 0.2f);
            }
        }
        void LibraryPaper(Builder& b) {
            for(int i = 0; i < 9; ++i) {
                b.Box(float3(-1.6f + 0.4f * static_cast<float>(i), 1.05f, -0.004f), float3(0.030f, 1.0f, 0.012f), 0x8FA88E);
                if(i < 7) {
                    b.Box(float3(-1.2f + 0.4f * static_cast<float>(i), 1.02f, 0), float3(0.07f, 0.07f, 0.006f), 0xD9C48A, kTau / 8.0f);
                }
            }
        }

        //---- 床（原点は部屋の真ん中。敷物の外の、壁ぎわの左右だけが見える）----
        void TatamiFloor(Builder& b) {
            for(int i = 0; i < 12; ++i) {
                const float side = i < 6 ? -1.0f : 1.0f;
                b.Box(float3(side * (0.80f + 0.42f * static_cast<float>(i % 6)), 0.002f, 0.9f), float3(0.030f, 0.004f, 1.6f), 0x6E8A5A);
            }
        }
        void SandFloor(Builder& b) {
            const std::uint32_t colors[] = {kPink, kMilk, 0xF2A05A, 0xBFE3F2};
            for(int i = 0; i < 12; ++i) {
                const float side = i < 6 ? -1.0f : 1.0f;
                b.Ball(float3(side * (1.02f + 0.17f * static_cast<float>(i % 6)), 0.008f, 1.40f - 0.17f * static_cast<float>((i * 5) % 6)), float3(0.055f, 0.020f, 0.045f), colors[i % 4], 0.3f);
            }
        }
        void NightFloor(Builder& b) {
            for(int i = 0; i < 14; ++i) {
                const float side = i < 7 ? -1.0f : 1.0f;
                b.Ball(float3(side * (0.98f + 0.15f * static_cast<float>(i % 7)), 0.004f, 1.42f - 0.15f * static_cast<float>((i * 4) % 7)), float3(0.032f, 0.008f, 0.032f), 0xFFE9A8, 0.9f);
            }
        }
        void GrassFloor(Builder& b) {
            for(int i = 0; i < 14; ++i) {
                const float side = i < 7 ? -1.0f : 1.0f;
                const bool  flower = i % 3 == 0;
                b.Ball(float3(side * (0.98f + 0.15f * static_cast<float>(i % 7)), 0.012f, 1.42f - 0.15f * static_cast<float>((i * 4) % 7)), flower ? float3(0.050f, 0.030f, 0.050f) : float3(0.090f, 0.050f, 0.060f),
                       flower ? (i % 2 == 0 ? kMilk : kGold) : 0x7DB57A, flower ? 0.4f : 0.12f);
            }
        }
        void BiscuitFloor(Builder& b) {
            for(int i = 0; i < 16; ++i) {
                const float side = i < 8 ? -1.0f : 1.0f;
                const int   col = i % 8 / 2, row = i % 2 * 2 + col % 2;
                b.Box(float3(side * (0.95f + 0.34f * static_cast<float>(col)), 0.002f, 1.43f - 0.34f * static_cast<float>(row)), float3(0.34f, 0.004f, 0.34f), 0xFFF1DC);
            }
        }
        void WoodFloor(Builder& b) {
            for(int i = 0; i < 7; ++i) {
                b.Box(float3(0, 0.002f, 1.50f - 0.24f * static_cast<float>(i)), float3(6.0f, 0.004f, 0.014f), 0x9A6A4B);
            }
            for(int i = 0; i < 8; ++i) {
                b.Box(float3((i < 4 ? -1.0f : 1.0f) * (1.0f + 0.32f * static_cast<float>(i % 4)), 0.002f, 1.38f - 0.24f * static_cast<float>(i * 3 % 5)), float3(0.014f, 0.004f, 0.24f), 0x9A6A4B);
            }
        }

        //==== 挑戦状の賞品 ====
        void GoldBonito(Builder& b) {    // 台の上で跳ねる、金のかつお
            b.Box(float3(0, 0.020f, 0), float3(0.20f, 0.040f, 0.12f), kDark);
            b.Box(float3(0, 0.048f, 0), float3(0.17f, 0.020f, 0.10f), kRed);
            b.Box(float3(0, 0.085f, 0), float3(0.022f, 0.070f, 0.022f), 0xF2B93F);
            b.Ball(float3(0, 0.165f, 0), float3(0.220f, 0.115f, 0.070f), kGold, 0.45f);
            b.Ball(float3(-0.020f, 0.143f, -0.012f), float3(0.150f, 0.060f, 0.060f), 0xFFF1C4, 0.45f);
            b.Box(float3(0.118f, 0.195f, 0), float3(0.030f, 0.080f, 0.018f), 0xF2B93F, -0.55f, 0.4f);
            b.Box(float3(0.118f, 0.145f, 0), float3(0.030f, 0.070f, 0.018f), 0xF2B93F, 0.60f, 0.4f);
            b.Box(float3(0.010f, 0.225f, 0), float3(0.060f, 0.035f, 0.014f), 0xF2B93F, -0.35f, 0.4f);
            b.Ball(float3(-0.070f, 0.180f, -0.032f), float3(0.018f, 0.020f, 0.010f), kInk);
            b.Ball(float3(-0.082f, 0.250f, -0.02f), float3(0.018f, 0.018f, 0.012f), kMilk, 0.9f);
            b.Ball(float3(0.080f, 0.255f, -0.02f), float3(0.013f, 0.013f, 0.010f), kMilk, 0.9f);
        }
        void HoneyFall(Builder& b) {    // 三段の皿を流れおちる、はちみつの噴水
            const float heights[] = {0.27f, 0.46f, 0.61f}, widths[] = {0.33f, 0.235f, 0.15f};
            b.Ball(float3(0, 0.03f, 0), float3(0.28f, 0.07f, 0.25f), kDark);
            b.Box(float3(0, 0.33f, 0), float3(0.050f, 0.62f, 0.050f), kWood);
            for(int i = 0; i < 3; ++i) {
                b.Ball(float3(0, heights[i], 0), float3(widths[i], 0.065f, widths[i] * 0.85f), kMilk);
                b.Ball(float3(0, heights[i] + 0.018f, 0), float3(widths[i] * 0.90f, 0.045f, widths[i] * 0.76f), 0xFFC04A, 0.45f);
            }
            b.Ball(float3(-0.085f, 0.370f, -0.045f), float3(0.034f, 0.180f, 0.030f), 0xFFCB4F, 0.45f);
            b.Ball(float3(0.090f, 0.375f, -0.030f), float3(0.030f, 0.170f, 0.028f), 0xFFCB4F, 0.45f);
            b.Ball(float3(0.010f, 0.545f, -0.062f), float3(0.028f, 0.140f, 0.024f), 0xFFCB4F, 0.45f);
            b.Ball(float3(0, 0.700f, 0), float3(0.070f, 0.080f, 0.066f), 0xFFC04A, 0.5f);
            b.Ball(float3(0.105f, 0.665f, -0.03f), float3(0.050f, 0.038f, 0.036f), kGold);    // みつばち
            b.Ball(float3(0.108f, 0.692f, -0.03f), float3(0.034f, 0.026f, 0.012f), kMilk, 0.5f);
        }
        void MusicBox(Builder& b) {    // ふたの開いた箱と、歌うことり
            b.Box(float3(0, 0.045f, 0), float3(0.22f, 0.090f, 0.15f), kWood);
            b.Box(float3(0, 0.094f, 0), float3(0.235f, 0.014f, 0.165f), kDark);
            b.Box(float3(0, 0.165f, 0.072f), float3(0.22f, 0.130f, 0.018f), kLeaf);
            b.Ball(float3(0, 0.168f, 0.058f), float3(0.130f, 0.090f, 0.012f), kMilk, 0.35f);
            b.Ball(float3(0, 0.103f, -0.005f), float3(0.110f, 0.020f, 0.100f), kGold, 0.35f);
            b.Ball(float3(0, 0.150f, -0.005f), float3(0.078f, 0.080f, 0.072f), kMilk, 0.3f);
            b.Ball(float3(0.044f, 0.145f, -0.005f), float3(0.030f, 0.045f, 0.050f), 0xC9BDB4);
            b.Ball(float3(-0.044f, 0.145f, -0.005f), float3(0.030f, 0.045f, 0.050f), 0xC9BDB4);
            b.Ball(float3(0, 0.150f, -0.044f), float3(0.018f, 0.012f, 0.018f), 0xF2A33C);
            b.Ball(float3(-0.017f, 0.164f, -0.036f), float3(0.010f, 0.012f, 0.008f), kInk);
            b.Ball(float3(0.017f, 0.164f, -0.036f), float3(0.010f, 0.012f, 0.008f), kInk);
            b.Ball(float3(0.075f, 0.250f, 0), float3(0.026f, 0.020f, 0.014f), kPink, 0.4f);    // 音符
            b.Box(float3(0.086f, 0.272f, 0), float3(0.006f, 0.050f, 0.006f), kPink, 0.0f, 0.4f);
            b.Box(float3(0.130f, 0.050f, 0), float3(0.040f, 0.012f, 0.012f), kGold);
            b.Ball(float3(0.150f, 0.068f, 0), float3(0.022f, 0.022f, 0.022f), kRed);
        }
        void Treasure(Builder& b) {    // 岩の上の宝箱
            b.Ball(float3(0, 0.12f, 0.01f), float3(0.34f, 0.28f, 0.28f), 0x9FB4BF);
            b.Box(float3(0, 0.340f, 0), float3(0.29f, 0.150f, 0.19f), kWood);
            b.Box(float3(-0.100f, 0.340f, -0.004f), float3(0.026f, 0.156f, 0.196f), 0xF2B93F);
            b.Box(float3(0.100f, 0.340f, -0.004f), float3(0.026f, 0.156f, 0.196f), 0xF2B93F);
            b.Box(float3(0, 0.520f, 0.090f), float3(0.29f, 0.160f, 0.030f), kDark);
            b.Ball(float3(0, 0.425f, -0.005f), float3(0.260f, 0.110f, 0.160f), kGold, 0.55f);
            b.Ball(float3(-0.070f, 0.478f, -0.030f), float3(0.055f, 0.055f, 0.050f), kRed, 0.4f);
            b.Ball(float3(0.030f, 0.490f, -0.020f), float3(0.060f, 0.060f, 0.055f), 0x7FD0E8, 0.4f);
            b.Ball(float3(0.095f, 0.466f, -0.030f), float3(0.046f, 0.046f, 0.044f), kMilk, 0.5f);
            b.Ball(float3(-0.015f, 0.350f, -0.100f), float3(0.050f, 0.058f, 0.020f), 0xF2B93F, 0.3f);
            b.Ball(float3(-0.015f, 0.346f, -0.112f), float3(0.014f, 0.022f, 0.008f), kInk);
            b.Ball(float3(0.125f, 0.225f, -0.090f), float3(0.070f, 0.030f, 0.060f), kPink);    // ひとで
        }
        void Tapestry(Builder& b) {    // 十色の四角をつないだ編みもの。すこしずつ、ずれている
            const std::uint32_t colors[] = {0xF59A4C, 0xA9744F, 0xF6EDE4, kPink, 0x6F8FD0, 0xFFF1D6, 0xEA9A48, 0xB9D98A, 0x8FCF7A};
            b.Box(float3(0, 0.132f, -0.018f), float3(0.29f, 0.018f, 0.020f), kWood);
            for(int i = 0; i < 9; ++i) {
                const float x = -0.080f + 0.080f * static_cast<float>(i % 3), y = 0.078f - 0.078f * static_cast<float>(i / 3);
                b.Box(float3(x, y, -0.014f - 0.002f * static_cast<float>(i % 2)), float3(0.080f, 0.078f, 0.014f), colors[i], (i % 2 == 0 ? 0.05f : -0.06f));
            }
            b.Ball(float3(0, 0, -0.026f), float3(0.036f, 0.032f, 0.010f), 0xD9A8DC, 0.35f);    // まんなかに、もう1匹ぶん
            for(int i = 0; i < 4; ++i) {
                b.Ball(float3(-0.090f + 0.060f * static_cast<float>(i), -0.128f, -0.016f), float3(0.022f, 0.030f, 0.018f), i % 2 == 0 ? kGold : kMint);
            }
        }
        void IceCastle(Builder& b) {
            constexpr std::uint32_t kIce = 0xCDEEFA, kRoof = 0x86BDE6;
            b.Ball(float3(0, 0.012f, 0), float3(0.28f, 0.034f, 0.19f), kMilk, 0.35f);
            b.Box(float3(0, 0.075f, 0.01f), float3(0.17f, 0.110f, 0.09f), kIce, 0.0f, 0.35f);
            b.Box(float3(0, 0.150f, 0.01f), float3(0.066f, 0.120f, 0.066f), kIce, 0.0f, 0.35f);
            for(int side = -1; side <= 1; side += 2) {
                const float x = 0.095f * static_cast<float>(side);
                b.Box(float3(x, 0.095f, 0), float3(0.050f, 0.150f, 0.050f), kIce, 0.0f, 0.35f);
                b.Box(float3(x, 0.182f, 0), float3(0.046f, 0.046f, 0.040f), kRoof, kTau / 8.0f, 0.35f);
            }
            b.Box(float3(0, 0.224f, 0.01f), float3(0.060f, 0.060f, 0.050f), kRoof, kTau / 8.0f, 0.35f);
            b.Ball(float3(0, 0.274f, 0.01f), float3(0.024f, 0.024f, 0.024f), kMilk, 0.9f);
            b.Ball(float3(0, 0.048f, -0.036f), float3(0.050f, 0.074f, 0.020f), 0x5B79A8);
            b.Ball(float3(0, 0.160f, -0.026f), float3(0.024f, 0.030f, 0.010f), kGold, 0.8f);
            b.Ball(float3(-0.095f, 0.110f, -0.026f), float3(0.018f, 0.024f, 0.010f), kGold, 0.8f);
            b.Ball(float3(0.095f, 0.110f, -0.026f), float3(0.018f, 0.024f, 0.010f), kGold, 0.8f);
            b.Ball(float3(0.080f, 0.035f, -0.070f), float3(0.032f, 0.036f, 0.030f), 0x3F5478);    // 見はりのペンギン
        }
        void CloudBed(Builder& b) {    // 星の柱に浮かぶ雲のベッド
            b.Ball(float3(0, 0.02f, 0), float3(0.22f, 0.045f, 0.20f), 0x8E8CC8);
            b.Box(float3(0, 0.20f, 0), float3(0.030f, 0.36f, 0.030f), kLilac);
            b.Ball(float3(0, 0.210f, -0.018f), float3(0.050f, 0.050f, 0.030f), kGold, 0.8f);
            b.Ball(float3(0, 0.430f, 0), float3(0.300f, 0.150f, 0.250f), kMilk, 0.4f);
            b.Ball(float3(-0.120f, 0.425f, -0.02f), float3(0.150f, 0.120f, 0.170f), kMilk, 0.4f);
            b.Ball(float3(0.120f, 0.425f, -0.02f), float3(0.150f, 0.120f, 0.170f), kMilk, 0.4f);
            b.Ball(float3(-0.095f, 0.515f, 0.02f), float3(0.120f, 0.075f, 0.120f), kPink);          // まくら
            b.Ball(float3(0.050f, 0.500f, -0.005f), float3(0.200f, 0.085f, 0.220f), 0xA9B4F0);      // ふとん
            b.Ball(float3(0.030f, 0.520f, -0.110f), float3(0.022f, 0.022f, 0.010f), kGold, 0.8f);
            b.Ball(float3(0.095f, 0.512f, -0.102f), float3(0.016f, 0.016f, 0.010f), kGold, 0.8f);
            b.Ball(float3(0.145f, 0.660f, 0.02f), float3(0.070f, 0.070f, 0.030f), kGold, 0.8f);     // お月さま
            b.Ball(float3(-0.060f, 0.680f, 0.02f), float3(0.024f, 0.024f, 0.016f), 0xFFE9A8, 0.9f);
            b.Ball(float3(0.040f, 0.735f, 0.02f), float3(0.018f, 0.018f, 0.014f), 0xFFE9A8, 0.9f);
        }
        void Carousel(Builder& b) {    // 三頭の木馬
            b.Ball(float3(0, 0.018f, 0), float3(0.27f, 0.036f, 0.22f), kPink);
            b.Box(float3(0, 0.120f, 0.02f), float3(0.028f, 0.190f, 0.028f), kGold, 0.0f, 0.3f);
            b.Ball(float3(0, 0.212f, 0), float3(0.270f, 0.050f, 0.220f), kMilk);
            b.Ball(float3(0, 0.234f, 0), float3(0.205f, 0.060f, 0.170f), kRed);
            b.Ball(float3(0, 0.258f, 0), float3(0.110f, 0.044f, 0.095f), kMilk);
            b.Ball(float3(0, 0.284f, 0), float3(0.026f, 0.026f, 0.026f), kGold, 0.5f);
            const std::uint32_t colors[] = {kMint, kMilk, kLilac};
            for(int i = 0; i < 3; ++i) {
                const float x = -0.080f + 0.080f * static_cast<float>(i), y = i == 1 ? 0.085f : 0.105f, z = i == 1 ? -0.070f : -0.030f;
                b.Box(float3(x, 0.120f, z), float3(0.007f, 0.180f, 0.007f), kGold);
                b.Ball(float3(x, y, z), float3(0.066f, 0.038f, 0.032f), colors[i], 0.25f);
                b.Ball(float3(x - 0.030f, y + 0.028f, z), float3(0.030f, 0.036f, 0.026f), colors[i], 0.25f);
            }
        }
        void FoxMask(Builder& b) {
            b.Box(float3(-0.074f, 0.090f, -0.016f), float3(0.076f, 0.076f, 0.024f), kMilk, kTau / 8.0f + 0.25f, 0.3f);
            b.Box(float3(0.074f, 0.090f, -0.016f), float3(0.076f, 0.076f, 0.024f), kMilk, kTau / 8.0f - 0.25f, 0.3f);
            b.Box(float3(-0.076f, 0.094f, -0.024f), float3(0.040f, 0.040f, 0.020f), kRed, kTau / 8.0f + 0.25f);
            b.Box(float3(0.076f, 0.094f, -0.024f), float3(0.040f, 0.040f, 0.020f), kRed, kTau / 8.0f - 0.25f);
            b.Ball(float3(0, 0.010f, -0.022f), float3(0.215f, 0.190f, 0.060f), kMilk, 0.3f);
            b.Ball(float3(0, -0.055f, -0.036f), float3(0.110f, 0.095f, 0.070f), kMilk, 0.3f);
            b.Box(float3(-0.050f, 0.018f, -0.054f), float3(0.058f, 0.013f, 0.010f), kInk, -0.35f);
            b.Box(float3(0.050f, 0.018f, -0.054f), float3(0.058f, 0.013f, 0.010f), kInk, 0.35f);
            b.Ball(float3(0, -0.050f, -0.072f), float3(0.022f, 0.016f, 0.010f), kInk);
            b.Ball(float3(0, 0.072f, -0.046f), float3(0.030f, 0.040f, 0.012f), kRed);
            b.Box(float3(-0.078f, -0.022f, -0.044f), float3(0.044f, 0.007f, 0.008f), kRed, 0.25f);
            b.Box(float3(0.078f, -0.022f, -0.044f), float3(0.044f, 0.007f, 0.008f), kRed, -0.25f);
            b.Ball(float3(-0.112f, -0.045f, -0.02f), float3(0.028f, 0.034f, 0.026f), kGold, 0.4f);    // 鈴
            b.Ball(float3(0.112f, -0.045f, -0.02f), float3(0.028f, 0.034f, 0.026f), kGold, 0.4f);
        }
        void Bamboo(Builder& b) {
            b.Ball(float3(0, 0.05f, 0), float3(0.30f, 0.12f, 0.24f), 0x7A9A6A);
            const float xs[] = {-0.070f, 0.015f, 0.085f}, tops[] = {0.62f, 0.78f, 0.55f};
            for(int i = 0; i < 3; ++i) {
                const float z = i == 1 ? 0.03f : -0.02f;
                b.Box(float3(xs[i], tops[i] * 0.5f + 0.03f, z), float3(0.038f, tops[i] - 0.06f, 0.038f), i == 1 ? 0x7DB56A : 0x93C77C);
                b.Box(float3(xs[i], tops[i] * 0.62f, z), float3(0.046f, 0.012f, 0.046f), 0x5E8F52);
                b.Ball(float3(xs[i] + (i == 0 ? -0.055f : 0.055f), tops[i] - 0.03f, z), float3(0.110f, 0.032f, 0.030f), kLeaf);
                b.Ball(float3(xs[i] + (i == 0 ? 0.045f : -0.045f), tops[i] + 0.005f, z), float3(0.100f, 0.030f, 0.028f), 0x9DD08F);
            }
            b.Box(float3(-0.010f, 0.200f, -0.105f), float3(0.050f, 0.075f, 0.010f), kMilk, 0.10f, 0.3f);    // みんなの名前の札
            b.Ball(float3(0.080f, 0.625f, -0.045f), float3(0.034f, 0.034f, 0.024f), 0xFFE9A8, 0.7f);        // 百年に一度の花
        }
        void Rainbow(Builder& b) {
            const std::uint32_t colors[] = {0xF58A98, 0xFFD66B, 0x8FCF9A, 0x86BDE6};
            for(int band = 0; band < 4; ++band) {    // 大きな円を重ね、下を雲で隠して虹にする
                const float size = 0.27f - 0.045f * static_cast<float>(band);
                b.Ball(float3(0, -0.035f, -0.008f - 0.006f * static_cast<float>(band)), float3(size, size, 0.016f), colors[band], 0.4f);
            }
            b.Ball(float3(0, -0.035f, -0.034f), float3(0.092f, 0.092f, 0.014f), 0xEAF6FF, 0.4f);
            const float xs[] = {-0.105f, -0.060f, -0.012f, 0.040f, 0.095f}, sizes[] = {0.085f, 0.100f, 0.092f, 0.102f, 0.088f};
            for(int i = 0; i < 5; ++i) {
                b.Ball(float3(xs[i], -0.105f + (i % 2 == 0 ? 0.0f : 0.012f), -0.044f), float3(sizes[i], sizes[i] * 0.80f, 0.030f), kMilk, 0.4f);
            }
            b.Ball(float3(0.030f, -0.052f, -0.062f), float3(0.050f, 0.040f, 0.026f), 0x8FCF7A);    // 橋をわたるかえる
            b.Ball(float3(0.018f, -0.032f, -0.066f), float3(0.018f, 0.018f, 0.016f), 0x8FCF7A);
            b.Ball(float3(0.042f, -0.032f, -0.066f), float3(0.018f, 0.018f, 0.016f), 0x8FCF7A);
        }
        void GroupPhoto(Builder& b) {
            b.Box(float3(0, 0, -0.012f), float3(0.29f, 0.215f, 0.022f), kWood);
            b.Box(float3(0, 0, -0.022f), float3(0.255f, 0.180f, 0.012f), 0xEAF3E2, 0.0f, 0.35f);
            b.Box(float3(0, -0.070f, -0.029f), float3(0.250f, 0.036f, 0.008f), 0x8CC2A8);
            const std::uint32_t colors[] = {0xF59A4C, 0xF6C3CE, 0x6F8FD0, 0xEA9A48, 0x8FCF7A, 0xFFF8EC};
            for(int i = 0; i < 6; ++i) {
                const float side = i < 3 ? -1.0f : 1.0f;
                const int   k    = i % 3;
                b.Ball(float3(side * (0.052f + 0.030f * static_cast<float>(k)), -0.030f + 0.036f * static_cast<float>(k % 2), -0.034f), float3(0.050f, 0.048f, 0.014f), colors[i], 0.25f);
            }
            b.Ball(float3(0, -0.026f, -0.036f), float3(0.082f, 0.076f, 0.014f), 0x9C7864);    // まんなかのはりねずみ
            b.Ball(float3(0, -0.034f, -0.042f), float3(0.056f, 0.048f, 0.014f), 0xF6DFC4, 0.25f);
            b.Ball(float3(-0.012f, -0.030f, -0.050f), float3(0.007f, 0.009f, 0.006f), kInk);
            b.Ball(float3(0.012f, -0.030f, -0.050f), float3(0.007f, 0.009f, 0.006f), kInk);
            b.Ball(float3(0, 0.116f, -0.024f), float3(0.036f, 0.036f, 0.020f), kRed);
        }
    }    // namespace

    std::vector<Tsukino::ECS::Entity> BuildFurniture(Tsukino::ECS::Scene& scene, const std::string& id, Tsukino::ECS::Entity root) {
        static const std::map<std::string, std::function<void(Builder&)>> kMakers = {
            {"Wreath", Wreath},   {"Abacus", Abacus},         {"Clock", Clock},           {"Garland", Garland},   {"Bonito", Bonito},     {"Trophy", Trophy},
            {"Honey", Honey},     {"TeaSet", TeaSet},         {"Perch", Perch},           {"YarnBasket", YarnBasket}, {"IceMachine", IceMachine},
            {"Cushions", Cushions}, {"StarLamp", StarLamp},   {"Plant", Plant},           {"KnitRug", KnitRug},   {"FlowerRug", FlowerRug},
            {"WoolCloth", WoolCloth}, {"NightCloth", NightCloth},
            {"Kakejiku", Kakejiku}, {"MoonWall", MoonWall}, {"StarWindow", StarWindow}, {"Donut", Donut},
            {"BookWall", BookWall}, {"FishWall", FishWall}, {"Wheel", Wheel}, {"Bonsai", Bonsai},
            {"Planet", Planet}, {"Cake", Cake}, {"CandyJar", CandyJar}, {"Globe", Globe},
            {"Books", Books}, {"Shell", Shell}, {"SailShip", SailShip}, {"Andon", Andon},
            {"Telescope", Telescope}, {"Mushroom", Mushroom}, {"SoftCream", SoftCream}, {"ReadingLamp", ReadingLamp},
            {"Lighthouse", Lighthouse}, {"TatamiRug", TatamiRug}, {"MoonRug", MoonRug}, {"CookieRug", CookieRug},
            {"PaperRug", PaperRug}, {"WaveRug", WaveRug}, {"LeafCloth", LeafCloth}, {"BerryCloth", BerryCloth},
            {"CheckCloth", CheckCloth}, {"SeaCloth", SeaCloth}, {"WashiPaper", WashiPaper}, {"SeaPaper", SeaPaper},
            {"SkyPaper", SkyPaper}, {"ForestPaper", ForestPaper}, {"SweetsPaper", SweetsPaper}, {"LibraryPaper", LibraryPaper},
            {"TatamiFloor", TatamiFloor}, {"SandFloor", SandFloor}, {"NightFloor", NightFloor}, {"GrassFloor", GrassFloor},
            {"BiscuitFloor", BiscuitFloor}, {"WoodFloor", WoodFloor},
            {"GoldBonito", GoldBonito},
            {"HoneyFall", HoneyFall},
            {"MusicBox", MusicBox},
            {"Treasure", Treasure},
            {"Tapestry", Tapestry},
            {"IceCastle", IceCastle},
            {"CloudBed", CloudBed},
            {"Carousel", Carousel},
            {"FoxMask", FoxMask},
            {"Bamboo", Bamboo},
            {"Rainbow", Rainbow},
            {"GroupPhoto", GroupPhoto},
        };
        Builder    builder(scene, root);
        const auto it = kMakers.find(id);
        if(it != kMakers.end()) {
            it->second(builder);
        }
        return builder.Take();
    }

    std::uint32_t RoomColor(const std::string& id, std::uint32_t fallback) {
        static const std::map<std::string, std::uint32_t> kColors = {
            {"WashiPaper", 0xFBF4DF}, {"SeaPaper", 0xA9DCEF},  {"SkyPaper", 0x6C6FB4},   {"ForestPaper", 0xDCEBC8},  {"SweetsPaper", 0xFBC9D3}, {"LibraryPaper", 0xA9BFA4},
            {"TatamiFloor", 0xC6D292}, {"SandFloor", 0xF6DFAE}, {"NightFloor", 0x565A9C}, {"GrassFloor", 0x9CCF94}, {"BiscuitFloor", 0xE6B676}, {"WoodFloor", 0xC98F62},
        };
        const auto it = kColors.find(id);
        return it == kColors.end() ? fallback : it->second;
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
