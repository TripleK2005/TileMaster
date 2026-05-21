#include "Renderer.h"

void Renderer::init() {}
void Renderer::shutdown() {}

void Renderer::drawText(const std::string &text, int x, int y, int size, Color color)
{
    DrawText(text.c_str(), x, y, size, color);
}

void Renderer::drawTile(Texture2D tex, int x, int y, int size)
{
    Rectangle src{0, 0, (float)tex.width, (float)tex.height};
    Rectangle dst{(float)x, (float)y, (float)size, (float)size};
    Vector2 origin{0, 0};
    DrawTexturePro(tex, src, dst, origin, 0.0f, WHITE);
}

void Renderer::drawTileWithBackground(Texture2D tex, int x, int y, int size, Color bg)
{
    float roundness = 0.2f;
    DrawRectangleRounded(Rectangle{(float)x, (float)y, (float)size, (float)size}, roundness, 8, bg);
    // inset the texture slightly for margin
    int pad = (int)(size * 0.08f);
    Rectangle src{0, 0, (float)tex.width, (float)tex.height};
    Rectangle dst{(float)(x + pad), (float)(y + pad), (float)(size - 2 * pad), (float)(size - 2 * pad)};
    Vector2 origin{0, 0};
    DrawTexturePro(tex, src, dst, origin, 0.0f, WHITE);
}

void Renderer::drawTileWithShadow(Texture2D tex, int x, int y, int size, int shadowOffset)
{
    // Draw shadow first
    Rectangle src{0, 0, (float)tex.width, (float)tex.height};
    Rectangle shadowDst{(float)(x + shadowOffset), (float)(y + shadowOffset), (float)size, (float)size};
    Vector2 origin{0, 0};
    DrawTexturePro(tex, src, shadowDst, origin, 0.0f, Fade(BLACK, 0.3f));
    // Draw tile
    Rectangle dst{(float)x, (float)y, (float)size, (float)size};
    DrawTexturePro(tex, src, dst, origin, 0.0f, WHITE);
}

void Renderer::drawRect(int x, int y, int w, int h, Color color)
{
    DrawRectangle(x, y, w, h, color);
}

void Renderer::drawRectOutline(int x, int y, int w, int h, int thickness, Color color)
{
    DrawRectangleLines(x, y, w, h, color);
    if (thickness > 1)
    {
        for (int i = 1; i < thickness; ++i)
        {
            DrawRectangleLines(x - i, y - i, w + 2 * i, h + 2 * i, color);
        }
    }
}

void Renderer::drawRoundedRect(int x, int y, int w, int h, float roundness, Color color)
{
    DrawRectangleRounded(Rectangle{(float)x, (float)y, (float)w, (float)h}, roundness, 12, color);
}

void Renderer::drawTextWithOutline(const std::string &text, int x, int y, int size, Color color, Color outlineColor, int outlineThickness)
{
    // Draw outline
    for (int dx = -outlineThickness; dx <= outlineThickness; ++dx)
    {
        for (int dy = -outlineThickness; dy <= outlineThickness; ++dy)
        {
            if (dx != 0 || dy != 0)
            {
                DrawText(text.c_str(), x + dx, y + dy, size, outlineColor);
            }
        }
    }
    // Draw main text
    DrawText(text.c_str(), x, y, size, color);
}

void Renderer::drawBackground(int screenW, int screenH)
{
    // Fallback to procedural gradient if no texture or if specifically using procedural mode
    // Gradient: Soft Sky Blue to Warm Peach (Anime sky style)
    Color topColor = Color{135, 206, 235, 255};    // Sky Blue
    Color bottomColor = Color{255, 182, 193, 255}; // Light Pink
    
    DrawRectangleGradientV(0, 0, screenW, screenH, topColor, bottomColor);
    
    // Add some soft "clouds" (white circles with fade) using random-ish positions relative to screen
    // We can use a deterministic seed or just fixed positions for consistency
    DrawCircleGradient(Vector2{screenW * 0.2f, screenH * 0.2f}, 150, Fade(WHITE, 0.4f), Fade(WHITE, 0.0f));
    DrawCircleGradient(Vector2{screenW * 0.8f, screenH * 0.15f}, 200, Fade(WHITE, 0.3f), Fade(WHITE, 0.0f));
    DrawCircleGradient(Vector2{screenW * 0.5f, screenH * 0.6f}, 180, Fade(WHITE, 0.2f), Fade(WHITE, 0.0f));
}

