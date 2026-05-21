#include "Game.h"
#include "Input.h"
#include "Renderer.h"
#include "core/LevelGenerator.h"
#include "core/ReverseLevelGenerator.h"
#include "core/Solver.h"
#include "core/Zobrist.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <raylib.h>
#include <vector>

namespace fs = std::filesystem;

static Renderer gRenderer;
static Input gInput;

static std::string resolveTileAssetDir()
{
  const std::vector<fs::path> candidates = {
      fs::path("../assets/tiles"),
      fs::path("assets/tiles")};

  for (const auto &candidate : candidates)
  {
    if (fs::exists(candidate) && fs::is_directory(candidate))
    {
      return candidate.lexically_normal().string();
    }
  }

  return "assets/tiles";
}

static void loadTileAssets(TileSet &tiles)
{
  const std::string tileDir = resolveTileAssetDir();
  tiles.loadFromDir(tileDir, 36);
  printf("Loaded %d tile textures from %s\n", tiles.count(), tileDir.c_str());
}

void Game::init(int width, int height, const std::string &title)
{
  InitWindow(width, height, title.c_str());
  SetTargetFPS(60);
  gRenderer.init();
  audio_.init();
  // Load tile textures from source assets when running in build/, otherwise
  // fall back to the local runtime assets copy.
  loadTileAssets(tiles_);

  // Initial Level Generation
  // We generate a legacy Board first (Phase 1 transitional step)
  Board b = LevelGenerator::generate(10, 8, 3, 12345); // Fixed seed for test

  // Init Zobrist Engine (Phase 2)
  Zobrist::init();

  // Convert to BoardState
  // Scale dimensions by 2 for Half-Step Grid support
  boardState_ = BoardState(b.width() * 2, b.height() * 2, b.layers());
  int count = 0;
  int texCount = tiles_.count();
  for (const auto &t : b.tiles())
  {
    if (t.id != 0)
    {
      TileState ts;
      // Normalize ID
      if (texCount > 0)
      {
        ts.id = 1 + ((t.id - 1) % texCount);
      }
      else
      {
        ts.id = t.id;
      }

      // SCALE COORDS BY 2 to fit new grid system
      ts.x = t.x * 2;
      ts.y = t.y * 2;
      ts.z = t.z;
      ts.visible = true;
      boardState_.tiles.push_back(ts);
      count++;
    }
  }
  boardState_.computeInitialHash();
  printf("Converted %d tiles to BoardState. Initial Hash: %llu\n", count,
         boardState_.zHash);

  resetScoreForBoard();

  computeLayout(); // Re-calc layout
  
  // Load AI
  botBrain_.LoadModel("assets/bot_model.onnx");
}

void Game::update()
{
  GameState prevState = gameState_;

  gInput.update();
  if (IsKeyPressed(KEY_B))
    useWhiteBG_ = !useWhiteBG_;

  if (IsKeyPressed(KEY_S))
  {
    printf("Solving...\n");
    if (gameState_ == GameState::Playing)
    {
      SolverResult res = Solver::isSolvable(boardState_);
      printf("Solved: %s in %.2fms (%d nodes)\n", res.solvable ? "YES" : "NO",
             res.timeMs, res.nodesExplored);
    }
  }

  if (IsKeyPressed(KEY_A))
  {
    printf("Analyzing...\n");
    if (gameState_ == GameState::Playing)
    {
      SolverResult res = Solver::isSolvable(boardState_);
      float difficulty = (res.maxDepth * 1.5f) + (res.deadEnds * 0.1f) +
                         (res.avgBranching * 5.0f);
      const char *rating = "Easy";
      if (difficulty > 150)
        rating = "Medium";
      if (difficulty > 300)
        rating = "Hard";

      printf("--- ANALYSIS ---\n");
      printf("Solvable: %s\n", res.solvable ? "YES" : "NO");
      printf("Time: %.2fms\n", res.timeMs);
      printf("Nodes: %d\n", res.nodesExplored);
      printf("Max Depth: %d\n", res.maxDepth);
      printf("Dead Ends: %d\n", res.deadEnds);
      printf("Avg Branching: %.2f\n", res.avgBranching);
      printf("Difficulty Score: %.2f (%s)\n", difficulty, rating);
      printf("----------------\n");
    }
  }

  if (IsKeyPressed(KEY_G))
  {
    printf("Regenerating Smart Level (Difficulty: %d triplets)...\n",
           currentDifficultyTriplets_);
    startSmartLevel(currentDifficultyTriplets_, currentBaseRadius_);
  }

  if (IsKeyPressed(KEY_R))
  {
    int oldCount = tiles_.count();
    const std::string tileDir = resolveTileAssetDir();
    bool ok = tiles_.loadFromDir(tileDir, 36);
    int newCount = tiles_.count();
    printf("Reload tiles (R) from %s: %d -> %d textures%s\n",
           tileDir.c_str(), oldCount, newCount,
           ok ? "" : " (fallback placeholders)");

    // Rebuild current level so newly loaded textures can immediately appear.
    if (gameState_ == GameState::Playing || gameState_ == GameState::Won ||
        gameState_ == GameState::Lost)
    {
      startSmartLevel(currentDifficultyTriplets_, currentBaseRadius_);
    }
  }

  // Gear button → open Settings overlay during gameplay
  if (gameState_ == GameState::Playing)
  {
    int screenW = GetScreenWidth();
    gearBtn_ = {(float)(screenW - 54), 10.0f, 44.0f, 44.0f};
    bool clicked = gInput.mouseLeftPressed();
    Vector2 m = GetMousePosition();
    if (clicked && CheckCollisionPointRec(m, gearBtn_))
    {
      prevState_ = gameState_;
      gameState_ = GameState::Settings;
      return;
    }

    // Auto Play Button Logic
    autoPlayBtn_ = {(float)(screenW / 2 - 60), 10.0f, 120.0f, 40.0f};
    if (clicked && CheckCollisionPointRec(m, autoPlayBtn_))
    {
      autoPlay_ = !autoPlay_;
    }

    // AI Auto Play Tick
    if (autoPlay_)
    {
      autoPlayTimer_ += GetFrameTime();
      if (autoPlayTimer_ >= 0.8) // approx 1 sec delay per move
      {
        autoPlayTimer_ = 0.0;
        int bestMove = botBrain_.GetBestMove(boardState_);
        if (bestMove >= 0)
        {
          const auto &t = boardState_.tiles[bestMove];
          float zLift = tileSize_ * 0.07f;
          float dx = offsetX_ + t.x * (tileSize_ / 2.0f);
          float dy = offsetY_ + t.y * (tileSize_ / 2.0f) - (t.z * zLift);

          GhostTile ghost;
          ghost.id = t.id; ghost.x = dx + 2; ghost.y = dy + 2;
          ghost.alpha = 0.5f; ghost.lifeTime = 0.3f;
          activeGhosts_.push_back(ghost);
          audio_.playSFX("click");

          int matchedId = boardState_.applyMove(bestMove);
          if (matchedId != -1)
          {
            audio_.playSFX("match");
            
            double now = GetTime();
            int gain = kBaseMatchScore_;
            if (hasLastMatchTime_ && (now - lastMatchTime_) <= kComboWindowSec_)
            {
              gain = kComboMatchScore_;
            }
            scoreCurrent_ += gain;
            if (scoreCurrent_ > scoreMax_)
              scoreCurrent_ = scoreMax_;
            boardState_.score = scoreCurrent_;
            lastMatchTime_ = now;
            hasLastMatchTime_ = true;

            int qSize = boardState_.queue.size();
            spawnExplosion(qSize, matchedId);
            spawnExplosion(qSize + 1, matchedId);
            spawnExplosion(qSize + 2, matchedId);
          }
        }
      }
    }
  }

  // Update visual effects
  if (gameState_ != GameState::MainMenu)
  {
    float dt = GetFrameTime();

    // Update Ghosts
    for (auto it = activeGhosts_.begin(); it != activeGhosts_.end();)
    {
      it->alpha -= dt * 3.3f; // Fade out in ~0.3s
      it->lifeTime -= dt;
      if (it->alpha <= 0.0f || it->lifeTime <= 0.0f)
      {
        it = activeGhosts_.erase(it);
      }
      else
      {
        ++it;
      }
    }

    // Update Particles
    for (auto it = activeParticles_.begin(); it != activeParticles_.end();)
    {
      it->x += it->vx * dt;
      it->y += it->vy * dt;
      it->alpha -= dt * 2.0f; // Fade out in ~0.5s
      it->lifeTime -= dt;
      it->size *= 0.95f; // Shrink slightly over time
      if (it->alpha <= 0.0f || it->lifeTime <= 0.0f)
      {
        it = activeParticles_.erase(it);
      }
      else
      {
        ++it;
      }
    }
  }

  audio_.update();

  if (gameState_ == GameState::MainMenu)
  {
    updateMenu();
  }
  else if (gameState_ == GameState::Settings)
  {
    updateSettings();
  }
  else
  {
    updateHover();
    if (gameState_ == GameState::Playing)
    {
      handleClick();
      // Check Win/Lose
      if (boardState_.isWin())
        gameState_ = GameState::Won;
      else if (boardState_.isLose())
        gameState_ = GameState::Lost;
    }
    
    // Auto Play auto-restart
    if (autoPlay_ && (gameState_ == GameState::Won || gameState_ == GameState::Lost))
    {
        autoPlayTimer_ += GetFrameTime();
        if (autoPlayTimer_ >= 1.5) // Wait 1.5s then restart
        {
            autoPlayTimer_ = 0.0;
            startSmartLevel(currentDifficultyTriplets_, currentBaseRadius_);
            gameState_ = GameState::Playing;
        }
    }
  }

  // One-shot terminal state SFX
  if (gameState_ != prevState)
  {
    if (gameState_ == GameState::Won)
    {
      gameOverInputLocked_ = true;
      audio_.playSFX("win");
    }
    else if (gameState_ == GameState::Lost)
    {
      gameOverInputLocked_ = true;
      audio_.playSFX("lose");
    }
  }
}

