#pragma once
#include <mapGame.hpp>

void makeCave(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> size,
              const int &stoneHeight);

void makeTunnels(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> size,
                 const int &stoneHeight);
