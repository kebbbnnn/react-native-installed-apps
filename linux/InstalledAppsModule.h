#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace ReactNativeInstalledApps {

/**
 * Application info structure matching the TypeScript AppInfo type
 */
struct AppInfo {
  std::string name;
  std::string identifier;
  std::string path;
  std::string icon;
  std::string categories;
  std::string description;
  std::string wmClass;
  std::string desktopId;
  bool isVariant = false;
};

/**
 * Linux native module for scanning installed applications.
 * Parses .desktop files from standard XDG directories.
 */
class InstalledAppsModule {
public:
  /**
   * Get list of installed GUI applications by parsing .desktop files.
   *
   * @param callback Callback receiving the list of applications
   */
  static void
  getInstalledApps(std::function<void(const std::vector<AppInfo> &)> callback);

private:
  /**
   * Parse a single .desktop file and extract app info.
   * Returns empty AppInfo if the file is not a valid GUI application.
   */
  static AppInfo parseDesktopFile(const std::string &filepath);

  /**
   * Get list of directories to scan for .desktop files.
   */
  static std::vector<std::string> getSearchPaths();

  /**
   * Recursively scan a directory for .desktop files.
   */
  static void scanDirectory(const std::string &dirPath,
                            std::vector<std::string> &outFiles);

  /**
   * Normalize and deduplicate the app list.
   */
  static std::vector<AppInfo>
  filterAndDeduplicate(const std::vector<AppInfo> &apps);
};

} // namespace ReactNativeInstalledApps
