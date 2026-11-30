#include "mapGame.hpp"
#include "randomGen.hpp"
#include <blocks.hpp>
#include <cstddef>
#include <utility>
#include <worldGenerator.hpp>

#include <random>
#include <memory>
#include <FastNoiseSIMD.h>
#include <algorithm>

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

void makeDesertBiome(MapGame &mapGame, const std::pair<size_t, size_t> size, int &seed,
                     const int &stoneHeight) {

  std::ranlux24_base rng(seed);
  const int startY = std::clamp(stoneHeight, 0, (int)size.second);
  const int maxSizeBiome = size.first / 5;
  const int minSizeBiome = size.first / 8;

  int startDesert = getRandomInt(rng, 10, size.first - maxSizeBiome);
  int endDesert = startDesert + getRandomInt(rng, minSizeBiome, maxSizeBiome);

  if (endDesert > size.first)
    endDesert = size.first;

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

    for (int y = 0; y < size.second; y++) {
      Block *b = &(mapGame.getBlockUnsafe(x, y));

      if (b->type == Block::grassBlock || b->type == Block::dirt)
        b->type = Block::sand;

      if (triangleStoneY > y && (b->type == Block::stone || b->type == Block::gold))
        b->type = getRandomChance(rng, 0.02f) ? Block::gold : Block::sandStone;
    }
  }
}

static void makeCave(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> size,
                     const int &stoneHeight) {
  const int startY = std::clamp(stoneHeight, 0, (int)size.second);
  const int noiseHeight = size.second - startY;
  constexpr float caveThreshold = 0.4f;

  if (noiseHeight <= 0)
    return;

  std::unique_ptr<FastNoiseSIMD> caveNoiseGenerator(FastNoiseSIMD::NewFastNoiseSIMD());

  // Set Generator
  caveNoiseGenerator->SetSeed(seed++);
  caveNoiseGenerator->SetNoiseType(FastNoiseSIMD::NoiseType::PerlinFractal);
  caveNoiseGenerator->SetFractalOctaves(3);
  caveNoiseGenerator->SetFrequency(0.02f);

  // Generate noise
  float *caveNoise = FastNoiseSIMD::GetEmptySet(size.first * noiseHeight);
  caveNoiseGenerator->FillNoiseSet(caveNoise, 0, 0, 0, noiseHeight, size.first, 1);

  // convert the range from [-1, 1] to [0, 1]
  for (int i = 0; i < size.first * noiseHeight; i++)
    caveNoise[i] = (caveNoise[i] + 1) / 2;

  // Make cave
  for (int y = 0; y < noiseHeight; y++)
    for (int x = 0; x < size.first; x++)

      if (caveNoise[x + y * size.first] < caveThreshold)
        mapGame.getBlockUnsafe(x, y + startY).type = Block::air;

  FastNoiseSIMD::FreeNoiseSet(caveNoise);
}

void generateWorld(MapGame &mapGame, int seed) {
  constexpr std::pair<size_t, size_t> size = {900, 500};
  std::ranlux24_base rng(seed);

  // Create empty map
  mapGame.create(size.first, size.second);

  // Generate Noise
  float *dirtNoise = simplexFractalmaker(seed, 1, 0.002f, size.first);
  float *stoneNoise = simplexFractalmaker(seed, 4, 0.002f, size.first);
  float *hillNoise = simplexFractalmaker(seed, 3, 0.015f, size.first);
  float *maskNoise = simplexFractalmaker(seed, 1, 0.004f, size.first);

  // Dirt stone and hill var
  constexpr int dirtOffsetStart = 2;
  constexpr int dirtOffsetEnd = 35;

  constexpr int stoneHeight = 80;

  constexpr float hillThreshold = 0.5f; // higher = rarer hills
  constexpr float hillFullAt = 1.f;     // mask value where hills reach full height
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

  // Delete Noise data
  FastNoiseSIMD::FreeNoiseSet(dirtNoise);
  FastNoiseSIMD::FreeNoiseSet(stoneNoise);
  FastNoiseSIMD::FreeNoiseSet(hillNoise);
  FastNoiseSIMD::FreeNoiseSet(maskNoise);

  return;
}
