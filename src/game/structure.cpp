#include "blocks.hpp"
#include "raylib.h"
#include <structure.hpp>
#include <assert.h>

void Structure::create(int w, int h) {
  *this = {};

  structureData.resize(w * h);

  this->w = w;
  this->h = h;

  for (auto &e : structureData)
    e = {};
}

// Get a block without the check of OOB
Block &Structure::getBlockUnsafe(int x, int y) {
  assert(structureData.size() == w * h);

  return structureData[x + y * w];
}

Block *Structure::getBlock(int x, int y) {
  assert(structureData.size() == w * h);

  if (x < 0 || y < 0 || x >= w || y >= h)
    return nullptr;

  return &structureData[x + y * w];
}

void Structure::copyFromMap(MapGame &map, Vector2 start, Vector2 end) {
  Block *blocks;

  if (start.x > map.w)
    start.x = map.w - 1;
  if (start.x < 0)
    start.x = 0;
  if (start.y > map.h)
    start.y = map.h - 1;
  if (start.y < 0)
    start.y = 0;

  if (end.x > map.w)
    end.x = map.w - 1;
  if (end.x < 0)
    end.x = 0;
  if (end.y > map.h)
    end.y = map.h - 1;
  if (end.y < 0)
    end.y = 0;

  if (start.x > end.x)
    std::swap(start.x, end.x);
  if (start.y > end.y)
    std::swap(start.y, end.y);

  Vector2 size{end.x + start.x + 1, end.y + start.y + 1};

  if (size.x > map.w || size.x < 0)
    return;
  if (size.y > map.h || size.y < 0)
    return;

  this->create(size.x, size.y);

  for (int y = 0; y < size.y; y++) {
    for (int x = 0; x < size.x; x++) {
      this->getBlockUnsafe(x, y) = map.getBlockUnsafe(x + start.x, y + start.y);
    }
  }
}
