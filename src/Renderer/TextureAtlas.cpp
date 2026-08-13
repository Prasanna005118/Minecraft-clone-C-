#include "Renderer/TextureAtlas.h"

#include "World/Blocks.h"
#include <GL/glew.h>
#include <png.h>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

bool loadPngRGBA(const std::string& path, std::vector<unsigned char>& out, int& w, int& h,
                 std::string* error) {
    FILE* fp = std::fopen(path.c_str(), "rb");
    if (fp == nullptr) {
        if (error) {
            *error = "Cannot open PNG: " + path;
        }
        return false;
    }

    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (png == nullptr) {
        std::fclose(fp);
        if (error) {
            *error = "png_create_read_struct failed";
        }
        return false;
    }
    png_infop info = png_create_info_struct(png);
    if (info == nullptr) {
        png_destroy_read_struct(&png, nullptr, nullptr);
        std::fclose(fp);
        if (error) {
            *error = "png_create_info_struct failed";
        }
        return false;
    }

    if (setjmp(png_jmpbuf(png))) {
        png_destroy_read_struct(&png, &info, nullptr);
        std::fclose(fp);
        if (error) {
            *error = "PNG decode error: " + path;
        }
        return false;
    }

    png_init_io(png, fp);
    png_set_palette_to_rgb(png);
    png_set_expand(png);
    png_set_gray_to_rgb(png);
    png_set_strip_16(png);
    png_set_packing(png);
    png_set_filler(png, 0xFF, PNG_FILLER_AFTER);

    png_read_png(png, info, PNG_TRANSFORM_IDENTITY, nullptr);

    w = static_cast<int>(png_get_image_width(png, info));
    h = static_cast<int>(png_get_image_height(png, info));

    png_bytepp rows = png_get_rows(png, info);
    out.resize(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);
    const size_t rowBytes = static_cast<size_t>(w) * 4u;
    for (int y = 0; y < h; ++y) {
        std::memcpy(out.data() + static_cast<size_t>(y) * rowBytes, rows[y], rowBytes);
    }

    png_destroy_read_struct(&png, &info, nullptr);
    std::fclose(fp);
    return true;
}

unsigned int hash2(int x, int y) {
    unsigned int n = static_cast<unsigned int>(x * 374761393u + y * 668265263u);
    n = (n ^ (n >> 13u)) * 1274126177u;
    n = n ^ (n >> 16u);
    return n;
}

// Smooth value noise in [0, 1].
float noise2(float x, float y) {
    int xi = static_cast<int>(std::floor(x));
    int yi = static_cast<int>(std::floor(y));
    float xf = x - static_cast<float>(xi);
    float yf = y - static_cast<float>(yi);
    xf = xf * xf * (3.0f - 2.0f * xf);
    yf = yf * yf * (3.0f - 2.0f * yf);

    float a = static_cast<float>(hash2(xi, yi)) / 4294967295.0f;
    float b = static_cast<float>(hash2(xi + 1, yi)) / 4294967295.0f;
    float c = static_cast<float>(hash2(xi, yi + 1)) / 4294967295.0f;
    float d = static_cast<float>(hash2(xi + 1, yi + 1)) / 4294967295.0f;

    float ab = a + (b - a) * xf;
    float cd = c + (d - c) * xf;
    return ab + (cd - ab) * yf;
}

float fbm(float x, float y, int octaves) {
    float sum = 0.0f;
    float amp = 0.5f;
    float freq = 1.0f;
    float norm = 0.0f;
    for (int i = 0; i < octaves; ++i) {
        sum += amp * noise2(x * freq, y * freq);
        norm += amp;
        amp *= 0.5f;
        freq *= 2.0f;
    }
    return sum / norm;
}

unsigned char clampByte(float v) {
    if (v < 0.0f) {
        return 0;
    }
    if (v > 255.0f) {
        return 255;
    }
    return static_cast<unsigned char>(v);
}

struct TileImage {
    std::vector<unsigned char> pixels;
};

void setPixel(TileImage& img, int w, int x, int y, unsigned char r, unsigned char g,
              unsigned char b, unsigned char a = 255) {
    size_t i = (static_cast<size_t>(y) * w + x) * 4u;
    img.pixels[i] = r;
    img.pixels[i + 1] = g;
    img.pixels[i + 2] = b;
    img.pixels[i + 3] = a;
}

void getPixel(const TileImage& img, int w, int x, int y, unsigned char& r, unsigned char& g,
              unsigned char& b) {
    size_t i = (static_cast<size_t>(y) * w + x) * 4u;
    r = img.pixels[i];
    g = img.pixels[i + 1];
    b = img.pixels[i + 2];
}

} // namespace

TextureAtlas::~TextureAtlas() {
    shutdown();
}

void TextureAtlas::shutdown() {
    if (m_tex != 0) {
        glDeleteTextures(1, &m_tex);
        m_tex = 0;
    }
}

