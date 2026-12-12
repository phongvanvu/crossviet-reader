#pragma once

#if FREEINK_DEVICE_X3
#include "Game2048.h"
#include "activities/Activity.h"
#include "components/UiAppHost.h"

class Game2048Activity final : public Activity, private UiAppHost {
 public:
  Game2048Activity(GfxRenderer& renderer, MappedInputManager& input)
      : Activity("2048", renderer, input), UiAppHost(renderer) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  Game2048 game;
  uint8_t refreshCount = 0;
  static void gameScreen(UiScreen& screen, void* user);
  void drawGame(UiScreen& screen);
};
#endif
