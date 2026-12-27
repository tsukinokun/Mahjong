//-------------------------------------------------------------
//! @file    SelectScene.hpp
//! @brief   キャラ選択と紹介の画面
//!
//! 1段目「だれで打つ？」で自分のキャラを、2段目「だれと打つ？」で相手3人を選ぶ。
//! 下に全員の顔の札が2段に並び（まだ来ていない子は影と条件だけ）、選んだ子が奥の舞台に出てきてひとこと話す。選んだ顔ぶれは設定に保存する。
//-------------------------------------------------------------
#pragma once
#include "Character/Characters.hpp"
#include "Character/Story.hpp"
#include "Game/Arrivals.hpp"
#include "Game/Friendship.hpp"
#include "Game/Settings.hpp"
#include "UI/RequestCard.hpp"
#include "UI/SpeechBubble.hpp"
#include "UI/UiKit.hpp"
#include "View/Mascot.hpp"
#include "View/SoundBank.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <array>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace Mahjong::Scenes {
    class SelectScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        //! autoPlay なら、少し間を置きながら自分で選んで対局まで進む（確かめる用）
        //! storyCharacter を渡すと、その子のおはなし一覧を開いて始まる
        explicit SelectScene(bool autoPlay = false, int storyCharacter = -1)
            : m_storyCharacter(storyCharacter), m_autoPlay(autoPlay) {}

        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        static constexpr int kRivals = 3;
        static constexpr int kHearts = 5;
        static constexpr int kUnused = -2;    // m_rivals の、三人打ちで使わない席

        struct Card {
            UI::SoftButton       button;
            Tsukino::ECS::Entity face{entt::null};
            UI::Soft             mark;    // 選んだ順の番号・「じぶん」
            Tsukino::ECS::Entity markText{entt::null};
            UI::Soft             fresh;    // まだ読んでいないおはなしがある印（星）
        };
        struct StoryRow {
            UI::SoftButton button;
            UI::Soft       fresh;
        };
        struct Trait {
            std::array<UI::Soft, kHearts> hearts{};
        };

        void BuildStage();
        void BuildCards();
        void BuildProfile();
        void BuildStories();
        UI::Soft MakeFreshMark(const hlslpp::float2& center, Tsukino::ECS::Entity parent, int sort, std::uint32_t seed);

        void ShowPlayerStep();
        void ShowRivalStep();
        //! 選んでいる子のおはなし一覧（紹介の板と入れ替わる）
        void ShowStories();
        //! 1段目で札を押した
        void PickPlayer(int index);
        //! 2段目で札を押した（選んでいれば外す）
        void ToggleRival(int index);
        void PickRandomRivals();
        //! 保存する顔ぶれ。三人打ちで使わない席も、前の子で埋めておく（四人打ちに戻したときのため）
        std::array<int, 4> CastToSave() const;
        void StartMatch(Tsukino::EngineIntegration::EngineAPI& api);
        void AutoStep(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime);

        //! まだ来ていない子か
        bool IsAway(int index) const { return m_away.contains(m_characters[index].id); }
        //! まだ来ていない子の札を押した。会える条件を教える
        void TellHint(int index);
        void RefreshCards();
        void RefreshStage();
        void Greet(int index, int slot);
        bool Press(const UI::SoftButton& button);

        const std::vector<Character::CharacterInfo>& m_characters = Character::AllCharacters();
        Game::UserSettings                         m_user;
        Game::FriendshipBook                       m_book;
        std::set<std::string>                      m_away;          // まだ来ていない子
        std::map<std::string, int>                 m_arrivalNow;    // その子に会うための、いまの数
        UI::Soft                                   m_toast;
        Tsukino::ECS::Entity                       m_toastText{entt::null};
        int                                        m_storyCharacter = -1;
        bool                                       m_storyOpen      = false;
        View::SoundBank                            m_sounds;
        bool                                       m_rivalStep = false;
        int                                        m_player    = 0;
        int                                        m_need      = kRivals;    // 相手の人数（三人打ちなら2）
        std::array<int, kRivals>                   m_rivals{-1, -1, -1};    // 舞台の左から。-1 は空き
        int                                        m_greeting = 0;          // あいさつの選び方をずらす
        bool                                       m_autoPlay = false;
        float                                      m_autoTime = 0.0f;
        int                                        m_autoStep = 0;

        std::vector<std::unique_ptr<View::Mascot>> m_mascots;
        std::vector<Card>                          m_cards;
        UI::Soft                                   m_heading;
        Tsukino::ECS::Entity                       m_headingText{entt::null};
        UI::SoftButton                             m_back;
        // 1段目: 紹介
        UI::Soft                                   m_profile;
        UI::Soft                                   m_nameRibbon;
        Tsukino::ECS::Entity                       m_nameText{entt::null};
        Tsukino::ECS::Entity                       m_kindText{entt::null};
        Tsukino::ECS::Entity                       m_personalityText{entt::null};
        Tsukino::ECS::Entity                       m_likesText{entt::null};
        Tsukino::ECS::Entity                       m_tellText{entt::null};
        std::array<Trait, 3>                       m_traits{};
        UI::SoftButton                             m_choose;
        UI::Soft                                   m_friendHeart;
        Tsukino::ECS::Entity                       m_friendLevel{entt::null};
        Tsukino::ECS::Entity                       m_friendNext{entt::null};
        UI::SoftButton                             m_story;
        UI::Soft                                   m_storyFresh;
        // 1段目: おはなしの一覧
        UI::Soft                                   m_stories;
        Tsukino::ECS::Entity                       m_storiesTitle{entt::null};
        std::array<StoryRow, Game::kMaxFriendLevel> m_storyRows{};
        // 2段目: 相手
        std::array<UI::Soft, kRivals>              m_slots{};
        std::array<Tsukino::ECS::Entity, kRivals>  m_slotTexts{};
        UI::SoftButton                             m_random;
        UI::RequestCard                            m_request;    // きょうのお願い（相手を選ぶ段で出す）
        UI::SoftButton                             m_start;
        std::array<UI::SpeechBubble, kRivals>      m_bubbles;       // 2段目（舞台の左から）
        UI::SpeechBubble                           m_playerBubble;    // 1段目
    };
}    // namespace Mahjong::Scenes
