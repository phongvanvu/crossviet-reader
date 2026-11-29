#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "src/util/BookProgress.h"

namespace {
float mockBookFraction(const std::vector<size_t>& spineSizes, const int spine, const float chapterFraction) {
  size_t total = 0;
  for (const size_t s : spineSizes) total += s;
  if (total == 0 || spine < 0 || spine >= static_cast<int>(spineSizes.size())) return 0.0f;
  size_t prev = 0;
  for (int i = 0; i < spine; ++i) prev += spineSizes[i];
  return (static_cast<float>(prev) + chapterFraction * static_cast<float>(spineSizes[spine])) /
         static_cast<float>(total);
}
}  // namespace

TEST(BookProgressTest, EndOfBookSentinelSpineReturns100) {
  const std::vector<size_t> spines = {9800, 200};
  EXPECT_EQ(bookprogress::epubPercent(2, 2, 0, 0, [&](int s, float f) { return mockBookFraction(spines, s, f); }),
            100);
}

TEST(BookProgressTest, SingleSpineFourPageStoryReturnsExpectedPercentages) {
  const std::vector<size_t> spines = {4000};
  const auto calc = [&](int s, float f) { return mockBookFraction(spines, s, f); };
  EXPECT_EQ(bookprogress::epubPercent(0, 1, 0, 4, calc), 0);
  EXPECT_EQ(bookprogress::epubPercent(0, 1, 1, 4, calc), 25);
  EXPECT_EQ(bookprogress::epubPercent(0, 1, 2, 4, calc), 50);
  // Last page (4/4) reports 100% on home, matching in-reader status bar and XTC.
  EXPECT_EQ(bookprogress::epubPercent(0, 1, 3, 4, calc), 100);
}

TEST(BookProgressTest, MultiSpineShortStoryWithTinyFinalSpineReturns100OnLastPage) {
  // Reproduces a 4-page short story where spine 0 holds ~98% and spine 1 holds 1 final page (~2%).
  const std::vector<size_t> spines = {9800, 200};
  const auto calc = [&](int s, float f) { return mockBookFraction(spines, s, f); };
  EXPECT_EQ(bookprogress::epubPercent(1, 2, 0, 1, calc), 100);
}

TEST(BookProgressTest, LastPageOfNonFinalChapterDoesNotReport100) {
  const std::vector<size_t> spines = {2000, 2000};
  const auto calc = [&](int s, float f) { return mockBookFraction(spines, s, f); };
  EXPECT_EQ(bookprogress::epubPercent(0, 2, 3, 4, calc), 38);
}

TEST(BookProgressTest, OutOfRangeAndLegacyZeroTotalBehaveSafely) {
  const std::vector<size_t> spines = {2000, 2000};
  const auto calc = [&](int s, float f) { return mockBookFraction(spines, s, f); };
  EXPECT_EQ(bookprogress::epubPercent(0, 0, 0, 1, calc), -1);
  EXPECT_EQ(bookprogress::epubPercent(-1, 2, 0, 1, calc), -1);
  EXPECT_EQ(bookprogress::epubPercent(3, 2, 0, 1, calc), -1);
  EXPECT_EQ(bookprogress::epubPercent(1, 2, 0, 0, calc), 50);
  EXPECT_EQ(bookprogress::epubPercent(1, 2, UINT16_MAX, 1, calc), 50);
}
