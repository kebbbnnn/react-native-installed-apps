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
 * Search options for getInstalledApps
 */
struct SearchOptions {
  std::vector<std::string> locations;   // "user" or "system"
  std::vector<std::string> customPaths; // Additional paths to search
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
   * @param options Search options specifying locations and custom paths
   * @param callback Callback receiving the list of applications
   */
  static void
  getInstalledApps(const SearchOptions &options,
                   std::function<void(const std::vector<AppInfo> &)> callback);

private:
  /**
   * Parse a single .desktop file and extract app info.
   * Returns empty AppInfo if the file is not a valid GUI application.
   */
  static AppInfo parseDesktopFile(const std::string &filepath);

  /**
   * Get list of directories to scan for .desktop files based on location type.
   */
  static std::vector<std::string> getUserAppPaths();
  static std::vector<std::string> getSystemAppPaths();

  /**
   * Build search paths from options.
   */
  static std::vector<std::string>
  buildSearchPaths(const SearchOptions &options);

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
