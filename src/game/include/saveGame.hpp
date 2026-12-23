#pragma once

#include <vector>
#include <blocks.hpp>

bool saveBlockDataToFile(std::vector<Block> &blocks, const int &w, const int &h,
                         const char *filename);
bool loadBlockDataFromFile(std::vector<Block> &blocks, int &w, int &h, const char *filename);

bool writeEntireFile(const char *fileName, const void *data, size_t size);

bool readEntireFile(const char *fileName, std::string &data);
