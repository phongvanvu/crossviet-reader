#pragma once

#include <array>
#include <cstdint>

class Game2048 {
 public:
  enum class Direction { Left, Right, Up, Down };
  enum class State { Playing, Won, Lost };
  using Board = std::array<uint16_t, 16>;

  explicit Game2048(const Board& initial = {}) : cells(initial) {}
  void reset(uint32_t first, uint32_t second);
  bool move(Direction direction, uint32_t random);
  const Board& board() const { return cells; }
  uint32_t score() const { return points; }
  State state() const;

 private:
  Board cells{};
  uint32_t points = 0;
  static int index(Direction direction, int line, int offset);
  void spawn(uint32_t random);
};
