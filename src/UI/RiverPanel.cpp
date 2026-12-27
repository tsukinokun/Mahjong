//-------------------------------------------------------------
//! @file    RiverPanel.cpp
//! @brief   捨て牌の一覧の実装
//-------------------------------------------------------------
#include "UI/RiverPanel.hpp"

#include "UI/Motion.hpp"
#include "UI/Theme.hpp"
#include "View/TableLayout.hpp"

#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

using namespace Tsukino::EngineIntegration;
using hlslpp::float2;

namespace Mahjong::UI {
    namespace {
        constexpr int   kSort     = 46;    // 対局の札やボタンより前、結果の画面より後ろ
        constexpr int   kPerRow   = 6;
        constexpr float kChipH    = 48.0f;
        constexpr float kStepX    = 44.0f;
        constexpr float kStepY    = 59.0f;
        constexpr float kColumnW  = 294.0f;
        constexpr float kFirstRow = -76.0f;
        const float2    kPanelPos(640.0f, 318.0f);
        const float2    kPanelSize(1216.0f, 404.0f);

        bool Same(const std::vector<RiverTile>& a, const std::vector<RiverTile>& b) {
            if(a.size() != b.size()) {
                return false;
            }
            for(std::size_t i = 0; i < a.size(); ++i) {
                if(!(a[i].tile == b[i].tile)) {
                    return false;
                }
            }
            return true;
        }
    }    // namespace

    void RiverPanel::Initialize(Tsukino::ECS::Scene& scene, const std::vector<Character::CharacterInfo>& characters, int humanSeat, const View::SoundBank* sounds) {
        m_scene        = &scene;
        m_sounds       = sounds;
        auto& registry = scene.GetRegistry();

        m_button = MakeSoftButton(scene, Skin::Pill, "すてはい", float2(92, 172), float2(142, 50), Theme::Sakura(), entt::null, 12, 0.5f);
        Motion::IdleStyle buttonIdle = Motion::Bouncy();
        buttonIdle.tiltDeg           = -1.5f;
        Motion::Idle(registry, m_button.soft.body, buttonIdle, 4000);

        m_root     = MakeNode(scene, float2(0, 0));
        m_backdrop = CreateUIPanel(scene, float2(0, 0), float2(1280, 720), Theme::Hex(0x5A3A35, 0.28f), m_root, kSort - 1, true);
        m_panel    = MakeSoft(scene, Skin::Panel, kPanelPos, kPanelSize, Theme::Cream(), m_root, kSort, true);
        Motion::IdleStyle idle = Motion::Gentle();
        idle.breathe           = 0.004f;    // 広い板なので、わずかだけ
        idle.swayDeg           = 0.2f;
        Motion::Idle(registry, m_panel.body, idle, 4001);

        static constexpr const char* kRelations[] = {"あなた", "下家", "対面", "上家"};    // 並びは View::SideOf
        const int                    count        = static_cast<int>(characters.size());
        m_columns.resize(characters.size());
        for(int seat = 0; seat < count; ++seat) {
            const float x       = (static_cast<float>(seat) - static_cast<float>(count - 1) * 0.5f) * kColumnW;
            m_columns[seat].node = MakeNode(scene, float2(x, 0), m_panel.body);
            const Soft head = MakeSoft(scene, Skin::Pill, float2(14, -148), float2(224, 50), Theme::SeatColor(seat), m_columns[seat].node, kSort + 2);
            Motion::IdleStyle headIdle = Motion::Gentle();
            headIdle.tiltDeg           = seat % 2 == 0 ? -1.0f : 1.0f;
            Motion::Idle(registry, head.body, headIdle, 4010 + static_cast<std::uint32_t>(seat));
            MakeDecor(scene, "Face_" + characters[seat].id + "_Calm", float2(-112, -4), float2(68, 68), hlslpp::float4(1, 1, 1, 1), head.body, kSort + 5);
            const bool own = humanSeat >= 0;
            MakeLabel(scene, characters[seat].name, float2(own ? -24.0f : 14.0f, -2), float2(110, 36), 0.5f, head.body, kSort + 5);
            if(own) {
                MakeLabel(scene, kRelations[View::SideOf((seat - humanSeat + count) % count, count)], float2(66, -2), float2(76, 34), 0.42f, head.body, kSort + 5);
            }
        }
        MakeLabel(scene, "うすい牌はツモ切り　・　横向きはリーチ　・　黄色はいちばん新しい牌", float2(0, 170), float2(900, 28), 0.42f, m_panel.body, kSort + 5);
        SetVisible(scene, m_root, false);
    }

