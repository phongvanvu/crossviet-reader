#include "BookProgress.h"

#include <Arduino.h>
#include <Epub.h>
#include <FsHelpers.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>
#include <Txt.h>
#include <Xtc.h>

#include <algorithm>
#include <cstdio>

#include "util/BookCacheUtils.h"

namespace {
uint32_t readLe32(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
}  // namespace

int loadBookProgress(const std::string& path) {
  uint8_t data[10]{};
  if (FsHelpers::hasReflowableBookExtension(path)) {
    const auto cache = Epub::findCachePath(path, "/.crosspoint");
    HalFile file;
    if (!Storage.exists(path.c_str()) || !Storage.openFileForRead("HOME", cache + "/progress.bin", file)) return -1;
    const auto size = file.size();
    if ((size != 4 && size != 6 && size != 10) || file.read(data, size) != static_cast<int>(size)) return -1;
    file.close();
    const uint16_t spine = data[0] | (data[1] << 8);
    const int page = data[2] | (data[3] << 8);
    const int total = size >= 6 ? data[4] | (data[5] << 8) : 0;
    uint32_t before, through, bookSize, first;
    uint16_t spineCount = 0;
    if (!BookMetadataCache::readProgressSizes(cache, spine, before, through, bookSize, first, &spineCount)) return -1;
    if (Txt::isTxtOrMd(path) && !Txt::validateCache(path, cache, first)) return -1;
    return bookprogress::epubPercent(spine, spineCount, page, total, [&](int, float fraction) {
      return (float(before) + fraction * float(through - before)) / float(bookSize);
    });
  }
  if (FsHelpers::hasXtcExtension(path)) {
    auto xtc = makeUniqueNoThrow<Xtc>(path, "/.crosspoint");
    if (!xtc) {
      LOG_ERR("HOME", "OOM: XTC progress metadata");
      return -1;
    }
    HalFile file;
    if (!Storage.openFileForRead("HOME", xtc->getCachePath() + "/progress.bin", file) || file.read(data, 4) != 4)
      return -1;
    file.close();
    if (!xtc->load()) return -1;
    const uint32_t page = readLe32(data);
    if (xtc->getPageCount() == 0) return -1;
    if (page >= xtc->getPageCount()) return 100;
    return xtc->calculateProgress(page);
  }
  return -1;
}

bool hasBookProgress(const std::string& path) {
  const std::string cachePath = getBookCachePath(path);
  return !cachePath.empty() && Storage.exists((cachePath + "/progress.bin").c_str());
}

void StartedProgressSet::collect() {
  count = 0;
  incomplete = false;
  auto dir = Storage.open("/.crosspoint");
  if (!dir || !dir.isDirectory()) return;

  hashes = makeUniqueNoThrow<size_t[]>(CAPACITY);
  if (!hashes) {
    LOG_ERR("LIB", "cannot allocate %u-byte progress hash cache", static_cast<unsigned>(CAPACITY * sizeof(size_t)));
    incomplete = true;
    return;
  }

  char name[64];
  char progPath[96];
  size_t scanned = 0;
  for (auto entry = dir.openNextFile(); entry; entry = dir.openNextFile()) {
    const bool isDir = entry.isDirectory();
    name[0] = '\0';
    entry.getName(name, sizeof(name));
    entry.close();
    if (!isDir) continue;

    size_t hash = 0;
    if (!parseBookCacheHash(name, hash)) continue;
    snprintf(progPath, sizeof(progPath), "/.crosspoint/%s/progress.bin", name);
    if (!Storage.exists(progPath)) continue;
    if (count >= CAPACITY) {
      incomplete = true;
      break;
    }
    hashes[count++] = hash;
    if ((++scanned & 0x3Fu) == 0) delay(1);
  }
  std::sort(hashes.get(), hashes.get() + count);
}

bool StartedProgressSet::contains(const std::string& path, const size_t pathHash) const {
  if (hashes && count > 0 && std::binary_search(hashes.get(), hashes.get() + count, pathHash)) {
    return hasBookProgress(path);
  }
  return incomplete && hasBookProgress(path);
}
