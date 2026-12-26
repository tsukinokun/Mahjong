//-------------------------------------------------------------
//! @file    ClubScene.cpp
//! @brief   「もふもふ荘」の部屋を飾る画面の実装
//-------------------------------------------------------------
#include "Scenes/ClubScene.hpp"

#include "Character/Characters.hpp"
#include "Scenes/TitleScene.hpp"
#include "UI/Motion.hpp"
#include "UI/Theme.hpp"
#include "View/ToonPaint.hpp"

#include <Tsukino/BuiltIn/ECS/Camera/CameraUtility.hpp>
#include <Tsukino/BuiltIn/ECS/Component/CameraComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>
#include <memory>

using namespace Tsukino::EngineIntegration;
using hlslpp::float2;
using hlslpp::float3;
using Tsukino::BuiltIn::ECS::CameraComponent;

namespace Mahjong::Scenes {
    using Game::Material;
    using Game::Spot;

    namespace {
        const float2    kScreen(1280.0f, 720.0f);
        constexpr float kLookIdle  = 0.66f;    // カメラが見る高さ。敷物と卓の布を選ぶときは下を見て、札に隠れないよう上へ寄せる
        constexpr float kLookPanel = 0.30f;
        constexpr float kLookZ     = 0.80f;
        const float2    kCardSize(188.0f, 146.0f);
        constexpr float kCardStep  = 196.0f;

        hlslpp::float4 White() { return hlslpp::float4(1, 1, 1, 1); }
        bool CameraShows(const CameraComponent& camera, const float3& position, float2& at) {
            return Tsukino::BuiltIn::ECS::CameraUtility::WorldToScreenPoint(camera, position, kScreen, at);
        }
        std::uint32_t ThemeColor(Game::Theme theme) {
            static constexpr std::uint32_t kColors[] = {0xD5DDA2, 0xA9DCEF, 0xC9C3F2, 0xB5DDA8, 0xFFC3CF, 0xE3C7A2, 0xFFFFFF};
            return kColors[static_cast<int>(theme)];
        }
        std::string    IconName(int material) { return std::string("Mat_") + Game::MaterialId(static_cast<Material>(material)); }
    }    // namespace

    void ClubScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        AddUICamera(m_scene, kScreen);
        m_sounds.Load(m_scene);
        m_club = Game::Clubhouse::Load();

        m_lookY     = kLookIdle;
        m_camera    = AddCamera(m_scene, float3(0, 1.85f, -1.5f), float3(0, m_lookY, kLookZ));
        auto& lens  = m_scene.GetRegistry().GetComponent<CameraComponent>(m_camera);
        lens.fov    = 32.0f;
        lens.dirty  = true;
        View::AddRoomLight(m_scene, float3(0.3f, -1.0f, 0.45f));
        m_room.Build(m_scene, m_club);
        m_records = Game::Records::Load();
        m_records.Adopt(m_club.Keepsakes());
        m_friends = Game::FriendshipBook::Load();
        m_away    = Game::AwayCharacters({m_records, m_club, m_friends});
        m_visitors.Initialize(m_scene, m_club, m_away);

