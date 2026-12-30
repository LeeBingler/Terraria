#include <mapGame.hpp>

#include <worldGenerator/worldGenerator.hpp>
#include <worldGenerator/makeBaseWorld.hpp>
#include <worldGenerator/makeTree.hpp>
#include <worldGenerator/makeBiome.hpp>
#include <worldGenerator/makeCave.hpp>

#include <cstddef>

void generateWorld(MapGame &mapGame, int seed) {
  constexpr std::pair<size_t, size_t> size = {900, 500};
  std::ranlux24_base rng(seed);

  // Create empty map
  mapGame.create(size.first, size.second);

  const int grassHeight = size.second / 3;
  const int stoneHeight = grassHeight + 10;

  makeFlatWorld(mapGame, size, grassHeight, stoneHeight);
  makeHills(mapGame, seed, size, grassHeight);
  makeMountains(mapGame, seed, size, grassHeight);

  makeDesertBiome(mapGame, size, seed, stoneHeight);
  makeSnowBiome(mapGame, size, seed, stoneHeight);

  makeCave(mapGame, seed, size, stoneHeight);

  /*
  const int nbPerlinWorms = getRandomInt(rng, 10, 20);
  makePerlinWorms(mapGame, seed, size, stoneHeight, nbPerlinWorms);
  */
  makeTree(mapGame, seed);
}
