#include "World/Chunk.h"

#include "World/World.h"
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

namespace {

struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float u, v;
    float brightness;
};

// Minecraft-style directional shading: top faces are brightest, sides dimmer,
// bottoms darkest. Indexed by face (0=+x, 1=-x, 2=+y, 3=-y, 4=+z, 5=-z).
const float FACE_BRIGHTNESS[6] = {0.8f, 0.8f, 1.0f, 0.5f, 0.8f, 0.8f};

const glm::ivec3 FACE_DIRS[6] = {
    {1, 0, 0}, {-1, 0, 0},
    {0, 1, 0}, {0, -1, 0},
    {0, 0, 1}, {0, 0, -1},
};

// Corners are wound counter-clockwise when viewed from outside the face.
const glm::ivec3 FACE_CORNERS[6][4] = {
    {{1, 0, 0}, {1, 1, 0}, {1, 1, 1}, {1, 0, 1}},
    {{0, 0, 1}, {0, 1, 1}, {0, 1, 0}, {0, 0, 0}},
    {{0, 1, 1}, {1, 1, 1}, {1, 1, 0}, {0, 1, 0}},
    {{0, 0, 0}, {1, 0, 0}, {1, 0, 1}, {0, 0, 1}},
    {{1, 0, 1}, {1, 1, 1}, {0, 1, 1}, {0, 0, 1}},
    {{0, 0, 0}, {0, 1, 0}, {1, 1, 0}, {1, 0, 0}},
};

// Maps a face corner (0..1 on each axis) to normalized UVs within a tile.
void cornerUV(int face, const glm::ivec3& corner, float u0, float v0, float u1, float v1,
              float& u, float& v) {
    float cu, cv;
    switch (face) {
        case 0: // +x
            cu = static_cast<float>(corner.z);
            cv = static_cast<float>(corner.y);
            break;
        case 1: // -x
            cu = 1.0f - static_cast<float>(corner.z);
            cv = static_cast<float>(corner.y);
            break;
        case 2: // +y (top)
            cu = static_cast<float>(corner.x);
            cv = 1.0f - static_cast<float>(corner.z);
            break;
        case 3: // -y (bottom)
            cu = static_cast<float>(corner.x);
            cv = static_cast<float>(corner.z);
            break;
        case 4: // +z
            cu = static_cast<float>(corner.x);
            cv = static_cast<float>(corner.y);
            break;
        default: // -z
            cu = 1.0f - static_cast<float>(corner.x);
            cv = static_cast<float>(corner.y);
            break;
    }
    u = u0 + cu * (u1 - u0);
    v = v0 + cv * (v1 - v0);
}

} // namespace

Chunk::Chunk(int cx, int cy, int cz) : m_cx(cx), m_cy(cy), m_cz(cz) {
}

Chunk::~Chunk() {
    if (m_vbo != 0) {
        glDeleteBuffers(1, &m_vbo);
        glDeleteBuffers(1, &m_ebo);
    }
}

BlockId Chunk::getBlock(int x, int y, int z) const {
    if (x < 0 || x >= CHUNK_SIZE || y < 0 || y >= CHUNK_SIZE || z < 0 || z >= CHUNK_SIZE) {
        return BlockId::Air;
    }
    return m_blocks[static_cast<size_t>(index(x, y, z))];
}

void Chunk::setBlock(int x, int y, int z, BlockId id) {
    if (x < 0 || x >= CHUNK_SIZE || y < 0 || y >= CHUNK_SIZE || z < 0 || z >= CHUNK_SIZE) {
        return;
    }
    m_blocks[static_cast<size_t>(index(x, y, z))] = id;
}

bool Chunk::isEmpty() const {
    for (BlockId id : m_blocks) {
        if (isSolid(id)) {
            return false;
        }
    }
    return true;
}

void Chunk::buildMesh(const World& world) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    const glm::vec3 origin(static_cast<float>(m_cx * CHUNK_SIZE),
                           static_cast<float>(m_cy * CHUNK_SIZE),
                           static_cast<float>(m_cz * CHUNK_SIZE));

    for (int y = 0; y < CHUNK_SIZE; ++y) {
        for (int z = 0; z < CHUNK_SIZE; ++z) {
            for (int x = 0; x < CHUNK_SIZE; ++x) {
                BlockId id = getBlock(x, y, z);
                if (id == BlockId::Air) {
                    continue;
                }

                const glm::ivec3 local(x, y, z);
                const glm::vec3 base = origin + glm::vec3(local);

                for (int face = 0; face < 6; ++face) {
                    glm::ivec3 neighbor = local + FACE_DIRS[face];
                    glm::ivec3 neighborWorld = glm::ivec3(m_cx * CHUNK_SIZE,
                                                          m_cy * CHUNK_SIZE,
                                                          m_cz * CHUNK_SIZE) +
                                               neighbor;
                    if (isSolid(world.getBlock(neighborWorld.x, neighborWorld.y,
                                               neighborWorld.z))) {
                        continue;
                    }

                    unsigned int first = static_cast<unsigned int>(vertices.size());
                    const glm::vec3 normal = glm::vec3(FACE_DIRS[face]);

                    const Tile tile = tileFor(id, face);
                    const float u0 = static_cast<float>(static_cast<int>(tile)) /
                                     static_cast<float>(ATLAS_COLS);
                    const float u1 = u0 + 1.0f / static_cast<float>(ATLAS_COLS);
                    const float v0 = 0.0f;
                    const float v1 = 1.0f;

                    for (const glm::ivec3& corner : FACE_CORNERS[face]) {
                        glm::vec3 pos = base + glm::vec3(corner);
                        float u, v;
                        cornerUV(face, corner, u0, v0, u1, v1, u, v);
                        vertices.push_back({pos.x, pos.y, pos.z,
                                            normal.x, normal.y, normal.z,
                                            u, v, FACE_BRIGHTNESS[face]});
                    }
                    indices.push_back(first);
                    indices.push_back(first + 1);
                    indices.push_back(first + 2);
                    indices.push_back(first);
                    indices.push_back(first + 2);
                    indices.push_back(first + 3);
                }
            }
        }
    }

    if (m_vbo == 0) {
        glGenBuffers(1, &m_vbo);
        glGenBuffers(1, &m_ebo);
    }

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
                 indices.data(), GL_STATIC_DRAW);

    m_indexCount = static_cast<unsigned int>(indices.size());
    m_meshValid = !indices.empty();
}

void Chunk::draw() const {
    if (!m_meshValid || m_vbo == 0) {
        return;
    }
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, x)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, nx)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, u)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, brightness)));

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(m_indexCount),
                   GL_UNSIGNED_INT, nullptr);

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glDisableVertexAttribArray(3);
}
