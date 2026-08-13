#pragma once

#include <string>
#include <vector>

class TextureAtlas {
public:
    TextureAtlas() = default;
    ~TextureAtlas();

    TextureAtlas(const TextureAtlas&) = delete;
    TextureAtlas& operator=(const TextureAtlas&) = delete;

    bool load(const std::string& directory, std::string* error = nullptr);
    void shutdown();

    void tileUV(int tile, float& u0, float& v0, float& u1, float& v1) const;

    unsigned int id() const { return m_tex; }
    int tileCols() const { return m_tileCols; }
    int tileRows() const { return m_tileRows; }
    int tileSize() const { return m_tileSize; }

private:
    unsigned int m_tex = 0;
    int m_tileCols = 0;
    int m_tileRows = 0;
    int m_tileSize = 0;
};
