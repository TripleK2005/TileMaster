#pragma once
#include <string>
#include <raylib.h>

class Renderer
{
public:
    void init();
    void shutdown();
    // Draw full screen background with cover mode
    void drawBackground(int screenW, int screenH);

    void drawTile(Texture2D tex, int x, int y, int size);
    void drawTileWithBackground(Texture2D tex, int x, int y, int size, Color bg);
    void drawText(const std::string &text, int x, int y, int size, Color color);
    void drawTextWithOutline(const std::string &text, int x, int y, int size, Color color, Color outlineColor, int outlineThickness);
    void drawTileWithShadow(Texture2D tex, int x, int y, int size, int shadowOffset);
    void drawTile3D(Texture2D tex, int x, int y, int size, int depth, int shadowOffset);
    void drawRect(int x, int y, int w, int h, Color color);
    void drawRectOutline(int x, int y, int w, int h, int thickness, Color color);
    void drawRoundedRect(int x, int y, int w, int h, float roundness, Color color);
    void drawInnerShadowRect(int x, int y, int w, int h, int shadowSize, Color color);
    void drawVignette(int screenW, int screenH, float intensity);
    void drawPattern(int screenW, int screenH, float opacity);
};
