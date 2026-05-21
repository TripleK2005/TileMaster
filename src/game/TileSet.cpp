#include "TileSet.h"
#include <filesystem>

namespace fs = std::filesystem;

static Texture2D makePlaceholder(Color a, Color b)
{
    Image img = GenImageChecked(128, 128, 16, 16, a, b);
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
    return tex;
}

bool TileSet::loadFromDir(const std::string &dirPath, int expectedSize)
{
    unload();
    placeholder_ = makePlaceholder(RED, RAYWHITE);

    // Load all png textures from directory
    std::vector<fs::path> files;
    if (fs::exists(dirPath) && fs::is_directory(dirPath))
    {
        for (auto &p : fs::directory_iterator(dirPath))
        {
            if (p.is_regular_file())
            {
                auto ext = p.path().extension().string();
                for (auto &c : ext)
                    c = std::tolower(c);
                if (ext == ".png")
                    files.push_back(p.path());
            }
        }
    }
    std::sort(files.begin(), files.end());

    for (auto &f : files)
    {
        Image img = LoadImage(f.string().c_str());
        if (img.data)
        {
            ImageMipmaps(&img);
            Texture2D t = LoadTextureFromImage(img);
            if (t.id != 0)
            {
                GenTextureMipmaps(&t);
                SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
                textures_.push_back(t);
            }
            UnloadImage(img);
        }
    }

    // If none found, keep only placeholder
    if (textures_.empty() && expectedSize > 0)
    {
        // Create a few colored placeholders (unique textures to avoid double-unload)
        const Color colors[] = {RED, BLUE, GREEN, ORANGE, PURPLE, GOLD, PINK, BROWN};
        int numColors = sizeof(colors) / sizeof(colors[0]);
        // Limit to number of unique colors so we don't produce duplicate-looking tiles with different IDs
        int count = (expectedSize < numColors) ? expectedSize : numColors;
        
        for (int i = 0; i < count; ++i)
        {
            Color c1 = colors[i];
            Color c2 = RAYWHITE;
            textures_.push_back(makePlaceholder(c1, c2));
        }
    }

    return !textures_.empty();
}

Texture2D TileSet::textureForId(unsigned int id) const
{
    if (textures_.empty())
        return placeholder_;
    if (id == 0)
        return placeholder_;
    size_t idx = (id - 1) % textures_.size();
    return textures_[idx];
}

void TileSet::unload()
{
    for (auto &t : textures_)
    {
        if (t.id != 0)
            UnloadTexture(t);
    }
    textures_.clear();
    if (placeholder_.id != 0)
    {
        UnloadTexture(placeholder_);
        placeholder_.id = 0;
    }
}
