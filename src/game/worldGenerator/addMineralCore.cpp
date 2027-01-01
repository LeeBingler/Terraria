#include <randomGen.hpp>
#include <blocks.hpp>
#include <worldGenerator/addMineralCore.hpp>

#include <vector>
#include <algorithm>
#include <utility>

static int spreadAround(MapGame &mapGame, std::vector<std::pair<int, int>> &arrBlockPosition,
                        const std::pair<int, int> &pos, const std::uint16_t type,
                        std::ranlux24_base &rng) {
  int nbOfAdjacentMineralBlock = 0;
  double chanceToTransform = 0;

  // Change the chance based on the type of block
  if (type == Block::iron || type == Block::copper)
    chanceToTransform = 0.1;
  else if (type == Block::gold)
    chanceToTransform = 0.05;

  for (int x = -1; x <= 1; x++) {
    for (int y = -1; y <= 1; y++) {
      const int bx = pos.first + x;
      const int by = pos.second + y;
      auto b = mapGame.getBlock(bx, by);

      if (!b || b->type != Block::stone) {
        nbOfAdjacentMineralBlock++;
        continue;
      }

      // Chance of the block around to transform in mineral
      if (getRandomChance(rng, chanceToTransform)) {
        b->type = type;
        arrBlockPosition.push_back({bx, by});
      }
    }
  }

  return nbOfAdjacentMineralBlock;
}

static void addMineral(const int &x, const int &y, MapGame &mapGame, std::ranlux24_base &rng,
                       const std::uint16_t type, const int round,
                       std::vector<std::pair<int, int>> &arrBlockPosition,
                       std::vector<int> &toErase) {

  Block *start = mapGame.getBlock(x, y);
  if (!start || start->type != Block::stone)
    return;

  start->type = type;
  toErase.clear();
  arrBlockPosition.clear();
  arrBlockPosition.push_back({x, y});

  for (int i = 0; i < round; i++) {
    const int arrBlockSize = arrBlockPosition.size();

    for (int posIndex = 0; posIndex < arrBlockSize; posIndex++) {
      const auto pos = arrBlockPosition[posIndex];

      if (spreadAround(mapGame, arrBlockPosition, pos, type, rng) >= 9)
        toErase.push_back(posIndex);
    }

    while (!toErase.empty()) {
      arrBlockPosition.erase(arrBlockPosition.begin() + toErase.back());
      toErase.pop_back();
    }
  }
}

void addMineralCore(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> size,
                    const int &stoneHeight) {
  std::ranlux24_base rng(seed++);
  const int startY = std::clamp(stoneHeight, 0, mapGame.h);
  const int stoneZoneH = mapGame.h - startY;
  const int mineralLevel = stoneZoneH / 3;

  std::vector<std::pair<int, int>> arrBlockPosition{};
  arrBlockPosition.reserve(64);
  std::vector<int> toErase{};
  toErase.reserve(64);

  // Chance of core to appear
  std::geometric_distribution<long long> skip(0.005);
  const int totalZoneStone = stoneZoneH * mapGame.w;

  for (int i = skip(rng); i < totalZoneStone; i += 1 + skip(rng)) {
    const int x = (int)(i % mapGame.w);
    const int y = startY + (int)(i / mapGame.w);
    const int depth = y - startY;

    std::uint16_t type = 0;
    int rounds = 0;

    if (depth > mineralLevel * 2) {
      type = Block::gold;
      rounds = 2;
    } else if (depth > mineralLevel) {
      type = Block::iron;
      rounds = 3;
    } else {
      type = Block::copper;
      rounds = 4;
    }

    addMineral(x, y, mapGame, rng, type, rounds, arrBlockPosition, toErase);
  }
}
