//-------------------------------------------------------------
//! @file    StoryScene.hpp
//! @brief   おはなしを読む画面
//!
//! 画面を押すと次へ進む（文字が出ている途中なら、先に全部出す）。
//! 最後まで読むか「とばす」で読んだことになり、キャラ選択のおはなし一覧へ戻る。
//-------------------------------------------------------------
#pragma once
#include "Character/Characters.hpp"
#include "Character/Story.hpp"
#include "UI/UiKit.hpp"
#include "View/Mascot.hpp"
#include "View/SoundBank.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

namespace Mahjong::Scenes {
    class StoryScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        //! character は Character::AllCharacters() の番号、episode は 0 から
        //! autoPlay なら自分で読み進め、読んだ記録は残さない（確かめる用）
        StoryScene(int character, int episode, bool autoPlay = false)
            : m_character(character), m_episodeIndex(episode), m_autoPlay(autoPlay) {}

        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        void ShowLine();
        void Finish(Tsukino::EngineIntegration::EngineAPI& api);
        bool IsTyping() const { return m_shown < m_letters; }

        int                             m_character    = 0;
        int                             m_episodeIndex = 0;
        bool                            m_autoPlay     = false;
        const Character::Episode*       m_episode      = nullptr;
        const Character::CharacterInfo* m_guestInfo    = nullptr;
        View::SoundBank                 m_sounds;
        View::Mascot                    m_self;
        View::Mascot                    m_guest;
        bool                            m_guestIn = false;    // いっしょに出る子が登場したか
        float                           m_selfX   = 0.0f;
        float                           m_guestX  = 0.0f;

        std::size_t                     m_line    = 0;
        int                             m_letters = 0;       // 今の行の文字数
        int                             m_shown   = 0;       // 出し終わった文字数
        float                           m_typed   = 0.0f;
        float                           m_waited  = 0.0f;    // 出し終わってからの秒数（自動で読むとき）

        Tsukino::ECS::Entity            m_screen{entt::null};    // 画面全体の押せるところ
        UI::Soft                        m_window;
        UI::Soft                        m_ribbon;
        Tsukino::ECS::Entity            m_ribbonText{entt::null};
        Tsukino::ECS::Entity            m_text{entt::null};
        UI::Soft                        m_next;
        UI::SoftButton                  m_skip;
    };
}    // namespace Mahjong::Scenes
