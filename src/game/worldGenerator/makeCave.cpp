#include <worldGenerator/makeCave.hpp>

#include <memory>
#include <FastNoiseSIMD.h>
#include <algorithm>

static float *simplexFractal2Dmaker(int &seed, int octave, float frequency,
                                    std::pair<size_t, size_t> size) {
  std::unique_ptr<FastNoiseSIMD> noiseGenerator(FastNoiseSIMD::NewFastNoiseSIMD());
  float *noise;

  noiseGenerator->SetSeed(seed++);

  noiseGenerator->SetNoiseType(FastNoiseSIMD::NoiseType::SimplexFractal);

  noiseGenerator->SetFractalOctaves(octave);
  noiseGenerator->SetFrequency(frequency);

  noise = FastNoiseSIMD::GetEmptySet(size.first * size.second);
  noiseGenerator->FillNoiseSet(noise, 0, 0, 0, size.first, size.second, 1);

  return noise;
}

void makeTunnels(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> size,
                 const int &stoneHeight) {
  const int startY = std::clamp(stoneHeight, 0, (int)size.second) + 10;
  const int noiseHeight = size.second - startY;

  if (noiseHeight <= 0)
    return;

  std::unique_ptr<FastNoiseSIMD> caveNoiseGenerator(FastNoiseSIMD::NewFastNoiseSIMD());

  // Generate noise
  float *tunnelsNoise = simplexFractal2Dmaker(seed, 3, 0.035f, {size.first, noiseHeight});

  // Make cave
  for (int x = 0; x < size.first; ++x) {
    for (int y = 0; y < noiseHeight; ++y) {
      // TODO: Make the width of the tunnels more random
      const float depth = y / (float)noiseHeight; // 0 at the stone line, 1 at the bottom
      const float width = 0.07f + 0.04f * depth;  // tunnels get wider deeper down

      if (std::abs(tunnelsNoise[x * noiseHeight + y]) < width) // raw [-1, 1] value, no remap
        mapGame.getBlockUnsafe(x, y + startY).type = Block::air;
    }
  }

  FastNoiseSIMD::FreeNoiseSet(tunnelsNoise);
}

void makeCave(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> size,
              const int &stoneHeight) {
  const int startY = std::clamp(stoneHeight, 0, (int)size.second) + 10;
  const int noiseHeight = size.second - startY;
  constexpr float caveThreshold = 0.25f;

  if (noiseHeight <= 0)
    return;

  std::unique_ptr<FastNoiseSIMD> caveNoiseGenerator(FastNoiseSIMD::NewFastNoiseSIMD());

  // Generate noise
  float *caveNoise = simplexFractal2Dmaker(seed, 3, 0.035f, {size.first, noiseHeight});

  // convert the range from [-1, 1] to [0, 1]
  for (int i = 0; i < size.first * noiseHeight; i++)
    caveNoise[i] = (caveNoise[i] + 1) / 2;

  // Make cave
  for (int x = 0; x < size.first; ++x) {
    for (int y = 0; y < noiseHeight; ++y) {
      if (caveNoise[x * noiseHeight + y] < caveThreshold)
        mapGame.getBlockUnsafe(x, y + startY).type = Block::air;
    }
  }

  FastNoiseSIMD::FreeNoiseSet(caveNoise);
}
