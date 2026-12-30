#include <worldGenerator/makeCave.hpp>

#include <memory>
#include <FastNoiseSIMD.h>
#include <algorithm>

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

void makeCave(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> size,
              const int &stoneHeight) {
  const int startY = std::clamp(stoneHeight, 0, (int)size.second) + 10;
  const int noiseHeight = size.second - startY;
  constexpr float caveThreshold = 0.4f;

  if (noiseHeight <= 0)
    return;

  std::unique_ptr<FastNoiseSIMD> caveNoiseGenerator(FastNoiseSIMD::NewFastNoiseSIMD());

  // Generate noise
  // float *caveNoise = simplexPerlin2Dmaker(seed, 3, 0.02f, {size.first, noiseHeight});

  std::unique_ptr<FastNoiseSIMD> noiseGenerator(FastNoiseSIMD::NewFastNoiseSIMD());

  noiseGenerator->SetSeed(seed++);

  noiseGenerator->SetNoiseType(FastNoiseSIMD::NoiseType::SimplexFractal);
  noiseGenerator->SetFractalOctaves(3);
  noiseGenerator->SetFrequency(0.035f);

  float *noise = FastNoiseSIMD::GetEmptySet(size.first * size.second);
  noiseGenerator->FillNoiseSet(noise, 0, 0, 0, noiseHeight, size.first, 1);

  // convert the range from [-1, 1] to [0, 1]
  for (int i = 0; i < size.first * size.second; i++)
    noise[i] = (noise[i] + 1) / 2;

  // Make cave
  for (int y = 0; y < noiseHeight; y++)
    for (int x = 0; x < size.first; x++)

      if (noise[x + y * size.first] < caveThreshold)
        mapGame.getBlockUnsafe(x, y + startY).type = Block::air;

  FastNoiseSIMD::FreeNoiseSet(noise);
}

// PERLIN WORMS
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

void makePerlinWorms(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> size,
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
