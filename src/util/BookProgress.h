#pragma once

#include <algorithm>
#include <cstdint>
#include <string>

// Saved reading percentage, or -1 when unavailable. Never builds reading caches.
int loadBookProgress(const std::string& path);

namespace bookprogress {

// Pure EPUB progress percentage calculation for unit testing without HalStorage.
// `calculateBookFraction(spine, chapterFraction)` returns 0.0-1.0 for the whole book.
template <typename CalculateBookFraction>
int epubPercent(const int spine, const int spineCount, const int page, const int total,
                CalculateBookFraction&& calculateBookFraction) {
  if (spineCount <= 0 || spine < 0 || spine > spineCount) return -1;
  if (spine == spineCount) return 100;
  // Treat the final page of the final spine as 100%, matching the in-reader status bar
  // and XTC home progress even when the user exits before turning onto End of book.
  if (spine == spineCount - 1 && total > 0 && page != UINT16_MAX && page + 1 >= total) return 100;
  const float fraction = total > 0 && page != UINT16_MAX ? std::clamp(float(page) / total, 0.0f, 1.0f) : 0.0f;
  return std::clamp(static_cast<int>(calculateBookFraction(spine, fraction) * 100.0f + 0.5f), 0, 100);
}

}  // namespace bookprogress
