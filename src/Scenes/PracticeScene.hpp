//-------------------------------------------------------------
//! @file    PracticeScene.hpp
//! @brief   れんしゅうの画面（「なに切る？」と「はじめての麻雀」）
//!
//! 材料や仲良し度は増えない。最高の点と、読んだ話だけを Records に残す。
//-------------------------------------------------------------
#pragma once
#include "Character/Lesson.hpp"
#include "Game/Quiz.hpp"
#include "Game/Records.hpp"
#include "UI/Widgets.hpp"
#include "View/Mascot.hpp"
#include "View/SoundBank.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace Mahjong::Scenes {
    class PracticeScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        //! quizSeed が 0 なら、毎回ちがう問題にする
        explicit PracticeScene(std::uint64_t quizSeed = 0)
            : m_quizSeed(quizSeed) {}

        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        enum class Mode { Menu, Quiz, QuizAnswer, QuizEnd, Lesson, LessonAsk, LessonRight };
        static constexpr int kMaxTiles = 14;
        static constexpr int kMaxWaits = 20;

        //! 答え合わせの1行（切る牌と、進む牌）
        struct AnswerRow {
            Tsukino::ECS::Entity                node{entt::null};
            Tsukino::ECS::Entity                text{entt::null};
            std::array<UI::TileChip, kMaxWaits> chips{};
        };

        void BuildMenu();
        void BuildBoard();
        void OpenMenu();
        void RefreshMenu();
        void StartQuiz();
        void ShowQuestion();
        void AnswerQuiz(int index);
        void EndQuiz();
        void PlaceMark(const UI::Soft& mark, int tile, float lift);
        void StartLesson(int index);
        void ShowPage();
        void AnswerLesson(int index);
        void Advance();
        void SaveRecords();

        //! 文を話す。speaker が true ならモコ、false なら自分の相棒
        void Say(const std::string& text, Character::Feeling feeling);
        void ShowTiles(const std::vector<std::vector<Tile>>& groups, float y);
        void FillAnswer(const AnswerRow& row, const std::string& text, const std::vector<TileType>& types);
        void SetButton(const std::string& label);
        bool IsTyping() const { return m_shown < m_letters; }
        bool CanChoose() const { return m_mode == Mode::Quiz || m_mode == Mode::LessonAsk; }

        std::uint64_t   m_quizSeed = 0;
        Game::Records   m_records;
        View::SoundBank m_sounds;
        View::Mascot    m_moko;
        View::Mascot    m_partner;
        bool            m_useMoko = true;
        float           m_mokoX = 0.0f, m_partnerX = 0.0f;
        std::string     m_partnerName;

        Mode                            m_mode = Mode::Menu;
        Game::QuizQuestion              m_quiz;               // いまの問題
        std::uint64_t                   m_seed     = 0;
        int                             m_cursor   = 0;       // 種の中で、次の問題をさがす位置
        int                             m_question = 0;
        int                             m_score    = 0;
        int                             m_perfect  = 0;
        int                             m_lesson   = 0;
        int                             m_page     = 0;

        // 文字を順に出す
        std::string m_text;
        int         m_letters = 0;
        int         m_shown   = 0;
        float       m_typed   = 0.0f;

        Tsukino::ECS::Entity                             m_screen{entt::null};
        Tsukino::ECS::Entity                             m_titleText{entt::null};
        UI::SoftButton                                   m_back;
        Tsukino::ECS::Entity                             m_menu{entt::null};
        UI::SoftButton                                   m_quizButton;
        Tsukino::ECS::Entity                             m_quizNote{entt::null};
        std::array<UI::SoftButton, Character::kLessonCount> m_lessonButtons{};
        std::array<UI::Soft, Character::kLessonCount>    m_lessonStars{};
        Tsukino::ECS::Entity                             m_play{entt::null};    // 盤と窓の親
        UI::Soft                                         m_board;
        Tsukino::ECS::Entity                             m_boardText{entt::null};
        Tsukino::ECS::Entity                             m_doraNode{entt::null};
        UI::TileChip                                     m_dora;
        Tsukino::ECS::Entity                             m_big{entt::null};    // 終わりの点
        std::array<UI::TileChip, kMaxTiles>              m_chips{};
        std::array<Tsukino::ECS::Entity, kMaxTiles>      m_pickers{};
        std::vector<Tile>                                m_tiles;    // 並べている牌
        int                                              m_hover = -1;
        UI::Soft                                         m_paw;
        UI::Soft                                         m_mine;
        std::array<AnswerRow, 2>                         m_rows{};
        UI::Soft                                         m_window;
        UI::Soft                                         m_ribbon;
        Tsukino::ECS::Entity                             m_ribbonText{entt::null};
        Tsukino::ECS::Entity                             m_windowText{entt::null};
        UI::SoftButton                                   m_next;
        UI::SparkleBurst                                 m_sparkle;
    };
}    // namespace Mahjong::Scenes
