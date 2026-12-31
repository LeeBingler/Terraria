#pragma once

#include <mapGame.hpp>
#include <cstddef>

void addMineralCore(MapGame &mapGame, int &seed, const std::pair<size_t, size_t> size,
                    const int &stoneHeight);
