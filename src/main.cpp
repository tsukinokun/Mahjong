//-------------------------------------------------------------
//! @file    main.cpp
//! @brief   エントリポイント
//!
//! 引数
//!   --frames=N   N フレームで終了する（人がいなくても起動を確かめるため）
//!   --autoplay   窓を開かず全員 CPU で半荘を打つ（--seed=N --matches=N --players=3|4）
//!   --clicks="x,y@秒;x,y@秒"  決めた時刻に画面を押す（1280×720 の座標。本物のマウスは動かさない）
//!   --select  キャラ選択から始める / --story=N  おはなしから始める（N = キャラの番号×10＋話数）。--auto で自動で進む
//!   --club  もふもふ荘の部屋から始める / --album  アルバムから始める
//!   --kifu  いちばん新しい牌譜のふりかえりから始める
//!   --practice  れんしゅうから始める（--seed=N で「なに切る？」の問題を決める）
//!   --profile  2秒ごとに、1フレームの時間の内訳をログへ書く
//!   --play --auto は仲良し度を残さない（残すなら --keep）
//!   --sanma  保存した設定にかかわらず三人打ちにする（--play / --watch のとき）
//!   --play / --watch  タイトルを飛ばして対局 / 観戦（--seed=N --speed=N。--play --auto で人の席もおまかせ）
//-------------------------------------------------------------
#include "Debug/ClickScript.hpp"
#include "Character/Characters.hpp"
#include "Game/AutoPlay.hpp"
#include "Game/Friendship.hpp"
#include "Game/Settings.hpp"
#include "Scenes/AlbumScene.hpp"
#include "Scenes/ChallengeScene.hpp"
#include "Scenes/ClubScene.hpp"
#include "Scenes/GameScene.hpp"
#include "Scenes/PracticeScene.hpp"
#include "Scenes/ReplayScene.hpp"
#include "Scenes/SelectScene.hpp"
#include "Scenes/StoryScene.hpp"
#include "Scenes/TitleScene.hpp"
#include "UI/Motion.hpp"
#include "View/SoundBank.hpp"

#include <Tsukino/Core/DebugTools/FrameProfiler.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineIntegration.hpp>

#include <Tsukino/Renderer/Renderer.hpp>

#include <SDL3/SDL_main.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <string>
#include <string_view>

namespace {
    using Tsukino::Core::DebugTools::FrameProfiler;

    //! 1フレームの時間の内訳を、2秒ごとにまとめてログへ書く（--profile）
    class ProfileReport {
    public:
        void Add(double updateMs, double renderMs) {
            m_update += updateMs;
            m_render += renderMs;
            m_worst = std::max(m_worst, updateMs + renderMs);
            ++m_frames;
            const double now = FrameProfiler::NowMilliseconds();
            if(m_begin == 0.0) {
                m_begin = now;
            }
            if(now - m_begin < 2000.0) {
                return;
            }
            char text[160];
            std::snprintf(text, sizeof(text), "Profile: %.1f fps, update %.1f ms, render %.1f ms, worst %.0f ms |", m_frames * 1000.0 / (now - m_begin), m_update / m_frames,
                          m_render / m_frames, m_worst);
            std::string line = text;
            for(const auto& timing : FrameProfiler::Get().GetSystemTimings()) {
                if(timing.averageMs >= 0.2) {
                    std::snprintf(text, sizeof(text), " %s %.1f", timing.name, timing.averageMs);
                    line += text;
                }
            }
            Tsukino::Core::Log::Info(line);
            *this   = ProfileReport{};
            m_begin = now;
        }

    private:
        double m_begin = 0.0, m_update = 0.0, m_render = 0.0, m_worst = 0.0;
        int    m_frames = 0;
    };

    //! @brief  "--name=value" の value を数として読む。無ければ fallback
    long long ReadIntArg(int argc, char* argv[], std::string_view name, long long fallback) {
        for(int i = 1; i < argc; ++i) {
            std::string_view arg = argv[i];
            if(arg.size() > name.size() + 1 && arg.substr(0, name.size()) == name && arg[name.size()] == '=') {
                return std::strtoll(argv[i] + name.size() + 1, nullptr, 10);
            }
        }
        return fallback;
    }

