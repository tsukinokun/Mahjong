//-------------------------------------------------------------
//! @file    LeavePanel.hpp
//! @brief   対局を途中でやめるボタンと、確かめる小さな板
//!
//! 「やめる」のボタンか Esc キーで開く。開いている間、GameScene は対局を止める。
//-------------------------------------------------------------
#pragma once
#include "UI/Widgets.hpp"
#include "View/SoundBank.hpp"

#include <string>

namespace Mahjong::UI {
    class LeavePanel {
    public:
        //! keepsRecord = 記録の残る対局か（観戦やおまかせでは、記録の話をしない）
        void Initialize(Tsukino::ECS::Scene& scene, bool keepsRecord, const View::SoundBank* sounds);
        //! 毎フレーム呼ぶ。「やめる」と決めたら true。escape = このフレームで Esc が押されたか
        bool Update(bool canOpen, bool escape);
        bool IsOpen() const { return m_open; }

    private:
        void SetOpen(bool open);

        Tsukino::ECS::Scene*   m_scene  = nullptr;
        const View::SoundBank* m_sounds = nullptr;
        SoftButton             m_button;
        Tsukino::ECS::Entity   m_root{entt::null};
        Soft                   m_panel;
        SoftButton             m_stay;
        SoftButton             m_leave;
        bool                   m_open = false;
    };
}    // namespace Mahjong::UI