void Game::shutdown()
{
  audio_.shutdown();
  gRenderer.shutdown();
  tiles_.unload();
  CloseWindow();
}

bool Game::shouldClose() const { return WindowShouldClose(); }

void Game::computeLayout()
{
  int screenW = GetScreenWidth();
  int screenH = GetScreenHeight();

  // Reset tileSize to default before calculate
  tileSize_ = 68;

  // Board layout
  // With 2x Coordinates, each unit is tileSize_/2
  // Board width in coord units = max_x + 2.
  // Pixel Width = (BoardW_units) * (tileSize_ / 2).

  // Find true bounding box of all tiles
  float minX = 99999.0f;
  float minY = 99999.0f;
  float maxX = -99999.0f;
  float maxY = -99999.0f;

  for (const auto &t : boardState_.tiles)
  {
    // Each tile takes up space from [x, x+2] and [y, y+2] in coord units.
    // Z lift: tileSize * 0.07 per layer (matches render formula, subtle 3D)
    float zLift0 = tileSize_ * 0.07f;
    float tx1 = t.x * (tileSize_ / 2.0f);
    float ty1 = t.y * (tileSize_ / 2.0f) - (t.z * zLift0);

    int padding = 3;
    float tx2 = tx1 + tileSize_ - padding;
    float ty2 = ty1 + tileSize_ - padding;
    tx1 += padding;
    ty1 += padding;

    if (tx1 < minX)
      minX = tx1;
    if (ty1 < minY)
      minY = ty1;
    if (tx2 > maxX)
      maxX = tx2;
    if (ty2 > maxY)
      maxY = ty2;
  }

  float boardPixelW = maxX - minX;
  float boardPixelH = maxY - minY;

  // Queue layout first to reserve space
  queueBarY_ = screenH - tileSize_ - 40;
  int queueTopY = queueBarY_ - 30;

  // Auto-scale down tileSize if board is too big for the screen
  float maxWidth = screenW - 40.0f;
  float maxTotalHeight = queueTopY - 80.0f;

  if (boardPixelW > maxWidth || boardPixelH > maxTotalHeight)
  {
    float scaleX = maxWidth / boardPixelW;
    float scaleY = maxTotalHeight / boardPixelH;
    float scale = (scaleX < scaleY) ? scaleX : scaleY;
    tileSize_ = (int)(tileSize_ * scale);

    // Re-calculate bounds with new tileSize
    minX = 99999.0f;
    minY = 99999.0f;
    maxX = -99999.0f;
    maxY = -99999.0f;
    float zLift1 = tileSize_ * 0.07f;
    for (const auto &t : boardState_.tiles)
    {
      float tx1 = t.x * (tileSize_ / 2.0f);
      float ty1 = t.y * (tileSize_ / 2.0f) - (t.z * zLift1);

      float padding = 2.0f * scale;
      float tx2 = tx1 + tileSize_ - padding;
      float ty2 = ty1 + tileSize_ - padding;
      tx1 += padding;
      ty1 += padding;
      if (tx1 < minX)
        minX = tx1;
      if (ty1 < minY)
        minY = ty1;
      if (tx2 > maxX)
        maxX = tx2;
      if (ty2 > maxY)
        maxY = ty2;
    }
    boardPixelW = maxX - minX;
    boardPixelH = maxY - minY;

    queueBarY_ = screenH - tileSize_ - 40;
    queueTopY = queueBarY_ - 30;
  }

  // Centering offsets
  // We want the bounding box (minX to maxX) to be centered in the screen.
  // Screen Center X = screenW / 2
  // Board Center X = minX + boardPixelW / 2
  // We must shift by: Screen Center X - Board Center X

  // For Y, we center it between top (let's say y=40) and queueTopY
  float availableH = queueTopY - 40;
  float expectedCenterY = 40 + availableH / 2.0f;
  float boardCenterY = minY + boardPixelH / 2.0f;

  offsetX_ = (screenW - boardPixelW) / 2 - minX;
  offsetY_ = expectedCenterY - boardCenterY;

  // Update board vars for debug/other uses
  boardWpx_ = (int)boardPixelW;
  boardHpx_ = (int)boardPixelH;
}

