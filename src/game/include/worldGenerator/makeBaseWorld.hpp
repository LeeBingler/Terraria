#pragma once

#include <mapGame.hpp>
#include <cstddef>

bool makeMountains(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> &size,
                   const int &grassHeight);

bool makeHills(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> &size,
               const int &grassHeight);

bool makeFlatWorld(MapGame &mapGame, const std::pair<size_t, size_t> &size, const int grassHeight,
                   const int stoneHeight);
