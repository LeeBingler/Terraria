#include "randomGen.hpp"
#include <array>
#include <cmath>
#include <worldGenerator/makeTree.hpp>
#include <mapGame.hpp>
#include <blocks.hpp>
#include <structure.hpp>
#include <saveGame.hpp>

#include <iostream>

bool makeTree(WorldGenContext &ctx) {
  std::ranlux24_base rng(ctx.seed);
  constexpr int nbOfTree = 3;
  std::array<Structure, nbOfTree> treeStructures{};

  for (int i = 1; i < nbOfTree + 1; i++) {
    Structure &tree = treeStructures[i - 1];
    std::string path = RESOURCES_PATH;
    path += "structures/tree/tree";
    path += ('0' + i);
    path += ".bin";

    std::cout << "--------------------PATH : " << path << std::endl;

    if (!loadBlockDataFromFile(tree.structureData, tree.w, tree.h, path.c_str())) {
      std::cerr << "unable to open:" << path << std::endl;
      return false;
    }
  }

  std::geometric_distribution<long long> skip(0.02);

  for (int x = skip(rng); x < ctx.map.w; x += 3 + skip(rng)) {

    for (int y = ctx.grassHeight; y < ctx.map.h; y++) {
      Block b = ctx.map.getBlockUnsafe(x, y);
      if (b.type == Block::air)
        continue;

      else if (b.type == Block::grassBlock) {
        Structure &tree = treeStructures[getRandomInt(rng, 0, 2)];

        Vector2 spawnPos{(float)x, (float)y};
        spawnPos.x -= std::floor(tree.w / 2.f);
        spawnPos.y -= tree.h;

        tree.pasteIntoMap(ctx.map, spawnPos);
        x += 3;
      } else {
        break;
      }
    }
  }

  return true;
}
