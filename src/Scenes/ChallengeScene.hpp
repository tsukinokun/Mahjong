//-------------------------------------------------------------
//! @file    ChallengeScene.hpp
//! @brief   挑戦状の掲示板。出した子をえらび、3枚の手紙から1枚に挑む
//!
//! 相手の3匹は出した子ごとに決まっている。いっしょに打つ子は、相手以外から選ぶ。
//-------------------------------------------------------------
#pragma once
#include "Game/Challenge.hpp"
#include "Game/Settings.hpp"
#include "UI/UiKit.hpp"
#include "View/SoundBank.hpp"

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <array>
#include <set>
#include <string>
#include <vector>

namespace Mahjong::Scenes {
    class ChallengeScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        //! host・partner は Character::AllCharacters() の番号（-1 なら、おまかせ）
        explicit ChallengeScene(int host = -1, int partner = -1)
            : m_host(host), m_wish(partner) {}

        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

        //! 席の順のキャラの番号。partner が相手と重なるときは、別の子に替える
        static std::array<int, 4> CastFor(const Game::Challenge& challenge, int partner);

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        struct Letter {
            const Game::Challenge* challenge = nullptr;
            UI::Soft               card;
            UI::SoftButton         start;    // ひらいていなければ作らない
            bool                   open = false;
        };
        struct Page {
            Tsukino::ECS::Entity                          node{entt::null};
            std::array<Letter, Game::kChallengesPerHost> letters{};
        };

        void BuildTop();
        void BuildHosts();
        void BuildPartner();
        //! その子の3枚を作る（はじめて開いたときだけ）
        void BuildPage(int host);
        void BuildLetter(Letter& letter, const Game::Challenge& challenge, float x, Tsukino::ECS::Entity parent);
        void Show(int host);
        //! 相手に入っていない、来ている子か
        bool CanPartner(int index) const;
        void TurnPartner(int step);
        void ShowPartner();
        void Toast(const std::string& text);
        void Start(Tsukino::EngineIntegration::EngineAPI& api, const Game::Challenge& challenge);

        Game::Records         m_records;
        Game::Clubhouse       m_club;
        Game::FriendshipBook  m_friends;
        Game::UserSettings    m_user;
        std::set<std::string> m_away;
        View::SoundBank       m_sounds;

        std::vector<UI::SoftButton>       m_hosts;
        std::vector<Page>                 m_pages;
        std::vector<Tsukino::ECS::Entity> m_partnerFaces;
        UI::Soft                          m_strip;
        Tsukino::ECS::Entity              m_partnerName{entt::null};
        UI::SoftButton                    m_previous;
        UI::SoftButton                    m_next;
        UI::SoftButton                    m_back;
        UI::Soft                          m_toast;
        Tsukino::ECS::Entity              m_toastText{entt::null};
        int                               m_host    = -1;
        int                               m_wish    = -1;    // 選んだ子。相手と重なるページでは一時的に別の子になる
        int                               m_partner = 0;
    };
}    // namespace Mahjong::Scenes
