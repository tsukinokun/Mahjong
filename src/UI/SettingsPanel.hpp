//-------------------------------------------------------------
//! @file    SettingsPanel.hpp
//! @brief   設定画面（タイトルの上に開く）
//!
//! 速さ・音量・動き・ルール（赤ドラ・喰いタン・東風戦）・くせ・アシストを、丸いボタンを押して選ぶ。
//! 選んでいるボタンは色が付いてふわふわ動き、選んでいないボタンはミルク色で静かに揺れる。
//-------------------------------------------------------------
#pragma once
#include "Game/Settings.hpp"
#include "UI/UiKit.hpp"
#include "View/SoundBank.hpp"

#include <array>
#include <string>
#include <vector>

namespace Mahjong::UI {
    class SettingsPanel {
    public:
        void Initialize(Tsukino::ECS::Scene& scene, const View::SoundBank* sounds);
        void Open(const Game::UserSettings& settings);
        bool IsOpen() const { return m_open; }
        //! 毎フレーム呼ぶ。「とじる」を押したフレームに true（Settings() に選んだ値）
        bool Update();
        const Game::UserSettings& Settings() const { return m_settings; }

    private:
        static constexpr int kVolumeDots = 5;
        static constexpr int kPages      = 2;

        struct Row {
            std::vector<SoftButton> options;
            int                     selected = 0;
            hlslpp::float4          color;
        };

        //! page の最後に選択肢の行を足す
        Row  MakeRow(int page, const std::string& label, float y, const std::vector<std::string>& options, const hlslpp::float4& color, float optionX = -130.0f, float optionWidth = 0.0f);
        //! 見せるページ（0 = あそびかた、1 = ルール）
        void ShowPage(int page, bool animate);
        void Select(Row& row, int index, bool animate);
        void RefreshVolume(bool animate);

        Tsukino::ECS::Scene*   m_scene  = nullptr;
        const View::SoundBank* m_sounds = nullptr;
        Game::UserSettings     m_settings;
        bool                   m_open = false;

        Tsukino::ECS::Entity m_root{entt::null};
        Soft                 m_panel;
        Row                  m_speed;
        Row                  m_motion;
        Row                  m_red;
        Row                  m_tanyao;
        Row                  m_tells;
        Row                  m_assist;
        Row                  m_length;
        Row                  m_players;
        Row                  m_extraWind;
        Row                  m_doubleRon;
        Row                  m_special;
        std::array<Tsukino::ECS::Entity, kPages> m_pages{};
        std::array<SoftButton, kPages>           m_tabs{};
        int                                      m_page = 0;
        SoftButton           m_volumeDown;
        SoftButton           m_volumeUp;
        std::array<Soft, kVolumeDots> m_volumeDots{};
        SoftButton           m_close;
    };
}    // namespace Mahjong::UI
