#include "blocks.hpp"
#include "mapGame.hpp"
#include "raylib.h"
#include <algorithm>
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
  start.x = std::clamp((int)start.x, 0, map.w - 1);
  start.y = std::clamp((int)start.y, 0, map.h - 1);

  end.x = std::clamp((int)end.x, 0, map.w - 1);
  end.y = std::clamp((int)end.y, 0, map.h - 1);

  if (start.x > end.x)
    std::swap(start.x, end.x);
  if (start.y > end.y)
    std::swap(start.y, end.y);

  Vector2 size{end.x - start.x + 1, end.y - start.y + 1};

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

void Structure::pasteIntoMap(MapGame &map, Vector2 start) {
  start.x = std::clamp((int)start.x, 0, map.w - 1);
  start.y = std::clamp((int)start.y, 0, map.h - 1);

  for (int y = 0; y < this->h; y++) {
    for (int x = 0; x < this->w; x++) {
      auto b = map.getBlock(start.x + x, start.y + y);
      if (b)
        *b = this->getBlockUnsafe(x, y);
    }
  }
}