        m_air.Initialize(m_scene);
        for(int i = 0; i < Game::kFurnitureSpots; ++i) {
            m_marks[i] = UI::MakeSoftButton(m_scene, UI::Skin::Circle, "＋", float2(-100, -100), float2(50, 53), UI::Theme::Hiyoko(), entt::null, 5, 0.8f);
            UI::Motion::Idle(m_scene.GetRegistry(), m_marks[i].soft.body, UI::Motion::Floaty(), 6100 + static_cast<std::uint32_t>(i));
        }
        m_keepsake = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "記念品 " + std::to_string(m_club.Keepsakes().size()), float2(-100, -100), float2(104, 38), UI::Theme::Cream(), entt::null, 5, 0.4f);
        UI::Motion::Idle(m_scene.GetRegistry(), m_keepsake.soft.body, UI::Motion::Gentle(), 6110);
        BuildTopBar();
        BuildPanel();
        BuildLayouts();
        RefreshMaterials();
        RefreshMarks();
        m_theme = m_club.CurrentTheme();
        RefreshRoom();
        Tsukino::Core::Log::Info("ClubScene: initialized");
    }

    void ClubScene::BuildTopBar() {
        auto&                 registry = m_scene.GetRegistry();
        UI::Motion::IdleStyle style    = UI::Motion::Bouncy();
        const UI::Soft title = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(128, 50), float2(222, 68), UI::Theme::Sakura(), entt::null, 20);
        UI::MakeLabel(m_scene, "もふもふ荘", float2(0, -3), float2(220, 66), 0.78f, title.body, 23);
        style.tiltDeg = -2.0f;
        UI::Motion::Idle(registry, title.body, style, 6000);

        for(int i = 0; i < Game::kMaterialCount; ++i) {
            const float x = 318.0f + 144.0f * static_cast<float>(i);
            m_chips[i]    = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(x, i % 2 == 0 ? 44.0f : 50.0f), float2(138, 56), UI::Theme::Milk(), entt::null, 20);
            UI::MakeDecor(m_scene, IconName(i), float2(-46, -2), float2(44, 44), White(), m_chips[i].body, 23);
            UI::MakeLabel(m_scene, Game::MaterialName(static_cast<Material>(i)), float2(20, -14), float2(100, 24), 0.36f, m_chips[i].body, 23);
            m_counts[i] = UI::MakeLabel(m_scene, "", float2(20, 9), float2(90, 32), 0.62f, m_chips[i].body, 23);
            UI::Motion::Idle(registry, m_chips[i].body, UI::Motion::Gentle(), 6010 + static_cast<std::uint32_t>(i));
        }
        m_back = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "もどる", float2(1194, 50), float2(134, 56), UI::Theme::Lavender(), entt::null, 20, 0.6f);
        style.tiltDeg = 2.0f;
        UI::Motion::Idle(registry, m_back.soft.body, style, 6001);

        m_hint = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(640, 676), float2(520, 54), UI::Theme::Cream(), entt::null, 20);
        m_hintText = UI::MakeLabel(m_scene, "", float2(0, -3), float2(510, 52), 0.56f, m_hint.body, 23);
        UI::Motion::Idle(registry, m_hint.body, UI::Motion::Bouncy(), 6002);

        const char*          names[]  = {"かべがみ", "ゆか", "ひかえ"};
        const hlslpp::float4 colors[] = {UI::Theme::Sakura(), UI::Theme::Mint(), UI::Theme::Lavender()};
        for(int i = 0; i < 3; ++i) {
            m_tools[i] = UI::MakeSoftButton(m_scene, UI::Skin::Pill, names[i], float2(496.0f + 144.0f * static_cast<float>(i), 626), float2(132, 46), colors[i], entt::null, 20, 0.5f);
            style.tiltDeg = i == 1 ? 1.0f : -1.0f;
            UI::Motion::Idle(registry, m_tools[i].soft.body, style, 6120 + static_cast<std::uint32_t>(i));
        }
    }

    void ClubScene::BuildPanel() {
        auto& registry = m_scene.GetRegistry();
        m_panel        = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(640, 606), float2(1236, 204), UI::Theme::Cream(), entt::null, 24);
        const UI::Soft ribbon = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(-500, -100), float2(196, 54), UI::Theme::Hiyoko(), m_panel.body, 27);
        m_panelTitle          = UI::MakeLabel(m_scene, "", float2(0, -3), float2(196, 54), 0.62f, ribbon.body, 30);
        m_clear = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "かたづける", float2(382, -100), float2(160, 50), UI::Theme::Milk(), m_panel.body, 27, 0.5f);
        m_close = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "とじる", float2(536, -100), float2(124, 50), UI::Theme::Lavender(), m_panel.body, 27, 0.54f);

        for(int i = 0; i < kMaxCards; ++i) {
            Card& card  = m_cards[i];
            card.button = UI::MakeSoftButton(m_scene, UI::Skin::Panel, "", float2(0, 10), kCardSize, UI::Theme::Milk(), m_panel.body, 27);
            const auto body = card.button.soft.body;
            card.name       = UI::MakeLabel(m_scene, "", float2(-8, -46), float2(170, 32), 0.48f, body, 31);
            for(Cost& cost : card.costs) {
                cost.node = UI::MakeNode(m_scene, float2(0, 0), body);
                for(int m = 0; m < Game::kMaterialCount; ++m) {
                    cost.icons[m] = UI::MakeNode(m_scene, float2(-12, 0), cost.node);
                    UI::MakeDecor(m_scene, IconName(m), float2(0, 0), float2(34, 34), White(), cost.icons[m], 31);
                }
                cost.count = UI::MakeLabel(m_scene, "", float2(15, 1), float2(34, 30), 0.48f, cost.node, 32);
            }
            card.state = UI::MakeLabel(m_scene, "", float2(0, 42), float2(180, 30), 0.44f, body, 31);
            card.tag     = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(-54, -73), float2(76, 28), UI::Theme::Milk(), body, 32);
            card.tagText = UI::MakeLabel(m_scene, "", float2(0, -1), float2(76, 26), 0.36f, card.tag.body, 35);
            for(const auto& info : Character::AllCharacters()) {
                const auto face = UI::MakeNode(m_scene, float2(74, -62), body);
                UI::MakeDecor(m_scene, "Face_" + info.id + "_Happy", float2(0, 0), float2(50, 50), White(), face, 33);
                card.faces.push_back(face);
            }
            UI::Motion::Idle(registry, body, UI::Motion::Gentle(), 6200 + static_cast<std::uint32_t>(i));
        }
        m_previous = UI::MakeSoftButton(m_scene, UI::Skin::Circle, "＜", float2(-70, -100), float2(50, 53), UI::Theme::Hiyoko(), m_panel.body, 27, 0.6f);
        m_next     = UI::MakeSoftButton(m_scene, UI::Skin::Circle, "＞", float2(70, -100), float2(50, 53), UI::Theme::Hiyoko(), m_panel.body, 27, 0.6f);
        const UI::Soft page = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(0, -100), float2(84, 40), UI::Theme::Milk(), m_panel.body, 25);
        m_pageText = UI::MakeLabel(m_scene, "", float2(0, -2), float2(84, 38), 0.44f, page.body, 30);
        UI::SetVisible(m_scene, m_panel.node, false);

        m_toast     = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(640, 452), float2(420, 56), UI::Theme::Mint(), entt::null, 40);
        m_toastText = UI::MakeLabel(m_scene, "", float2(0, -3), float2(410, 54), 0.6f, m_toast.body, 43);
        UI::Motion::Idle(registry, m_toast.body, UI::Motion::Bouncy(), 6003);
        UI::Motion::Hide(registry, m_toast.body);
    }

    void ClubScene::BuildLayouts() {
        auto& registry = m_scene.GetRegistry();
        m_layoutPanel  = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(640, 606), float2(1000, 204), UI::Theme::Cream(), entt::null, 24);
        const UI::Soft ribbon = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(-340, -100), float2(260, 54), UI::Theme::Hiyoko(), m_layoutPanel.body, 27);
        UI::MakeLabel(m_scene, "お部屋のひかえ", float2(0, -3), float2(256, 54), 0.6f, ribbon.body, 30);
        m_layoutClose = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "とじる", float2(420, -100), float2(124, 50), UI::Theme::Lavender(), m_layoutPanel.body, 27, 0.54f);
        for(int i = 0; i < Game::Clubhouse::kLayoutCount; ++i) {
            LayoutCard& card = m_layouts[i];
            card.soft        = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(-318.0f + 318.0f * static_cast<float>(i), 10), float2(300, 146), UI::Theme::Milk(), m_layoutPanel.body, 27);
            const auto body  = card.soft.body;
            UI::MakeLabel(m_scene, "ひかえ " + std::to_string(i + 1), float2(-70, -40), float2(140, 34), 0.56f, body, 31);
            card.state = UI::MakeLabel(m_scene, "", float2(70, -40), float2(140, 34), 0.44f, body, 31);
            card.keep  = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "いまのを残す", float2(-66, 22), float2(134, 48), UI::Theme::Mint(), body, 31, 0.44f);
            card.use   = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "これにする", float2(74, 22), float2(126, 48), UI::Theme::Sakura(), body, 31, 0.46f);
            UI::Motion::Idle(registry, body, UI::Motion::Gentle(), 6220 + static_cast<std::uint32_t>(i));
        }
        UI::SetVisible(m_scene, m_layoutPanel.node, false);
    }

    void ClubScene::RefreshLayouts() {
        for(int i = 0; i < Game::Clubhouse::kLayoutCount; ++i) {
            const int size = m_club.LayoutSize(i);
            UI::SetText(m_scene, m_layouts[i].state, size > 0 ? std::to_string(size) + "こ 飾り" : "からっぽ");
            UI::SetVisible(m_scene, m_layouts[i].use.soft.node, size > 0);
        }
    }

    void ClubScene::ShowLayouts(bool shown) {
        if(shown && m_open >= 0) {
            Open(-1);
        }
        m_layoutsOpen = shown;
        UI::SetVisible(m_scene, m_layoutPanel.node, shown);
        UI::SetVisible(m_scene, m_hint.node, !shown);
        for(const auto& tool : m_tools) {
            UI::SetVisible(m_scene, tool.soft.node, !shown);
        }
        if(shown) {
            RefreshLayouts();
            UI::Motion::PopIn(m_scene.GetRegistry(), m_layoutPanel.body);
            Tsukino::Core::Log::Info("Club: open layouts");
        }
    }

    void ClubScene::UpdateLayouts() {
        if(UI::Clicked(m_scene, m_layoutClose.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            ShowLayouts(false);
            return;
        }
        for(int i = 0; i < Game::Clubhouse::kLayoutCount; ++i) {
            if(UI::Clicked(m_scene, m_layouts[i].keep.soft.body)) {
                m_club.SaveLayout(i);
                Save();
                m_sounds.Play(View::Sfx::Riichi, 0.5f);
                RefreshLayouts();
                Toast("ひかえ" + std::to_string(i + 1) + "に残したよ", UI::Theme::Mint());
                Tsukino::Core::Log::Info("Club: kept layout " + std::to_string(i + 1));
                return;
            }
            if(UI::Clicked(m_scene, m_layouts[i].use.soft.body) && m_club.UseLayout(i)) {
                Save();
                m_sounds.Play(View::Sfx::TileDiscard, 0.7f);
                for(int s = 0; s < Game::kSpotCount; ++s) {
                    m_room.Show(static_cast<Spot>(s), m_club.At(static_cast<Spot>(s)), true);
                }
                RefreshMarks();
                Toast("もようがえ！", UI::Theme::Sakura());
                RefreshRoom();
                Tsukino::Core::Log::Info("Club: used layout " + std::to_string(i + 1));
                return;
            }
        }
    }

    void ClubScene::RefreshRoom() {
        const auto away = Game::AwayCharacters({m_records, m_club, m_friends});
        m_visitors.Refresh(m_club, away);
        const Game::Theme theme = m_club.CurrentTheme();
        m_air.Show(theme);
        if(theme != m_theme && theme != Game::Theme::None) {
            Toast(std::string(Game::ThemeName(theme)) + "のお部屋が、かんせい！", UI::Theme::Hiyoko());
            m_sounds.Play(View::Sfx::Win, 0.6f);
            Tsukino::Core::Log::Info(std::string("Club: theme ") + Game::ThemeId(theme));
        }
        m_theme = theme;
        std::string who;    // 家具やテーマの条件が、いま満たされた子
        for(const auto& c : Character::AllCharacters()) {
            if(m_away.contains(c.id) && !away.contains(c.id)) {
                who += (who.empty() ? "" : "と") + c.name;
                Tsukino::Core::Log::Info("Club: " + c.id + " arrived");
            }
        }
        if(!who.empty()) {
            Toast(who + "がやって来た！", UI::Theme::Hiyoko());
            m_sounds.Play(View::Sfx::Win, 0.6f);
        }
        m_away = away;
        // いちばん集まっているテーマを案内する
        Game::Theme best = Game::Theme::None;
        int         most = 1;
        for(int i = 0; i < Game::kThemeCount; ++i) {
            const int count = m_club.ThemeCount(static_cast<Game::Theme>(i));
            if(count > most) {
                most = count;
                best = static_cast<Game::Theme>(i);
            }
        }
        std::string text = "丸い印をおして、お部屋をかざろう";
        if(theme != Game::Theme::None) {
            text = std::string(Game::ThemeName(theme)) + "のお部屋だよ。ゆっくりしていってね";
        } else if(best != Game::Theme::None) {
            text = std::string(Game::ThemeName(best)) + "の家具、あと" + std::to_string(Game::kThemeNeeds - most) + "つで何かがおきる……？";
        }
        UI::SetText(m_scene, m_hintText, text);
    }

    std::vector<const Game::Furniture*> ClubScene::Choices() const {
        std::vector<const Game::Furniture*> fits;
        for(const Game::Furniture& f : Game::AllFurniture()) {
            if(f.place == Game::PlaceOf(OpenSpot())) {
                fits.push_back(&f);
            }
        }
        return fits;
    }

    void ClubScene::TurnPage(int step) {
        const int pages = (static_cast<int>(Choices().size()) + kMaxCards - 1) / kMaxCards;
        m_page          = (m_page + step + pages) % pages;
        RefreshCards();
        for(int i = 0; i < kMaxCards; ++i) {
            if(m_cards[i].furniture != nullptr) {
                UI::Motion::PopIn(m_scene.GetRegistry(), m_cards[i].button.soft.body, 0.03f * static_cast<float>(i));
            }
        }
        Tsukino::Core::Log::Info("Club: page " + std::to_string(m_page + 1));
    }

    void ClubScene::TellKeepsake() {
        if(m_club.Keepsakes().empty()) {
            Toast("役満を和了ると、ここにかざるよ", UI::Theme::Hiyoko());
            return;
        }
        const auto it = std::next(m_club.Keepsakes().begin(), m_keepsakeIndex++ % static_cast<int>(m_club.Keepsakes().size()));
        Toast(*it + "の記念品だよ！", UI::Theme::Hiyoko());
    }

    void ClubScene::Toast(const std::string& text, const hlslpp::float4& color) {
        UI::SetText(m_scene, m_toastText, text);
        UI::SetSoftColor(m_scene, m_toast, color);
        UI::Motion::PopIn(m_scene.GetRegistry(), m_toast.body);
        UI::Motion::PopOut(m_scene.GetRegistry(), m_toast.body, 1.8f);
    }

    void ClubScene::RefreshMaterials() {
        for(int i = 0; i < Game::kMaterialCount; ++i) {
            UI::SetText(m_scene, m_counts[i], std::to_string(m_club.Count(static_cast<Material>(i))));
        }
    }

    void ClubScene::RefreshMarks() {
        for(int i = 0; i < Game::kFurnitureSpots; ++i) {
            const bool empty = m_club.At(static_cast<Spot>(i)).empty();
            UI::SetText(m_scene, m_marks[i].label, empty ? "＋" : "かえる");
            m_scene.GetRegistry().GetComponent<Tsukino::BuiltIn::ECS::FontComponent>(m_marks[i].label).scale = empty ? 0.8f : 0.38f;
            UI::SetSoftSize(m_scene, m_marks[i].soft, empty ? float2(50, 53) : float2(56, 44));
            UI::SetSoftColor(m_scene, m_marks[i].soft, i == m_open ? UI::Theme::Sakura() : empty ? UI::Theme::Hiyoko() : UI::Theme::Milk());
        }
    }

    void ClubScene::RefreshCards() {
        const auto  fits       = Choices();
        const int   pages      = (static_cast<int>(fits.size()) + kMaxCards - 1) / kMaxCards;
        const int   first      = m_page * kMaxCards;
        const int   count      = std::min(static_cast<int>(fits.size()) - first, kMaxCards);
        UI::SetText(m_scene, m_pageText, std::to_string(m_page + 1) + " / " + std::to_string(pages));
        UI::SetVisible(m_scene, m_previous.soft.node, pages > 1);
        UI::SetVisible(m_scene, m_next.soft.node, pages > 1);
        const auto& characters = Character::AllCharacters();
        for(int i = 0; i < kMaxCards; ++i) {
            Card& card     = m_cards[i];
            card.furniture = i < count ? fits[first + i] : nullptr;
            UI::SetVisible(m_scene, card.button.soft.node, card.furniture != nullptr);
            if(card.furniture == nullptr) {
                continue;
            }
            const Game::Furniture& f = *card.furniture;
            UI::SetPosition(m_scene, card.button.soft.node, float2(kCardStep * (static_cast<float>(i) - static_cast<float>(count - 1) * 0.5f), 10.0f));
            UI::SetText(m_scene, card.name, f.name);
            UI::SetVisible(m_scene, card.tag.node, f.theme != Game::Theme::None);
            UI::SetText(m_scene, card.tagText, Game::ThemeName(f.theme));
            UI::SetSoftColor(m_scene, card.tag, UI::Theme::Hex(ThemeColor(f.theme)));
            const bool here = m_club.At(OpenSpot()) == f.id;
            const bool owns = m_club.Owns(f.id);
            const bool can  = m_club.CanMake(f);
            UI::SetText(m_scene, card.state, here ? "かざってあるよ" : owns ? "かざる" : f.prize ? "挑戦状の賞品" : can ? "つくって、かざる" : "材料がたりない");
            UI::SetSoftColor(m_scene, card.button.soft, here ? UI::Theme::Sakura() : owns ? UI::Theme::Mint() : can ? UI::Theme::Hiyoko() : UI::Theme::Hex(0xE9DFD3));
            for(int c = 0; c < static_cast<int>(card.faces.size()); ++c) {
                UI::SetVisible(m_scene, card.faces[c], characters[c].id == f.likedBy && !m_away.contains(f.likedBy));
            }

            std::vector<int> kinds;
            for(int m = 0; m < Game::kMaterialCount; ++m) {
                if(f.cost[m] > 0) {
                    kinds.push_back(m);
                }
            }
            const int kindCount = std::min(static_cast<int>(kinds.size()), kMaxCosts);
            for(int k = 0; k < kMaxCosts; ++k) {
                Cost&      cost  = card.costs[k];
                const bool shown = k < kindCount && !owns;
                UI::SetVisible(m_scene, cost.node, shown);
                if(!shown) {
                    continue;
                }
                UI::SetPosition(m_scene, cost.node, float2(56.0f * (static_cast<float>(k) - static_cast<float>(kindCount - 1) * 0.5f), -4.0f));
                for(int m = 0; m < Game::kMaterialCount; ++m) {
                    UI::SetVisible(m_scene, cost.icons[m], m == kinds[k]);
                }
                UI::SetText(m_scene, cost.count, std::to_string(f.cost[kinds[k]]));
                UI::SetTextColor(m_scene, cost.count, m_club.Count(static_cast<Material>(kinds[k])) < f.cost[kinds[k]] ? UI::Theme::Hex(0xD9475F) : UI::Theme::Choco());
            }
        }
        UI::SetVisible(m_scene, m_clear.soft.node, !m_club.At(OpenSpot()).empty());
    }

    void ClubScene::Open(int spot) {
        if(m_open >= 0) {    // 試し置きを元に戻す
            m_room.Show(OpenSpot(), m_club.At(OpenSpot()), false);
        }
        m_visitors.Hush();
        const bool wasOpen = m_open >= 0;
        m_open             = spot;
        UI::SetVisible(m_scene, m_panel.node, spot >= 0);
        UI::SetVisible(m_scene, m_hint.node, spot < 0);
        for(const auto& tool : m_tools) {
            UI::SetVisible(m_scene, tool.soft.node, spot < 0);
        }
        RefreshMarks();
        if(spot < 0) {
            return;
        }
        UI::SetText(m_scene, m_panelTitle, Game::SpotName(OpenSpot()));
        // いま飾ってあるもののページから開く
        m_page              = 0;
        const auto fits     = Choices();
        for(std::size_t i = 0; i < fits.size(); ++i) {
            if(fits[i]->id == m_club.At(OpenSpot())) {
                m_page = static_cast<int>(i) / kMaxCards;
            }
        }
        RefreshCards();
        auto& registry = m_scene.GetRegistry();
        if(!wasOpen) {
            UI::Motion::PopIn(registry, m_panel.body);
        }
        for(int i = 0; i < kMaxCards; ++i) {
            if(m_cards[i].furniture != nullptr) {
                UI::Motion::PopIn(registry, m_cards[i].button.soft.body, 0.04f * static_cast<float>(i));
            }
        }
        Tsukino::Core::Log::Info(std::string("Club: open ") + Game::SpotId(OpenSpot()));
    }

    void ClubScene::Save() {
        if(!m_club.Save()) {
            Tsukino::Core::Log::Warn("ClubScene: could not save the clubhouse");
        }
    }

    void ClubScene::Choose(const Game::Furniture& furniture, Card& card) {
        if(m_club.At(OpenSpot()) == furniture.id) {
            return;
        }
        const bool made = m_club.Make(furniture.id);
        if(!made && !m_club.Owns(furniture.id)) {
            m_sounds.Play(View::Sfx::Button, 0.4f);
            UI::Motion::Wiggle(m_scene.GetRegistry(), card.button.soft.body, 5.0f);
            Toast(furniture.prize ? "挑戦状をかなえると、もらえるよ" : "材料がたりないよ", UI::Theme::Hex(0xE9DFD3));
            return;
        }
        for(int i = 0; i < Game::kSpotCount; ++i) {    // 別の場所から移すときは、そちらを空ける
            if(i != m_open && m_club.At(static_cast<Spot>(i)) == furniture.id) {
                m_room.Show(static_cast<Spot>(i), "", false);
            }
        }
        m_club.Put(OpenSpot(), furniture.id);
        Save();
        m_sounds.Play(made ? View::Sfx::Riichi : View::Sfx::TileDiscard, 0.7f);
        m_room.Show(OpenSpot(), "", false);    // 試し置きの上からでも、もう一度ぽよんと出す
        m_room.Show(OpenSpot(), furniture.id, true);
        const auto& all  = Character::AllCharacters();
        const auto  fan  = std::find_if(all.begin(), all.end(), [&](const auto& c) { return c.id == furniture.likedBy; });
        const bool  away = fan != all.end() && m_away.contains(fan->id);    // まだ会っていない子の名前は出さない
        Toast(away ? "だれかが好きそう……？" : fan != all.end() ? fan->name + "のおきにいりだよ！" : "いいかんじ！", fan != all.end() ? UI::Theme::Hex(fan->accent) : UI::Theme::Mint());
        if(made) {
            RefreshMaterials();
            for(int i = 0; i < Game::kMaterialCount; ++i) {
                if(furniture.cost[i] > 0) {
                    UI::Motion::Bump(m_scene.GetRegistry(), m_chips[i].body, 0.14f);
                }
            }
        }
        RefreshCards();
        RefreshMarks();
        RefreshRoom();
        Tsukino::Core::Log::Info("Club: put " + furniture.id + " at " + Game::SpotId(OpenSpot()) + (made ? " (made)" : ""));
    }

    void ClubScene::PlaceMarks() {
        const auto& camera = m_scene.GetRegistry().GetComponent<CameraComponent>(m_camera);
        for(int i = 0; i < Game::kFurnitureSpots; ++i) {
            const Spot spot = static_cast<Spot>(i);
            float2     at;
            const bool seen = CameraShows(camera, View::ClubRoom::MarkPosition(spot), at);
            const auto kind = Game::PlaceOf(spot);
            if(!m_club.At(spot).empty() && kind != Game::Place::Rug && kind != Game::Place::Cloth) {
                at = at + float2(0.0f, 62.0f);    // 飾ってある家具に重ねない
            }
            // 札や上の帯に重なる印は隠す
            UI::SetVisible(m_scene, m_marks[i].soft.node, seen && !((m_open >= 0 || m_layoutsOpen) && (float(at.y) > 470.0f || float(at.y) < 100.0f)));
            UI::SetPosition(m_scene, m_marks[i].soft.node, at);
        }
        float2     shelf;
        const bool seen = CameraShows(camera, View::ClubRoom::KeepsakeMark(), shelf);
        UI::SetVisible(m_scene, m_keepsake.soft.node, seen && float(shelf.y) > 100.0f);
        UI::SetPosition(m_scene, m_keepsake.soft.node, shelf);
    }

    void ClubScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);
        m_room.Update(deltaTime);
        const bool low = m_open >= 0 && (OpenSpot() == Spot::Rug || OpenSpot() == Spot::Cloth);
        m_lookY += ((low ? kLookPanel : kLookIdle) - m_lookY) * (1.0f - std::exp(-7.0f * deltaTime));
        auto& camera        = m_scene.GetRegistry().GetComponent<CameraComponent>(m_camera);
        camera.lookAtTarget = float3(0, m_lookY, kLookZ);
        camera.dirty        = true;
        PlaceMarks();
        m_visitors.Update(deltaTime, camera);
        m_air.Update(deltaTime);

        if(UI::Clicked(m_scene, m_back.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            api.ChangeScene(std::make_unique<TitleScene>());
            return;
        }
        for(int i = 0; i < Game::kFurnitureSpots; ++i) {
            if(UI::Clicked(m_scene, m_marks[i].soft.body)) {
                m_sounds.Play(View::Sfx::Button, 0.6f);
                if(m_layoutsOpen) {
                    ShowLayouts(false);
                }
                Open(i == m_open ? -1 : i);
                return;
            }
        }
        for(int i = 0; i < 3; ++i) {
            if(UI::Clicked(m_scene, m_tools[i].soft.body)) {
                m_sounds.Play(View::Sfx::Button, 0.6f);
                if(i == 2) {
                    ShowLayouts(true);
                } else {
                    Open(static_cast<int>(i == 0 ? Spot::Wallpaper : Spot::Flooring));
                }
                return;
            }
        }
        if(m_layoutsOpen) {
            UpdateLayouts();
            return;
        }
        if(UI::Clicked(m_scene, m_keepsake.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            TellKeepsake();
            return;
        }
        if(m_open < 0) {
            return;
        }
        if(UI::Clicked(m_scene, m_close.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            Open(-1);
            return;
        }
        if(UI::Clicked(m_scene, m_clear.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            m_club.Put(OpenSpot(), "");
            Save();
            m_room.Show(OpenSpot(), "", false);
            RefreshCards();
            RefreshMarks();
            RefreshRoom();
            return;
        }
        const int turn = (UI::Clicked(m_scene, m_next.soft.body) ? 1 : 0) - (UI::Clicked(m_scene, m_previous.soft.body) ? 1 : 0);
        if(turn != 0) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            TurnPage(turn);
            return;
        }
        std::string preview = m_club.At(OpenSpot());
        for(Card& card : m_cards) {
            if(card.furniture == nullptr) {
                continue;
            }
            if(UI::Clicked(m_scene, card.button.soft.body)) {
                Choose(*card.furniture, card);
                return;
            }
            if(UI::Hovered(m_scene, card.button.soft.body)) {
                preview = card.furniture->id;
            }
        }
        m_room.Show(OpenSpot(), preview, true);
    }
}    // namespace Mahjong::Scenes