void Renderer::drawTile3D(Texture2D tex, int x, int y, int size, int depth, int shadowOffset)
{
    // High quality "Mahjong" style block rendering
    
    // 1. Shadow (Drop shadow)
    // Soft, large shadow for depth
    DrawRectangleRounded(Rectangle{(float)x + 4, (float)y + 6, (float)size, (float)size}, 0.2f, 8, Fade(BLACK, 0.25f));
    
    // 2. 3D Body (Side walls)
    // Darker shade of the main tile color (usually white/cream) to simulate thickness
    Color sideColor = Color{200, 195, 185, 255}; 
    // Draw the "thickness" by drawing a slightly larger rounded rect behind, or multiple rects shifted
    // Here we draw the side wall:
    DrawRectangleRounded(Rectangle{(float)x, (float)y + 4, (float)size, (float)size}, 0.2f, 8, sideColor);

    // 3. Main Face
    // Bright cream color
    Color faceColor = Color{250, 248, 245, 255};
    DrawRectangleRounded(Rectangle{(float)x, (float)y, (float)size, (float)size}, 0.2f, 8, faceColor);

    // 4. Border/Highlight on top face
    // Very subtle white inner highlight at top-left
    // And subtle dark outline at bottom-right for bevel effect
    // We can use DrawRectangleRoundedLines for a simple border
    DrawRectangleRoundedLinesEx(Rectangle{(float)x, (float)y, (float)size, (float)size}, 0.2f, 8, 1, Color{220, 215, 210, 255});

    // 5. Texture (Icon)
    // Draw centered with padding
    if (tex.id != 0)
    {
        int pad = (int)(size * 0.15f); // Consistent padding
        Rectangle src{0, 0, (float)tex.width, (float)tex.height};
        Rectangle dst{(float)(x + pad), (float)(y + pad), (float)(size - 2 * pad), (float)(size - 2 * pad)};
        Vector2 origin{0, 0};
        DrawTexturePro(tex, src, dst, origin, 0.0f, WHITE);
    }
}

void Renderer::drawInnerShadowRect(int x, int y, int w, int h, int shadowSize, Color color)
{
    // Draw base rect
    DrawRectangle(x, y, w, h, color);

    // Draw inner shadow (gradients from edges inward)
    for (int i = 0; i < shadowSize; ++i)
    {
        float alpha = (1.0f - (float)i / shadowSize) * 0.3f;
        Color shadowColor = Fade(BLACK, alpha);
        // Top shadow
        DrawRectangle(x + i, y + i, w - 2 * i, 1, shadowColor);
        // Left shadow
        DrawRectangle(x + i, y + i, 1, h - 2 * i, shadowColor);
        // Bottom shadow (lighter)
        DrawRectangle(x + i, y + h - i - 1, w - 2 * i, 1, Fade(shadowColor, 0.5f));
        // Right shadow (lighter)
        DrawRectangle(x + w - i - 1, y + i, 1, h - 2 * i, Fade(shadowColor, 0.5f));
    }
}

void Renderer::drawVignette(int screenW, int screenH, float intensity)
{
    // Radial gradient vignette - mềm mại hơn, tối từ góc vào trong
    float centerX = screenW / 2.0f;
    float centerY = screenH / 2.0f;
    float maxDist = sqrt(centerX * centerX + centerY * centerY);

    // Draw in a grid pattern for radial effect
    int step = 20; // pixel step for performance
    for (int y = 0; y < screenH; y += step)
    {
        for (int x = 0; x < screenW; x += step)
        {
            float dx = x - centerX;
            float dy = y - centerY;
            float dist = sqrt(dx * dx + dy * dy);
            float ratio = dist / maxDist;

            // Smooth falloff - only darken edges significantly
            if (ratio > 0.5f)
            {
                float edgeFactor = (ratio - 0.5f) / 0.5f;                  // 0 to 1
                float alpha = intensity * edgeFactor * edgeFactor * 0.15f; // Max 15% darkness
                Color vignetteColor = Fade(BLACK, alpha);
                DrawRectangle(x, y, step, step, vignetteColor);
            }
        }
    }
}

void Renderer::drawPattern(int screenW, int screenH, float opacity)
{
    // Draw subtle pattern (simple dots/circles)
    int spacing = 40;
    Color patternColor = Fade(Color{200, 190, 180, 255}, opacity);

    for (int y = 0; y < screenH; y += spacing)
    {
        for (int x = 0; x < screenW; x += spacing)
        {
            // Alternate pattern
            if ((x / spacing + y / spacing) % 2 == 0)
            {
                DrawCircle(x, y, 2, patternColor);
            }
        }
    }
}
