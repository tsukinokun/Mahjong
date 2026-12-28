//-------------------------------------------------------------
//! @file    ResultPanel.hpp
//! @brief   局の結果と最終順位の画面
//!
//! 一度に全部を出さず、順に出していく（和了の人 → 手牌 → ドラ → 役を1つずつ → 符・翻 →
//! 満貫などの判子 → 点数の数え上げ → 全員の点数の増減 → 次へ）。
//! 画面を押すと演出を飛ばして最後の状態にする。
//-------------------------------------------------------------
#pragma once
#include "Game/Souvenir.hpp"
#include "Mahjong/Match.hpp"
#include "UI/SpeechBubble.hpp"
#include "UI/Widgets.hpp"
#include "View/SoundBank.hpp"

#include <array>
#include <functional>
#include <string>
#include <vector>

namespace Mahjong::UI {
    class ResultPanel {
    public:
        void Initialize(Tsukino::ECS::Scene& scene, const View::SoundBank* sounds);

        //! quote は和了した人・トップの人のひとこと（空なら出さない）
        //! 局の結果。showButton なら「次へ」を出す。winIndex は見せる和了（ダブロンのとき 1 以上もある）
        void ShowRound(const Match& match, const Round& round, const std::vector<std::string>& names, bool showButton, const std::string& quote, int winIndex = 0);
        //! 最終順位と「タイトルへ」
        void ShowStandings(const Match& match, const std::vector<std::string>& names, const std::string& quote);
        //! 最終順位に、自分のキャラとの仲良し度の札を足す（ShowStandings のすぐ後に呼ぶ）
        void ShowFriendship(const std::string& characterId, const std::string& text, bool levelUp);
        //! 最終順位の上に、うれしい知らせの札を足す（新しい子が来たとき）
        void ShowNews(const std::string& text);
        //! この半荘で届いた実績の名前を、右上に並べる（多ければ「ほか○こ」）
        void ShowAchievements(const std::vector<std::string>& names);
        //! もらった材料の札を足す（ShowRound・ShowStandings のすぐ後に呼ぶ）。title は札の見出し
        void ShowSouvenir(const Game::Materials& materials, const std::string& title);
        //! 最終順位に、お願いの結果を足す
        void ShowRequest(const Game::Request& request, bool met);
        //! 最終順位に、挑戦状の結果を足す（お願いと同じ場所。どちらか1つだけ）
        void ShowChallenge(const std::string& text, bool met);
        //! 最終順位のボタンの文字（はじめは「タイトルへ」）
        void SetExitLabel(const std::string& text) { m_exitLabel = text; }
        //! 最終順位に「ふりかえる」のボタンを足す（ShowStandings の後に呼ぶ）
        void ShowReviewButton();
        bool ReviewClicked() const;
        void Hide();
        //! 毎フレーム呼ぶ（順に出す演出・数え上げ）
        void Update(float deltaTime);

        bool ButtonClicked() const;
        //! ボタンを押せる状態か（演出が終わって、ボタンが出ている）
        bool ButtonReady() const;
        //! 演出の途中なら、最後まで飛ばす
        void Skip();

    private:
        static constexpr int kMaxHand  = 18;
        static constexpr int kMaxDora  = 5;
        static constexpr int kMaxYaku  = 14;

        struct YakuRow {
            Tsukino::ECS::Entity node{entt::null};
            Tsukino::ECS::Entity name{entt::null};
            Tsukino::ECS::Entity han{entt::null};
        };
        struct Card {
            Soft                 soft;
            Tsukino::ECS::Entity rank{entt::null};
            Tsukino::ECS::Entity name{entt::null};
            Tsukino::ECS::Entity score{entt::null};
            Tsukino::ECS::Entity delta{entt::null};
            Soft                 crown;
            CountUp              count;
        };
        Soft                 m_friend;
        Tsukino::ECS::Entity m_friendText{entt::null};
        Tsukino::ECS::Entity m_friendFace{entt::null};

        struct SouvenirSlot {
            Tsukino::ECS::Entity                                   node{entt::null};
            std::array<Tsukino::ECS::Entity, Game::kMaterialCount> icons{};    // 全部の材料を重ね、1つだけ見せる
            Tsukino::ECS::Entity                                   count{entt::null};
        };
        std::string                                    m_exitLabel = "タイトルへ";
        Soft                                           m_news;
        Tsukino::ECS::Entity                           m_newsText{entt::null};
        static constexpr int                           kMaxGoals = 3;
        Soft                                           m_goalTitle;    // 「じっせき達成！」
        std::array<Soft, kMaxGoals>                    m_goals{};
        std::array<Tsukino::ECS::Entity, kMaxGoals>    m_goalNames{};
        Soft                                           m_souvenir;
        Tsukino::ECS::Entity                           m_souvenirTitle{entt::null};
        std::array<SouvenirSlot, Game::kMaterialCount> m_souvenirSlots{};
        Soft                                           m_request;
        Tsukino::ECS::Entity                           m_requestText{entt::null};

        struct Step {
            float                 at = 0.0f;
            std::function<void()> run;
        };

        void Begin();
        void At(float seconds, std::function<void()> run);
        void FinishAll();
        void HideContents();
        void Pop(Tsukino::ECS::Entity node, Tsukino::ECS::Entity body, float bump = 0.0f);
        void PlaceTileRow(const std::vector<Tile>& tiles, const std::vector<bool>& sideways, const std::vector<float>& gapsBefore, int glowIndex);
        void PlaceDoraRow(const std::vector<Tile>& dora, const std::vector<Tile>& ura);
        void SetupCard(int index, int count, int seat, const std::string& name, int before, int after, const std::string& note, float delay);

        Tsukino::ECS::Scene*   m_scene  = nullptr;
        const View::SoundBank* m_sounds = nullptr;

        Tsukino::ECS::Entity m_root{entt::null};    // 全体の表示の切り替え
        Tsukino::ECS::Entity m_backdrop{entt::null};
        Soft                 m_panel;
        Soft                 m_header;
        Tsukino::ECS::Entity m_headerText{entt::null};
        Tsukino::ECS::Entity m_subText{entt::null};
        SpeechBubble         m_quote;

        std::array<TileChip, kMaxHand> m_hand{};
        Tsukino::ECS::Entity           m_handRow{entt::null};
        Tsukino::ECS::Entity           m_doraLabel{entt::null};
        Tsukino::ECS::Entity           m_uraLabel{entt::null};
        std::array<TileChip, kMaxDora> m_dora{};
        std::array<TileChip, kMaxDora> m_ura{};
        Tsukino::ECS::Entity           m_doraRow{entt::null};

        std::array<YakuRow, kMaxYaku> m_yaku{};
        Tsukino::ECS::Entity          m_fuHan{entt::null};
        Soft                          m_stamp;
        Tsukino::ECS::Entity          m_stampText{entt::null};
        Tsukino::ECS::Entity          m_points{entt::null};
        CountUp                       m_pointsCount;
        Tsukino::ECS::Entity          m_message{entt::null};    // 流局などの文

        std::array<Card, kMaxPlayers> m_cards{};
        SparkleBurst                  m_burst;
        SoftButton                    m_button;
        SoftButton                    m_review;
        bool                          m_showReview = false;

        std::vector<Step> m_steps;
        std::size_t       m_next = 0;
        float             m_time = 0.0f;
        bool              m_showButton = false;
    };
}    // namespace Mahjong::UI
