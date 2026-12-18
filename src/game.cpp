#include "game.h"

#include <algorithm>

#include "sceneMain.h"
#include "sceneResult.h"
#include "play_scene.h"

Game::Game() {
    InitWindow(kScreenWidth, kScreenHeight, "Touhou - The Embodiment of Scarlet Devil");

    // 关闭默认的 Esc 退出，Esc 由各个场景自行处理
    SetExitKey(KEY_NULL);

    // 不调用 SetTargetFPS：帧率不设上限

    titleBackground_ = LoadTexture("res/title.png");
    levelBackground_ = LoadTexture("res/level bkgd.png");
    playerSheet_ = LoadTexture("res/character_and_spell.png");
    enemySheet_ = LoadTexture("res/enemies.png");
    SetTextureFilter(enemySheet_, TEXTURE_FILTER_BILINEAR);
    uiFont_ = LoadFontEx("res/ui.ttf", 48, nullptr, 0);
    SetTextureFilter(uiFont_.texture, TEXTURE_FILTER_BILINEAR);

    // 所有场景先画到固定 960x720 的画布上，再按窗口大小缩放显示，
    // 这样全屏切换时坐标和布局都不需要改
    canvas_ = LoadRenderTexture(kScreenWidth, kScreenHeight);
    SetTextureFilter(canvas_.texture, TEXTURE_FILTER_BILINEAR);

    scene_ = std::make_unique<TitleScene>(*this);
}

Game::~Game() {
    scene_.reset();
    nextScene_.reset();

    UnloadRenderTexture(canvas_);
    UnloadFont(uiFont_);
    UnloadTexture(enemySheet_);
    UnloadTexture(playerSheet_);
    UnloadTexture(levelBackground_);
    UnloadTexture(titleBackground_);

    CloseWindow();
}

void Game::Run() {
    while (!exitRequested_ && !WindowShouldClose()) {
        if (IsKeyPressed(KEY_F11)) {
            ToggleFullscreen();

            // 丢弃这个按键，避免标题画面把 F11 当成“任意键”
            while (GetKeyPressed() != 0) {
            }
        }

        scene_->Update();

        if (nextScene_) {
            scene_ = std::move(nextScene_);

            // 丢弃切换瞬间缓冲的按键，避免新场景立刻又被切走
            while (GetKeyPressed() != 0) {
            }
        }

        BeginTextureMode(canvas_);
        ClearBackground(BLACK);
        scene_->Draw();
        EndTextureMode();

        BeginDrawing();
        ClearBackground(BLACK);

        // 按实际渲染分辨率缩放并居中（保持 4:3，两侧/上下留黑边）
        const float renderWidth = static_cast<float>(GetRenderWidth());
        const float renderHeight = static_cast<float>(GetRenderHeight());
        const float scale = std::min(renderWidth / kScreenWidth, renderHeight / kScreenHeight);
        const float destWidth = kScreenWidth * scale;
        const float destHeight = kScreenHeight * scale;

        const Rectangle source{0.0f, 0.0f, static_cast<float>(canvas_.texture.width),
                               -static_cast<float>(canvas_.texture.height)};
        const Rectangle dest{(renderWidth - destWidth) * 0.5f, (renderHeight - destHeight) * 0.5f,
                             destWidth, destHeight};
        DrawTexturePro(canvas_.texture, source, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);

        EndDrawing();
    }
}

void Game::StartMenu() {
    nextScene_ = std::make_unique<MenuScene>(*this);
}

void Game::BackToTitle() {
    nextScene_ = std::make_unique<TitleScene>(*this);
}

void Game::StartDifficulty() {
    nextScene_ = std::make_unique<DifficultyScene>(*this);
}

void Game::BackToMenu() {
    nextScene_ = std::make_unique<MenuScene>(*this);
}

void Game::StartPlay() {
    nextScene_ = std::make_unique<PlayScene>(*this);
}

void Game::BackToDifficulty() {
    nextScene_ = std::make_unique<DifficultyScene>(*this);
}

void Game::ShowResult(const GameResult& result) {
    lastResult_ = result;
    nextScene_ = std::make_unique<ResultScene>(*this);
}
