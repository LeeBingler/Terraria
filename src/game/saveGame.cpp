#include <fstream>
#include <iostream>
#include <saveGame.hpp>

bool saveBlockDataToFile(std::vector<Block> blocks, const int w, const int h,
                         const char *filename) {

  if (!filename || filename[0] == '\0') {
    std::cerr << "saveBlockDataToFile: filename Incorrect.\n";
    return false;
  }

  if (blocks.empty() || blocks.size() != w * h) {
    std::cerr
        << "saveBlockDataToFile: blocks size does not match the width and height of the map.\n";
    return false;
  }

  std::ofstream f(filename, std::ofstream::binary);
  if (!f.is_open()) {
    std::cerr << "saveBlockDataToFile: cannot open the file " << filename << ".\n";
    return false;
  }

  f.write((const char *)&w, sizeof(w));
  f.write((const char *)&h, sizeof(h));
  f.write((const char *)blocks.data(), sizeof(Block) * blocks.size());

  f.close();
  return true;
}
