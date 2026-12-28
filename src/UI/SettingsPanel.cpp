//-------------------------------------------------------------
//! @file    SettingsPanel.cpp
//! @brief   設定画面の実装
//-------------------------------------------------------------
#include "UI/SettingsPanel.hpp"

#include "UI/Motion.hpp"
#include "UI/Theme.hpp"

#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>

using namespace Tsukino::EngineIntegration;

namespace Mahjong::UI {
    namespace {
        constexpr int        kSort = 70;
        const hlslpp::float2 kPanelPos(640.0f, 360.0f);
        const hlslpp::float2 kPanelSize(780.0f, 620.0f);
        constexpr float      kLabelX   = -270.0f;
        constexpr float      kOptionX0 = -130.0f;    // 最初の選択肢の左端
        constexpr float      kRowTop   = -140.0f;
        constexpr float      kRowStep  = 54.0f;
    }    // namespace

    SettingsPanel::Row SettingsPanel::MakeRow(int page, const std::string& label, float y, const std::vector<std::string>& options, const hlslpp::float4& color, float optionX, float optionWidth) {
        Row row;
        row.color = color;
        if(!label.empty()) {
            MakeLabel(*m_scene, label, hlslpp::float2(kLabelX, y), hlslpp::float2(150, 44), 0.56f, m_pages[page], kSort + 4);
        }
        float x = optionX;
        for(std::size_t i = 0; i < options.size(); ++i) {
            const float width = optionWidth > 0.0f ? optionWidth : options[i].size() > 9 ? 150.0f : 126.0f;    // UTF-8 で 4 文字以上は少し広く
            SoftButton  b     = MakeSoftButton(*m_scene, Skin::Pill, options[i], hlslpp::float2(x + width * 0.5f, y), hlslpp::float2(width, 48), Theme::Milk(),
                                               m_pages[page], kSort + 4, 0.52f);
            row.options.push_back(b);
            x += width + 12.0f;
        }
        return row;
    }