bool TextureAtlas::load(const std::string& directory, std::string* error) {
    const int tileCount = static_cast<int>(Tile::Leaves) + 1;

    std::vector<TileImage> tiles(tileCount);
    const int w = TILE_SIZE;
    const int h = TILE_SIZE;

    std::vector<unsigned char> raw;
    int pw = 0, ph = 0;

    auto loadFile = [&](const char* name) -> bool {
        return loadPngRGBA(directory + "/" + name, raw, pw, ph, error);
    };

    // Load base source textures.
    TileImage dirt;
    TileImage stone;
    TileImage sand;
    TileImage gravel;
    TileImage moss;
    TileImage logSide;
    TileImage logTop;

    if (!loadFile("dirt.png") || pw != w || ph != h) {
        if (error) {
            *error = "TextureAtlas: dirt.png must be 16x16";
        }
        return false;
    }
    dirt.pixels = raw;
    if (!loadFile("cobblestone.png") || pw != w || ph != h) {
        if (error) {
            *error = "TextureAtlas: cobblestone.png must be 16x16";
        }
        return false;
    }
    stone.pixels = raw;
    if (!loadFile("sand.png") || pw != w || ph != h) {
        if (error) {
            *error = "TextureAtlas: sand.png must be 16x16";
        }
        return false;
    }
    sand.pixels = raw;
    if (!loadFile("gravel.png") || pw != w || ph != h) {
        if (error) {
            *error = "TextureAtlas: gravel.png must be 16x16";
        }
        return false;
    }
    gravel.pixels = raw;
    if (!loadFile("moss_block.png") || pw != w || ph != h) {
        if (error) {
            *error = "TextureAtlas: moss_block.png must be 16x16";
        }
        return false;
    }
    moss.pixels = raw;
    if (!loadFile("log_oak_side.png") || pw != w || ph != h) {
        if (error) {
            *error = "TextureAtlas: log_oak_side.png must be 16x16";
        }
        return false;
    }
    logSide.pixels = raw;
    if (!loadFile("log_oak_top.png") || pw != w || ph != h) {
        if (error) {
            *error = "TextureAtlas: log_oak_top.png must be 16x16";
        }
        return false;
    }
    logTop.pixels = raw;

    // Dirt and stone (cobblestone) as-is.
    tiles[static_cast<int>(Tile::Dirt)] = dirt;
    tiles[static_cast<int>(Tile::Stone)] = stone;
    tiles[static_cast<int>(Tile::Sand)] = sand;
    tiles[static_cast<int>(Tile::Gravel)] = gravel;
    tiles[static_cast<int>(Tile::WoodSide)] = logSide;
    tiles[static_cast<int>(Tile::WoodTop)] = logTop;

    // Grass top: the moss block is already a natural green noise texture.
    tiles[static_cast<int>(Tile::GrassTop)] = moss;

    // Grass side: green moss fringe over dirt with a jagged boundary.
    {
        TileImage side = dirt;
        for (int x = 0; x < w; ++x) {
            const int cutoff = 3 + static_cast<int>(hash2(x, 0) % 3u); // 3..5
            for (int y = 0; y < h; ++y) {
                unsigned char mr, mg, mb;
                unsigned char dr, dg, db;
                getPixel(moss, w, x, y, mr, mg, mb);
                getPixel(dirt, w, x, y, dr, dg, db);
                if (y < cutoff) {
                    setPixel(side, w, x, y, mr, mg, mb);
                } else if (y == cutoff) {
                    setPixel(side, w, x, y, (mr + dr) / 2, (mg + dg) / 2, (mb + db) / 2);
                }
            }
        }
        tiles[static_cast<int>(Tile::GrassSide)] = side;
    }

    // Bedrock: blotchy dark gray-brown derived from stone.
    {
        TileImage bedrock = stone;
        for (int x = 0; x < w; ++x) {
            for (int y = 0; y < h; ++y) {
                float big = fbm(x * 0.35f, y * 0.35f, 2);
                float small = noise2(x, y);
                float shade = 0.28f + 0.42f * big + 0.10f * small;
                unsigned char r, g, b;
                getPixel(stone, w, x, y, r, g, b);
                setPixel(bedrock, w, x, y, clampByte(r * shade),
                         clampByte(g * shade * 0.95f), clampByte(b * shade * 0.82f));
            }
        }
        tiles[static_cast<int>(Tile::Bedrock)] = bedrock;
    }

    // Leaves: darkened moss with speckled variation.
    {
        TileImage leaves = moss;
        for (int x = 0; x < w; ++x) {
            for (int y = 0; y < h; ++y) {
                unsigned char r, g, b;
                getPixel(moss, w, x, y, r, g, b);
                float jitter = 0.7f + 0.5f * noise2(x * 0.8f, y * 0.8f);
                setPixel(leaves, w, x, y, clampByte(r * 0.8f * jitter),
                         clampByte(g * 0.85f * jitter), clampByte(b * 0.7f * jitter));
            }
        }
        tiles[static_cast<int>(Tile::Leaves)] = leaves;
    }

    const int cols = ATLAS_COLS;
    const int rows = ATLAS_ROWS;
    std::vector<unsigned char> atlas(static_cast<size_t>(w * cols) * (h * rows) * 4u);

    for (int t = 0; t < tileCount; ++t) {
        const int col = t % cols;
        const int row = t / cols;
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const size_t src = (static_cast<size_t>(y) * w + x) * 4u;
                const size_t dst = (static_cast<size_t>((row * h) + y) * (w * cols) +
                                    (col * w) + x) *
                                   4u;
                std::memcpy(&atlas[dst], &tiles[t].pixels[src], 4u);
            }
        }
    }

    glGenTextures(1, &m_tex);
    glBindTexture(GL_TEXTURE_2D, m_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w * cols, h * rows, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, atlas.data());

    m_tileCols = cols;
    m_tileRows = rows;
    m_tileSize = w;
    return true;
}

void TextureAtlas::tileUV(int tile, float& u0, float& v0, float& u1, float& v1) const {
    const int col = tile % m_tileCols;
    const int row = tile / m_tileCols;
    u0 = static_cast<float>(col) / static_cast<float>(m_tileCols);
    u1 = static_cast<float>(col + 1) / static_cast<float>(m_tileCols);
    v0 = static_cast<float>(m_tileRows - 1 - row) / static_cast<float>(m_tileRows);
    v1 = static_cast<float>(m_tileRows - row) / static_cast<float>(m_tileRows);
}
