#include "worldGenerator/worldGenerator.hpp"
#include <worldGenerator/makeBiome.hpp>
#include <mapGame.hpp>
#include <randomGen.hpp>
#include <blocks.hpp>

#include <algorithm>

void makeDesertBiome(WorldGenContext &ctx) {
  std::ranlux24_base rng(ctx.seed);
  const int startY = std::clamp(ctx.stoneHeight, 0, (int)ctx.map.h);
  const int maxSizeBiome = ctx.map.w / 5;
  const int minSizeBiome = ctx.map.w / 8;

  int startDesert = getRandomInt(rng, 10, ctx.map.w - maxSizeBiome);
  int endDesert = startDesert + getRandomInt(rng, minSizeBiome, maxSizeBiome);

  if (endDesert > ctx.map.w)
    endDesert = ctx.map.w;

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

    for (int y = 0; y < ctx.map.h; y++) {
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
  const int startY = std::clamp(ctx.stoneHeight, 0, (int)ctx.map.h);
  const int maxSizeBiome = ctx.map.w / 5;
  const int minSizeBiome = ctx.map.w / 8;

  int startSnow = getRandomInt(rng, 10, ctx.map.w - maxSizeBiome);
  int endSnow = startSnow + getRandomInt(rng, minSizeBiome, maxSizeBiome);

  if (endSnow > ctx.map.w)
    endSnow = ctx.map.w;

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

    for (int y = 0; y < ctx.map.h; y++) {
      Block *b = &(ctx.map.getBlockUnsafe(x, y));

      if (b->type == Block::grassBlock || b->type == Block::dirt)
        b->type = getRandomChance(rng, 0.02f) ? Block::snowBlueRuby : Block::snow;

      if (triangleStoneY > y && (b->type == Block::stone || b->type == Block::gold))
        b->type = Block::ice;
    }
  }
}
