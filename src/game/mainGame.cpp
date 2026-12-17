#include <structure.hpp>
#include <mainGame.hpp>
#include <mapGame.hpp>
#include <assetsManager.hpp>
#include <blocks.hpp>
#include <helpers.hpp>
#include <utility>
#include <worldGenerator.hpp>
#include <saveGame.hpp>

#include <raylib.h>
#include <raymath.h>
#include <imgui.h>
#include <rlImGui.h>

#include <iostream>
#include <cmath>
#include <cstdint>

struct GameData {
  double positionX = 0;
  double positionY = 0;
  const float blockSize = 1;

  int blockType = Block::air;

  Camera2D camera;
  float cameraSpeed = 1;
  bool showImGUI = true;

  MapGame mapGame;

  Structure copyStructure;
  Vector2 startSelection = {};
  Vector2 endSelection = {};
  char saveName[100] = {};
} gamedata;

AssetsManager assetManager;

GameData &getGameData() { return gamedata; }

bool gameInit() {
  // Assets
  assetManager.loadAll();

  // Map
  generateWorld(gamedata.mapGame, 1234);

  // Camera
  gamedata.camera.target = {240, 40};
  gamedata.camera.zoom = 100;
  gamedata.camera.rotation = 0;

  return true;
}

void handleCameraMovement(double deltatime) {
  if (IsKeyDown(KEY_UP))
    gamedata.camera.target.y -= gamedata.cameraSpeed * deltatime;
  if (IsKeyDown(KEY_DOWN))
    gamedata.camera.target.y += gamedata.cameraSpeed * deltatime;
  if (IsKeyDown(KEY_RIGHT))
    gamedata.camera.target.x += gamedata.cameraSpeed * deltatime;
  if (IsKeyDown(KEY_LEFT))
    gamedata.camera.target.x -= gamedata.cameraSpeed * deltatime;

  float mouseWheelMovement = GetMouseWheelMove();
  gamedata.camera.zoom += mouseWheelMovement;
}

void handleMouseUpdateBlock(int blockX, int blockY) {
  if (!gamedata.showImGUI)
    return;

  if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
    auto block = gamedata.mapGame.getBlock(blockX, blockY);

    if (block)
      *block = {};

    block = gamedata.mapGame.getBlockBg(blockX, blockY);

    if (block)
      *block = {};
  }

  if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
    Block *block = {};

    if (gamedata.blockType < 0)
      gamedata.blockType = 0;
    if (gamedata.blockType >= Block::BLOCKS_COUNT)
      gamedata.blockType = Block::BLOCKS_COUNT - 1;

    if (gamedata.blockType < Block::BLOCK_BACKGROUND)
      block = gamedata.mapGame.getBlock(blockX, blockY);
    else
      block = gamedata.mapGame.getBlockBg(blockX, blockY);

    if (block)
      block->type = gamedata.blockType;
  }

  if (IsMouseButtonDown(MOUSE_MIDDLE_BUTTON)) {
    Block *block = nullptr;

    if (gamedata.blockType < Block::BLOCK_BACKGROUND)
      block = gamedata.mapGame.getBlock(blockX, blockY);
    else
      block = gamedata.mapGame.getBlockBg(blockX, blockY);

    if (block)
      gamedata.blockType = block->type;
  }

  // Structure Copy/Paste
  if (IsKeyDown(KEY_ONE)) {
    gamedata.startSelection = Vector2{(float)blockX, (float)blockY};
    std::cout << "StartSelection: " << blockX << " - " << blockY << std::endl;
  }

  if (IsKeyDown(KEY_TWO)) {
    gamedata.endSelection = Vector2{(float)blockX, (float)blockY};
    std::cout << "EndSelection: " << blockX << " - " << blockY << std::endl;
  }

  if (gamedata.startSelection.x > gamedata.endSelection.x)
    std::swap(gamedata.startSelection.x, gamedata.endSelection.x);
  if (gamedata.startSelection.y > gamedata.endSelection.y)
    std::swap(gamedata.startSelection.y, gamedata.endSelection.y);

  if (IsKeyDown(KEY_THREE)) {
    gamedata.copyStructure.pasteIntoMap(gamedata.mapGame, Vector2{(float)blockX, (float)blockY});
    std::cout << "PASTE" << std::endl;
  }
}