    void RiverPanel::Fill(Column& column, const std::vector<RiverTile>& river, const Tile& last, bool animate) {
        auto&     registry = m_scene->GetRegistry();
        const int count    = static_cast<int>(river.size());
        while(static_cast<int>(column.chips.size()) < count) {
            column.chips.push_back(MakeTileChip(*m_scene, Tile{}, float2(0, 0), kChipH, column.node, kSort + 2));
        }
        const float width    = TileChipWidth(kChipH);
        int         sideways = 0;
        for(int i = 0; i < static_cast<int>(column.chips.size()); ++i) {
            const TileChip& chip = column.chips[i];
            SetVisible(*m_scene, chip.soft.node, i < count);
            if(i >= count) {
                continue;
            }
            const RiverTile& r   = river[i];
            const int        col = i % kPerRow;
            if(col == 0) {
                sideways = 0;
            }
            const float extra = kChipH - width;
            const float x     = (static_cast<float>(col) - 2.5f) * kStepX + extra * (static_cast<float>(sideways) + (r.riichi ? 0.5f : 0.0f)) - 5.0f;
            const float y     = kFirstRow + static_cast<float>(i / kPerRow) * kStepY + (r.riichi ? extra * 0.5f : 0.0f);
            sideways += r.riichi ? 1 : 0;
            SetTileChip(*m_scene, chip, r.tile);
            SetTileChipSideways(*m_scene, chip, kChipH, r.riichi);
            SetPosition(*m_scene, chip.soft.node, float2(x, y));
            const bool newest = r.tile == last;
            SetSoftColor(*m_scene, chip.soft, newest ? Theme::Hiyoko() : r.tsumogiri ? Theme::Hex(0xE3DACA) : Theme::Hex(0xFFFDF6));
            registry.GetComponent<Tsukino::BuiltIn::ECS::SpriteComponent>(chip.face).tintColor =
                newest ? Theme::Hiyoko() : hlslpp::float4(1, 1, 1, r.tsumogiri ? 0.5f : 1.0f);
            if(animate && i >= static_cast<int>(column.shown.size())) {
                Motion::PopIn(registry, chip.soft.body);
            }
        }
        column.shown = river;
    }

    void RiverPanel::Refresh(const View::TableView& table, bool animate) {
        const Tile last    = table.LastDiscard();
        const bool changed = !(last == m_last);
        m_last             = last;
        for(int seat = 0; seat < static_cast<int>(m_columns.size()); ++seat) {
            if(!animate || changed || !Same(m_columns[seat].shown, table.River(seat))) {
                Fill(m_columns[seat], table.River(seat), last, animate);
            }
        }
    }

    void RiverPanel::Open(const View::TableView& table) {
        m_open = true;
        SetVisible(*m_scene, m_root, true);    // 使わない牌は、この後の Fill が隠し直す
        Refresh(table, false);
        Motion::PopIn(m_scene->GetRegistry(), m_panel.body);
        Tsukino::Core::Log::Info("UI: rivers open");
    }

    void RiverPanel::Close() {
        if(m_open) {
            m_open = false;
            SetVisible(*m_scene, m_root, false);
            Tsukino::Core::Log::Info("UI: rivers close");
        }
    }

    void RiverPanel::Update(const View::TableView& table, bool canOpen) {
        if(m_scene == nullptr) {
            return;
        }
        if(!canOpen) {
            Close();
            return;
        }
        const auto* input = GetEngineContext(*m_scene).inputSystem;
        const bool  tab   = input != nullptr && input->IsKeyPressed(Tsukino::Input::KeyCode::Tab);
        const bool  press = tab || Clicked(*m_scene, m_open ? m_backdrop : m_button.soft.body);
        if(press) {
            if(m_sounds != nullptr) {
                m_sounds->Play(View::Sfx::Button, 0.6f);
            }
            if(m_open) {
                Close();
            } else {
                Open(table);
            }
            return;
        }
        if(m_open) {
            Refresh(table, true);
        }
    }
}    // namespace Mahjong::UI
