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
  float *maskNoise = simplexFractal1Dmaker(ctx.seed, 1, 0.0002f, ctx.size.first);
  ctx.nextSeed();
  // shape: more octaves, gives the jagged peaks
  float *shapeNoise = simplexFractal1Dmaker(ctx.seed, 4, 0.008f, ctx.size.first);

  const int mountainMaxSize = ctx.grassHeight * 3 / 4;

  for (size_t x = 0; x < ctx.size.first; ++x) {
    float mask = smoothstep(0.70f, 0.80f, maskNoise[x]);
    float shape = smoothstep(0.25f, 0.75f, shapeNoise[x]);
    int rise = mountainMaxSize * mask * shape;

    if (rise <= 0)
      continue;

    // Find the current surface (first non-air block, from the top)
    size_t surface = 0;
    while (surface < ctx.size.second && ctx.map.getBlockUnsafe(x, surface).type != Block::stone)
      ++surface;

    if (surface >= ctx.size.second)
      continue;

    const int top = std::max(0, (int)surface - rise);

    const int realRise = (int)surface - top;

    // Fill with stone from the new peak down to the existing stone layer
    for (size_t y = top; y < ctx.size.second; ++y) {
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
  float *dirtNoise = simplexFractal1Dmaker(ctx.seed, 4, 0.002f, ctx.size.first);
  const int hillMaxSize = ctx.grassHeight / 3;
  int height = ctx.grassHeight;

  for (size_t x = 0; x < ctx.size.first; ++x) {
    height = ctx.grassHeight - hillMaxSize * dirtNoise[x];

    for (size_t y = 0; y < ctx.size.second; ++y) {
      Block *b = &(ctx.map.getBlockUnsafe(x, y));

      if (b->type == Block::stone)
        break;

      if (y > height)
        b->type = Block::dirt;

      if (y == height)
        b->type = Block::grassBlock;
    }
  }

  FastNoiseSIMD::FreeNoiseSet(dirtNoise);
  return true;
}

bool makeFlatWorld(WorldGenContext &ctx) {
  for (size_t x = 0; x < ctx.size.first; ++x) {
    for (size_t y = 0; y < ctx.size.second; ++y) {
      Block *b = &(ctx.map.getBlockUnsafe(x, y));

      if (y > ctx.grassHeight)
        b->type = Block::dirt;

      if (y == ctx.grassHeight)
        b->type = Block::grassBlock;

      if (y >= ctx.stoneHeight)
        b->type = Block::stone;
    }
  }

  return true;
}
