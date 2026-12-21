//-------------------------------------------------------------
//! @file    SoundBank.hpp
//! @brief   効果音（Tools/gen_sounds.py で作った Assets/Sounds/*.wav）
//-------------------------------------------------------------
#pragma once
#include <Tsukino/Engine/Asset/AssetHandle.hpp>

#include <array>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::View {
    enum class Sfx { TileDraw, TileDiscard, Call, Riichi, Win, RoundDraw, Button, Count };

    class SoundBank {
    public:
        void Load(Tsukino::ECS::Scene& scene);
        void Play(Sfx sfx, float volume = 1.0f) const;
        //! すべての効果音に掛ける音量（設定の音量。0〜1）
        static void  SetMasterVolume(float volume);
        static float MasterVolume();

    private:
        Tsukino::ECS::Scene*                                                   m_scene = nullptr;
        std::array<Tsukino::Asset::AssetHandle, static_cast<int>(Sfx::Count)> m_sounds{};
    };
}    // namespace Mahjong::View
