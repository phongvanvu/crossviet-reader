#include <gtest/gtest.h>

#include <algorithm>
#include <numeric>

#include "src/activities/games/Game2048.h"

using Direction = Game2048::Direction;
using State = Game2048::State;

TEST(Game2048, ResetCreatesTwoTilesAndClearsScore) {
  Game2048 game({2, 2});
  ASSERT_TRUE(game.move(Direction::Left, 16));
  ASSERT_EQ(game.score(), 4u);
  game.reset(16, 17);
  EXPECT_EQ(std::count(game.board().begin(), game.board().end(), 2), 2);
  EXPECT_EQ(std::count(game.board().begin(), game.board().end(), 0), 14);
  EXPECT_EQ(game.score(), 0u);
  EXPECT_EQ(game.state(), State::Playing);
}

TEST(Game2048, MergesEachPairOnceAndAddsTheirValuesToScore) {
  Game2048 game({2, 2, 2, 2});
  ASSERT_TRUE(game.move(Direction::Left, 16));
  EXPECT_EQ(game.board()[0], 4);
  EXPECT_EQ(game.board()[1], 4);
  EXPECT_EQ(game.score(), 8u);
  EXPECT_EQ(std::count(game.board().begin(), game.board().end(), 2), 1);
}

TEST(Game2048, CompactsGapsWithoutMergingTheResultAgain) {
  Game2048 game({2, 0, 2, 4});
  ASSERT_TRUE(game.move(Direction::Left, 16));
  EXPECT_EQ(game.board()[0], 4);
  EXPECT_EQ(game.board()[1], 4);
  EXPECT_EQ(game.score(), 4u);
}

TEST(Game2048, AllDirectionsMergeTowardTheSelectedEdge) {
  struct Example {
    Direction direction;
    Game2048::Board board;
    int destination;
  };
  const Example examples[] = {
      {Direction::Left, {2, 2}, 0},
      {Direction::Right, {2, 2}, 3},
      {Direction::Up, {2, 0, 0, 0, 2}, 0},
      {Direction::Down, {2, 0, 0, 0, 2}, 12},
  };
  for (const auto& example : examples) {
    Game2048 game(example.board);
    ASSERT_TRUE(game.move(example.direction, 16));
    EXPECT_EQ(game.board()[example.destination], 4);
    EXPECT_EQ(game.score(), 4u);
    EXPECT_EQ(std::accumulate(game.board().begin(), game.board().end(), 0), 6);
  }
}

TEST(Game2048, UnchangedMoveDoesNotSpawnOrScore) {
  Game2048 game({2, 4, 8, 16});
  const auto before = game.board();
  EXPECT_FALSE(game.move(Direction::Left, 16));
  EXPECT_EQ(game.board(), before);
  EXPECT_EQ(game.score(), 0u);
}

TEST(Game2048, SpawnCanProduceFour) {
  Game2048 game;
  game.reset(0, 16);
  EXPECT_EQ(std::count(game.board().begin(), game.board().end(), 4), 1);
  EXPECT_EQ(std::count(game.board().begin(), game.board().end(), 2), 1);
}

TEST(Game2048, DetectsFullBoardWithAndWithoutRemainingMerges) {
  const Game2048::Board full = {2, 4, 2, 4, 4, 2, 4, 2, 2, 4, 2, 4, 4, 2, 4, 2};
  Game2048 lost(full);
  EXPECT_EQ(lost.state(), State::Lost);
  EXPECT_FALSE(lost.move(Direction::Up, 16));
  EXPECT_EQ(lost.board(), full);
  auto horizontal = full;
  horizontal[0] = 4;
  EXPECT_EQ(Game2048(horizontal).state(), State::Playing);
  auto vertical = full;
  vertical[4] = 2;
  EXPECT_EQ(Game2048(vertical).state(), State::Playing);
}

TEST(Game2048, Reaching2048EndsTheGameUntilReset) {
  Game2048 game({1024, 1024});
  ASSERT_TRUE(game.move(Direction::Left, 16));
  EXPECT_EQ(game.state(), State::Won);
  EXPECT_EQ(game.score(), 2048u);
  const auto won = game.board();
  EXPECT_FALSE(game.move(Direction::Right, 32));
  EXPECT_EQ(game.board(), won);
  game.reset(16, 17);
  EXPECT_EQ(game.state(), State::Playing);
}

TEST(Game2048, RepeatedMovesPreserveTileMassExceptForOneSpawn) {
  uint32_t random = 12345;
  for (int round = 0; round < 100; ++round) {
    Game2048 game;
    game.reset(random, random + 16);
    for (int turn = 0; turn < 500 && game.state() == State::Playing; ++turn) {
      random = random * 1664525u + 1013904223u;
      const int before = std::accumulate(game.board().begin(), game.board().end(), 0);
      const auto score = game.score();
      const bool changed = game.move(static_cast<Direction>((random >> 16) % 4), random);
      const int after = std::accumulate(game.board().begin(), game.board().end(), 0);
      EXPECT_EQ(after - before, changed ? ((random / 16) % 10 == 0 ? 4 : 2) : 0);
      EXPECT_GE(game.score(), score);
      for (const auto tile : game.board()) EXPECT_EQ(tile & (tile - 1), 0);
    }
  }
}
