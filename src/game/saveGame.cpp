#include <fstream>
#include <iostream>
#include <saveGame.hpp>
#include <string>

struct BlockSaveRepresentation1 {
  std::uint16_t type = 0;
  std::uint16_t variation = 0;
  bool isBackground() { return type > Block::BLOCK_BACKGROUND; };

  Block toBlock() {
    Block b;
    b.type = this->type;
    b.variation = this->variation;
    return b;
  }
};

const int VERSION = 1;

BlockSaveRepresentation1 toBlockRepresentation(Block &b) {
  BlockSaveRepresentation1 rez;
  rez.type = b.type;

  return rez;
}

bool saveBlockDataToFile(std::vector<Block> &blocks, const int &w, const int &h,
                         const char *filename) {

  if (!filename || filename[0] == '\0') {
    std::cerr << "saveBlockDataToFile: filename Incorrect.\n";
    return false;
  }

  if (blocks.size() != w * h) {
    std::cerr
        << "saveBlockDataToFile: blocks size does not match the width and height of the map.\n";
    return false;
  }

  std::ofstream f(filename, std::ofstream::binary);
  if (!f.is_open()) {
    std::cerr << "saveBlockDataToFile: cannot open the file " << filename << ".\n";
    return false;
  }

  f.write((const char *)&VERSION, sizeof(VERSION));
  f.write((const char *)&w, sizeof(w));
  f.write((const char *)&h, sizeof(h));

  for (int i = 0; i < blocks.size(); i++) {
    auto b = toBlockRepresentation(blocks[i]);
    f.write((const char *)&b, sizeof(b));
  }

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

  int readVersion = 1;

  if (!f.read((char *)&readVersion, sizeof(readVersion))) {
    std::cerr << "loadBlockDataFromFile: failed to read version of the save.\n";
    w = h = 0;
    return false;
  }

  if (!f.read((char *)&w, sizeof(w)) || !f.read((char *)&h, sizeof(h))) {
    std::cerr << "loadBlockDataFromFile: failed to read size map.\n";
    w = h = 0;
    return false;
  }

  if (w <= 0 || w > 10000 || h <= 0 || h > 10000) {
    std::cerr << "loadBlockDataFromFile: data corrupt (bad size).\n";
    w = h = 0;
    return false;
  }

  size_t count = w * h;
  blocks.resize(count);

  switch (readVersion) {

  case 1: {

    size_t nbBlock = w * h;
    blocks.resize(nbBlock);

    for (int i = 0; i < nbBlock; i++) {
      BlockSaveRepresentation1 read;

      if (!f.read((char *)&read, sizeof(read))) {
        w = h = 0;
        f.close();
        return false;
      }

      blocks[i] = read.toBlock();
    }

    break;
  }

  default: {
    w = h = 0;
    f.close();
    return false;
  }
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
