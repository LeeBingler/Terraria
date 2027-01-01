#include "blocks.hpp"
#include <cstdint>
#include <worldGenerator/makeBaseWorld.hpp>

#include <algorithm>
#include <memory>
#include <FastNoiseSIMD.h>

static float *simplexFractal1Dmaker(int &seed, int octave, float frequency, size_t w) {
  std::unique_ptr<FastNoiseSIMD> noiseGenerator(FastNoiseSIMD::NewFastNoiseSIMD());
  float *noise;

  noiseGenerator->SetSeed(seed);

  noiseGenerator->SetNoiseType(FastNoiseSIMD::NoiseType::SimplexFractal);

  noiseGenerator->SetFractalOctaves(octave);
  noiseGenerator->SetFrequency(frequency);

  noise = FastNoiseSIMD::GetEmptySet(w);
  noiseGenerator->FillNoiseSet(noise, 0, 0, 0, w, 1, 1);

  // convert the range from [-1, 1] to [0, 1]
  for (int i = 0; i < w; i++)
    noise[i] = (noise[i] + 1) / 2;

  return noise;
}

static float smoothstep(float a, float b, float v) {
  float t = std::clamp((v - a) / (b - a), 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

bool makeMountains(WorldGenContext &ctx) {
  // mask: very slow noise, decides WHERE mountain ranges are
  float *maskNoise = simplexFractal1Dmaker(ctx.seed, 1, 0.0002f, ctx.map.w);
  ctx.nextSeed();
  // shape: more octaves, gives the jagged peaks
  float *shapeNoise = simplexFractal1Dmaker(ctx.seed, 4, 0.008f, ctx.map.w);

  const int mountainMaxSize = ctx.map.h / 3;

  for (size_t x = 0; x < ctx.map.w; ++x) {
    float mask = smoothstep(0.70f, 0.80f, maskNoise[x]);
    float shape = smoothstep(0.25f, 0.75f, shapeNoise[x]);
    int rise = mountainMaxSize * mask * shape;

    if (rise <= 0)
      continue;

    // Find the current surface (first non-air block, from the top)
    size_t surface = 0;
    while (surface < ctx.map.h && ctx.map.getBlockUnsafe(x, surface).type != Block::stone)
      ++surface;

    if (surface >= ctx.map.h)
      continue;

    const int top = std::max(0, (int)surface - rise);

    const int realRise = (int)surface - top;

    // Fill with stone from the new peak down to the existing stone layer
    for (size_t y = top; y < ctx.map.h; ++y) {
      Block &b = ctx.map.getBlockUnsafe(x, y);

      if (b.type == Block::stone)
        break;

      b.type = Block::stone;
    }
  }

  FastNoiseSIMD::FreeNoiseSet(maskNoise);
  FastNoiseSIMD::FreeNoiseSet(shapeNoise);
  return true;
}

bool makeHills(WorldGenContext &ctx) {
  float *dirtNoise = simplexFractal1Dmaker(ctx.seed, 4, 0.002f, ctx.map.w);
  ctx.nextSeed();
  float *stoneNoise = simplexFractal1Dmaker(ctx.seed, 4, 0.002f, ctx.map.w);

  const int hillMaxSize = ctx.grassHeight / 3;
  int maxHeightGrass = ctx.map.h;

  for (size_t x = 0; x < ctx.map.w; ++x) {
    int dirtHeight = ctx.grassHeight - hillMaxSize * dirtNoise[x];
    int stoneHeight = ctx.stoneHeight + ((float)hillMaxSize / 2) * stoneNoise[x];

    if (dirtHeight < maxHeightGrass)
      maxHeightGrass = dirtHeight;

    for (size_t y = dirtHeight; y < ctx.map.h; ++y) {
      Block &b = ctx.map.getBlockUnsafe(x, y);

      if (y >= stoneHeight)
        break;

      else if (y == dirtHeight)
        b.type = Block::grassBlock;
      else if (y > dirtHeight)
        b.type = Block::dirt;
    }
  }

  ctx.grassHeight = maxHeightGrass;

  FastNoiseSIMD::FreeNoiseSet(dirtNoise);
  FastNoiseSIMD::FreeNoiseSet(stoneNoise);
  return true;
}

bool makeFlatWorld(WorldGenContext &ctx) {
  for (size_t y = 0; y < ctx.map.h; ++y) {
    uint16_t type = 0;

    if (y >= ctx.stoneHeight)
      type = Block::stone;
    else if (y > ctx.grassHeight)
      type = Block::dirt;
    else if (y == ctx.grassHeight)
      type = Block::grassBlock;
    else
      continue;

    for (size_t x = 0; x < ctx.map.w; ++x)
      ctx.map.getBlockUnsafe(x, y).type = type;
  }

  return true;
}
