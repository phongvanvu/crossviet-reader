#pragma once
#include <functional>
#include <vector>

#include "./FileBrowserActivity.h"
#include "RecentBooksStore.h"
#include "activities/Activity.h"
#include "components/CoverGridHomeUi.h"
#include "util/ButtonNavigator.h"

struct Rect;

class HomeActivity final : public Activity {
  std::unique_ptr<CoverGridHomeUi> coverGridUi;
  ButtonNavigator buttonNavigator;
  int selectorIndex = 0;
  bool recentsLoading = false;
  bool recentsLoaded = false;
  bool firstRenderDone = false;
  bool hasOpdsServers = false;
  bool hasPlugins = false;
  // The home slot (index 2 in Cover Grid, index 3 on minimalist Home) shows
  // Plugins while enabled, otherwise OPDS when a server is configured. NONE
  // hides the slot. NetworkModeSelectionActivity lists OPDS in the other cases.
  HomeMenuItem slotItem() const {
    if (hasPlugins) return HomeMenuItem::PLUGINS;
    return hasOpdsServers ? HomeMenuItem::OPDS_BROWSER : HomeMenuItem::NONE;
  }
  bool hasContinueReading = false;
  int continueReadingProgress = -1;
  std::string continueReadingLabel;
  std::vector<RecentBook> recentBooks;
  const HomeMenuItem initialMenuItem;
  const bool cleanInitialRefresh;

  // Convert HomeMenuItem to menu index (used in onEnter)
  static int menuItemToIndex(HomeMenuItem item, HomeMenuItem slot, bool includeUnread) {
    int i = 0;
    if (includeUnread) {
      if (item == HomeMenuItem::UNREAD_BOOKS) return i;
      ++i;
      if (item == HomeMenuItem::LIBRARY) return i;
      ++i;
      if (item == HomeMenuItem::FILE_BROWSER) return i;
      ++i;
    } else {
      if (item == HomeMenuItem::FILE_BROWSER) return i;
      ++i;
      if (item == HomeMenuItem::LIBRARY || item == HomeMenuItem::UNREAD_BOOKS) return i;
      ++i;
    }
    if (slot != HomeMenuItem::NONE && item == slot) return i;
    if (item == HomeMenuItem::PLUGINS) return 0;
    if (slot != HomeMenuItem::NONE) ++i;
    // File Transfer also opens the OPDS browser, so it returns there without its slot.
    if (item == HomeMenuItem::FILE_TRANSFER || item == HomeMenuItem::OPDS_BROWSER) return i;
    ++i;
    if (item == HomeMenuItem::SETTINGS_MENU) return i;
    return 0;
  }

  // Convert menu index to HomeMenuItem (used in loop)
  static HomeMenuItem indexToMenuItem(int idx, HomeMenuItem slot, bool includeUnread) {
    int i = 0;
    if (includeUnread) {
      if (idx == i++) return HomeMenuItem::UNREAD_BOOKS;
      if (idx == i++) return HomeMenuItem::LIBRARY;
      if (idx == i++) return HomeMenuItem::FILE_BROWSER;
    } else {
      if (idx == i++) return HomeMenuItem::FILE_BROWSER;
      if (idx == i++) return HomeMenuItem::LIBRARY;
    }
    if (slot != HomeMenuItem::NONE && idx == i++) return slot;
    if (idx == i++) return HomeMenuItem::FILE_TRANSFER;
    if (idx == i) return HomeMenuItem::SETTINGS_MENU;
    return HomeMenuItem::NONE;
  }
  void onRecentBookSelected(const std::string& path);
  void onUnreadBooksOpen();
  void onFileBrowserOpen();
  void onLibraryOpen();
  void onSettingsOpen();
  void onFileTransferOpen();
  void onOpdsBrowserOpen();
  void onPluginsOpen();

  int getMenuItemCount() const;
  void loadRecentBooks(int maxBooks);
  // Returns whether a cover-grid book's cover changed (made, or found missing).
  bool loadRecentCovers(int coverHeight);
  void fillCoverGridFromLibrary();
  void resolveGridCoverPaths();
  void loadGridCover(RecentBook& book, int height, bool& showingLoading, Rect& popupRect);

 public:
  explicit HomeActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                        HomeMenuItem initialMenuItemValue = HomeMenuItem::NONE, bool cleanInitialRefresh = false)
      : Activity("Home", renderer, mappedInput),
        initialMenuItem(initialMenuItemValue),
        cleanInitialRefresh(cleanInitialRefresh) {}
  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool isHomeActivity() const override { return true; }
};