void handleKeyboardBlock() {
  // GUI
  if (IsKeyDown(KEY_F11))
    gamedata.showImGUI = !gamedata.showImGUI;
}

void drawMap() {
  // Get border of screen to render only what we see
  Vector2 topLeftView = GetScreenToWorld2D({0, 0}, gamedata.camera);
  Vector2 bottomRightView =
      GetScreenToWorld2D({(float)GetScreenWidth(), (float)GetScreenHeight()}, gamedata.camera);

  int startViewX = (int)floorf(topLeftView.x - 1);
  int endViewX = (int)ceilf(bottomRightView.x - 1);
  int startViewY = (int)floorf(topLeftView.y - 1);
  int endViewY = (int)ceilf(bottomRightView.y - 1);

  startViewX = Clamp(startViewX, 0, gamedata.mapGame.w - 1);
  endViewX = Clamp(endViewX, 0, gamedata.mapGame.w - 1);

  startViewY = Clamp(startViewY, 0, gamedata.mapGame.h - 1);
  endViewY = Clamp(endViewY, 0, gamedata.mapGame.h - 1);

  // Drawing map
  for (int y = startViewY; y <= endViewY; ++y) {
    for (int x = startViewX; x <= endViewX; ++x) {
      auto block = gamedata.mapGame.getBlockUnsafe(x, y);
      auto blockBg = gamedata.mapGame.getBlockUnsafeBg(x, y);
      const float positionX = x * gamedata.blockSize;
      const float positionY = y * gamedata.blockSize;

      // Drawing background block
      if (blockBg.type != Block::air) {

        DrawTexturePro(assetManager.blockTextures,
                       getTextureAtlas(blockBg.type - 1, blockBg.variation, 32, 32),
                       {positionX, positionY, gamedata.blockSize, gamedata.blockSize}, {}, 0,
                       WHITE);
      }

      // Drawing front block
      if (block.type != Block::air && block.type != Block::woodLog) {

        DrawTexturePro(
            assetManager.blockTextures, getTextureAtlas(block.type, block.variation, 32, 32),
            {positionX, positionY, gamedata.blockSize, gamedata.blockSize}, {}, 0, WHITE);

        // Draw woolLog
      } else if (block.type == Block::woodLog) {
        const auto blockUp = gamedata.mapGame.getBlock(x, y - 1);
        const auto blockDown = gamedata.mapGame.getBlock(x, y + 1);
        const auto blockRight = gamedata.mapGame.getBlock(x + 1, y);
        const auto blockLeft = gamedata.mapGame.getBlock(x - 1, y);

        const bool hasVertical = blockDown && blockUp;
        const bool hasHorizontal = blockLeft && blockRight;

        // Middle trunc without leaves
        int tiles = 0;

        // Base trunc
        if (hasVertical && blockDown->type != Block::air && blockDown->type != Block::woodLog) {

          // Base trunc without wood up
          if (blockUp->type != Block::woodLog)
            tiles = 7;

          // Base trunc
          else
            tiles = 4;

          // Middle trunc
        } else if (hasVertical && hasHorizontal && blockUp->type == Block::woodLog &&
                   blockDown->type == Block::woodLog) {

          // Middle trunc leaves only right
          if (blockRight->type == Block::leaves && blockLeft->type != Block::leaves)
            tiles = 2;

          // Middle trunc leaves only left
          else if (blockRight->type != Block::leaves && blockLeft->type == Block::leaves)
            tiles = 3;

          // Middle trunc leaves two sides
          else if (blockRight->type == Block::leaves && blockLeft->type == Block::leaves)
            tiles = 1;

          // Top Trunc
        } else if (hasVertical && hasHorizontal && blockDown->type == Block::woodLog &&
                   blockUp->type != Block::woodLog) {

          // Top trunc with leaves
          if (blockLeft->type == Block::leaves && blockRight->type == Block::leaves &&
              blockUp->type == Block::leaves)
            tiles = 5;

          // Top trunc without leaves
          else
            tiles = 6;
        }

        DrawTexturePro(assetManager.treeTextures, getTextureAtlas(tiles, block.variation, 32, 32),
                       {positionX, positionY, gamedata.blockSize, gamedata.blockSize}, {}, 0,
                       WHITE);
      }
    }
  }
}

