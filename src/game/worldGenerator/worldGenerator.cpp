#include <randomGen.hpp>
#include <blocks.hpp>
#include <memory>
#include <FastNoiseSIMD.h>

#include <worldGenerator/worldGenerator.hpp>
#include <worldGenerator/makeTree.hpp>
#include <worldGenerator/makeBiome.hpp>
#include <worldGenerator/makeCave.hpp>

#include <cstddef>
#include <utility>
#include <random>
#include <algorithm>

static auto smoothstep = [](float a, float b, float v) {
  float t = std::clamp((v - a) / (b - a), 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
};

static float *simplexFractal1Dmaker(int &seed, int octave, float frequency, size_t w) {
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

void generateWorld(MapGame &mapGame, int seed) {
  constexpr std::pair<size_t, size_t> size = {900, 500};
  std::ranlux24_base rng(seed);

  // Create empty map
  mapGame.create(size.first, size.second);

  // Generate Noise
  float *dirtNoise = simplexFractal1Dmaker(seed, 1, 0.002f, size.first);
  float *stoneNoise = simplexFractal1Dmaker(seed, 4, 0.002f, size.first);
  float *hillNoise = simplexFractal1Dmaker(seed, 3, 0.015f, size.first);
  float *maskNoise = simplexFractal1Dmaker(seed, 1, 0.004f, size.first);

  // Dirt stone and hill var
  constexpr int dirtOffsetStart = 2;
  constexpr int dirtOffsetEnd = 35;

  constexpr int stoneHeight = 90;

  constexpr float hillThreshold = 0.5f; // higher = rarer hills
  constexpr float hillFullAt = .8f;     // mask value where hills reach full height
  constexpr int hillMaxHeight = 100;

  for (size_t x = 0; x < size.first; ++x) {
    float hillMask = smoothstep(hillThreshold, hillFullAt, maskNoise[x]);
    int hillHeight = hillMask * hillMaxHeight * hillNoise[x];

    int currentStoneHeight = dirtOffsetEnd + stoneHeight * stoneNoise[x];
    int grassHeight = dirtOffsetStart + (dirtOffsetEnd - dirtOffsetStart) * dirtNoise[x];

    grassHeight = stoneHeight - grassHeight - hillHeight;

    for (size_t y = 0; y < size.second; ++y) {
      Block *b = &(mapGame.getBlockUnsafe(x, y));

      if (y > grassHeight)
        b->type = Block::dirt;

      if (y == grassHeight)
        b->type = Block::grassBlock;

      if (y >= currentStoneHeight)
        b->type = getRandomChance(rng, 0.01f) ? Block::gold : Block::stone;
    }
  }

  makeDesertBiome(mapGame, size, seed, stoneHeight);
  makeCave(mapGame, seed, size, stoneHeight);

  const int nbPerlinWorms = getRandomInt(rng, 10, 20);
  makePerlinWorms(mapGame, seed, size, stoneHeight, nbPerlinWorms);

  makeTree(mapGame, seed);

  // Delete Noise data
  FastNoiseSIMD::FreeNoiseSet(dirtNoise);
  FastNoiseSIMD::FreeNoiseSet(stoneNoise);
  FastNoiseSIMD::FreeNoiseSet(hillNoise);
  FastNoiseSIMD::FreeNoiseSet(maskNoise);
}