void Game::renderTile(int id, int x, int y, int w, int h, Color tint)
{
  Texture2D tex = tiles_.textureForId(id);

  // 1. Draw Tile Background (Creamy White Card)
  Color bgColor = WHITE;
  if (tint.r != 255)
    bgColor = {150, 150, 150,
               255}; // Distinctly dark background for blocked tiles

  DrawRectangleRounded(Rectangle{(float)x, (float)y, (float)w, (float)h}, 0.15f,
                       8, bgColor);

  // 2. Draw Texture (Centered with padding)
  float pad = (float)w * 0.1f;
  Rectangle src = {0, 0, (float)tex.width, (float)tex.height};
  Rectangle dst = {(float)(x + pad), (float)(y + pad), (float)(w - 2 * pad),
                   (float)(h - 2 * pad)};
  Vector2 origin = {0, 0};
  DrawTexturePro(tex, src, dst, origin, 0.0f, tint);

  // 3. Draw Border (Dark outline instead of drop shadow to prevent visual blurring)
  Color borderColor = {80, 80, 80, 255};
  DrawRectangleRoundedLinesEx(Rectangle{(float)x, (float)y, (float)w, (float)h},
                            0.15f, 8, 3, borderColor);
}

void Game::render()
{
  BeginDrawing();
  ClearBackground(RAYWHITE); // Default background

  // Draw fancy background using Renderer
  int screenW = GetScreenWidth();
  int screenH = GetScreenHeight();

  // Draw sky/gradient if needed, or just white
  if (useWhiteBG_)
  {
    DrawRectangleGradientV(0, 0, screenW, screenH, SKYBLUE,
                           PINK); // Dynamic background
  }
  else
  {
    ClearBackground(DARKGRAY);
  }

  // Home screen uses its own opaque background and does not render gameplay
  // scene behind it.
  if (gameState_ == GameState::MainMenu)
  {
    Color top = {120, 190, 245, 255};
    Color bottom = {236, 122, 196, 255};
    DrawRectangleGradientV(0, 0, screenW, screenH, top, bottom);

    // Soft pattern to give depth without transparency to gameplay content.
    DrawCircleGradient(Vector2{(float)(screenW * 0.18f), (float)(screenH * 0.20f)}, 180,
                       Fade(WHITE, 0.32f), Fade(WHITE, 0.0f));
    DrawCircleGradient(Vector2{(float)(screenW * 0.82f), (float)(screenH * 0.15f)}, 210,
                       Fade(WHITE, 0.24f), Fade(WHITE, 0.0f));
    DrawCircleGradient(Vector2{(float)(screenW * 0.70f), (float)(screenH * 0.78f)}, 220,
                       Fade(WHITE, 0.18f), Fade(WHITE, 0.0f));

    renderMenu();
    EndDrawing();
    return;
  }

  // Draw tiles with correct Mahjong Z-ordering:
  // Render z=0 first, then z=1 on top, etc. Within each Z-layer, sort by Y
  // (ascending) so tiles lower on screen (closer to viewer) draw last.
  // This matches Mahjong convention: higher-layer tiles always cover lower-layer
  // tiles they are placed on, regardless of Y position.
  float zLift = tileSize_ * 0.07f; // subtle proportional lift per layer
  float zScale = (float)tileSize_ / 68.0f;

  for (int z = 0; z < boardState_.layers; ++z)
  {
    for (int i = 0; i < (int)boardState_.tiles.size(); ++i)
    {
      const auto &t = boardState_.tiles[i];
      if (t.z != z || !t.visible)
        continue;

      int dx = offsetX_ + static_cast<int>(t.x * (tileSize_ / 2.0f));
      int dy = offsetY_ + static_cast<int>(t.y * (tileSize_ / 2.0f)) -
               static_cast<int>(t.z * zLift);

      int pad = (int)(2.0f * zScale);
      if (pad < 1)
        pad = 1;

      Color tint = WHITE;
      if (!boardState_.isExposed(i))
        tint = Color{80, 80, 80, 255};

      renderTile(t.id, dx + pad, dy + pad, tileSize_ - pad * 2,
                 tileSize_ - pad * 2, tint);
    }
  }

  // Draw Ghosts
  for (const auto &ghost : activeGhosts_)
  {
    int size = tileSize_ - 4; // Assuming pad=2
    renderTile(ghost.id, (int)ghost.x, (int)ghost.y, size, size, Fade(WHITE, ghost.alpha));
  }

  if (hoverIndex_ != -1)
  {
    const auto &t = boardState_.tiles[hoverIndex_];
    int dx = offsetX_ + static_cast<int>(t.x * (tileSize_ / 2.0f));
    float zLiftH = tileSize_ * 0.07f;
    int dy = offsetY_ + static_cast<int>(t.y * (tileSize_ / 2.0f)) -
             static_cast<int>(t.z * zLiftH);

    float zScaleH = (float)tileSize_ / 68.0f;
    int pad = (int)(2.0f * zScaleH);
    if (pad < 1)
      pad = 1;

    DrawRectangleLinesEx({(float)dx + pad - 2, (float)dy + pad - 2,
                          (float)tileSize_ - pad * 2 + 4,
                          (float)tileSize_ - pad * 2 + 4},
                         3, GOLD);
  }

  renderQueue();
  renderGameOver();

  if (gameState_ == GameState::Settings)
    renderSettings();

  // Draw Particles (over everything else including queue)
  for (const auto &p : activeParticles_)
  {
    DrawCircle(p.x, p.y, p.size, Fade(p.color, p.alpha));
  }

  // Draw gear/settings button during gameplay
  if (gameState_ == GameState::Playing)
  {
    int screenW = GetScreenWidth();
    int gbx = screenW - 54;
    int gby = 10;
    int gbs = 44;
    // Button background
    DrawRectangleRounded({(float)gbx, (float)gby, (float)gbs, (float)gbs},
                         0.3f, 8, {30, 30, 30, 180});
    DrawRectangleRoundedLinesEx({(float)gbx, (float)gby, (float)gbs, (float)gbs},
                              0.3f, 8, 2, {200, 200, 200, 200});
    // Gear symbol (unicode ⚙ doesn't render in raylib default font → use text)
    int fs = 22;
    int tw = MeasureText("#", fs);
    gRenderer.drawText("\xE2\x9A\x99", gbx + (gbs - tw) / 2, gby + (gbs - fs) / 2, fs, WHITE);
    // Fallback: draw a simple gear-like circle with lines
    Vector2 center = {(float)(gbx + gbs / 2), (float)(gby + gbs / 2)};
    DrawCircleV(center, 10.0f, {200, 200, 200, 255});
    DrawCircleV(center, 6.0f, {30, 30, 30, 180});
    // Teeth
    for (int i = 0; i < 8; i++)
    {
      float angle = (i * 45.0f) * DEG2RAD;
      float tx = center.x + cosf(angle) * 12.0f;
      float ty = center.y + sinf(angle) * 12.0f;
      DrawCircleV({tx, ty}, 3.5f, {200, 200, 200, 255});
    }

    // Draw Auto Play Button
    int abx = screenW / 2 - 60;
    int aby = 10;
    Color btnColor = autoPlay_ ? ORANGE : Color{30, 30, 30, 180};
    DrawRectangleRounded({(float)abx, (float)aby, 120.0f, 40.0f}, 0.3f, 8, btnColor);
    DrawRectangleRoundedLinesEx({(float)abx, (float)aby, 120.0f, 40.0f}, 0.3f, 8, 2, WHITE);
    gRenderer.drawText(autoPlay_ ? "AUTO: ON" : "AUTO: OFF", abx + 15, aby + 10, 20, WHITE);
  }

  renderScoreHUD();

  EndDrawing();
}