void ImGUIHandler() {
  if (!gamedata.showImGUI)
    return;

  ImGui::Begin("Game Control");
  ImGui::SliderFloat("Camera Speed", &gamedata.cameraSpeed, 5, 100);

  ImGui::Separator();

  if (ImGui::Button("Copy")) {
    gamedata.copyStructure.copyFromMap(gamedata.mapGame, gamedata.startSelection,
                                       gamedata.endSelection);
    std::cout << "COPY" << std::endl;
  }

  ImGui::InputText("File name", gamedata.saveName, sizeof(gamedata.saveName));
  if (ImGui::Button("Safe to file")) {
    std::string path = RESOURCES_PATH "structures/";
    path += gamedata.saveName;
    path += ".bin";

    saveBlockDataToFile(gamedata.copyStructure.structureData, gamedata.copyStructure.w,
                        gamedata.copyStructure.h, path.c_str());
  }

  if (ImGui::Button("Load from file")) {
    std::string path = RESOURCES_PATH "structures/";
    path += gamedata.saveName;
    path += ".bin";
    std::cout << path << std::endl;

    loadBlockDataFromFile(gamedata.copyStructure.structureData, gamedata.copyStructure.w,
                          gamedata.copyStructure.h, path.c_str());
  }

  ImGui::Separator();

  for (int i = 0; i < Block::BLOCKS_COUNT; i++) {
    auto atlas = getTextureAtlas(i, 0, 32, 32);
    atlas.x /= assetManager.blockTextures.width;
    atlas.width /= assetManager.blockTextures.width;
    atlas.y /= assetManager.blockTextures.height;
    atlas.height /= assetManager.blockTextures.height;

    ImGui::PushID(i);

    ImTextureID tex = (ImTextureID)(intptr_t)assetManager.blockTextures.id;

    if (ImGui::ImageButton(tex, {35, 35}, {atlas.x, atlas.y},
                           {atlas.x + atlas.width, atlas.y + atlas.height}))
      gamedata.blockType = i;

    ImGui::PopID();
    if (i % 10 != 0)
      ImGui::SameLine();
  }

  ImGui::End();
}

bool gameUpdate() {
  double deltatime = GetFrameTime();
  if (deltatime > 1. * 5)
    deltatime = 1. * 5;

  gamedata.camera.offset = {GetScreenWidth() / 2.f, GetScreenHeight() / 2.f};

  Vector2 worldPos = GetScreenToWorld2D(GetMousePosition(), gamedata.camera);
  const int blockX = (int)floor(worldPos.x);
  const int blockY = (int)floor(worldPos.y);

  handleCameraMovement(deltatime);
  handleKeyboardBlock();
  handleMouseUpdateBlock(blockX, blockY);

  BeginMode2D(gamedata.camera);

  drawMap();

  // Draw the seleted block on mouse position
  DrawTexturePro(assetManager.blockTextures, getTextureAtlas(gamedata.blockType, 0, 32, 32),
                 {(float)blockX, (float)blockY, gamedata.blockSize, gamedata.blockSize}, {}, 0,
                 Fade(WHITE, 0.5));

  ImGUIHandler();

  EndMode2D();

  return true;
}

bool gameClose() {
  std::cout << "\n\nCLOSED!!!!!!!!!\n\n";
  return true;
}
