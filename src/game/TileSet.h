#pragma once
#include <vector>
#include <string>
#include <raylib.h>

class TileSet
{
public:
    bool loadFromDir(const std::string &dirPath, int expectedSize = 0);
    Texture2D textureForId(unsigned int id) const;
    void unload();
    int count() const { return static_cast<int>(textures_.size()); }

private:
    std::vector<Texture2D> textures_;
    Texture2D placeholder_{};
};
