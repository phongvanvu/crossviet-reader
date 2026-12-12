#include "Game2048Activity.h"

#if FREEINK_DEVICE_X3
#include <Arduino.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>

#include "components/UITheme.h"

namespace fui = freeink::ui;

void Game2048Activity::onEnter() {
  Activity::onEnter();
  game.reset(random(0x7fffffffL), random(0x7fffffffL));
  resetUi();
  app.setScreen(&Game2048Activity::gameScreen, this);
  requestUpdate();
}

void Game2048Activity::loop() {
  using Button = MappedInputManager::Button;
  if (mappedInput.wasReleased(Button::Back)) {
    finish();
    return;
  }
  RenderLock lock(*this);
  if (!routingReady()) return;
  if (mappedInput.wasReleased(Button::Confirm) && game.state() != Game2048::State::Playing) {
    game.reset(random(0x7fffffffL), random(0x7fffffffL));
    refreshCount = 0;
    requestUpdate();
    return;
  }
  static constexpr Button buttons[] = {Button::Left, Button::Right, Button::Up, Button::Down};
  static constexpr Game2048::Direction directions[] = {Game2048::Direction::Left, Game2048::Direction::Right,
                                                       Game2048::Direction::Up, Game2048::Direction::Down};
  for (int i = 0; i < 4; ++i) {
    if (!mappedInput.wasReleased(buttons[i])) continue;
    if (game.move(directions[i], random(0x7fffffffL))) requestUpdate();
    return;
  }
}

void Game2048Activity::gameScreen(UiScreen& screen, void* user) {
  static_cast<Game2048Activity*>(user)->drawGame(screen);
}

void Game2048Activity::drawGame(UiScreen& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  const int lineHeight = screen.target().lineHeight(screen.theme().smallText.font);
  const int top = safe.y + metrics.topPadding + metrics.headerHeight + metrics.verticalSpacing;
  auto textStyle = screen.theme().smallText;
  textStyle.align = fui::TextAlign::Center;
  char scoreText[64];
  snprintf(scoreText, sizeof(scoreText), tr(STR_GAME_2048_SCORE), static_cast<unsigned long>(game.score()));
  screen.target().text(fui::Rect{static_cast<int16_t>(safe.x), static_cast<int16_t>(top),
                                 static_cast<int16_t>(safe.width), static_cast<int16_t>(lineHeight)},
                       scoreText, textStyle);

  const int boardTop = top + lineHeight + metrics.verticalSpacing;
  const int availableHeight = safe.y + safe.height - boardTop - lineHeight * 3 - metrics.verticalSpacing;
  const int cellSize = std::min(safe.width - 2 * metrics.contentSidePadding, availableHeight) / 4;
  if (cellSize <= 0) return;
  const int left = safe.x + (safe.width - cellSize * 4) / 2;
  for (int i = 0; i < 16; ++i) {
    const int x = left + (i % 4) * cellSize;
    const int y = boardTop + (i / 4) * cellSize;
    renderer.drawRect(x + 2, y + 2, cellSize - 4, cellSize - 4);
    if (game.board()[i] == 0) continue;
    char tile[8];
    snprintf(tile, sizeof(tile), "%u", static_cast<unsigned>(game.board()[i]));
    screen.target().text(fui::Rect{static_cast<int16_t>(x), static_cast<int16_t>(y + (cellSize - lineHeight) / 2),
                                   static_cast<int16_t>(cellSize), static_cast<int16_t>(lineHeight)},
                         tile, textStyle);
  }
  const char* status = tr(STR_GAME_2048_HINT);
  switch (game.state()) {
    case Game2048::State::Playing:
      break;
    case Game2048::State::Won:
      status = tr(STR_GAME_2048_WON);
      break;
    case Game2048::State::Lost:
      status = tr(STR_GAME_2048_LOST);
      break;
  }
  textStyle.maxLines = 3;
  screen.target().text(fui::Rect{static_cast<int16_t>(safe.x + metrics.contentSidePadding),
                                 static_cast<int16_t>(boardTop + cellSize * 4 + metrics.verticalSpacing),
                                 static_cast<int16_t>(safe.width - 2 * metrics.contentSidePadding),
                                 static_cast<int16_t>(lineHeight * 3)},
                       status, textStyle);
}

void Game2048Activity::render(RenderLock&&) {
  renderer.clearScreen();
  GUI.drawHeader(renderer, UITheme::getInstance().getHeaderRect(renderer, true, false), tr(STR_GAME_2048));
  renderUi();
  // mapLabels rotates navigation hints; the game uses fixed logical directions.
  const bool swapped = mappedInput.isNavDirectionSwapped();
  const auto labels =
      mappedInput.mapLabels(tr(STR_BACK), game.state() == Game2048::State::Playing ? "" : tr(STR_GAME_2048_AGAIN),
                            swapped ? tr(STR_GAME_2048_RIGHT) : tr(STR_GAME_2048_LEFT),
                            swapped ? tr(STR_GAME_2048_LEFT) : tr(STR_GAME_2048_RIGHT));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer(refreshCount == 0 ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH);
  refreshCount = (refreshCount + 1) % 10;
}
#endif