void Game::checkMatches()
{
  // Logic is already inside BoardState::applyMove
}

void Game::spawnExplosion(int queueIndex, int tileId)
{
  int screenW = GetScreenWidth();
  int queueSlotSize = tileSize_;
  int spacing = 10;
  int totalWidth = boardState_.queueCapacity * (queueSlotSize + spacing) - spacing;
  int startX = (screenW - totalWidth) / 2;
  int startY = queueBarY_;

  // Calculate center of the slot
  float cx = startX + queueIndex * (queueSlotSize + spacing) + queueSlotSize / 2.0f;
  float cy = startY + queueSlotSize / 2.0f;

  // Get color hint from tile (we'll just use some nice bright colors for now)
  Color colors[] = {GOLD, ORANGE, YELLOW, SKYBLUE, PINK, LIGHTGRAY};
  Color baseColor = colors[tileId % 6];

  // Spawn 15-20 particles per tile
  int numParticles = GetRandomValue(15, 20);
  for (int i = 0; i < numParticles; ++i)
  {
    Particle p;
    p.x = cx;
    p.y = cy;

    // Random circular velocity
    float angle = GetRandomValue(0, 360) * DEG2RAD;
    float speed = GetRandomValue(50, 250);
    p.vx = cosf(angle) * speed;
    p.vy = sinf(angle) * speed;

    p.color = baseColor;
    p.alpha = 1.0f;
    p.lifeTime = GetRandomValue(30, 60) / 100.0f; // 0.3s to 0.6s
    p.size = GetRandomValue(3, 8);

    activeParticles_.push_back(p);
  }
}

void Game::handleClick()
{
  if (!gInput.mouseLeftPressed())
    return;
  if (gameState_ != GameState::Playing)
    return;

  if (hoverIndex_ != -1)
  {
    // Create Ghost Tile Effect before applying move
    const auto &t = boardState_.tiles[hoverIndex_];

    // Calculate screen coordinates
    float zLift = tileSize_ * 0.07f;
    float dx = offsetX_ + t.x * (tileSize_ / 2.0f);
    float dy = offsetY_ + t.y * (tileSize_ / 2.0f) - (t.z * zLift);

    float zScale = (float)tileSize_ / 68.0f;
    int pad = (int)(2.0f * zScale);
    if (pad < 1)
      pad = 1;

    GhostTile ghost;
    ghost.id = t.id;
    ghost.x = dx + pad;
    ghost.y = dy + pad;
    ghost.alpha = 0.5f;
    ghost.lifeTime = 0.3f;
    activeGhosts_.push_back(ghost);
    audio_.playSFX("click"); // SFX: tile click

    // Apply move
    int matchedId = boardState_.applyMove(hoverIndex_);

    // If a match happened
    if (matchedId != -1)
    {
      audio_.playSFX("match"); // SFX: match success

      double now = GetTime();
      int gain = kBaseMatchScore_;
      if (hasLastMatchTime_ && (now - lastMatchTime_) <= kComboWindowSec_)
      {
        gain = kComboMatchScore_;
      }
      scoreCurrent_ += gain;
      if (scoreCurrent_ > scoreMax_)
        scoreCurrent_ = scoreMax_;
      boardState_.score = scoreCurrent_;
      lastMatchTime_ = now;
      hasLastMatchTime_ = true;

      int qSize = boardState_.queue.size();
      spawnExplosion(qSize, matchedId);
      spawnExplosion(qSize + 1, matchedId);
      spawnExplosion(qSize + 2, matchedId);
    }

    // Check Win/Lose
    if (boardState_.isWin())
      gameState_ = GameState::Won;
    else if (boardState_.isLose())
      gameState_ = GameState::Lost;
  }
}

void Game::updateHover()
{
  hoverIndex_ = -1;
  if (gameState_ != GameState::Playing)
    return;

  Vector2 m = GetMousePosition();

  // Find top-most tile under mouse
  // Iterate all visible tiles and track the one with the highest depthScore
  int bestIdx = -1;
  float maxDepthScore = -99999.0f;

  for (int i = 0; i < (int)boardState_.tiles.size(); ++i)
  {
    const auto &t = boardState_.tiles[i];
    if (!t.visible)
      continue;

    // Exact pixel rect
    int dx = offsetX_ + static_cast<int>(t.x * (tileSize_ / 2.0f));
    float zLift = tileSize_ * 0.07f;
    int dy = offsetY_ + static_cast<int>(t.y * (tileSize_ / 2.0f)) -
             static_cast<int>(t.z * zLift);

    float zScale = (float)tileSize_ / 68.0f;
    int pad = (int)(2.0f * zScale);
    if (pad < 1)
      pad = 1;

    Rectangle r = {(float)dx + pad, (float)dy + pad, (float)tileSize_ - pad * 2,
                   (float)tileSize_ - pad * 2};

    if (CheckCollisionPointRec(m, r))
    {
      // Calculate the identical depth score used in rendering
      float depthScore = (float)t.y * 100.0f + (float)t.z * 10.0f + (float)t.x;
      if (depthScore >= maxDepthScore)
      {
        maxDepthScore = depthScore;
        bestIdx = i;
      }
    }
  }

  if (bestIdx != -1)
  {
    // Verify it is exposed (clickable)
    if (boardState_.isExposed(bestIdx))
    {
      hoverIndex_ = bestIdx;
    }
  }
}

