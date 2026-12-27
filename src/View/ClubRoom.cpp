//-------------------------------------------------------------
//! @file    ClubRoom.cpp
//! @brief   「もふもふ荘」の部屋の実装
//-------------------------------------------------------------
#include "View/ClubRoom.hpp"

#include "UI/Theme.hpp"
#include "View/FurnitureView.hpp"
#include "View/TableLayout.hpp"
#include "View/ToonPaint.hpp"

#include <Tsukino/BuiltIn/ECS/Component/MaterialPropertyBlockComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/Engine/ECS/Scene.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>

using namespace Tsukino::EngineIntegration;
using hlslpp::float3;
using Tsukino::BuiltIn::ECS::TransformComponent;

namespace Mahjong::View {
    using Game::Spot;

    namespace {
        constexpr float kWallZ    = 1.60f;    // 壁の面
        constexpr float kShelfTop = 0.45f;
        constexpr float kKeepsakeY   = 0.70f;    // 記念品の棚の、下の段の高さ
        constexpr float kKeepsakeRow = 0.13f;
        constexpr float kPopTime  = 0.45f;

        float3 SpotPosition(Spot spot) {
            switch(spot) {
                case Spot::WallLeft: return float3(-0.40f, 0.81f, kWallZ);
                case Spot::WallRight: return float3(0.40f, 0.81f, kWallZ);
                case Spot::ShelfLeft: return float3(-0.71f, kShelfTop, 1.44f);
                case Spot::ShelfRight: return float3(0.71f, kShelfTop, 1.44f);
                case Spot::FloorLeft: return float3(-1.05f, 0.0f, 1.36f);
                case Spot::FloorRight: return float3(1.05f, 0.0f, 1.36f);
                case Spot::Rug:
                case Spot::Flooring: return float3(0, 0, 0);
                case Spot::Wallpaper: return float3(0, 0, kWallZ);
                default: return float3(0, Dim::TableTop, 0);
            }
        }

        //! 少し行きすぎてから戻る
        float OutBack(float t) {
            const float u = t - 1.0f;
            return 1.0f + 2.70158f * u * u * u + 1.70158f * u * u;
        }

        //! 対局での置き場所。見おろすカメラに入るように、棚と床の家具を卓のそばへ寄せる
        float3 MatchPosition(Spot spot) {
            switch(spot) {
                case Spot::ShelfLeft: return float3(-0.55f, kShelfTop, 0.80f);
                case Spot::ShelfRight: return float3(0.55f, kShelfTop, 0.80f);
                case Spot::FloorLeft: return float3(-1.20f, 0.0f, 0.62f);
                case Spot::FloorRight: return float3(1.20f, 0.0f, 0.62f);
                default: return SpotPosition(spot);
            }
        }
    }    // namespace

    float3 ClubRoom::MarkPosition(Spot spot) {
        switch(Game::PlaceOf(spot)) {
            case Game::Place::Wall: return SpotPosition(spot);
            case Game::Place::Shelf: return SpotPosition(spot) + float3(0, 0.12f, 0);
            case Game::Place::Floor: return SpotPosition(spot) + float3(0, 0.36f, 0);
            case Game::Place::Rug:
            case Game::Place::Flooring: return float3(1.30f, 0.03f, 0.62f);
            case Game::Place::Wallpaper: return float3(0, 1.1f, kWallZ);
            default: return SpotPosition(spot);
        }
    }

    float3 ClubRoom::KeepsakeMark() { return float3(0, kKeepsakeY - 0.04f, kWallZ - 0.05f); }

    void ClubRoom::BuildKeepsakes(const Game::Clubhouse& club) {
        constexpr int kColumns = 6;
        const int     first    = static_cast<int>(Yaku::Kokushi);
        const int     count    = static_cast<int>(Yaku::Count) - first;
        for(int row = 0; row < (count + kColumns - 1) / kColumns; ++row) {
            PaintToon(*m_scene, CreatePrimitive(*m_scene, PrimitiveShape::Cube, float3(0, kKeepsakeY + kKeepsakeRow * static_cast<float>(row), kWallZ - 0.035f), float3(0.42f, 0.014f, 0.07f)),
                      0.90f, 0.70f, 0.53f);
        }
        for(int i = 0; i < count; ++i) {
            const Yaku yaku = static_cast<Yaku>(first + i);
            if(!club.Keepsakes().contains(YakuName(yaku))) {
                continue;
            }
            const auto root = m_scene->CreateEntity();
            // 上の段の左から並べる
            m_scene->GetRegistry().AddComponent<TransformComponent>(root).position =
                float3(0.068f * (static_cast<float>(i % kColumns) - 0.5f * (kColumns - 1)), kKeepsakeY + 0.007f + (i < kColumns ? kKeepsakeRow : 0.0f), kWallZ - 0.038f);
            BuildKeepsake(*m_scene, yaku, root);
        }
    }

