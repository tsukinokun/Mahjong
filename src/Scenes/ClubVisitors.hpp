//-------------------------------------------------------------
//! @file    ClubVisitors.hpp
//! @brief   大好きな家具につられて「もふもふ荘」に遊びに来た子たち
//!
//! 大好きな家具が飾ってあるあいだ部屋でくつろぎ、ときどきひとこと話す。片づけると帰る。
//-------------------------------------------------------------
#pragma once
#include "Character/Characters.hpp"
#include "Game/Clubhouse.hpp"
#include "UI/SpeechBubble.hpp"
#include "View/Mascot.hpp"

#include <Tsukino/BuiltIn/ECS/Component/CameraComponent.hpp>
#include <Tsukino/Core/Math/Random.hpp>

#include <memory>
#include <set>
#include <string>
#include <vector>

namespace Mahjong::Scenes {
    class ClubVisitors {
    public:
        //! away は、まだ来ていない子の id（好きな家具があっても来ない）
        void Initialize(Tsukino::ECS::Scene& scene, const Game::Clubhouse& club, const std::set<std::string>& away);
        //! 飾り付けが変わった。新しく来た子は、すぐにひとこと言う
        void Refresh(const Game::Clubhouse& club, const std::set<std::string>& away);
        void Update(float deltaTime, const Tsukino::BuiltIn::ECS::CameraComponent& camera);
        //! 吹き出しを引っこめる（カメラが動くとき）
        void Hush();

    private:
        struct Visitor {
            View::Mascot                    mascot;
            const Character::CharacterInfo* info  = nullptr;
            int                             place = -1;    // 居場所の番号（来ていなければ -1）
            bool                            wants = false;    // 好きな家具があって、来たがっている
            std::vector<std::string>        lines;
            std::string                     last;
        };

        //! 帰る子を帰し、来た子の居場所を決める
        void Settle(const Game::Clubhouse& club, std::vector<Visitor*>& arrived);
        void SendHome(Visitor& visitor);

        std::vector<std::unique_ptr<Visitor>> m_visitors;
        UI::SpeechBubble                      m_leftBubble;     // 画面の左半分の子
        UI::SpeechBubble                      m_rightBubble;    // 右半分の子
        std::set<std::string>                 m_away;
        Visitor*                              m_waiting = nullptr;    // これから話す子
        std::string                           m_line;
        float                                 m_next = 2.0f;    // 次に話すまで
        Tsukino::Core::Math::Random           m_random;
    };
}    // namespace Mahjong::Scenes
