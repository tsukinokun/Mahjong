//-------------------------------------------------------------
//! @file    SpeechBubble.hpp
//! @brief   キャラクターのセリフの吹き出し（文字の量に合わせて大きさが変わる）
//-------------------------------------------------------------
#pragma once
#include "UI/UiKit.hpp"

#include <cstdint>
#include <string>

namespace Mahjong::UI {
    class SpeechBubble {
    public:
        //! どの端をそろえて伸び縮みするか（しっぽはその端の下に付く）
        enum class Anchor { Left, Right };

        //! edge = そろえる端の x と、吹き出しの中心の y（親の座標）
        void Initialize(Tsukino::ECS::Scene& scene, const hlslpp::float2& edge, Anchor anchor, const hlslpp::float4& color, Tsukino::ECS::Entity parent,
                        int sortOrder, std::uint32_t seed);
        //! 出して、holdSeconds 後に消す（0 以下なら Hide まで出しておく）
        void Show(const std::string& text, float holdSeconds);
        void Hide();
        //! そろえる端の位置を変える（次の Show から）
        void SetEdge(const hlslpp::float2& edge) { m_edge = edge; }
        void SetColor(const hlslpp::float4& color);

        //! 読み終わるまでのおおよその秒数
        static float ReadingSeconds(const std::string& text);

    private:
        Tsukino::ECS::Scene* m_scene  = nullptr;
        hlslpp::float2       m_edge   = hlslpp::float2(0, 0);
        Anchor               m_anchor = Anchor::Left;
        Soft                 m_bubble;
        Tsukino::ECS::Entity m_text{entt::null};
    };
}    // namespace Mahjong::UI
