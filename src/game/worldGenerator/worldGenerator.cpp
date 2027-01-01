#include <mapGame.hpp>

#include <worldGenerator/worldGenerator.hpp>
#include <worldGenerator/makeBaseWorld.hpp>
#include <worldGenerator/makeTree.hpp>
#include <worldGenerator/makeBiome.hpp>
#include <worldGenerator/makeCave.hpp>
#include <worldGenerator/addMineralCore.hpp>

void generateWorld(MapGame &mapGame, int seed) {
  constexpr std::pair<size_t, size_t> size = {900, 500};

  // Create empty map
  mapGame.create(size.first, size.second);

  const int grassHeight = size.second / 3;

  WorldGenContext ctx{mapGame, size, seed, grassHeight, grassHeight + 10};

  makeFlatWorld(ctx);
  ctx.nextSeed();
  makeHills(ctx);
  ctx.nextSeed();
  makeMountains(ctx);
  ctx.nextSeed();

  makeDesertBiome(ctx);
  ctx.nextSeed();
  makeSnowBiome(ctx);
  ctx.nextSeed();

  makeCave(ctx);
  ctx.nextSeed();
  makeTunnels(ctx);
  ctx.nextSeed();
  addMineralCore(ctx);
  ctx.nextSeed();

  makeTree(ctx);
  ctx.nextSeed();
}
