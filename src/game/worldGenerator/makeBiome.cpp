#include "worldGenerator/worldGenerator.hpp"
#include <worldGenerator/makeBiome.hpp>
#include <mapGame.hpp>
#include <randomGen.hpp>
#include <blocks.hpp>

#include <algorithm>

void makeDesertBiome(WorldGenContext &ctx) {
  std::ranlux24_base rng(ctx.seed);
  const int startY = std::clamp(ctx.stoneHeight, 0, (int)ctx.size.second);
  const int maxSizeBiome = ctx.size.first / 5;
  const int minSizeBiome = ctx.size.first / 8;

  int startDesert = getRandomInt(rng, 10, ctx.size.first - maxSizeBiome);
  int endDesert = startDesert + getRandomInt(rng, minSizeBiome, maxSizeBiome);

  if (endDesert > ctx.size.first)
    endDesert = ctx.size.first;

  const int midDesert = (startDesert + endDesert) / 2;
  const int midWidthDesert = (endDesert - startDesert) / 2;
  const int desertStoneEnd = (endDesert - startDesert) + startY;

  int distFromCenter;
  float desertDistance;
  int triangleStoneY;

  for (int x = startDesert; x < endDesert; x++) {
    distFromCenter = std::abs(x - midDesert);
    desertDistance = std::pow(1 - distFromCenter / float(midWidthDesert), 0.5f);
    triangleStoneY = startY + desertDistance * desertStoneEnd;

    for (int y = 0; y < ctx.size.second; y++) {
      Block *b = &(ctx.map.getBlockUnsafe(x, y));

      if (b->type == Block::grassBlock || b->type == Block::dirt)
        b->type = Block::sand;

      if (triangleStoneY > y && (b->type == Block::stone || b->type == Block::gold))
        b->type = getRandomChance(rng, 0.02f) ? Block::sandRuby : Block::sandStone;
    }
  }
}

void makeSnowBiome(WorldGenContext &ctx) {
  std::ranlux24_base rng(ctx.seed);
  const int startY = std::clamp(ctx.stoneHeight, 0, (int)ctx.size.second);
  const int maxSizeBiome = ctx.size.first / 5;
  const int minSizeBiome = ctx.size.first / 8;

  int startSnow = getRandomInt(rng, 10, ctx.size.first - maxSizeBiome);
  int endSnow = startSnow + getRandomInt(rng, minSizeBiome, maxSizeBiome);

  if (endSnow > ctx.size.first)
    endSnow = ctx.size.first;

  const int midSnow = (startSnow + endSnow) / 2;
  const int midWidthSnow = (endSnow - startSnow) / 2;
  const int desertStoneEnd = (endSnow - startSnow) + startY;

  int distFromCenter;
  float desertDistance;
  int triangleStoneY;

  for (int x = startSnow; x < endSnow; x++) {
    distFromCenter = std::abs(x - midSnow);
    desertDistance = std::pow(1 - distFromCenter / float(midWidthSnow), 0.5f);
    triangleStoneY = startY + desertDistance * desertStoneEnd;

    for (int y = 0; y < ctx.size.second; y++) {
      Block *b = &(ctx.map.getBlockUnsafe(x, y));

      if (b->type == Block::grassBlock || b->type == Block::dirt)
        b->type = getRandomChance(rng, 0.02f) ? Block::snowBlueRuby : Block::snow;

      if (triangleStoneY > y && (b->type == Block::stone || b->type == Block::gold))
        b->type = Block::ice;
    }
  }
}