    void ClubRoom::Build(Tsukino::ECS::Scene& scene, const Game::Clubhouse& club, Layout layout) {
        using Dim::TableHalf;
        using Dim::TableTop;
        m_scene   = &scene;
        auto at   = [layout](Spot spot) { return layout == Layout::Match ? MatchPosition(spot) : SpotPosition(spot); };
        auto cube = [&](const float3& position, const float3& size, float r, float g, float b) {
            PaintToon(scene, CreatePrimitive(scene, PrimitiveShape::Cube, position, size), r, g, b);
        };
        // 床と壁（色は UI のクリームに合わせて淡く）、腰板と幅木
        m_floor = CreatePrimitive(scene, PrimitiveShape::Plane, float3(0, 0, 0), float3(16, 1, 16));
        m_wall  = CreatePrimitive(scene, PrimitiveShape::Cube, float3(0, 1.5f, kWallZ + 0.05f), float3(16, 3, 0.1f));
        PaintToon(scene, m_floor, 1, 1, 1);
        PaintToon(scene, m_wall, 1, 1, 1);
        PaintRoom(Spot::Wallpaper, "");
        PaintRoom(Spot::Flooring, "");
        cube(float3(0, 0.27f, kWallZ - 0.005f), float3(16, 0.54f, 0.02f), 0.99f, 0.95f, 0.89f);
        cube(float3(0, 0.55f, kWallZ - 0.015f), float3(16, 0.025f, 0.04f), 0.86f, 0.68f, 0.54f);
        // 左右の棚
        for(const Spot spot : {Spot::ShelfLeft, Spot::ShelfRight}) {
            const float3 top = at(spot);
            const float  x   = float(top.x), z = float(top.z);
            cube(float3(x, kShelfTop * 0.5f - 0.01f, z), float3(0.29f, kShelfTop - 0.02f, 0.22f), 0.80f, 0.60f, 0.46f);
            cube(float3(x, kShelfTop - 0.012f, z), float3(0.33f, 0.024f, 0.25f), 0.90f, 0.70f, 0.53f);
            for(int i = 0; i < 2; ++i) {
                const float y = 0.12f + 0.19f * static_cast<float>(i);
                cube(float3(x, y, z - 0.112f), float3(0.24f, 0.15f, 0.012f), 0.90f, 0.72f, 0.56f);
                PaintToon(scene, CreatePrimitive(scene, PrimitiveShape::Sphere, float3(x, y, z - 0.125f), float3(0.03f, 0.03f, 0.02f)), 1.0f, 0.95f, 0.85f);
            }
        }
        // 卓の下の丸い敷物
        PaintToon(scene, CreatePrimitive(scene, PrimitiveShape::Sphere, float3(0, 0, 0), float3(3.4f, 0.03f, 3.4f)), 0.80f, 0.74f, 0.93f);
        // 卓の台と天板（ミント寄りのラシャ）、明るい木の縁
        cube(float3(0, TableTop * 0.5f - 0.01f, 0), float3(TableHalf * 2 + 0.1f, TableTop - 0.02f, TableHalf * 2 + 0.1f), 0.70f, 0.50f, 0.40f);
        cube(float3(0, TableTop - 0.005f, 0), float3(TableHalf * 2, 0.01f, TableHalf * 2), 0.27f, 0.56f, 0.50f);
        for(int side = 0; side < 4; ++side) {
            const float s   = side < 2 ? 1.0f : -1.0f;
            const bool  onX = side % 2 == 0;
            const float edge = s * (TableHalf + 0.025f);
            cube(onX ? float3(edge, TableTop + 0.005f, 0) : float3(0, TableTop + 0.005f, edge),
                 onX ? float3(0.05f, 0.03f, TableHalf * 2 + 0.1f) : float3(TableHalf * 2 + 0.1f, 0.03f, 0.05f), 0.86f, 0.64f, 0.48f);
        }

        BuildKeepsakes(club);

        auto& registry = scene.GetRegistry();
        for(int i = 0; i < Game::kSpotCount; ++i) {
            const Spot spot = static_cast<Spot>(i);
            Place&     place = m_places[i];
            place.root       = scene.CreateEntity();
            registry.AddComponent<TransformComponent>(place.root).position = at(spot);
            Show(spot, club.At(spot), false);
        }
    }

    void ClubRoom::PaintRoom(Spot spot, const std::string& id) {
        const bool          wall  = spot == Spot::Wallpaper;
        const std::uint32_t color = RoomColor(id, wall ? 0xFAE0CC : 0xEDCCC2);
        auto&               block = m_scene->GetRegistry().GetComponent<Tsukino::BuiltIn::ECS::MaterialPropertyBlockComponent>(wall ? m_wall : m_floor);
        block.baseColor           = UI::Theme::Hex(color);
    }

    void ClubRoom::Show(Spot spot, const std::string& id, bool pop) {
        Place& place = m_places[static_cast<int>(spot)];
        if(place.id == id) {
            return;
        }
        for(const auto part : place.parts) {
            m_scene->DestroyEntity(part);
        }
        place.id    = id;
        place.parts = BuildFurniture(*m_scene, id, place.root);
        if(spot == Spot::Wallpaper || spot == Spot::Flooring) {    // 部屋全体のものは、ぽよんとさせずに替える
            PaintRoom(spot, id);
            pop = false;
        }
        place.pop   = pop ? 0.0f : 1.0f;
        auto& root  = m_scene->GetRegistry().GetComponent<TransformComponent>(place.root);
        root.scale  = pop ? float3(0.01f, 0.01f, 0.01f) : float3(1, 1, 1);
        root.dirty  = true;
    }

    void ClubRoom::Update(float deltaTime) {
        for(int i = 0; i < Game::kSpotCount; ++i) {
            Place& place = m_places[i];
            if(place.pop >= 1.0f) {
                continue;
            }
            place.pop         = std::min(1.0f, place.pop + deltaTime / kPopTime);
            const float size  = std::max(0.01f, OutBack(place.pop));
            const auto  kind  = Game::PlaceOf(static_cast<Spot>(i));
            const bool  flat  = kind == Game::Place::Rug || kind == Game::Place::Cloth;    // 平らなものは広がるだけにして、はみ出させない
            const float wide  = flat ? std::min(size, 1.0f) : size;
            auto&       root  = m_scene->GetRegistry().GetComponent<TransformComponent>(place.root);
            root.scale        = float3(wide, flat ? 1.0f : size, wide);
            root.dirty        = true;
        }
    }
}    // namespace Mahjong::View
