//-------------------------------------------------------------
//! @file    HumanInput.cpp
//! @brief   人の操作の実装
//-------------------------------------------------------------
#include "UI/HumanInput.hpp"

#include <Tsukino/BuiltIn/ECS/Camera/CameraUtility.hpp>
#include <Tsukino/BuiltIn/ECS/Component/CameraComponent.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>

using namespace Tsukino::EngineIntegration;
using Tsukino::BuiltIn::ECS::CameraComponent;

namespace Mahjong::UI {
    namespace {
        const hlslpp::float2 kScreen(1280.0f, 720.0f);    // UI の基準の大きさ
        constexpr float      kButtonW = 128.0f;
        constexpr float      kButtonH = 48.0f;
        constexpr float      kButtonY = 482.0f;    // 左右の席の名札（y 420〜454）の下

        //! "456s" の形（数牌3枚、赤は 0）
        std::string RunNotation(std::vector<Tile> tiles) {
            std::sort(tiles.begin(), tiles.end(), [](const Tile& a, const Tile& b) { return a.type < b.type; });
            std::string text;
            for(const Tile& t : tiles) {
                text += ToNotation(t).substr(0, 1);
            }
            return text + ToNotation(tiles.back()).substr(1);
        }
        constexpr float      kButtonRight = 1250.0f;

        std::string ButtonLabel(const Action& a) {
            switch(a.type) {
                case ActionType::Riichi: return "リーチ";
                case ActionType::Tsumo: return "ツモ";
                case ActionType::Ron: return "ロン";
                case ActionType::Pon: return "ポン";
                case ActionType::Chi: return "チー " + RunNotation({a.tiles[0], a.tiles[1], a.tile});
                case ActionType::Daiminkan: return "カン";
                case ActionType::Ankan: return "カン " + ToNotation(a.tiles.front().type);
                case ActionType::Kakan: return "カン " + ToNotation(a.tile.type);
                case ActionType::KyuushuKyuuhai: return "九種九牌";
                case ActionType::Pass: return "スキップ";
                default: return "";
            }
        }

        hlslpp::float4 ButtonColor(ActionType type) {
            switch(type) {
                case ActionType::Tsumo:
                case ActionType::Ron: return Srgb(0.75f, 0.2f, 0.15f);
                case ActionType::Riichi: return Srgb(0.8f, 0.5f, 0.1f);
                case ActionType::Pass: return Srgb(0.3f, 0.3f, 0.33f);
                default: return Srgb(0.15f, 0.4f, 0.6f);
            }
        }

        const Action* FindByTile(const std::vector<Action>& actions, const Tile& tile) {
            for(const Action& a : actions) {
                if(a.tile.id == tile.id) {
                    return &a;
                }
            }
            for(const Action& a : actions) {    // 同じ種類の別の牌で出ている場合
                if(a.tile.type == tile.type && a.tile.red == tile.red) {
                    return &a;
                }
            }
            return nullptr;
        }
    }    // namespace

    void HumanInput::Initialize(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera, const View::SoundBank* sounds) {
        m_scene  = &scene;
        m_camera = camera;
        m_sounds = sounds;
        for(auto& picker : m_pickers) {
            picker = CreateUIPanel(scene, hlslpp::float2(0, 0), hlslpp::float2(10, 10), hlslpp::float4(0, 0, 0, 0), entt::null, 2, true);
            SetVisible(scene, picker, false);
        }
        for(auto& button : m_buttons) {
            button = MakeButton(scene, "", hlslpp::float2(0, kButtonY), hlslpp::float2(kButtonW, kButtonH), Srgb(0.15f, 0.4f, 0.6f), entt::null, 20, 0.62f);
            SetVisible(scene, button.panel, false);
        }
    }

    bool HumanInput::IsSelectable(const Tile& tile) const {
        if(!m_selfTurn) {
            return false;
        }
        return FindByTile(m_riichiMode ? m_riichiDiscards : m_discards, tile) != nullptr;
    }

    void HumanInput::Activate(Game::MatchDriver& driver, View::TableView& table) {
        const std::vector<Action> legal = driver.HumanLegalActions();
        m_active     = true;
        m_riichiMode = false;
        m_discards.clear();
        m_riichiDiscards.clear();
        m_buttonActions.clear();

        bool hasRiichi = false;
        bool hasPass   = false;
        for(const Action& a : legal) {
            switch(a.type) {
                case ActionType::Discard: m_discards.push_back(a); break;
                case ActionType::Riichi:
                    m_riichiDiscards.push_back(a);
                    hasRiichi = true;
                    break;
                case ActionType::Pass: hasPass = true; break;
                default: m_buttonActions.push_back(a); break;
            }
        }
        m_selfTurn = !m_discards.empty();
        if(hasRiichi) {
            m_buttonActions.insert(m_buttonActions.begin(), Action{ActionType::Riichi, driver.HumanSeat(), {}, {}});
        }
        if(hasPass) {
            m_buttonActions.push_back(Action{ActionType::Pass, driver.HumanSeat(), {}, {}});
        }
        if(m_buttonActions.size() > kMaxButtons) {
            m_buttonActions.resize(kMaxButtons);
        }

        // 右から並べる（スキップが一番右）
        const int count = static_cast<int>(m_buttonActions.size());
        for(int i = 0; i < kMaxButtons; ++i) {
            Button& button = m_buttons[i];
            if(i >= count) {
                SetVisible(*m_scene, button.panel, false);
                continue;
            }
            const Action& a = m_buttonActions[i];
            SetText(*m_scene, button.label, ButtonLabel(a));
            SetPanelColor(*m_scene, button.panel, ButtonColor(a.type));
            SetPosition(*m_scene, button.panel, hlslpp::float2(kButtonRight - (count - i) * (kButtonW + 10.0f), kButtonY));
            SetVisible(*m_scene, button.panel, true);
        }
        RefreshDimming(driver, table);
    }

