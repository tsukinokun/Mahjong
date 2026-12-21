//-------------------------------------------------------------
//! @file    SoundBank.cpp
//! @brief   効果音の読み込みと再生
//-------------------------------------------------------------
#include "View/SoundBank.hpp"

#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

namespace Mahjong::View {
    void SoundBank::Load(Tsukino::ECS::Scene& scene) {
        static constexpr const char* kPaths[] = {
            "Assets/Sounds/TileDraw.wav", "Assets/Sounds/TileDiscard.wav", "Assets/Sounds/Call.wav",   "Assets/Sounds/Riichi.wav",
            "Assets/Sounds/Win.wav",      "Assets/Sounds/RoundDraw.wav",   "Assets/Sounds/Button.wav",
        };
        m_scene = &scene;
        for(int i = 0; i < static_cast<int>(Sfx::Count); ++i) {
            m_sounds[i] = Tsukino::EngineIntegration::LoadAsset(scene, kPaths[i]);
        }
    }

    namespace {
        float g_masterVolume = 0.8f;
    }

    void SoundBank::Play(Sfx sfx, float volume) const {
        const auto& handle = m_sounds[static_cast<int>(sfx)];
        if(m_scene != nullptr && handle.IsValid() && g_masterVolume > 0.0f) {
            Tsukino::EngineIntegration::PlayAudio(*m_scene, handle, volume * g_masterVolume);
        }
    }

    void  SoundBank::SetMasterVolume(float volume) { g_masterVolume = volume < 0.0f ? 0.0f : volume > 1.0f ? 1.0f : volume; }
    float SoundBank::MasterVolume() { return g_masterVolume; }
}    // namespace Mahjong::View
