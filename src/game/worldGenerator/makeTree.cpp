#include <worldGenerator/makeTree.hpp>
#include <mapGame.hpp>
#include <blocks.hpp>
#include <structure.hpp>
#include <saveGame.hpp>

#include <iostream>

bool makeTree(MapGame &mapgame, int &seed) {
  std::ranlux24_base rng(seed++);
  Structure treeStructure;
  if (!loadBlockDataFromFile(treeStructure.structureData, treeStructure.w, treeStructure.h,
                             RESOURCES_PATH "structures/tree.bin")) {
    std::cerr << "unable to open tree file." << std::endl;
    return false;
  }

  for (int x = 0; x < mapgame.w; x++) {
    if (getRandomChance(rng, 0.02)) {
      for (int y = 0; y < mapgame.h; y++) {
        Block b = mapgame.getBlockUnsafe(x, y);
        if (b.type == Block::air)
          continue;
        else if (b.type == Block::grassBlock) {
          Vector2 spawnPos{(float)x, (float)y};
          spawnPos.x -= treeStructure.w / 2.f;
          spawnPos.y -= treeStructure.h;

          treeStructure.pasteIntoMap(mapgame, spawnPos);
          x += 3;
        } else {
          break;
        }
      }
    }
  }

  return true;
}
