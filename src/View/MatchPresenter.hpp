//-------------------------------------------------------------
//! @file    MatchPresenter.hpp
//! @brief   半荘の演出（卓の牌・席ごとの演出・HUD・結果画面）
//-------------------------------------------------------------
#pragma once
#include "Game/MatchDriver.hpp"
#include "UI/Callout.hpp"
#include "UI/Hud.hpp"
#include "UI/ResultPanel.hpp"
#include "UI/SpeechBubble.hpp"
#include "Character/Dialogue.hpp"
#include "View/Mascot.hpp"
#include "View/SeatPresenter.hpp"
#include "View/SoundBank.hpp"
#include "View/TableView.hpp"

#include <memory>
#include <string>
#include <vector>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::View {
    class MatchPresenter : public Game::IMatchPresenter {
    public:
        //! humanSeat >= 0 なら、局の結果で「次へ」を待つ
        void Initialize(Tsukino::ECS::Scene& scene, int playerCount, int humanSeat);
        void SetNames(const std::vector<std::string>& names);
        //! 席にキャラクターを座らせる（席の順。席0 はカメラの位置なので体は置かない）
        void SetCharacters(const std::vector<Character::CharacterInfo>& characters, std::uint64_t seed);
        //! くせ（読みのヒント）を出す。呼ばなければ出さない。relaxed は席の順で、好きな家具が部屋にあるか
        void EnableTells(std::uint64_t seed, const std::vector<bool>& relaxed, bool always);
        //! 毎フレーム呼ぶ（HUD の数字の数え上げなど）
        void Update(float deltaTime);

        void  BeginRound(const Match& match, const Round& round) override;
        float Present(const Match& match, const Round& round, const Event& e) override;
        float PresentRoundEnd(const Match& match, const Round& round, int page) override;
        void  PresentMatchEnd(const Match& match) override;

        //! 牌譜の再生にする（ひとりごとと、おみやげの札を出さない）
        void SetReplay() { m_replay = true; }
        //! 場面を飛ぶ間は、牌だけを並べて、音・掛け声・表情を出さない。終わったら Settle を呼ぶ
        void SetQuiet(bool on) { m_quiet = on; }
        //! 牌を終わりの位置へ置き、点などを今の場面に合わせる
        void Settle(const Match& match, const Round& round);

        //! 手前の子が助言を話す（空なら消す）。次の助言か、ほかのセリフまで出しておく
        void Advise(const std::string& text);

        TableView&       Table() { return m_table; }
        UI::ResultPanel& Result() { return m_result; }
        const SoundBank& Sounds() const { return m_sounds; }

    private:
        //! 出来事に合わせた効果音と掛け声。掛け声を見せる間の秒数を返す
        float PlaySoundAndCallout(const Event& e);
        //! 出来事に合わせてキャラクターを動かす
        void ReactCharacters(const Event& e, const Round& round);
        //! 打牌した子のくせを出すか決める
        void MaybeTell(int seat, const Round& round);
        void Say(const std::vector<Character::Speech>& speeches);
        void ClearSpeeches();

        Tsukino::ECS::Scene*                      m_scene     = nullptr;
        int                                         m_humanSeat = -1;
        TableView                                   m_table;
        UI::Hud                                     m_hud;
        UI::ResultPanel                             m_result;
        UI::Callout                                 m_callout;
        SoundBank                                   m_sounds;
        std::vector<std::unique_ptr<SeatPresenter>> m_seats;
        std::vector<std::string>                    m_names;
        std::vector<std::string>                    m_resultNames;    // 結果画面用（人の席に「（あなた）」を付けたもの）
        std::vector<std::unique_ptr<Mascot>>        m_mascots;    // 添字は席（席0 は nullptr）
        std::vector<Character::TellKind>            m_tellKinds;    // 添字は席
        Character::TellDice                         m_tellDice;
        bool                                        m_tells = false;
        bool                                        m_replay = false;
        bool                                        m_quiet  = false;
        Character::Dialogue                         m_dialogue;
        std::vector<Character::Speech>              m_speeches;    // これから話すもの（delay が残り秒数）
        std::vector<UI::SpeechBubble>               m_bubbles;     // 添字は席
    };
}    // namespace Mahjong::View
