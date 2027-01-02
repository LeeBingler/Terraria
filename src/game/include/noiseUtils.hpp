#pragma once

#include <memory>
#include <FastNoiseSIMD.h>

float *simplexFractal1Dmaker(int &seed, int octave, float frequency, size_t w);

float *simplexFractal2Dmaker(int &seed, int octave, float frequency,
                             std::pair<size_t, size_t> size);