    void SettingsPanel::Initialize(Tsukino::ECS::Scene& scene, const View::SoundBank* sounds) {
        m_scene        = &scene;
        m_sounds       = sounds;
        auto& registry = scene.GetRegistry();

        m_root = MakeNode(scene, hlslpp::float2(0, 0));
        CreateUIPanel(scene, hlslpp::float2(0, 0), hlslpp::float2(1280, 720), Theme::Hex(0x5A3A35, 0.3f), m_root, kSort - 2, true);
        m_panel = MakeSoft(scene, Skin::Panel, kPanelPos, kPanelSize, Theme::Cream(), m_root, kSort, true);
        Motion::IdleStyle idle = Motion::Gentle();
        idle.tiltDeg           = 0.6f;
        Motion::Idle(registry, m_panel.body, idle, 3000);

        const Soft header = MakeSoft(scene, Skin::Pill, hlslpp::float2(0, -266), hlslpp::float2(240, 62), Theme::Lavender(), m_panel.body, kSort + 4);
        MakeLabel(scene, "せってい", hlslpp::float2(0, -3), hlslpp::float2(240, 62), 0.8f, header.body, kSort + 6);
        Motion::IdleStyle headerIdle = Motion::Bouncy();
        headerIdle.tiltDeg           = -2.0f;
        Motion::Idle(registry, header.body, headerIdle, 3001);
        const auto paw = MakeSoft(scene, Skin::Paw, hlslpp::float2(150, -284), hlslpp::float2(46, 48), Theme::Sakura(), m_panel.body, kSort + 7);
        Motion::IdleStyle pawIdle = Motion::Bouncy();
        pawIdle.tiltDeg           = 20.0f;
        pawIdle.swayDeg           = 8.0f;
        Motion::Idle(registry, paw.body, pawIdle, 3002);

        // ページの切り替え
        const char* const names[] = {"あそびかた", "ルール"};
        for(int i = 0; i < kPages; ++i) {
            m_pages[i] = MakeNode(scene, hlslpp::float2(0, 0), m_panel.body);
            m_tabs[i]  = MakeSoftButton(scene, Skin::Pill, names[i], hlslpp::float2(i == 0 ? -98.0f : 98.0f, -204.0f), hlslpp::float2(184, 50), Theme::Milk(), m_panel.body, kSort + 4, 0.56f);
        }

        float y  = kRowTop;
        m_speed  = MakeRow(0, "速さ", y, {"ゆっくり", "ふつう", "はやい"}, Theme::Sakura());
        y += kRowStep;
        // 音量: − ●●●●● ＋
        MakeLabel(scene, "音量", hlslpp::float2(kLabelX, y), hlslpp::float2(150, 44), 0.56f, m_pages[0], kSort + 4);
        m_volumeDown = MakeSoftButton(scene, Skin::Circle, "−", hlslpp::float2(kOptionX0 + 26.0f, y), hlslpp::float2(50, 53), Theme::Milk(), m_pages[0], kSort + 4, 0.7f);
        for(int i = 0; i < kVolumeDots; ++i) {
            m_volumeDots[i] = MakeSoft(scene, Skin::Circle, hlslpp::float2(kOptionX0 + 84.0f + 40.0f * static_cast<float>(i), y), hlslpp::float2(30, 32), Theme::Milk(),
                                       m_pages[0], kSort + 4);
        }
        m_volumeUp = MakeSoftButton(scene, Skin::Circle, "＋", hlslpp::float2(kOptionX0 + 84.0f + 40.0f * kVolumeDots + 14.0f, y), hlslpp::float2(50, 53), Theme::Milk(),
                                    m_pages[0], kSort + 4, 0.7f);
        y += kRowStep;
        m_motion = MakeRow(0, "動き", y, {"ふわふわ", "ひかえめ"}, Theme::Mint());
        y += kRowStep;
        m_tells = MakeRow(0, "くせ", y, {"見せる", "見せない"}, Theme::Sakura());
        y += kRowStep;
        m_assist = MakeRow(0, "アシスト", y, {"なし", "きいたら", "いつも"}, Theme::Mint());

        y        = kRowTop;
        m_length = MakeRow(1, "対局", y, {"半荘戦", "東風戦", "一局戦"}, Theme::Lavender());
        y += kRowStep;
        m_players = MakeRow(1, "人数", y, {"4人", "3人"}, Theme::Hiyoko());
        y += kRowStep;
        m_red = MakeRow(1, "赤ドラ", y, {"あり", "なし"}, Theme::Hiyoko());
        y += kRowStep;
        m_tanyao = MakeRow(1, "喰いタン", y, {"あり", "なし"}, Theme::Hiyoko());
        y += kRowStep;
        m_extraWind = MakeRow(1, "延長（西入）", y, {"あり", "なし"}, Theme::Mint());
        y += kRowStep;
        m_doubleRon = MakeRow(1, "ダブロン", y, {"あり", "なし"}, Theme::Mint());
        y += kRowStep;
        m_special = MakeRow(1, "特別ルール", y, {"なし", "Wドラ", "割れ目"}, Theme::Sakura());

        MakeLabel(scene, "キー：左右でえらぶ・Enter で打つ・Space でスキップ・Tab で捨て牌・Esc でやめる", hlslpp::float2(0, 146), hlslpp::float2(750, 28), 0.48f, m_pages[0], kSort + 4);
        MakeLabel(scene, "右端のボタン：A オート和了・S 鳴かない・D ツモ切り・F 北抜き（局ごとに切れるよ）", hlslpp::float2(0, 182), hlslpp::float2(750, 28), 0.48f, m_pages[0], kSort + 4);
        m_close = MakeSoftButton(scene, Skin::Pill, "とじる", hlslpp::float2(0, 264), hlslpp::float2(190, 54), Theme::Mint(), m_panel.body, kSort + 6, 0.72f);
        Motion::Idle(registry, m_close.soft.body, Motion::Bouncy(), 3003);
        SetVisible(scene, m_root, false);
    }

    void SettingsPanel::ShowPage(int page, bool animate) {
        m_page = page;
        for(int i = 0; i < kPages; ++i) {
            SetVisible(*m_scene, m_pages[i], i == page);
            SetSoftColor(*m_scene, m_tabs[i].soft, i == page ? Theme::Lavender() : Theme::Milk());
        }
        if(animate) {
            Motion::Bump(m_scene->GetRegistry(), m_tabs[page].soft.body, 0.15f);
        }
    }

    void SettingsPanel::Select(Row& row, int index, bool animate) {
        auto& registry = m_scene->GetRegistry();
        row.selected   = index;
        for(int i = 0; i < static_cast<int>(row.options.size()); ++i) {
            const bool on = i == index;
            SetSoftColor(*m_scene, row.options[i].soft, on ? row.color : Theme::Milk());
            Motion::IdleStyle style = on ? Motion::Bouncy() : Motion::Gentle();
            style.tiltDeg           = on ? (i % 2 == 0 ? -2.0f : 2.0f) : 0.0f;
            Motion::Idle(registry, row.options[i].soft.body, style, 3100 + static_cast<std::uint32_t>(i) * 7 + static_cast<std::uint32_t>(row.options.size()));
            if(on && animate) {
                Motion::Bump(registry, row.options[i].soft.body, 0.2f);
            }
        }
    }