    void HumanInput::Deactivate(View::TableView& table) {
        m_active     = false;
        m_selfTurn   = false;
        m_riichiMode = false;
        for(auto& picker : m_pickers) {
            SetVisible(*m_scene, picker, false);
        }
        for(auto& button : m_buttons) {
            SetVisible(*m_scene, button.panel, false);
        }
        for(const Tile& t : m_dimmed) {
            table.SetDimmed(t, false);
        }
        m_dimmed.clear();
    }

    void HumanInput::RefreshDimming(Game::MatchDriver& driver, View::TableView& table) {
        for(const Tile& t : m_dimmed) {
            table.SetDimmed(t, false);
        }
        m_dimmed.clear();
        if(!m_selfTurn) {
            return;
        }
        for(const Tile& t : table.HandTiles(driver.HumanSeat())) {
            if(!IsSelectable(t)) {
                table.SetDimmed(t, true);
                m_dimmed.push_back(t);
            }
        }
    }

    void HumanInput::PlacePickers(Game::MatchDriver& driver, View::TableView& table) {
        const int   seat  = driver.HumanSeat();
        const auto& hand  = table.HandTiles(seat);
        auto&       registry = m_scene->GetRegistry();
        const auto& camera   = registry.GetComponent<CameraComponent>(m_camera);

        int hover = -1;
        for(int i = 0; i < kMaxPickers; ++i) {
            const Tsukino::ECS::Entity picker = m_pickers[i];
            if(i >= static_cast<int>(hand.size()) || !IsSelectable(hand[i])) {
                SetVisible(*m_scene, picker, false);
                continue;
            }
            // 立てた牌の表の四角（浮かせた分も含める）を画面へ写す
            const View::Pose     pose = table.HandTilePose(seat, i);
            const float          hw   = View::Dim::TileWidth * 0.5f;
            const float          hh   = View::Dim::TileHeight * 0.5f;
            const hlslpp::float3 topLeft  = pose.position + hlslpp::float3(-hw, hh + 0.012f, 0.0f);
            const hlslpp::float3 botRight = pose.position + hlslpp::float3(hw, -hh, 0.0f);
            hlslpp::float2       a, b;
            if(!Tsukino::BuiltIn::ECS::CameraUtility::WorldToScreenPoint(camera, topLeft, kScreen, a) ||
               !Tsukino::BuiltIn::ECS::CameraUtility::WorldToScreenPoint(camera, botRight, kScreen, b)) {
                SetVisible(*m_scene, picker, false);
                continue;
            }
            SetPosition(*m_scene, picker, a);
            SetSize(*m_scene, picker, b - a);
            SetVisible(*m_scene, picker, true);
            if(Hovered(*m_scene, picker)) {
                hover = i;
            }
        }
        table.SetHover(seat, hover);
    }

    void HumanInput::Submit(Game::MatchDriver& driver, View::TableView& table, const Action& action) {
        Deactivate(table);
        driver.SubmitHuman(action);
    }

    void HumanInput::Update(Game::MatchDriver& driver, View::TableView& table) {
        if(driver.HumanSeat() < 0) {
            return;
        }
        if(!driver.IsWaitingForHuman()) {
            if(m_active) {
                Deactivate(table);
            }
            return;
        }
        if(!m_active) {
            Activate(driver, table);
            // リーチ中などで、ツモ切りしか選べないなら自動で打つ
            if(m_buttonActions.empty() && m_discards.size() == 1) {
                const std::vector<Action> legal = driver.HumanLegalActions();
                if(legal.size() == 1) {
                    Submit(driver, table, m_discards.front());
                    return;
                }
            }
        }

        // ボタン（前のフレームで見えていたものだけが押される）
        for(int i = 0; i < static_cast<int>(m_buttonActions.size()); ++i) {
            if(!Clicked(*m_scene, m_buttons[i].panel)) {
                continue;
            }
            const Action& a = m_buttonActions[i];
            if(m_sounds != nullptr) {
                m_sounds->Play(View::Sfx::Button, 0.6f);
            }
            if(a.type == ActionType::Riichi) {
                m_riichiMode = !m_riichiMode;
                SetText(*m_scene, m_buttons[i].label, m_riichiMode ? "リーチ取消" : "リーチ");
                RefreshDimming(driver, table);
                return;
            }
            Submit(driver, table, a);
            return;
        }

        if(!m_selfTurn) {
            return;
        }
        // 手牌
        const auto& hand = table.HandTiles(driver.HumanSeat());
        for(int i = 0; i < static_cast<int>(hand.size()) && i < kMaxPickers; ++i) {
            if(!Clicked(*m_scene, m_pickers[i]) || !IsSelectable(hand[i])) {
                continue;
            }
            const Action* a = FindByTile(m_riichiMode ? m_riichiDiscards : m_discards, hand[i]);
            if(a != nullptr) {
                Action chosen = *a;
                Submit(driver, table, chosen);
                return;
            }
        }
        PlacePickers(driver, table);
    }
}    // namespace Mahjong::UI
