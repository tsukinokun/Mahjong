include "External/TsukinoEngine/Tools/premake/tsukino.lua"

workspace "Mahjong"
    startproject "Mahjong"
    location ".build"
    tsukino_workspace_defaults()

include "External/TsukinoEngine"

----------------------------------------
-- Debug でも最適化して動かす（最適化なしだと対局中は 20fps ほど、ありで 40fps ほど。Release は 60fps）。
-- 画面まわりのコードを1行ずつ追いたいときは false にしてビルドし直す。
-- ルールと CPU は、いつも最適化なしの Mahjong.Tests のほうで追える
----------------------------------------
local OPTIMIZE_DEBUG = true

local function optimize_debug()
    if not OPTIMIZE_DEBUG then
        return
    end
    filter "configurations:Debug"
        optimize "Speed"
        runtime "Debug"          -- 書かないと premake が Release の CRT を選び、ほかと混ざってしまう
        editandcontinue "Off"
        runtimechecks "Off"      -- /RTC1 は最適化と同時に使えない
    filter {}
end

for _, name in ipairs { "Core", "GraphicsCommon", "Engine", "Renderer", "Physics", "Audio", "BuiltIn", "EngineIntegration" } do
    project("Tsukino." .. name)
    optimize_debug()
end

project "Mahjong"
    kind "WindowedApp"
    language "C++"
    cppdialect "C++20"
    location ".build/Mahjong"

    -- exe・ウィンドウ・タスクバーのアイコン（Tools/gen_icon.py で作る）
    tsukino_icon("image/Icon.ico")

    targetdir ("bin/%{cfg.buildcfg}")
    objdir ("bin-int/%{cfg.buildcfg}/Mahjong")

    files { "src/**.cpp", "src/**.hpp" }
    includedirs { "src" }

    filter "action:vs*"
        buildoptions { "/permissive-" }
    filter {}

    optimize_debug()
    tsukino_link()             -- エンジンのinclude・lib・NuGet
    tsukino_release_payload()  -- 組み込みアセット・ツール・ライセンス条文

    -- Release は exe のあるフォルダを基準に素材を読むので、ゲームの素材もそこへ置く
    -- （ビルド後の手順は exe が変わらないと動かないため、素材だけ変えたときも写るようビルド前に行う）
    filter "configurations:Release"
        prebuildcommands { "{COPYDIR} %{wks.location}/../Assets %{cfg.targetdir}/Assets" }
    filter {}

----------------------------------------
-- ルール層の単体テスト。bin/<構成>/Mahjong.Tests.exe を実行し、終了コード 0 なら全部成功
-- ルール層（src/Mahjong）と CPU（src/AI）、キャラクターのセリフ（src/Character）はエンジンに依存しないので、そのファイルだけを一緒にコンパイルする
----------------------------------------
project "Mahjong.Tests"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++20"
    location ".build/Mahjong.Tests"

    targetdir ("bin/%{cfg.buildcfg}")
    objdir ("bin-int/%{cfg.buildcfg}/Mahjong.Tests")

    files { "tests/**.cpp", "src/Mahjong/**.cpp", "src/Mahjong/**.hpp", "src/AI/**.cpp", "src/AI/**.hpp",
            "src/Character/**.cpp", "src/Character/**.hpp", "src/Game/Settings.cpp", "src/Game/Friendship.cpp",
            "src/Game/Furniture.cpp", "src/Game/Clubhouse.cpp", "src/Game/Souvenir.cpp",
            "src/Game/Records.cpp", "src/Game/Achievements.cpp", "src/Game/Arrivals.cpp",
            "src/Game/Challenge.cpp", "src/Game/MatchDriver.cpp", "src/Game/HumanChoices.cpp", "src/Game/AutoHelp.cpp", "src/Game/Kifu.cpp", "src/Game/Review.cpp", "src/Game/Quiz.cpp", "src/Game/SaveFile.cpp",
            "src/View/TableLayout.cpp", "src/View/TableLayout.hpp" }
    includedirs { "src" }

    filter "action:vs*"
        buildoptions { "/permissive-" }
    filter {}

    tsukino_link()
