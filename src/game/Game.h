#pragma once
#include <string>
#include <cstdint>
#include "TileSet.h"
#include "core/BoardState.h"
#include "core/AudioManager.h"
#include "AI/BotBrain.h"
#include <vector>
#include <raylib.h>

struct GhostTile
{
    int id;
    float x, y;
    float alpha;
    float lifeTime;
};

struct Particle
{
    float x, y;
    float vx, vy;
    Color color;
    float alpha;
    float lifeTime;
    float size;
};

enum class GameState
{
    MainMenu,
    Playing,
    Won,
    Lost,
    Settings // NEW: settings overlay
};

enum class Language
{
    Vietnamese,
    English
};

class Game
{
public:
    void init(int width, int height, const std::string &title);
    void update();
    void render();
    void shutdown();
    bool shouldClose() const;

private:
    TileSet tiles_;
    BoardState boardState_;
    GameState gameState_{GameState::MainMenu};
    GameState prevState_{GameState::MainMenu}; // State to return to from settings
    Language language_{Language::Vietnamese};

    int tileSize_{68};
    int spacing_{6};
    int offsetX_{100};
    int offsetY_{80};
    int queueBarY_{620};
    int boardWpx_{0};
    int boardHpx_{0};
    bool useWhiteBG_{true};

    // Audio
    AudioManager audio_;

    // Visual Effects
    std::vector<GhostTile> activeGhosts_;
    std::vector<Particle> activeParticles_;

    int hoverIndex_{-1};
    float hoverScale_{1.0f};
    float targetHoverScale_{1.0f};
    int currentDifficultyTriplets_ = 15;
    int currentBaseRadius_ = 10;
    Rectangle gearBtn_{0, 0, 44, 44};
    Rectangle autoPlayBtn_{0, 0, 120, 40};

    // AI Auto Play
    BotBrain botBrain_;
    bool autoPlay_{false};
    double autoPlayTimer_{0.0};


    // Settings slider state
    bool draggingBGM_{false};
    bool draggingSFX_{false};
    bool langDropOpen_{false}; // If dropdown is expanded
    bool gameOverInputLocked_{false};

    // Scoring
    int scoreCurrent_{0};
    int scoreMax_{0};
    double lastMatchTime_{-1000.0};
    bool hasLastMatchTime_{false};
    static constexpr double kComboWindowSec_ = 4.0;
    static constexpr int kBaseMatchScore_ = 5;
    static constexpr int kComboMatchScore_ = 8;

    void startSmartLevel(int triplets, int baseRadius = 10);

    // Helpers
    void computeLayout();
    void spawnExplosion(int queueIndex, int tileId);
    void checkMatches();
    void handleClick();
    void updateHover();
    void renderQueue();
    void renderTile(int id, int x, int y, int w, int h, Color tint);
    void renderGameOver();
    void renderScoreHUD();
    void resetScoreForBoard();

    // Settings
    void updateSettings();
    void renderSettings();

    // Menu
    void updateMenu();
    void renderMenu();

    // Helper: draw a horizontal slider and return new value if dragged
    float drawSlider(float x, float y, float width, float height,
                     float value, bool &dragging);
};
