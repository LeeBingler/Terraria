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

  makeDesertBiome(mapGame, size, seed, stoneHeight);
  makeCave(mapGame, seed, size, stoneHeight);

  const int nbPerlinWorms = getRandomInt(rng, 10, 20);
  makePerlinWorms(mapGame, seed, size, stoneHeight, nbPerlinWorms);

  makeTree(mapGame, seed);
}
