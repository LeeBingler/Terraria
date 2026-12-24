#include <mapGame.hpp>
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

static float smoothstep(float a, float b, float v) {
  float t = std::clamp((v - a) / (b - a), 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

bool makeMountains(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> &size,
                   const int &grassHeight) {
  // mask: very slow noise, decides WHERE mountain ranges are
  float *maskNoise = simplexFractal1Dmaker(seed, 1, 0.0002f, size.first);
  // shape: more octaves, gives the jagged peaks
  float *shapeNoise = simplexFractal1Dmaker(seed, 4, 0.008f, size.first);

  const int mountainMaxSize = grassHeight * 3 / 4;

  for (size_t x = 0; x < size.first; ++x) {
    float mask = smoothstep(0.70f, 0.80f, maskNoise[x]);
    float shape = smoothstep(0.25f, 0.75f, shapeNoise[x]);
    int rise = mountainMaxSize * mask * shape;

    if (rise <= 0)
      continue;

    // Find the current surface (first non-air block, from the top)
    size_t surface = 0;
    while (surface < size.second && mapGame.getBlockUnsafe(x, surface).type != Block::stone)
      ++surface;

    if (surface >= size.second)
      continue;

    const int top = std::max(0, (int)surface - rise);
    const int realRise = (int)surface - top;

    // Fill with stone from the new peak down to the existing stone layer
    for (size_t y = top; y < size.second; ++y) {
      Block &b = mapGame.getBlockUnsafe(x, y);

      if (b.type == Block::stone)
        break;

      b.type = Block::stone;
    }
  }

  FastNoiseSIMD::FreeNoiseSet(maskNoise);
  FastNoiseSIMD::FreeNoiseSet(shapeNoise);
  return true;
}

bool makeHills(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> &size,
               const int &grassHeight) {
  std::ranlux24_base rng(seed++);
  float *dirtNoise = simplexFractal1Dmaker(seed, 4, 0.002f, size.first);
  const int hillMaxSize = grassHeight / 3;
  int height = grassHeight;

  for (size_t x = 0; x < size.first; ++x) {
    height = grassHeight - hillMaxSize * dirtNoise[x];

    for (size_t y = 0; y < size.second; ++y) {
      Block *b = &(mapGame.getBlockUnsafe(x, y));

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

bool makeFlatWorld(MapGame &mapGame, const std::pair<size_t, size_t> &size, const int grassHeight,
                   const int stoneHeight) {
  for (size_t x = 0; x < size.first; ++x) {
    for (size_t y = 0; y < size.second; ++y) {
      Block *b = &(mapGame.getBlockUnsafe(x, y));

      if (y > grassHeight)
        b->type = Block::dirt;

      if (y == grassHeight)
        b->type = Block::grassBlock;

      if (y >= stoneHeight)
        b->type = Block::stone;
    }
  }

  return true;
}

void generateWorld(MapGame &mapGame, int seed) {
  constexpr std::pair<size_t, size_t> size = {900, 500};
  std::ranlux24_base rng(seed);

  // Create empty map
  mapGame.create(size.first, size.second);

  const int grassHeight = size.second / 3;
  const int stoneHeight = grassHeight + 10;
  makeFlatWorld(mapGame, size, grassHeight, stoneHeight);
  makeHills(mapGame, seed, size, grassHeight);
  makeMountains(mapGame, seed, size, grassHeight);

  makeDesertBiome(mapGame, size, seed, stoneHeight);
  makeCave(mapGame, seed, size, stoneHeight);

  /*
  const int nbPerlinWorms = getRandomInt(rng, 10, 20);
  makePerlinWorms(mapGame, seed, size, stoneHeight, nbPerlinWorms);
  */
  makeTree(mapGame, seed);
}
