#pragma once
#include <mapGame.hpp>

struct WorldGenContext {
  MapGame &map;
  int seed;
  int grassHeight;
  int stoneHeight;

  int nextSeed() { return seed++; }
};

void generateWorld(MapGame &mapGame, int seed = 1234);
