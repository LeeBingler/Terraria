#include "mapGame.hpp"
#include "randomGen.hpp"
#include "raylib.h"
#include "saveGame.hpp"
#include "structure.hpp"
#include <blocks.hpp>
#include <worldGenerator/worldGenerator.hpp>
#include <memory>
#include <FastNoiseSIMD.h>

#include <cmath>
#include <cstddef>
#include <utility>
#include <random>
#include <algorithm>
#include <iostream>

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

static float *simplexPerlin2Dmaker(int &seed, int octave, float frequency,
                                   std::pair<size_t, size_t> size) {
  std::unique_ptr<FastNoiseSIMD> noiseGenerator(FastNoiseSIMD::NewFastNoiseSIMD());
  float *noise;

  noiseGenerator->SetSeed(seed++);

  noiseGenerator->SetNoiseType(FastNoiseSIMD::NoiseType::PerlinFractal);

  noiseGenerator->SetFractalOctaves(octave);
  noiseGenerator->SetFrequency(frequency);

  noise = FastNoiseSIMD::GetEmptySet(size.first * size.second);
  noiseGenerator->FillNoiseSet(noise, 0, 0, 0, size.second, size.first, 1);

  // convert the range from [-1, 1] to [0, 1]
  for (int i = 0; i < size.first * size.second; i++)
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
  const int startY = std::clamp(stoneHeight, 0, (int)size.second) + 10;
  const int noiseHeight = size.second - startY;
  constexpr float caveThreshold = 0.4f;

  if (noiseHeight <= 0)
    return;

  std::unique_ptr<FastNoiseSIMD> caveNoiseGenerator(FastNoiseSIMD::NewFastNoiseSIMD());

  // Generate noise
  float *caveNoise = simplexPerlin2Dmaker(seed, 3, 0.02f, {size.first, noiseHeight});

  // Make cave
  for (int y = 0; y < noiseHeight; y++)
    for (int x = 0; x < size.first; x++)

      if (caveNoise[x + y * size.first] < caveThreshold)
        mapGame.getBlockUnsafe(x, y + startY).type = Block::air;

  FastNoiseSIMD::FreeNoiseSet(caveNoise);
}

static void carvePerlinWorms(MapGame &mapGame, std::pair<size_t, size_t> &pos,
                             const int &radiusWorms) {

  for (int x = -radiusWorms; x < radiusWorms; x++) {
    for (int y = -radiusWorms; y < radiusWorms; y++) {
      float distance = std::sqrt(x * x + y * y);

      Block *b = mapGame.getBlock(x + pos.first, y + pos.second);
      if (b && distance < radiusWorms)
        b->type = Block::air;
    }
  }
}

static void makePerlinWorms(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> size,
                            const int &stoneHeight, const int nbWorms) {
  std::ranlux24_base rng(seed++);

  const float maxTurnRate = 0.3f;
  double currentAngle = getRandomFloat(rng, 0.01, 2.0);

  // Set noise generator
  std::unique_ptr<FastNoiseSIMD> noiseGenerator(FastNoiseSIMD::NewFastNoiseSIMD());
  noiseGenerator->SetSeed(seed++);

  noiseGenerator->SetNoiseType(FastNoiseSIMD::NoiseType::PerlinFractal);

  noiseGenerator->SetFractalOctaves(1);
  noiseGenerator->SetFrequency(0.02f);

  // Generate Noise
  float *noise = FastNoiseSIMD::GetEmptySet(size.first * size.second);
  noiseGenerator->FillNoiseSet(noise, 0, 0, 0, size.second, size.first, 1);

  std::pair<size_t, size_t> pos;
  int radiusWorms;
  int length;
  int speed;

  for (int nb = 0; nb < nbWorms; nb++) {

    pos.first = getRandomInt(rng, 0, size.first);
    pos.second = getRandomInt(rng, stoneHeight, size.second);
    radiusWorms = getRandomInt(rng, 5, 10);
    length = getRandomInt(rng, 30, 60);
    speed = getRandomInt(rng, 2, 5);

    for (int i = 0; i < length; i++) {
      currentAngle += noise[i] * maxTurnRate;

      pos.first += std::cos(currentAngle) * speed;
      pos.second += std::sin(currentAngle) * speed;

      carvePerlinWorms(mapGame, pos, radiusWorms);
    }
  }

  FastNoiseSIMD::FreeNoiseSet(noise);
}

bool addTree(MapGame &mapgame, int &seed) {
  std::ranlux24_base rng(seed++);
  Structure treeStructure;
  if (!loadBlockDataFromFile(treeStructure.structureData, treeStructure.w, treeStructure.h,
                             RESOURCES_PATH "structures/tree.bin")) {
    std::cerr << "unable to open tree file." << std::endl;
    return false;
  }

  for (int x = 0; x < mapgame.w; x++) {
    if (getRandomChance(rng, 0.02)) {
      for (int y = 0; y < mapgame.h; y++) {
        Block b = mapgame.getBlockUnsafe(x, y);
        if (b.type == Block::air)
          continue;
        else if (b.type == Block::grassBlock) {
          Vector2 spawnPos{(float)x, (float)y};
          spawnPos.x -= treeStructure.w / 2.f;
          spawnPos.y -= treeStructure.h;

          treeStructure.pasteIntoMap(mapgame, spawnPos);
          x += 3;
        } else {
          break;
        }
      }
    }
  }

  return true;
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

  addTree(mapGame, seed);

  // Delete Noise data
  FastNoiseSIMD::FreeNoiseSet(dirtNoise);
  FastNoiseSIMD::FreeNoiseSet(stoneNoise);
  FastNoiseSIMD::FreeNoiseSet(hillNoise);
  FastNoiseSIMD::FreeNoiseSet(maskNoise);
}
