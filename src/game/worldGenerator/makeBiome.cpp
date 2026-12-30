#include <worldGenerator/makeBiome.hpp>
#include <mapGame.hpp>
#include <randomGen.hpp>
#include <blocks.hpp>

#include <algorithm>

void makeDesertBiome(MapGame &mapGame, const std::pair<size_t, size_t> size, int &seed,
                     const int &stoneHeight) {

  std::ranlux24_base rng(seed++);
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
        b->type = getRandomChance(rng, 0.02f) ? Block::sandRuby : Block::sandStone;
    }
  }
}

void makeSnowBiome(MapGame &mapGame, const std::pair<size_t, size_t> size, int &seed,
                   const int &stoneHeight) {

  std::ranlux24_base rng(seed++);
  const int startY = std::clamp(stoneHeight, 0, (int)size.second);
  const int maxSizeBiome = size.first / 5;
  const int minSizeBiome = size.first / 8;

  int startSnow = getRandomInt(rng, 10, size.first - maxSizeBiome);
  int endSnow = startSnow + getRandomInt(rng, minSizeBiome, maxSizeBiome);

  if (endSnow > size.first)
    endSnow = size.first;

  const int midSnow = (startSnow + endSnow) / 2;
  const int midWidthSnow = (endSnow - startSnow) / 2;
  const int desertStoneEnd = (endSnow - startSnow) + startY;

  int distFromCenter;
  float desertDistance;
  int triangleStoneY;

  for (int x = startSnow; x < endSnow; x++) {
    distFromCenter = std::abs(x - midSnow);
    desertDistance = std::pow(1 - distFromCenter / float(midWidthSnow), 0.5f);
    triangleStoneY = startY + desertDistance * desertStoneEnd;

    for (int y = 0; y < size.second; y++) {
      Block *b = &(mapGame.getBlockUnsafe(x, y));

      if (b->type == Block::grassBlock || b->type == Block::dirt)
        b->type = Block::snow;

      if (triangleStoneY > y && (b->type == Block::stone || b->type == Block::gold))
        b->type = getRandomChance(rng, 0.02f) ? Block::blueRubyBlock : Block::ice;
    }
  }
}
