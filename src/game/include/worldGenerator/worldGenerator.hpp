#pragma once
#include <mapGame.hpp>

struct WorldGenContext {
  MapGame &map;
  std::pair<size_t, size_t> size;
  int seed;
  int grassHeight;
  int stoneHeight;

  int nextSeed() { return seed++; }
};

void generateWorld(MapGame &mapGame, int seed = 1234);
