//-------------------------------------------------------------
//! @file    HumanInput.hpp
//! @brief   人の操作（手牌のクリックで打牌、鳴き・リーチ・和了のボタン）と、その手助けの表示
//!
//! 手牌の上に透明な UI の四角を重ね、カーソルの下の牌を浮かせ、押された牌を打つ。
//! 四角の位置は、牌の置き場所を毎フレーム画面へ写して決める。
//!
//! 手助けの表示:
//! - ボタンは右下に丸いおもちのボタンで、右から順に弾んで出る（和了は大きく、きらきら付き）
//! - 打つとテンパイになる牌の上に星（リーチできる牌はひよこ色）
//! - テンパイ中は「待ち」の牌と残り枚数。フリテンや役なしで和了できないときも知らせる。カーソルを乗せた牌を切ったときの待ちも見せる
//! - 自分の番に「そうだん」を押すと、自分のキャラがおすすめの牌を持ち上げ（肉球の印）、理由を話す
//! - 鳴きやロンを選ぶときの「そうだん」は、押すとよいボタンに肉球を付ける
//! - リーチした相手がいれば、「そうだん」で手牌にも印が付く（ハート = 当たらない、！ = あぶないかも）
//! - 自分の番になると「あなたの番」、鳴けるときは「鳴けるよ」などの小さな札
//!
//! キーボード: 左右で牌を選び Enter で打つ。Space でスキップ、1〜9 で左上から順にボタンを押す
//-------------------------------------------------------------
#pragma once
#include "AI/Adviser.hpp"
#include "Game/AutoHelp.hpp"
#include "Game/HumanChoices.hpp"
#include "Game/MatchDriver.hpp"
#include "UI/Widgets.hpp"
#include "View/SoundBank.hpp"
#include "View/TableView.hpp"

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace Mahjong::UI {
    class HumanInput {
    public:
        void Initialize(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera, const View::SoundBank* sounds);
        //! シーンの更新のあと、毎フレーム呼ぶ
        void Update(Game::MatchDriver& driver, View::TableView& table);
        //! おまかせ（人の席を CPU の判断で、ボタンや牌を押したように進める。確かめる用）
        void SetAutoPlay(bool on) { m_autoPlay = on; }

        //! 助言の出し方。mode は UserSettings::assist と同じ。say は吹き出しに出す（空の文字なら消す）
        void SetAssist(int mode, const std::string& characterId, std::function<void(const std::string&)> say);

        //! 便利ボタンの状態（毎フレーム渡す）
        void SetAutoHelp(const Game::AutoHelp& help) { m_help = help; }

        //! キーボードでの操作を受けるか（一覧などが前に出ている間は false）
        void SetKeysEnabled(bool on) { m_keysEnabled = on; }

        //! 相手の捨て牌に、鳴くか・ロンするかを選ぶ場面か
        bool IsChoosingCall() const { return m_active && !m_selfTurn && !m_buttonActions.empty(); }

    private:
        static constexpr int kMaxPickers = 14;
        static constexpr int kMaxButtons = Game::kMaxHumanButtons;
        static constexpr int kMaxWaits   = 13;    // 国士無双の13面待ちまで

        //! 待ちの表示の中身（同じなら作り直さない）
        struct WaitView {
            AI::WaitCheck waits;
            bool          preview   = false;    // カーソルを乗せた牌を切ったときの待ち
            bool          canRiichi = false;    // 役が無くても、リーチすればロンできる
            bool operator==(const WaitView&) const = default;
        };

        void Activate(Game::MatchDriver& driver, View::TableView& table);
        void Deactivate(View::TableView& table, int pressedButton = -1);
        void RefreshDimming(Game::MatchDriver& driver, View::TableView& table);
        void PlacePickers(Game::MatchDriver& driver, View::TableView& table);
        bool IsSelectable(const Tile& tile) const;
        //! 左右キーで、打てる牌だけを順に選ぶ
        void MoveKeyHover(const std::vector<Tile>& hand);
        void Submit(Game::MatchDriver& driver, View::TableView& table, const Action& action, int pressedButton = -1);
        void LayoutButtons();
        void StyleButton(int index, const Action& action);
        void ShowNote(const std::string& text, const hlslpp::float4& color, const hlslpp::float2& center, float seconds);
        void HideNote();

        //! 今の手の待ち（テンパイでなければ空）。hoverTile が有効なら、それを切った後の待ち
        WaitView ComputeWaits(const Game::MatchDriver& driver, const Tile* discard) const;
        void     ShowWaits(const WaitView& view);
        void     UpdateWaits(const Game::MatchDriver& driver, const View::TableView& table, int hoverIndex);

        Tsukino::ECS::Scene*                          m_scene = nullptr;
        Tsukino::ECS::Entity                          m_camera{entt::null};
        const View::SoundBank*                        m_sounds = nullptr;
        std::array<Tsukino::ECS::Entity, kMaxPickers> m_pickers{};
        std::array<Soft, kMaxPickers>                 m_marks{};    // 打つとテンパイになる牌の星
        std::array<SoftButton, kMaxButtons>           m_buttons{};
        std::array<Tsukino::ECS::Entity, kMaxButtons> m_buttonSparkles{};    // 和了のボタンのきらきら（node）
        std::vector<Action>                           m_buttonActions;    // ボタンの順。Riichi はリーチの切り替え
        std::vector<Action>                           m_discards;
        std::vector<Action>                           m_riichiDiscards;
        std::vector<Tile>                             m_dimmed;
        std::vector<std::uint8_t>                     m_tenpaiDiscards;    // 打つとテンパイになる牌の id
        bool                                          m_active     = false;
        bool                                          m_selfTurn   = false;
        bool                                          m_riichiMode = false;
        int                                           m_lastHover  = -1;
        bool                                          m_autoPlay   = false;
        int                                           m_autoFrames = 0;
        Action                                        m_autoAction{};
        int                                           m_autoHover  = -1;
        bool                                          m_keysEnabled = true;
        int                                           m_keyHover    = -1;    // 左右キーで選んでいる牌
        int                                           m_mouseHover  = -1;

        //! 助言を出す／片づける
        void ShowAdvice(const Game::MatchDriver& driver);
        void ClearAdvice();
        Soft MakeRiskyMark(const hlslpp::float2& center, Tsukino::ECS::Entity parent, int sortOrder);

        // 助言（そうだん）
        int                                     m_assist = 0;
        std::string                             m_adviserId;
        std::function<void(const std::string&)> m_say;
        SoftButton                              m_askButton;
        Soft                                    m_adviceMark;    // すすめる牌の上の肉球
        Soft                                    m_buttonMark;    // すすめるボタンのかどの肉球
        std::array<hlslpp::float2, kMaxButtons> m_buttonCorner{};    // ボタンの左上のかど
        std::array<Soft, kMaxPickers>           m_safeMarks{};     // 当たらない牌のハート
        std::array<Soft, kMaxPickers>           m_riskyMarks{};    // あぶないかもしれない牌の「！」
        Soft                                    m_legend;          // 印の説明の札
        bool                                    m_showSafety = false;
        std::array<AI::TileSafety, kTileTypeCount> m_safety{};     // 種類ごとの危なさ（印を出す間だけ使う）
        std::optional<AI::Advice>               m_advice;
        bool                                    m_adviceShown = false;
        int                                     m_adviceTurn  = 0;

        //! 便利ボタンの1フレーム分。行動を出したら true
        bool HelpStep(Game::MatchDriver& driver, View::TableView& table);
        Game::AutoHelp      m_help;
        std::vector<Action> m_legal;             // いま選べる行動
        int                 m_helpFrames = 0;    // 便利ボタンの行動を出すまでに待ったフレーム

        //! おまかせの1フレーム分。行動を出したら true
        bool AutoStep(Game::MatchDriver& driver, View::TableView& table);

        // 小さな札（あなたの番・鳴けるよ）
        Soft                 m_note;
        Tsukino::ECS::Entity m_noteText{entt::null};

        // 待ちの表示
        Soft                                   m_waitPanel;
        Tsukino::ECS::Entity                   m_waitTitle{entt::null};
        std::array<TileChip, kMaxWaits>        m_waitChips{};
        std::array<Tsukino::ECS::Entity, kMaxWaits> m_waitLeft{};
        WaitView                               m_waitShown;
        WaitView                               m_waitCurrent;    // 切る前（13 枚）の待ち
        std::string                            m_waitKey;
        int                                    m_waitRound = -1;    // 待ちを数えた局
        float                                  m_waitRight = 0.0f;    // 待ちの表示の右端。ボタンはここより左へ並べない
        int                                    m_buttonRows = 0;
        bool                                   m_waitVisible = false;
    };
}    // namespace Mahjong::UI
