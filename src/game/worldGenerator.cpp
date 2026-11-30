#include "mapGame.hpp"
#include "randomGen.hpp"
#include <blocks.hpp>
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

void makeDesertBiome(MapGame &mapGame, const int &w, const int &h, int &seed,
                     const int &stoneHeight) {

  std::ranlux24_base rng(seed);
  const int startY = std::clamp(stoneHeight, 0, h);
  const int maxSizeBiome = w / 5;
  const int minSizeBiome = w / 8;

  int startDesert = getRandomInt(rng, 10, w - maxSizeBiome);
  int endDesert = startDesert + getRandomInt(rng, minSizeBiome, maxSizeBiome);

  if (endDesert > w)
    endDesert = w;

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

    for (int y = 0; y < h; y++) {
      Block *b = &(mapGame.getBlockUnsafe(x, y));

      if (b->type == Block::grassBlock || b->type == Block::dirt)
        b->type = Block::sand;

      if (triangleStoneY > y && (b->type == Block::stone || b->type == Block::gold))
        b->type = getRandomChance(rng, 0.02f) ? Block::gold : Block::sandStone;
    }
  }
}

static void makeCave(MapGame &mapGame, int &seed, const int &w, const int &h,
                     const int &stoneHeight) {
  const int startY = std::clamp(stoneHeight, 0, h);
  const int noiseHeight = h - startY;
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
  float *caveNoise = FastNoiseSIMD::GetEmptySet(w * noiseHeight);
  caveNoiseGenerator->FillNoiseSet(caveNoise, 0, 0, 0, noiseHeight, w, 1);

  // convert the range from [-1, 1] to [0, 1]
  for (int i = 0; i < w * noiseHeight; i++)
    caveNoise[i] = (caveNoise[i] + 1) / 2;

  // Make cave
  for (int y = 0; y < noiseHeight; y++)
    for (int x = 0; x < w; x++)

      if (caveNoise[x + y * w] < caveThreshold)
        mapGame.getBlockUnsafe(x, y + startY).type = Block::air;

  FastNoiseSIMD::FreeNoiseSet(caveNoise);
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
  constexpr int dirtOffsetStart = 2;
  constexpr int dirtOffsetEnd = 35;

  constexpr int stoneHeight = 80;

  constexpr float hillThreshold = 0.5f; // higher = rarer hills
  constexpr float hillFullAt = 1.f;     // mask value where hills reach full height
  constexpr int hillMaxHeight = 100;

  for (size_t x = 0; x < w; ++x) {
    float hillMask = smoothstep(hillThreshold, hillFullAt, maskNoise[x]);
    int hillHeight = hillMask * hillMaxHeight * hillNoise[x];

    int currentStoneHeight = dirtOffsetEnd + stoneHeight * stoneNoise[x];
    int grassHeight = dirtOffsetStart + (dirtOffsetEnd - dirtOffsetStart) * dirtNoise[x];

    grassHeight = stoneHeight - grassHeight - hillHeight;

    for (size_t y = 0; y < h; ++y) {
      Block *b = &(mapGame.getBlockUnsafe(x, y));

      if (y > grassHeight)
        b->type = Block::dirt;

      if (y == grassHeight)
        b->type = Block::grassBlock;

      if (y >= currentStoneHeight)
        b->type = getRandomChance(rng, 0.01f) ? Block::gold : Block::stone;
    }
  }

  makeDesertBiome(mapGame, w, h, seed, stoneHeight);
  makeCave(mapGame, seed, w, h, stoneHeight);

  // Delete Noise data
  FastNoiseSIMD::FreeNoiseSet(dirtNoise);
  FastNoiseSIMD::FreeNoiseSet(stoneNoise);
  FastNoiseSIMD::FreeNoiseSet(hillNoise);
  FastNoiseSIMD::FreeNoiseSet(maskNoise);

  return;
}