    std::string ReadTextArg(int argc, char* argv[], std::string_view name) {
        for(int i = 1; i < argc; ++i) {
            const std::string_view arg = argv[i];
            if(arg.size() > name.size() + 1 && arg.substr(0, name.size()) == name && arg[name.size()] == '=') {
                return std::string(arg.substr(name.size() + 1));
            }
        }
        return {};
    }

    bool HasFlag(int argc, char* argv[], std::string_view name) {
        for(int i = 1; i < argc; ++i) {
            if(name == argv[i]) {
                return true;
            }
        }
        return false;
    }
}    // namespace

int main(int argc, char* argv[]) {
    Tsukino::Core::Log::SetLogFile("Logs/Game.log");

    const long long maxFrames = ReadIntArg(argc, argv, "--frames", 0);

    // 画面なしの自動対戦（全員 CPU）。結果はログへ、終了コード 0 なら問題なし
    if(HasFlag(argc, argv, "--autoplay")) {
        const auto seed    = static_cast<std::uint64_t>(ReadIntArg(argc, argv, "--seed", 1));
        const int  matches = static_cast<int>(ReadIntArg(argc, argv, "--matches", 1));
        const int  players = static_cast<int>(ReadIntArg(argc, argv, "--players", 4));
        return Mahjong::Game::RunAutoPlay(seed, matches, players == 3 ? 3 : 4);
    }

    Tsukino::EngineIntegration::EngineIntegration engine;
    if(!engine.Initialize(1280, 720, "麻雀")) {
        return EXIT_FAILURE;
    }
    Tsukino::EngineIntegration::EngineAPI api(engine.GetContext());
    // キャラも牌もいつも少し動くので、輪郭のギザギザをならす
    Tsukino::Renderer::RenderQualitySettings quality;
    quality.antiAliasing = !HasFlag(argc, argv, "--no-aa");    // --no-aa は見比べるため
    engine.GetContext().renderer->SetQuality(quality);
    // 遊ぶ人の設定（音量・動きの強さ）を先に当てる
    const Mahjong::Game::UserSettings user = Mahjong::Game::LoadSettings();
    Mahjong::View::SoundBank::SetMasterVolume(user.VolumeScale());
    Mahjong::UI::Motion::SetAmount(user.MotionAmount());
    // --play / --watch でタイトルを飛ばす（確かめるため）
    if(HasFlag(argc, argv, "--play") || HasFlag(argc, argv, "--watch")) {
        Mahjong::Scenes::GameSettings settings;
        settings.seed      = static_cast<std::uint64_t>(ReadIntArg(argc, argv, "--seed", static_cast<long long>(std::time(nullptr))));
        settings.speed     = static_cast<float>(ReadIntArg(argc, argv, "--speed", 1));
        settings.humanSeat = HasFlag(argc, argv, "--play") ? 0 : -1;
        settings.autoHuman = HasFlag(argc, argv, "--auto");
        settings.keepBond  = !settings.autoHuman || HasFlag(argc, argv, "--keep");
        settings.cast      = user.cast;
        settings.showTells = user.showTells;
        settings.assist    = std::clamp(static_cast<int>(ReadIntArg(argc, argv, "--assist", user.assist)), 0, 2);    // 助言（0 = なし、1 = きいたら、2 = いつも）
        settings.testTells = HasFlag(argc, argv, "--tells");    // 打牌のたびにくせを出す
        Mahjong::Game::UserSettings format = user;
        format.sanma       = format.sanma || HasFlag(argc, argv, "--sanma");
        format.length      = HasFlag(argc, argv, "--ikkyoku") ? 2 : format.length;
        format.extraWind   = format.extraWind || HasFlag(argc, argv, "--west");
        format.doubleRon   = format.doubleRon || HasFlag(argc, argv, "--double-ron");
        format.special     = std::clamp(static_cast<int>(ReadIntArg(argc, argv, "--special", format.special)), 0, 2);    // 特別ルール（1 = Wドラ、2 = 割れ目）
        settings.rules     = format.Rules();
        if(HasFlag(argc, argv, "--tonpuu")) {    // 東風戦（最終順位まで早く確かめるため）
            settings.rules.roundWindCount = 1;
        }
        // 挑戦状の番号（0〜29）。決まりと相手も、その挑戦のものになる
        const auto  number     = ReadIntArg(argc, argv, "--challenge", -1);
        const auto& challenges = Mahjong::Game::AllChallenges();
        if(settings.humanSeat == Mahjong::Game::kChallengeSeat && number >= 0 && number < static_cast<long long>(challenges.size())) {
            const auto& challenge = challenges[static_cast<std::size_t>(number)];
            settings.challenge    = challenge.id;
            settings.rules        = challenge.Rules();
            settings.cast         = Mahjong::Scenes::ChallengeScene::CastFor(challenge, user.cast[0]);
        }
        api.ChangeScene(std::make_unique<Mahjong::Scenes::GameScene>(settings));
    } else if(const int story = static_cast<int>(ReadIntArg(argc, argv, "--story", -1)); story >= 0) {
        const int character = std::clamp(story / 10, 0, static_cast<int>(Mahjong::Character::AllCharacters().size()) - 1);
        const int episode   = std::clamp(story % 10, 1, Mahjong::Game::kMaxFriendLevel) - 1;
        api.ChangeScene(std::make_unique<Mahjong::Scenes::StoryScene>(character, episode, HasFlag(argc, argv, "--auto")));
    } else if(HasFlag(argc, argv, "--kifu")) {    // いちばん新しい牌譜から始める
        auto kept   = Mahjong::Game::ListKifu();
        auto review = kept.empty() ? std::nullopt : Mahjong::Game::MakeReview(kept.front().kifu);
        if(review) {
            api.ChangeScene(std::make_unique<Mahjong::Scenes::ReplayScene>(std::move(kept.front()), std::move(*review), false));
        } else {
            Tsukino::Core::Log::Warn("main: no kifu to replay");
            api.ChangeScene(std::make_unique<Mahjong::Scenes::TitleScene>());
        }
    } else if(HasFlag(argc, argv, "--practice")) {    // れんしゅうから始める
        api.ChangeScene(std::make_unique<Mahjong::Scenes::PracticeScene>(static_cast<std::uint64_t>(ReadIntArg(argc, argv, "--seed", 0))));
    } else if(HasFlag(argc, argv, "--album")) {    // アルバムから始める
        api.ChangeScene(std::make_unique<Mahjong::Scenes::AlbumScene>());
    } else if(HasFlag(argc, argv, "--challenges")) {    // 挑戦状の掲示板から始める
        api.ChangeScene(std::make_unique<Mahjong::Scenes::ChallengeScene>());
    } else if(HasFlag(argc, argv, "--club")) {    // 部屋の飾り付けから始める
        api.ChangeScene(std::make_unique<Mahjong::Scenes::ClubScene>());
    } else if(HasFlag(argc, argv, "--select")) {    // キャラ選択から始める（--auto で自動で進む）
        api.ChangeScene(std::make_unique<Mahjong::Scenes::SelectScene>(HasFlag(argc, argv, "--auto")));
    } else {
        api.ChangeScene(std::make_unique<Mahjong::Scenes::TitleScene>(HasFlag(argc, argv, "--settings")));
    }

    Mahjong::Debug::ClickScript clicks(ReadTextArg(argc, argv, "--clicks"));
    const bool    profile = HasFlag(argc, argv, "--profile");
    ProfileReport report;
    long long frame = 0;
    auto last = std::chrono::steady_clock::now();
    while(api.ProcessMessages()) {
        auto now = std::chrono::steady_clock::now();
        float dt = std::min(std::chrono::duration<float>(now - last).count(), 1.0f / 15.0f);
        last = now;
        clicks.Update(dt);
        const double updateAt = FrameProfiler::NowMilliseconds();
        api.Update(dt);
        const double renderAt = FrameProfiler::NowMilliseconds();
        api.Render();
        if(profile) {
            report.Add(renderAt - updateAt, FrameProfiler::NowMilliseconds() - renderAt);
        }
        if(maxFrames > 0 && ++frame >= maxFrames) {
            Tsukino::Core::Log::Info("main: reached --frames=" + std::to_string(maxFrames));
            break;
        }
    }
    return 0;
}
