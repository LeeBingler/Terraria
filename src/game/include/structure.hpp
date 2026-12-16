#pragma once
#include <blocks.hpp>
#include <vector>

struct MapStructure {
  int w = 0;
  int h = 0;

  std::vector<Block> mapData;
  std::vector<Block> mapDataBg;

  void create(int w, int h);

  Block *getBlock(int x, int y);
  Block &getBlockUnsafe(int x, int y);

  Block &getBlockUnsafeBg(int x, int y);
  Block *getBlockBg(int x, int y);
};