void Game::renderQueue()
{
  int screenW = GetScreenWidth();
  int queueSlotSize = tileSize_; // Use same size as board tiles
  int spacing = 10;
  int totalWidth =
      boardState_.queueCapacity * (queueSlotSize + spacing) - spacing;
  // Recalculate startX/Y to allow centering
  int startX = (screenW - totalWidth) / 2;
  int startY = queueBarY_; // Use calculated Y

  // Draw dock container (tray/khay chứa)
  int containerPadding = 15;
  DrawRectangleRounded(
      {(float)startX - containerPadding, (float)startY - containerPadding,
       (float)totalWidth + containerPadding * 2,
       (float)queueSlotSize + containerPadding * 2},
      0.2f, 10, {100, 80, 60, 200}); // Wood-like color with alpha
  DrawRectangleRoundedLinesEx(
      {(float)startX - containerPadding, (float)startY - containerPadding,
       (float)totalWidth + containerPadding * 2,
       (float)queueSlotSize + containerPadding * 2},
      0.2f, 10, 3, {60, 40, 20, 255}); // Dark wood outline
  int containerX = startX - containerPadding;
  int containerY = queueBarY_ - containerPadding;
  int containerW = totalWidth + 2 * containerPadding;
  int containerH = queueSlotSize + 2 * containerPadding;

  // Draw wooden tray/frosted glass container
  gRenderer.drawRoundedRect(containerX, containerY, containerW, containerH,
                            0.15f, Color{180, 150, 120, 255});
  // Add inner highlight for depth
  gRenderer.drawRoundedRect(containerX + 2, containerY + 2, containerW - 4,
                            containerH - 4, 0.15f, Color{200, 170, 140, 255});
  // Container border
  DrawRectangleRoundedLinesEx(Rectangle{(float)containerX, (float)containerY,
                                      (float)containerW, (float)containerH},
                            0.15f, 12, 3, Color{140, 110, 80, 255});

  // Draw slots with inner shadow (lõm xuống)
  for (int i = 0; i < boardState_.queueCapacity; ++i)
  {
    int x = startX + i * (queueSlotSize + spacing);
    Color slotColor = Color{220, 210, 200, 255}; // Neutral slot color

    // Draw slot with inner shadow for indented look
    gRenderer.drawInnerShadowRect(x, queueBarY_, queueSlotSize, queueSlotSize,
                                  6, slotColor);
    gRenderer.drawRectOutline(x, queueBarY_, queueSlotSize, queueSlotSize, 1,
                              Color{160, 150, 140, 255});
  }

  // Draw tiles in queue
  for (size_t i = 0; i < boardState_.queue.size(); ++i)
  {
    int id = boardState_.queue[i];
    Texture2D tex = tiles_.textureForId(id);
    int x = startX + static_cast<int>(i) * (queueSlotSize + spacing);

    // Draw tile with slight shadow to show it's "inside" the slot
    Rectangle src{0, 0, (float)tex.width, (float)tex.height};
    Rectangle dst{(float)(x + 4), (float)(queueBarY_ + 4),
                  (float)(queueSlotSize - 8), (float)(queueSlotSize - 8)};
    Vector2 origin{0, 0};
    DrawTexturePro(tex, src, dst, origin, 0.0f, WHITE);
  }

  // Draw queue count with strong outline for readability
  char buf[32];
  snprintf(buf, sizeof(buf), "Match 3 to Clear - %d/%d",
           static_cast<int>(boardState_.queue.size()),
           boardState_.queueCapacity);
  // Dark chocolate brown với outline trắng đậm
  gRenderer.drawTextWithOutline(buf, startX, queueBarY_ - 30, 18,
                                Color{70, 50, 30, 255}, WHITE, 2);
}

void Game::renderGameOver()
{
  // Only show/handle game-over UI in terminal gameplay states.
  if (gameState_ != GameState::Won && gameState_ != GameState::Lost)
    return;

  int screenW = GetScreenWidth();
  int screenH = GetScreenHeight();

  // Semi-transparent overlay
  gRenderer.drawRect(0, 0, screenW, screenH, Fade(BLACK, 0.55f));

  const char *msg = (gameState_ == GameState::Won)
                        ? ((language_ == Language::Vietnamese) ? "BAN THANG!" : "YOU WIN!")
                        : ((language_ == Language::Vietnamese) ? "THUA ROI" : "GAME OVER");
  Color msgColor = (gameState_ == GameState::Won)
                       ? Color{80, 220, 100, 255}
                       : Color{220, 80, 80, 255};

  int fontSize = 56;
  int msgW = MeasureText(msg, fontSize);
  gRenderer.drawTextWithOutline(msg, (screenW - msgW) / 2, screenH / 2 - 70,
                                fontSize, msgColor, BLACK, 3);

  int btnW = 230, btnH = 54, gap = 16;
  int totalW = btnW * 2 + gap;
  int btnY = screenH / 2 + 14;
  int replayX = (screenW - totalW) / 2;
  int menuX = replayX + btnW + gap;

  Rectangle replayRect = {(float)replayX, (float)btnY, (float)btnW, (float)btnH};
  Rectangle menuRect = {(float)menuX, (float)btnY, (float)btnW, (float)btnH};
  Vector2 m = GetMousePosition();
  Color replayColor = CheckCollisionPointRec(m, replayRect)
                          ? Color{70, 190, 90, 255}
                          : Color{90, 210, 110, 255};
  Color menuColor = CheckCollisionPointRec(m, menuRect)
                        ? Color{210, 90, 60, 255}
                        : Color{230, 110, 70, 255};

  DrawRectangleRounded(replayRect, 0.4f, 10, replayColor);
  DrawRectangleRoundedLinesEx(replayRect, 0.4f, 10, 2, WHITE);
  DrawRectangleRounded(menuRect, 0.4f, 10, menuColor);
  DrawRectangleRoundedLinesEx(menuRect, 0.4f, 10, 2, WHITE);

  const char *replayLabel = (language_ == Language::Vietnamese) ? "CHOI LAI" : "PLAY AGAIN";
  const char *menuLabel = (language_ == Language::Vietnamese) ? "VE TRANG CHU" : "MAIN MENU";
  int lblSize = 20;
  int replayW = MeasureText(replayLabel, lblSize);
  int menuW = MeasureText(menuLabel, lblSize);
  gRenderer.drawText(replayLabel, replayX + (btnW - replayW) / 2,
                     btnY + (btnH - lblSize) / 2, lblSize, WHITE);
  gRenderer.drawText(menuLabel, menuX + (btnW - menuW) / 2,
                     btnY + (btnH - lblSize) / 2, lblSize, WHITE);

  // Prevent the click that caused the final move from instantly pressing a button.
  if (gameOverInputLocked_)
  {
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
      gameOverInputLocked_ = false;
    return;
  }

  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
  {
    if (CheckCollisionPointRec(m, replayRect))
    {
      startSmartLevel(currentDifficultyTriplets_, currentBaseRadius_);
      return;
    }
    if (CheckCollisionPointRec(m, menuRect))
    {
      gameState_ = GameState::MainMenu;
      return;
    }
  }
}

void Game::startSmartLevel(int triplets, int baseRadius)
{
  printf("DEBUG: startSmartLevel called with %d triplets: %llu\n", triplets,
         (uint64_t)GetTime() * 1000000ULL);
  currentDifficultyTriplets_ = triplets;
  currentBaseRadius_ = baseRadius;

  // Board size scales with baseRadius so map doesn't get cut off
  // Each tile = 2 coord units; board must fit (baseRadius+2)*2 each way
  int boardW = (baseRadius + 4) * 2 + 4;
  int boardH = (baseRadius + 4) * 2 + 4;

  // Generate verified solvable level
  boardState_ = ReverseLevelGenerator::generate(boardW, boardH, triplets,
                                                (uint64_t)GetTime() * 1000000ULL,
                                                baseRadius);

  // Init logic
  boardState_.queueCapacity = 8; // User requested 8 slots
  boardState_.queue.clear();

  // Normalize IDs to match available texture count
  int texCount = tiles_.count();
  if (texCount > 0)
  {
    for (auto &t : boardState_.tiles)
    {
      t.id = 1 + ((t.id - 1) % texCount);
    }
  }

  boardState_.computeInitialHash();
  resetScoreForBoard();
  computeLayout(); // Re-calc layout
  gameState_ = GameState::Playing;
}

