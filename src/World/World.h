#pragma once

#include "World/Blocks.h"
#include <memory>
#include <unordered_map>

class Chunk;

class World {
public:
  World();
  ~World();

  World(const World &) = delete;
  World &operator=(const World &) = delete;

  Chunk *getChunk(int cx, int cy, int cz);
  const Chunk *getChunk(int cx, int cy, int cz) const;

  BlockId getBlock(int wx, int wy, int wz) const;
  void setBlock(int wx, int wy, int wz, BlockId id);

  void addChunk(std::unique_ptr<Chunk> chunk);
  void rebuildMeshes();
  void rebuildMeshesAround(int wx, int wy, int wz);

  void drawAll() const;

  // Returns the y of the highest solid block above the given column, or -1
  // if the column is entirely air.
  int highestSolidAt(int wx, int wz) const;

private:
  int chunkKey(int cx, int cy, int cz) const;
  static int floorDiv(int a, int b);

  std::unordered_map<int, std::unique_ptr<Chunk>> m_chunks;
};
