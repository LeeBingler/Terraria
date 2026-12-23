#include <fstream>
#include <iostream>
#include <saveGame.hpp>
#include <string>

bool saveBlockDataToFile(std::vector<Block> blocks, const int &w, const int &h,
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

bool loadBlockDataFromFile(std::vector<Block> &blocks, int &w, int &h, const char *filename) {
  if (!filename || filename[0] == '\0') {
    std::cerr << "loadBlockDataFromFile: filename Incorrect.\n";
    return false;
  }

  blocks.clear();

  std::ifstream f(filename);

  if (!f.is_open()) {
    std::cerr << "loadBlockDataFromFile: unable to open file.\n";
    return false;
  }

  if (!f.read((char *)&w, sizeof(w)) || !f.read((char *)&h, sizeof(h))) {
    std::cerr << "loadBlockDataFromFile: failed to read size map.\n";
    return false;
  }

  if (w <= 0 || w > 10000 || h <= 0 || h > 10000) {
    std::cerr << "loadBlockDataFromFile: data corrupt (bad size).\n";
    return false;
  }

  size_t count = w * h;
  blocks.resize(count);

  if (!f.read((char *)blocks.data(), sizeof(Block) * count)) {
    w = 0;
    h = 0;
    blocks.clear();

    std::cerr << "loadBlockDataFromFile: failed to read blocks (read " << f.gcount() << " of "
              << sizeof(Block) * count << " bytes).\n";
    f.close();
    return false;
  }

  f.close();

  return true;
}

bool writeEntireFile(const char *fileName, const void *data, size_t size) {
  std::ofstream file(fileName, std::ofstream::binary);

  if (!file.is_open()) {
    std::cerr << "Unable to open file : " << fileName << ".";
    return false;
  }

  file.write((char *)data, size);

  file.close();

  return true;
}

bool readEntireFile(const char *fileName, std::string &data) {
  std::ifstream file(fileName, std::ifstream::binary);

  data.clear();

  if (!file.is_open()) {
    std::cerr << "Unable to open file : " << fileName << ".";
    return false;
  }

  std::string line;
  while (std::getline(file, line))
    data += line;

  file.close();
  return true;
}