void Game::resetScoreForBoard()
{
  scoreCurrent_ = 0;
  boardState_.score = 0;
  hasLastMatchTime_ = false;
  lastMatchTime_ = -1000.0;

  int visibleTiles = 0;
  for (const auto &t : boardState_.tiles)
  {
    if (t.visible)
      ++visibleTiles;
  }

  int triplets = visibleTiles / 3;
  if (triplets <= 0)
  {
    scoreMax_ = 0;
    return;
  }

  // Best case: first match gets base points, all following matches are combo.
  scoreMax_ = kBaseMatchScore_ + (triplets - 1) * kComboMatchScore_;
}

void Game::renderScoreHUD()
{
  if (gameState_ == GameState::MainMenu)
    return;

  int boxX = 16;
  int boxY = 14;
  int boxW = 230;
  int boxH = 64;

  DrawRectangleRounded({(float)boxX, (float)boxY, (float)boxW, (float)boxH},
                       0.25f, 10, Color{20, 20, 30, 180});
  DrawRectangleRoundedLinesEx({(float)boxX, (float)boxY, (float)boxW, (float)boxH},
                            0.25f, 10, 2, Color{240, 240, 240, 220});

  const char *label = (language_ == Language::Vietnamese) ? "DIEM" : "SCORE";
  DrawText(label, boxX + 12, boxY + 10, 20, WHITE);

  char scoreBuf[64];
  snprintf(scoreBuf, sizeof(scoreBuf), "%d / %d", scoreCurrent_, scoreMax_);
  DrawText(scoreBuf, boxX + 12, boxY + 36, 20, Color{255, 230, 120, 255});
}

void Game::updateMenu()
{
  if (gameState_ != GameState::MainMenu)
    return;

  int screenW = GetScreenWidth();
  int screenH = GetScreenHeight();

  bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
  Vector2 m = GetMousePosition();

  int btnW = 320;
  int btnH = 60;
  int totalBtnH = 3 * btnH + 2 * 30;
  int startY = (screenH - totalBtnH) / 2 + 50;
  int x = (screenW - btnW) / 2;

  // Easy (19 triplets = 57 tiles) — small compact map
  Rectangle btnEasy = {(float)x, (float)startY, (float)btnW, (float)btnH};
  if (CheckCollisionPointRec(m, btnEasy) && clicked)
  {
    startSmartLevel(19, 6);
    return;
  }

  // Medium (67 triplets = 201 tiles) — medium map
  Rectangle btnMed = {(float)x, (float)startY + 80, (float)btnW, (float)btnH};
  if (CheckCollisionPointRec(m, btnMed) && clicked)
  {
    startSmartLevel(67, 8);
    return;
  }

  // Hard (95 triplets = 285 tiles) — large map
  Rectangle btnHard = {(float)x, (float)startY + 160, (float)btnW, (float)btnH};
  if (CheckCollisionPointRec(m, btnHard) && clicked)
  {
    startSmartLevel(95, 11);
    return;
  }
}

void Game::renderMenu()
{
  int screenW = GetScreenWidth();
  int screenH = GetScreenHeight();

  // Title with outline
  const char *title = "TileMaster AI";
  int titleSize = 60;
  int tw = MeasureText(title, titleSize);
  gRenderer.drawTextWithOutline(title, (screenW - tw) / 2, 100, titleSize,
                                Color{139, 90, 43, 255}, WHITE, 3);

  const char *sub = "Select Difficulty";
  int subSize = 30;
  int sw = MeasureText(sub, subSize);
  gRenderer.drawTextWithOutline(sub, (screenW - sw) / 2, 180, subSize,
                                Color{100, 90, 80, 255}, WHITE, 2);

  int btnW = 320;
  int btnH = 60;
  // Calculate total height to center properly: Title (60) + space (20) + Sub
  // (30) + space (40) + 3*Btn(60) + 2*Space(20) = ~350 But we just want to
  // center the group. Center of buttons:
  int totalBtnH = 3 * btnH + 2 * 30;
  int startY =
      (screenH - totalBtnH) / 2 + 50; // Shift down a bit to clear title
  int x = (screenW - btnW) / 2;
  Vector2 m = GetMousePosition();

  auto drawBtn = [&](const char *text, int y, Color baseColor)
  {
    Rectangle r = {(float)x, (float)y, (float)btnW, (float)btnH};
    bool hover = CheckCollisionPointRec(m, r);

    // Shadow
    gRenderer.drawRoundedRect(x + 4, y + 4, btnW, btnH, 0.8f,
                              Fade(BLACK, 0.2f));

    // Button Body
    Color c = hover ? Fade(baseColor, 0.8f) : baseColor;
    gRenderer.drawRoundedRect(x, y, btnW, btnH, 0.8f, c);

    // Outline (White inner, or just simple border)
    DrawRectangleRoundedLinesEx(r, 0.8f, 16, 2, WHITE);

    int fs = 24;
    int w = MeasureText(text, fs);
    gRenderer.drawText(text, x + (btnW - w) / 2, y + (btnH - fs) / 2, fs,
                       WHITE);
  };

  // Pastel Colors
  drawBtn("EASY  (57 tiles)", startY, Color{100, 200, 120, 255});
  drawBtn("MEDIUM  (201 tiles)", startY + 80, Color{250, 160, 80, 255});
  drawBtn("HARD  (285 tiles)", startY + 160, Color{220, 90, 90, 255});
}

// ─────────────────────────────────────────────────────────────────────────────
//  Settings: drawSlider helper
// ─────────────────────────────────────────────────────────────────────────────
float Game::drawSlider(float sx, float sy, float sw, float sh,
                       float value, bool &dragging)
{
  // Track BG
  DrawRectangleRounded({sx, sy, sw, sh}, 1.0f, 8, Color{200, 200, 200, 255});

  // Filled portion (blue-ish)
  float filled = value * sw;
  if (filled > 2.f)
  {
    DrawRectangleRounded({sx, sy, filled, sh}, 1.0f, 8, Color{80, 160, 230, 255});
  }

  // Handle
  float hx = sx + filled - sh * 0.5f;
  DrawCircle((int)(hx + sh * 0.5f), (int)(sy + sh * 0.5f), sh * 0.7f,
             Fade(WHITE, 0.95f));
  DrawCircleLines((int)(hx + sh * 0.5f), (int)(sy + sh * 0.5f), sh * 0.7f,
                  Color{160, 160, 160, 255});

  // --- Interaction ---
  Vector2 m = GetMousePosition();
  Rectangle track = {sx - 4, sy - 6, sw + 8, sh + 12};

  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
      CheckCollisionPointRec(m, track))
  {
    dragging = true;
  }
  if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
  {
    dragging = false;
  }
  if (dragging)
  {
    value = (m.x - sx) / sw;
    if (value < 0.f)
      value = 0.f;
    if (value > 1.f)
      value = 1.f;
  }
  return value;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Settings: update (input)
