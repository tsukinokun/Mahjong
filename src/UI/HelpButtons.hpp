//-------------------------------------------------------------
//! @file    HelpButtons.hpp
//! @brief   対局画面の右端の便利ボタン（オート和了・鳴かない・ツモ切り・北抜き）
//!
//! 押すたびに入り切りする。局が始まるたびに全部切れる。キーは A・S・D・F。
//-------------------------------------------------------------
#pragma once
#include "Game/AutoHelp.hpp"
#include "UI/Widgets.hpp"
#include "View/SoundBank.hpp"

#include <vector>

namespace Mahjong::UI {
    class HelpButtons {
    public:
        void Initialize(Tsukino::ECS::Scene& scene, int playerCount, const View::SoundBank* sounds);
        //! 毎フレーム呼ぶ。round は局の通し番号（変わったら全部切る）
        void Update(int round, bool keysEnabled);
        const Game::AutoHelp& State() const { return m_state; }

    private:
        void Refresh();

        Tsukino::ECS::Scene*    m_scene  = nullptr;
        const View::SoundBank*  m_sounds = nullptr;
        std::vector<SoftButton> m_buttons;
        Game::AutoHelp          m_state;
        int                     m_round = -1;
    };
}    // namespace Mahjong::UI
