#include "World/World.h"

#include "World/Chunk.h"
#include <cmath>

World::World() = default;
World::~World() = default;

int World::floorDiv(int a, int b) {
  int q = a / b;
  int r = a % b;
  if (r < 0) {
    --q;
  }
  return q;
}

int World::chunkKey(int cx, int cy, int cz) const {
  return (cx * 4096) + (cy * 64) + cz;
}

Chunk *World::getChunk(int cx, int cy, int cz) {
  auto it = m_chunks.find(chunkKey(cx, cy, cz));
  return it != m_chunks.end() ? it->second.get() : nullptr;
}

const Chunk *World::getChunk(int cx, int cy, int cz) const {
  auto it = m_chunks.find(chunkKey(cx, cy, cz));
  return it != m_chunks.end() ? it->second.get() : nullptr;
}

BlockId World::getBlock(int wx, int wy, int wz) const {
  int cx = floorDiv(wx, CHUNK_SIZE);
  int cy = floorDiv(wy, CHUNK_SIZE);
  int cz = floorDiv(wz, CHUNK_SIZE);

  const Chunk *chunk = getChunk(cx, cy, cz);
  if (chunk == nullptr) {
    return BlockId::Air;
  }
  return chunk->getBlock(wx - cx * CHUNK_SIZE, wy - cy * CHUNK_SIZE,
                         wz - cz * CHUNK_SIZE);
}

void World::setBlock(int wx, int wy, int wz, BlockId id) {
  int cx = floorDiv(wx, CHUNK_SIZE);
  int cy = floorDiv(wy, CHUNK_SIZE);
  int cz = floorDiv(wz, CHUNK_SIZE);

  Chunk *chunk = getChunk(cx, cy, cz);
  if (chunk == nullptr) {
    return;
  }
  chunk->setBlock(wx - cx * CHUNK_SIZE, wy - cy * CHUNK_SIZE,
                  wz - cz * CHUNK_SIZE, id);
}

void World::addChunk(std::unique_ptr<Chunk> chunk) {
  if (chunk == nullptr) {
    return;
  }
  m_chunks[chunkKey(chunk->cx(), chunk->cy(), chunk->cz())] = std::move(chunk);
}

void World::rebuildMeshes() {
  for (auto &[key, chunk] : m_chunks) {
    (void)key;
    chunk->buildMesh(*this);
  }
}

void World::rebuildMeshesAround(int wx, int wy, int wz) {
  // Editing a boundary block changes the visible faces in its neighboring
  // chunks too, but rebuilding the whole world for one click is needless.
  constexpr int directions[][3] = {
      {0, 0, 0},  {1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
      {0, -1, 0}, {0, 0, 1}, {0, 0, -1},
  };
  Chunk *rebuilt[7]{};
  int rebuiltCount = 0;
  for (const auto &direction : directions) {
    const int cx = floorDiv(wx + direction[0], CHUNK_SIZE);
    const int cy = floorDiv(wy + direction[1], CHUNK_SIZE);
    const int cz = floorDiv(wz + direction[2], CHUNK_SIZE);
    Chunk *chunk = getChunk(cx, cy, cz);
    if (chunk == nullptr) {
      continue;
    }
    bool alreadyRebuilt = false;
    for (int i = 0; i < rebuiltCount; ++i) {
      alreadyRebuilt = rebuilt[i] == chunk;
      if (alreadyRebuilt) {
        break;
      }
    }
    if (!alreadyRebuilt) {
      chunk->buildMesh(*this);
      rebuilt[rebuiltCount++] = chunk;
    }
  }
}

void World::drawAll() const {
  for (const auto &[key, chunk] : m_chunks) {
    (void)key;
    chunk->draw();
  }
}

int World::highestSolidAt(int wx, int wz) const {
  for (int y = CHUNK_SIZE - 1; y >= 0; --y) {
    if (isSolid(getBlock(wx, y, wz))) {
      return y;
    }
  }
  return -1;
}