// ─────────────────────────────────────────────────────────────────────────────
void Game::updateSettings()
{
  int screenW = GetScreenWidth();
  int screenH = GetScreenHeight();

  int panelW = 400;
  int panelH = 390;
  int panelX = (screenW - panelW) / 2;
  int panelY = (screenH - panelH) / 2 - 20;

  // Slider positions
  float sliderX = panelX + 70.f;
  float sliderW = panelW - 130.f;
  float sh = 14.f;
  float bgmY = panelY + 115.f;
  float sfxY = panelY + 175.f;

  // Update BGM slider
  float newBGM = drawSlider(sliderX, bgmY, sliderW, sh, audio_.bgmVolume, draggingBGM_);
  if (newBGM != audio_.bgmVolume)
  {
    audio_.bgmVolume = newBGM;
    audio_.applyBGMVolume();
  }

  // Update SFX slider
  float newSFX = drawSlider(sliderX, sfxY, sliderW, sh, audio_.sfxVolume, draggingSFX_);
  if (newSFX != audio_.sfxVolume)
  {
    audio_.sfxVolume = newSFX;
    audio_.applySFXVolume();
  }

  Vector2 m = GetMousePosition();
  bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

  // 1. ESC → close settings
  if (IsKeyPressed(KEY_ESCAPE))
  {
    gameState_ = prevState_;
    langDropOpen_ = false;
    return;
  }

  // 2. [X] close button — checked first so it always wins
  Rectangle closeBtn = {(float)(panelX + panelW - 36), (float)(panelY + 8), 28, 28};
  if (clicked && CheckCollisionPointRec(m, closeBtn))
  {
    gameState_ = prevState_;
    langDropOpen_ = false;
    return;
  }

  // 3. Language dropdown — MUST be checked before buttons to avoid overlap
  //    ddY matches renderSettings (panelY + 240)
  int ddX = panelX + 60;
  int ddY = panelY + 240; // ← fixed: was 235
  int ddW = panelW - 120;

  // If dropdown is open check the options first (shown ABOVE the header)
  if (langDropOpen_)
  {
    Rectangle vnRect = {(float)ddX, (float)(ddY - 76), (float)ddW, 38.f};
    if (clicked && CheckCollisionPointRec(m, vnRect))
    {
      language_ = Language::Vietnamese;
      langDropOpen_ = false;
      return;
    }
    Rectangle enRect = {(float)ddX, (float)(ddY - 38), (float)ddW, 38.f};
    if (clicked && CheckCollisionPointRec(m, enRect))
    {
      language_ = Language::English;
      langDropOpen_ = false;
      return;
    }
  }

  // Toggle dropdown header
  Rectangle ddHeader = {(float)ddX, (float)ddY, (float)ddW, 38.f};
  if (clicked && CheckCollisionPointRec(m, ddHeader))
  {
    langDropOpen_ = !langDropOpen_;
    return; // don't fall through to buttons
  }

  // When dropdown is open, consume click to prevent click-through to buttons.
  // This avoids accidental "Main Menu" activation because dropdown options
  // visually overlap the bottom button row.
  if (clicked && langDropOpen_)
  {
    Rectangle ddAll = {(float)ddX, (float)(ddY - 76), (float)ddW, 38.f + 76.f};
    if (!CheckCollisionPointRec(m, ddAll))
    {
      langDropOpen_ = false;
    }
    return;
  }

  // 4. Buttons (only reached if dropdown did NOT consume the click)
  int btnW = 160, btnH = 50;
  int btnGap = 16;
  int resumeX = panelX + (panelW / 2) - btnW - btnGap / 2;
  int menuBtnX = panelX + (panelW / 2) + btnGap / 2;
  int btnY = panelY + panelH - 70;

  Rectangle resumeRect = {(float)resumeX, (float)btnY, (float)btnW, (float)btnH};
  if (clicked && CheckCollisionPointRec(m, resumeRect))
  {
    gameState_ = prevState_;
    langDropOpen_ = false;
    return;
  }

  Rectangle menuRect = {(float)menuBtnX, (float)btnY, (float)btnW, (float)btnH};
  if (clicked && CheckCollisionPointRec(m, menuRect))
  {
    gameState_ = GameState::MainMenu;
    langDropOpen_ = false;
    return;
  }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Settings: render (draw)
// ─────────────────────────────────────────────────────────────────────────────
void Game::renderSettings()
{
  int screenW = GetScreenWidth();
  int screenH = GetScreenHeight();

  // Semi-transparent overlay
  DrawRectangle(0, 0, screenW, screenH, Fade(BLACK, 0.45f));

  // Panel
  int panelW = 400, panelH = 390;
  int panelX = (screenW - panelW) / 2;
  int panelY = (screenH - panelH) / 2 - 20;

  // Shadow
  DrawRectangleRounded({(float)(panelX + 4), (float)(panelY + 6),
                        (float)panelW, (float)panelH},
                       0.15f, 12,
                       Fade(BLACK, 0.35f));
  // Body
  DrawRectangleRounded({(float)panelX, (float)panelY,
                        (float)panelW, (float)panelH},
                       0.15f, 12,
                       Color{245, 245, 250, 255});
  DrawRectangleRoundedLinesEx({(float)panelX, (float)panelY,
                             (float)panelW, (float)panelH},
                            0.15f, 12, 2,
                            Color{210, 210, 215, 255});

  // [X] Close button
  int cx = panelX + panelW - 28, cy = panelY + 14;
  DrawRectangleRounded({(float)(panelX + panelW - 36), (float)(panelY + 8), 28, 28},
                       0.5f, 8, Color{220, 80, 80, 255});
  DrawText("X", cx, cy, 16, WHITE);

  // Title
  const char *title = (language_ == Language::Vietnamese) ? "CAI DAT" : "SETTINGS";
  int titleFS = 26;
  int titleW = MeasureText(title, titleFS);
  DrawText(title, panelX + (panelW - titleW) / 2, panelY + 16, titleFS,
           Color{50, 50, 80, 255});

  // Separator
  DrawLine(panelX + 20, panelY + 52, panelX + panelW - 20, panelY + 52,
           Color{210, 210, 210, 255});

  // ── AUDIO section ─────────────────────────────────────────────────────
  const char *audioLabel = (language_ == Language::Vietnamese) ? "AM THANH" : "AUDIO";
  int aLW = MeasureText(audioLabel, 16);
  DrawText(audioLabel, panelX + (panelW - aLW) / 2, panelY + 60, 16,
           Color{80, 80, 130, 255});

  float sliderX = panelX + 70.f;
  float sliderW = panelW - 130.f;
  float sh = 14.f;
  float bgmY = (float)(panelY + 115);
  float sfxY = (float)(panelY + 175);

  // BGM row
  const char *bgmLbl = (language_ == Language::Vietnamese) ? "Nhac Nen" : "Music";
  DrawText(bgmLbl, panelX + 20, panelY + 93, 15, Color{80, 80, 80, 255});
  // Speaker icon (simple circles)
  DrawCircle(panelX + 38, (int)(bgmY + sh / 2), 7, Color{80, 160, 230, 255});
  DrawCircle(panelX + 38, (int)(bgmY + sh / 2), 4, Color{245, 245, 250, 255});
  // Draw slider (we call it again in render only for visual; interaction is in update)
  bool dummy1 = draggingBGM_, dummy2 = draggingSFX_;
  drawSlider(sliderX, bgmY, sliderW, sh, audio_.bgmVolume, dummy1);
  // Bear icon on right
  DrawCircle((int)(sliderX + sliderW + 22), (int)(bgmY + sh / 2), 12,
             Color{210, 170, 130, 255});
  DrawCircle((int)(sliderX + sliderW + 16), (int)(bgmY + sh / 2 - 9), 5,
             Color{210, 170, 130, 255});
  DrawCircle((int)(sliderX + sliderW + 28), (int)(bgmY + sh / 2 - 9), 5,
             Color{210, 170, 130, 255});

  // SFX row
  const char *sfxLbl = (language_ == Language::Vietnamese) ? "Hieu Ung" : "Effects";
  DrawText(sfxLbl, panelX + 20, panelY + 153, 15, Color{80, 80, 80, 255});
  // Paw icon
  DrawCircle(panelX + 38, (int)(sfxY + sh / 2), 7, Color{230, 160, 80, 255});
  drawSlider(sliderX, sfxY, sliderW, sh, audio_.sfxVolume, dummy2);
  // Bear icon on right
  DrawCircle((int)(sliderX + sliderW + 22), (int)(sfxY + sh / 2), 12,
             Color{210, 170, 130, 255});
  DrawCircle((int)(sliderX + sliderW + 16), (int)(sfxY + sh / 2 - 9), 5,
             Color{210, 170, 130, 255});
  DrawCircle((int)(sliderX + sliderW + 28), (int)(sfxY + sh / 2 - 9), 5,
             Color{210, 170, 130, 255});

  // Separator
  DrawLine(panelX + 20, panelY + 208, panelX + panelW - 20, panelY + 208,
           Color{210, 210, 210, 255});

  // ── LANGUAGE section ──────────────────────────────────────────────────
  const char *langLabel = (language_ == Language::Vietnamese) ? "NGON NGU" : "LANGUAGE";
  int lLW = MeasureText(langLabel, 16);
  DrawText(langLabel, panelX + (panelW - lLW) / 2, panelY + 218, 16,
           Color{80, 80, 130, 255});

  int ddX = panelX + 60;
  int ddY = panelY + 240;
  int ddW = panelW - 120;

  bool isVN = (language_ == Language::Vietnamese);
  const char *curLangStr = isVN ? "Tieng Viet" : "English";

  // Dropdown header
  DrawRectangleRounded({(float)ddX, (float)ddY, (float)ddW, 38.f}, 0.2f, 8,
                       WHITE);
  DrawRectangleRoundedLinesEx({(float)ddX, (float)ddY, (float)ddW, 38.f}, 0.2f, 8, 2,
                            Color{200, 200, 200, 255});
  // Flag placeholder (colored square)
  DrawRectangle(ddX + 10, ddY + 10, 22, 16,
                isVN ? Color{218, 37, 29, 255} : Color{0, 82, 165, 255});
  DrawText(curLangStr, ddX + 40, ddY + 9, 18, Color{40, 40, 40, 255});
  // Arrow
  DrawText("v", ddX + ddW - 22, ddY + 10, 18, Color{100, 100, 100, 255});

  // Dropdown open
  if (langDropOpen_)
  {
    DrawRectangleRounded({(float)ddX, (float)(ddY - 76), (float)ddW, 76.f},
                         0.15f, 8, Color{250, 250, 255, 255});
    DrawRectangleRoundedLinesEx({(float)ddX, (float)(ddY - 76), (float)ddW, 76.f},
                              0.15f, 8, 1, Color{200, 200, 200, 255});
    // VN option
    DrawRectangle(ddX + 10, ddY - 76 + 10, 22, 16, Color{218, 37, 29, 255});
    DrawText("Tieng Viet", ddX + 40, ddY - 76 + 9, 18, Color{40, 40, 40, 255});
    // EN option
    DrawRectangle(ddX + 10, ddY - 38 + 10, 22, 16, Color{0, 82, 165, 255});
    DrawText("English", ddX + 40, ddY - 38 + 9, 18, Color{40, 40, 40, 255});
  }

  // Separator
  DrawLine(panelX + 20, panelY + 300, panelX + panelW - 20, panelY + 300,
           Color{210, 210, 210, 255});

  // ── Buttons ───────────────────────────────────────────────────────────
  int btnW = 160, btnH = 50;
  int btnGap = 16;
  int resumeX = panelX + (panelW / 2) - btnW - btnGap / 2;
  int menuBtnX = panelX + (panelW / 2) + btnGap / 2;
  int btnY = panelY + panelH - 68;

  Vector2 m = GetMousePosition();

  // Resume button (green)
  Color resumeC = CheckCollisionPointRec(m, {(float)resumeX, (float)btnY, (float)btnW, (float)btnH})
                      ? Color{70, 190, 90, 255}
                      : Color{90, 210, 110, 255};
  DrawRectangleRounded({(float)resumeX, (float)btnY, (float)btnW, (float)btnH},
                       0.5f, 10, resumeC);
  DrawRectangleRoundedLinesEx({(float)resumeX, (float)btnY, (float)btnW, (float)btnH},
                            0.5f, 10, 2, WHITE);
  const char *resumeStr = (language_ == Language::Vietnamese) ? "VE TRO CHOI" : "RESUME";
  int rs = 18, rw = MeasureText(resumeStr, rs);
  DrawText(resumeStr, resumeX + (btnW - rw) / 2, btnY + (btnH - rs) / 2, rs, WHITE);

  // Main Menu button (orange-red)
  Color menuC = CheckCollisionPointRec(m, {(float)menuBtnX, (float)btnY, (float)btnW, (float)btnH})
                    ? Color{210, 90, 60, 255}
                    : Color{230, 110, 70, 255};
  DrawRectangleRounded({(float)menuBtnX, (float)btnY, (float)btnW, (float)btnH},
                       0.5f, 10, menuC);
  DrawRectangleRoundedLinesEx({(float)menuBtnX, (float)btnY, (float)btnW, (float)btnH},
                            0.5f, 10, 2, WHITE);
  const char *menuStr = (language_ == Language::Vietnamese) ? "VE TRANG CHU" : "MAIN MENU";
  int ms = 18, mw = MeasureText(menuStr, ms);
  DrawText(menuStr, menuBtnX + (btnW - mw) / 2, btnY + (btnH - ms) / 2, ms, WHITE);
}
