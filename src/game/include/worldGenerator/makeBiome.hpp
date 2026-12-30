#pragma once
#include <utility>
#include <cstddef>
#include <mapGame.hpp>

void makeDesertBiome(MapGame &mapGame, const std::pair<size_t, size_t> size, int &seed,
                     const int &stoneHeight);

void makeSnowBiome(MapGame &mapGame, const std::pair<size_t, size_t> size, int &seed,
                   const int &stoneHeight);
