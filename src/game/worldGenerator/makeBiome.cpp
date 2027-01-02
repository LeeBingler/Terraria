#include <worldGenerator/makeBiome.hpp>
#include <mapGame.hpp>
#include <randomGen.hpp>
#include <blocks.hpp>
#include <noiseUtils.hpp>

#include <algorithm>

void makeDesertBiome(WorldGenContext &ctx) {
  std::ranlux24_base rng(ctx.seed);
  const int startY = std::clamp(ctx.stoneHeight, 0, (int)ctx.map.h);
  const int maxSizeBiome = ctx.map.w / 4;
  const int minSizeBiome = ctx.map.w / 6;

  const int startDesert = getRandomInt(rng, 10, ctx.map.w - maxSizeBiome);
  const int endDesert =
      std::min(startDesert + getRandomInt(rng, minSizeBiome, maxSizeBiome), ctx.map.w - 1);

  const int midDesert = (startDesert + endDesert) / 2;
  const int midWidthDesert = (endDesert - startDesert) / 2;
  const int desertStoneEnd = (ctx.map.h - startY) * 3 / 4;

  for (int x = startDesert; x < endDesert; x++) {
    const int distFromCenter = std::abs(x - midDesert);
    const float desertDistance = std::pow(1 - distFromCenter / float(midWidthDesert), 0.5f);
    const float triangleStoneY =
        std::min(startY + desertDistance * desertStoneEnd, (float)ctx.map.h - 1);

    for (int y = ctx.grassHeight; y < triangleStoneY; y++) {
      Block &b = ctx.map.getBlockUnsafe(x, y);

      if (b.type == Block::grassBlock || b.type == Block::dirt)
        b.type = Block::sand;

      if (b.type == Block::stone)
        b.type = getRandomChance(rng, 0.02f) ? Block::sandRuby : Block::sandStone;
    }
  }
}

void makeSnowBiome(WorldGenContext &ctx) {
  std::ranlux24_base rng(ctx.seed);
  const int startY = std::clamp(ctx.stoneHeight, 0, (int)ctx.map.h);
  const int maxSizeBiome = ctx.map.w / 5;
  const int minSizeBiome = ctx.map.w / 8;

  const int startSnow = getRandomInt(rng, 10, ctx.map.w - maxSizeBiome);
  const int endSnow =
      std::min(startSnow + getRandomInt(rng, minSizeBiome, maxSizeBiome), ctx.map.w);

  const int snowStoneEnd = startY + (ctx.map.h - startY) / 2;
  constexpr int sideWobble = 15;
  constexpr int bottomWobble = 20;

  // Generate noise
  float *rightNoise = simplexFractal1Dmaker(ctx.seed, 2, 0.03f, ctx.map.h);
  ctx.nextSeed();
  float *leftNoise = simplexFractal1Dmaker(ctx.seed, 2, 0.05f, ctx.map.h);
  ctx.nextSeed();
  float *bottomNoise = simplexFractal1Dmaker(ctx.seed, 3, 1.f, ctx.map.w);

  // convert the range from [-1, 1] to [0, 1]
  for (int i = 0; i < ctx.map.h; i++) {
    rightNoise[i] = (rightNoise[i] + 1) / 2;
    leftNoise[i] = (leftNoise[i] + 1) / 2;
  }

  for (int i = 0; i < ctx.map.w; i++)
    bottomNoise[i] = (bottomNoise[i] + 1) / 2;

  for (int y = ctx.grassHeight; y < snowStoneEnd; y++) {
    const int stonePadding = (y - ctx.grassHeight) / 2;
    const int startX =
        std::clamp((int)(startSnow - stonePadding - rightNoise[y] * sideWobble), 0, ctx.map.w);
    const int endX =
        std::clamp((int)(endSnow + stonePadding + leftNoise[y] * sideWobble), 0, ctx.map.w);

    for (int x = startX; x < endX; x++) {
      const int bottom = snowStoneEnd - bottomNoise[x] * bottomWobble;
      if (y >= bottom)
        continue;

      Block &b = ctx.map.getBlockUnsafe(x, y);

      if (b.type == Block::grassBlock || b.type == Block::dirt)
        b.type = getRandomChance(rng, 0.02f) ? Block::snowBlueRuby : Block::snow;

      else if (b.type == Block::stone)
        b.type = Block::ice;
    }
  }

  FastNoiseSIMD::FreeNoiseSet(leftNoise);
  FastNoiseSIMD::FreeNoiseSet(rightNoise);
  FastNoiseSIMD::FreeNoiseSet(bottomNoise);
}