    void SettingsPanel::RefreshVolume(bool animate) {
        auto& registry = m_scene->GetRegistry();
        for(int i = 0; i < kVolumeDots; ++i) {
            const bool on = i < m_settings.volume;
            SetSoftColor(*m_scene, m_volumeDots[i], on ? Theme::Sakura() : Theme::Milk());
            Motion::Idle(registry, m_volumeDots[i].body, on ? Motion::Bouncy() : Motion::Gentle(), 3200 + static_cast<std::uint32_t>(i));
        }
        if(animate && m_settings.volume > 0) {
            Motion::Bump(registry, m_volumeDots[m_settings.volume - 1].body, 0.4f);
        }
    }

    void SettingsPanel::Open(const Game::UserSettings& settings) {
        m_settings = settings;
        m_open     = true;
        Select(m_speed, m_settings.speed, false);
        Select(m_motion, m_settings.calmMotion ? 1 : 0, false);
        Select(m_red, m_settings.redFives ? 0 : 1, false);
        Select(m_tanyao, m_settings.openTanyao ? 0 : 1, false);
        Select(m_tells, m_settings.showTells ? 0 : 1, false);
        Select(m_assist, m_settings.assist, false);
        Select(m_length, m_settings.length, false);
        Select(m_extraWind, m_settings.extraWind ? 0 : 1, false);
        Select(m_doubleRon, m_settings.doubleRon ? 0 : 1, false);
        Select(m_special, m_settings.special, false);
        Select(m_players, m_settings.sanma ? 1 : 0, false);
        RefreshVolume(false);
        SetVisible(*m_scene, m_root, true);
        ShowPage(0, false);
        Motion::PopIn(m_scene->GetRegistry(), m_panel.body);
    }

    bool SettingsPanel::Update() {
        if(!m_open) {
            return false;
        }
        auto click = [&](const SoftButton& b) {
            if(!Clicked(*m_scene, b.soft.body)) {
                return false;
            }
            if(m_sounds != nullptr) {
                m_sounds->Play(View::Sfx::Button, 0.6f);
            }
            return true;
        };
        auto rowClick = [&](Row& row) {
            for(int i = 0; i < static_cast<int>(row.options.size()); ++i) {
                if(click(row.options[i])) {
                    Select(row, i, true);
                    return true;
                }
            }
            return false;
        };
        for(int i = 0; i < kPages; ++i) {
            if(click(m_tabs[i])) {
                ShowPage(i, true);
            }
        }
        if(rowClick(m_speed)) m_settings.speed = m_speed.selected;
        if(rowClick(m_motion)) {
            m_settings.calmMotion = m_motion.selected == 1;
            Motion::SetAmount(m_settings.MotionAmount());
        }
        if(rowClick(m_red)) m_settings.redFives = m_red.selected == 0;
        if(rowClick(m_tanyao)) m_settings.openTanyao = m_tanyao.selected == 0;
        if(rowClick(m_tells)) m_settings.showTells = m_tells.selected == 0;
        if(rowClick(m_assist)) m_settings.assist = m_assist.selected;
        if(rowClick(m_length)) m_settings.length = m_length.selected;
        if(rowClick(m_extraWind)) m_settings.extraWind = m_extraWind.selected == 0;
        if(rowClick(m_doubleRon)) m_settings.doubleRon = m_doubleRon.selected == 0;
        if(rowClick(m_special)) m_settings.special = m_special.selected;
        if(rowClick(m_players)) m_settings.sanma = m_players.selected == 1;
        const bool down = Clicked(*m_scene, m_volumeDown.soft.body);
        const bool up   = Clicked(*m_scene, m_volumeUp.soft.body);
        if(down || up) {
            m_settings.volume = std::clamp(m_settings.volume + (up ? 1 : -1), 0, kVolumeDots);
            View::SoundBank::SetMasterVolume(m_settings.VolumeScale());
            RefreshVolume(true);
            if(m_sounds != nullptr) {
                m_sounds->Play(View::Sfx::TileDiscard, 0.9f);    // 今の音量で鳴らして聞かせる
            }
        }
        if(click(m_close)) {
            m_open = false;
            SetVisible(*m_scene, m_root, false);
            Game::SaveSettings(m_settings);
            return true;
        }
        return false;
    }
}    // namespace Mahjong::UI
