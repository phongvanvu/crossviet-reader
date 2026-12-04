#pragma once

#include <cstddef>
#include <string>

// Cache directory inside /.crosspoint for a book file, or empty if unsupported.
std::string getBookCachePath(const std::string& path);

// Parse the hash suffix from an epub_<hash> or xtc_<hash> cache directory name.
bool parseBookCacheHash(const char* name, size_t& outHash);

// True if `path` resides inside /read/ (case-insensitive for FAT storage).
bool isInReadFolder(const std::string& path);

// Clears the reading cache for a book file if its extension is recognised
// (EPUB, XTC, or TXT). Does nothing for other file types.
void clearBookCache(const std::string& path);

// Call after the file at `path` is replaced or removed. If it is a custom sleep
// image (/sleep.bmp, or a file in /sleep or /.sleep), removes the converted
// copies in /.crosspoint so the next sleep converts it again.
void sleepImageChanged(const char* path);

// Returns true if the directory name matches a book cache entry.
bool isBookCacheDirectoryName(const char* name);

// Delete a local book and its local clipping state after the file is removed.
bool removeBookFile(const std::string& path);
