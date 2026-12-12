#include "Game2048.h"

#if FREEINK_DEVICE_X3
int Game2048::index(const Direction direction, const int line, const int offset) {
  switch (direction) {
    case Direction::Left:
      return line * 4 + offset;
    case Direction::Right:
      return line * 4 + 3 - offset;
    case Direction::Up:
      return offset * 4 + line;
    case Direction::Down:
      return (3 - offset) * 4 + line;
  }
  return 0;
}

void Game2048::reset(const uint32_t first, const uint32_t second) {
  cells.fill(0);
  points = 0;
  spawn(first);
  spawn(second);
}

void Game2048::spawn(const uint32_t random) {
  int empty = 0;
  for (const auto value : cells) {
    if (value == 0) ++empty;
  }
  if (empty == 0) return;
  int selected = random % empty;
  for (auto& value : cells) {
    if (value != 0) continue;
    if (selected-- == 0) {
      value = (random / 16) % 10 == 0 ? 4 : 2;
      return;
    }
  }
}

bool Game2048::move(const Direction direction, const uint32_t random) {
  if (state() != State::Playing) return false;
  bool changed = false;
  for (int line = 0; line < 4; ++line) {
    uint16_t packed[4]{};
    int count = 0;
    for (int offset = 0; offset < 4; ++offset) {
      const auto value = cells[index(direction, line, offset)];
      if (value != 0) packed[count++] = value;
    }
    uint16_t merged[4]{};
    int output = 0;
    for (int i = 0; i < count; ++i) {
      uint16_t value = packed[i];
      if (i + 1 < count && packed[i + 1] == value) {
        value *= 2;
        points += value;
        ++i;
      }
      merged[output++] = value;
    }
    for (int offset = 0; offset < 4; ++offset) {
      auto& value = cells[index(direction, line, offset)];
      changed |= value != merged[offset];
      value = merged[offset];
    }
  }
  if (changed) spawn(random);
  return changed;
}

Game2048::State Game2048::state() const {
  bool available = false;
  for (int i = 0; i < 16; ++i) {
    if (cells[i] >= 2048) return State::Won;
    if (cells[i] == 0 || (i % 4 < 3 && cells[i] == cells[i + 1]) || (i < 12 && cells[i] == cells[i + 4])) {
      available = true;
    }
  }
  return available ? State::Playing : State::Lost;
}
#endif
