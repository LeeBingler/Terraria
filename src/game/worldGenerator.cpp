#include "randomGen.hpp"
#include <blocks.hpp>
#include <worldGenerator.hpp>

#include <random>
#include <memory>
#include <FastNoiseSIMD.h>
#include <algorithm>

static float lerp(float start, float end, float amount) { return start + amount * (end - start); }

static auto smoothstep = [](float a, float b, float v) {
  float t = std::clamp((v - a) / (b - a), 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
};

static float *simplexFractalmaker(int &seed, int octave, float frequency, size_t w) {
  std::unique_ptr<FastNoiseSIMD> noiseGenerator(FastNoiseSIMD::NewFastNoiseSIMD());
  float *noise;

  noiseGenerator->SetSeed(seed++);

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

void makeDesertBiome(MapGame &mapGame, const int &w, const int &h, std::ranlux24_base &rng) {
  constexpr int maxSizeBiome = 210;
  int startDesert = getRandomInt(rng, 10, w - maxSizeBiome);
  int endDesert = startDesert + getRandomInt(rng, 100, maxSizeBiome);

  if (endDesert > w)
    endDesert = w;
  for (int x = startDesert; x < endDesert; x++) {
    for (int y = 0; y < h; y++) {
      Block *b = &(mapGame.getBlockUnsafe(x, y));

      if (b->type == Block::grassBlock || b->type == Block::dirt)
        b->type = Block::sand;

      if (b->type == Block::stone || b->type == Block::gold)
        b->type = Block::sandStone;
    }
  }
}

void generateWorld(MapGame &mapGame, int seed) {
  constexpr size_t w = 900;
  constexpr size_t h = 500;
  std::ranlux24_base rng(seed);

  // Create empty map
  mapGame.create(w, h);

  // Generate Noise
  float *dirtNoise = simplexFractalmaker(seed, 1, 0.002f, w);
  float *stoneNoise = simplexFractalmaker(seed, 4, 0.002f, w);
  float *hillNoise = simplexFractalmaker(seed, 3, 0.015f, w);
  float *maskNoise = simplexFractalmaker(seed, 1, 0.004f, w);

  // Dirt stone and hill var
  constexpr int dirtOffStart = 2;
  constexpr int dirtOffEnd = 35;

  constexpr int stoneHeightStart = 80;
  constexpr int stoneHeightEnd = 170;

  constexpr float hillThreshold = 0.5f; // higher = rarer hills
  constexpr float hillFullAt = 1.f;     // mask value where hills reach full height
  constexpr int hillMaxHeight = 100;

  for (size_t x = 0; x < w; ++x) {
    float hillMask = smoothstep(hillThreshold, hillFullAt, maskNoise[x]);
    int hillHeight = hillMask * hillMaxHeight * hillNoise[x];

    int stoneHeight = stoneHeightStart + (stoneHeightEnd - stoneHeightStart) * stoneNoise[x];
    int grassHeight = dirtOffStart + (dirtOffEnd - dirtOffStart) * dirtNoise[x];

    grassHeight = stoneHeight - grassHeight - hillHeight;

    for (size_t y = 0; y < h; ++y) {
      Block *b = &(mapGame.getBlockUnsafe(x, y));

      if (y > grassHeight)
        b->type = Block::dirt;

      if (y == grassHeight)
        b->type = Block::grassBlock;

      if (y >= stoneHeight)
        b->type = getRandomChance(rng, 0.01f) ? Block::gold : Block::stone;
    }
  }

  makeDesertBiome(mapGame, w, h, rng);

  // Delete Noise data
  FastNoiseSIMD::FreeNoiseSet(dirtNoise);
  FastNoiseSIMD::FreeNoiseSet(stoneNoise);
  FastNoiseSIMD::FreeNoiseSet(hillNoise);
  FastNoiseSIMD::FreeNoiseSet(maskNoise);

  return;
}
