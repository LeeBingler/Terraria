#pragma once
#include "raylib.h"
#include <mapGame.hpp>
#include <blocks.hpp>
#include <vector>

struct Structure {
  int w = 0;
  int h = 0;

  std::vector<Block> structureData;

  void create(int w, int h);

  Block *getBlock(int x, int y);
  Block &getBlockUnsafe(int x, int y);

  void copyFromMap(MapGame &mapgame, Vector2 start, Vector2 end);
  void pasteIntoMap(MapGame &map, Vector2 start);
};
