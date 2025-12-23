#include "InstalledAppsModule.h"

#include <algorithm>
#include <cstdlib>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <unordered_map>
#include <unordered_set>

namespace ReactNativeInstalledApps {

std::vector<std::string> InstalledAppsModule::getUserAppPaths() {
  std::vector<std::string> paths;

  // Standard XDG application directories for user apps
  paths.push_back("/usr/share/applications");
  paths.push_back("/usr/local/share/applications");

  // User local applications
  const char *home = std::getenv("HOME");
  if (home) {
    paths.push_back(std::string(home) + "/.local/share/applications");

    // Flatpak user apps
    paths.push_back(std::string(home) +
                    "/.local/share/flatpak/exports/share/applications");
  }

  // Snap applications
  paths.push_back("/var/lib/snapd/desktop/applications");

  // Flatpak system apps
  paths.push_back("/var/lib/flatpak/exports/share/applications");

  return paths;
}

std::vector<std::string> InstalledAppsModule::getSystemAppPaths() {
  std::vector<std::string> paths;

  const char *home = std::getenv("HOME");

  // Nix profile
  if (home) {
    paths.push_back(std::string(home) + "/.nix-profile/share/applications");
    paths.push_back(std::string(home) + "/.guix-profile/share/applications");
  }

  // NixOS
  paths.push_back("/run/current-system/sw/share/applications");

  // Guix
  paths.push_back("/run/current-system/profile/share/applications");

  // KDE/GNOME specific
  paths.push_back("/usr/share/applications/kde4");
  paths.push_back("/usr/share/applications/kde5");
  paths.push_back("/usr/share/applications/gnome");

  // Optional paths
  paths.push_back("/opt");
  paths.push_back("/usr/local/opt");
  paths.push_back("/snap");

  return paths;
}

std::vector<std::string>
InstalledAppsModule::buildSearchPaths(const SearchOptions &options) {
  std::vector<std::string> paths;

  for (const auto &location : options.locations) {
    if (location == "user") {
      auto userPaths = getUserAppPaths();
      paths.insert(paths.end(), userPaths.begin(), userPaths.end());
    } else if (location == "system") {
      auto systemPaths = getSystemAppPaths();
      paths.insert(paths.end(), systemPaths.begin(), systemPaths.end());
    }
  }

  // Add custom paths
  paths.insert(paths.end(), options.customPaths.begin(),
               options.customPaths.end());

  return paths;
}

void InstalledAppsModule::scanDirectory(const std::string &dirPath,
                                        std::vector<std::string> &outFiles) {
  DIR *dir = opendir(dirPath.c_str());
  if (!dir)
    return;

  struct dirent *entry;
  while ((entry = readdir(dir)) != nullptr) {
    std::string name = entry->d_name;
    if (name == "." || name == "..")
      continue;

    std::string fullPath = dirPath + "/" + name;

    struct stat statBuf;
    if (stat(fullPath.c_str(), &statBuf) != 0)
      continue;

    if (S_ISDIR(statBuf.st_mode)) {
      // Recurse into subdirectory
      scanDirectory(fullPath, outFiles);
    } else if (S_ISREG(statBuf.st_mode)) {
      // Check if it's a .desktop file
      if (name.length() > 8 && name.substr(name.length() - 8) == ".desktop") {
        outFiles.push_back(fullPath);
      }
    }
  }

  closedir(dir);
}

// Trim whitespace from string
static std::string trim(const std::string &s) {
  size_t start = s.find_first_not_of(" \t\r\n");
  if (start == std::string::npos)
    return "";
  size_t end = s.find_last_not_of(" \t\r\n");
  return s.substr(start, end - start + 1);
}

// Convert string to lowercase
static std::string toLower(const std::string &s) {
  std::string result = s;
  std::transform(result.begin(), result.end(), result.begin(), ::tolower);
  return result;
}

// Extract executable from Exec line
static std::string extractExecutable(const std::string &execLine) {
  std::string result;
  std::istringstream iss(execLine);
  std::string token;

  // Skip env and variable assignments
  while (iss >> token) {
    if (token == "env")
      continue;
    if (token.find('=') != std::string::npos)
      continue;
    if (token.rfind('%', 0) == 0)
      continue; // Skip field codes

    // Skip shell wrappers
    if (token == "sh" || token == "bash") {
      std::string next;
      if (iss >> next && next == "-c") {
        // Get the actual command (might be quoted)
        std::getline(iss, result);
        result = trim(result);
        // Remove surrounding quotes
        if (!result.empty() && (result[0] == '"' || result[0] == '\'')) {
          result = result.substr(1);
          if (!result.empty() &&
              (result.back() == '"' || result.back() == '\'')) {
            result.pop_back();
          }
        }
        // Extract first word
        size_t space = result.find(' ');
        if (space != std::string::npos) {
          result = result.substr(0, space);
        }
        return result;
      }
    }

    // This is the executable
    result = token;
    break;
  }

  return result;
}

// Check if name indicates a variant launcher
static bool isVariantName(const std::string &name) {
  std::string lower = toLower(name);
  const char *patterns[] = {"profile manager",  "new window",
                            "new empty window", "private browsing",
                            "incognito",        "safe mode"};

  for (const char *pattern : patterns) {
    if (lower.find(pattern) != std::string::npos) {
      return true;
    }
  }
  return false;
}

AppInfo InstalledAppsModule::parseDesktopFile(const std::string &filepath) {
  AppInfo info;

  std::ifstream file(filepath);
  if (!file.is_open())
    return info;

  bool inDesktopEntry = false;
  std::string typeVal, terminalVal, noDisplayVal, hiddenVal;

  std::string line;
  while (std::getline(file, line)) {
    line = trim(line);

    if (line == "[Desktop Entry]") {
      inDesktopEntry = true;
      continue;
    }

    // Stop at next section
    if (!line.empty() && line[0] == '[') {
      if (inDesktopEntry)
        break;
      continue;
    }

    if (!inDesktopEntry)
      continue;

    size_t eq = line.find('=');
    if (eq == std::string::npos)
      continue;

    std::string key = line.substr(0, eq);
    std::string value = line.substr(eq + 1);

    if (key == "Type") {
      typeVal = value;
    } else if (key == "Terminal") {
      terminalVal = toLower(value);
    } else if (key == "NoDisplay") {
      noDisplayVal = toLower(value);
    } else if (key == "Hidden") {
      hiddenVal = toLower(value);
    } else if (key == "Name") {
      info.name = value;
      if (isVariantName(value)) {
        info.isVariant = true;
      }
    } else if (key == "Exec") {
      info.path = extractExecutable(value);
    } else if (key == "Icon") {
      info.icon = value;
    } else if (key == "Categories") {
      info.categories = value;
    } else if (key == "Comment" || key == "GenericName") {
      if (info.description.empty()) {
        info.description = value;
      }
    } else if (key == "StartupWMClass") {
      info.wmClass = value;
    }
  }

  // Extract desktop ID from filename
  size_t lastSlash = filepath.rfind('/');
  std::string filename = (lastSlash != std::string::npos)
                             ? filepath.substr(lastSlash + 1)
                             : filepath;
  if (filename.length() > 8 &&
      filename.substr(filename.length() - 8) == ".desktop") {
    info.desktopId = filename.substr(0, filename.length() - 8);
    info.identifier = info.desktopId;
  }

  // Filter out non-GUI applications
  if (!typeVal.empty() && typeVal != "Application") {
    return AppInfo{}; // Return empty
  }
  if (terminalVal == "true") {
    return AppInfo{};
  }
  if (noDisplayVal == "true") {
    return AppInfo{};
  }
  if (hiddenVal == "true") {
    return AppInfo{};
  }

  // Must have name and path
  if (info.name.empty() || info.path.empty()) {
    return AppInfo{};
  }

  return info;
}

std::vector<AppInfo>
InstalledAppsModule::filterAndDeduplicate(const std::vector<AppInfo> &apps) {
  // Group by canonical key
  std::unordered_map<std::string, std::vector<AppInfo>> groups;

  for (const auto &app : apps) {
    std::string key;

    // Determine canonical key
    if (app.path.find("snap:") == 0 || app.path.find("flatpak:") == 0) {
      key = app.path;
    } else {
      // Use basename
      size_t lastSlash = app.path.rfind('/');
      key = (lastSlash != std::string::npos) ? app.path.substr(lastSlash + 1)
                                             : app.path;
    }

    if (!key.empty()) {
      groups[key].push_back(app);
    }
  }

  // Select best representative from each group
  std::vector<AppInfo> result;
  std::unordered_set<std::string> seenNames;

  for (auto &[key, appList] : groups) {
    // Sort: prefer non-variant, has metadata, shorter name
    std::sort(appList.begin(), appList.end(),
              [](const AppInfo &a, const AppInfo &b) {
                if (a.isVariant != b.isVariant)
                  return !a.isVariant;
                bool aHasMeta = !a.categories.empty() || !a.icon.empty();
                bool bHasMeta = !b.categories.empty() || !b.icon.empty();
                if (aHasMeta != bHasMeta)
                  return aHasMeta;
                return a.name.length() < b.name.length();
              });

    const AppInfo &best = appList[0];
    if (seenNames.find(best.name) == seenNames.end()) {
      result.push_back(best);
      seenNames.insert(best.name);
    }
  }

  // Sort by name
  std::sort(result.begin(), result.end(),
            [](const AppInfo &a, const AppInfo &b) {
              return toLower(a.name) < toLower(b.name);
            });

  return result;
}

void InstalledAppsModule::getInstalledApps(
    const SearchOptions &options,
    std::function<void(const std::vector<AppInfo> &)> callback) {
  std::vector<std::string> desktopFiles;

  // Build search paths from options
  auto searchPaths = buildSearchPaths(options);

  // Scan all search paths
  for (const auto &path : searchPaths) {
    scanDirectory(path, desktopFiles);
  }

  // Parse all desktop files
  std::vector<AppInfo> apps;
  for (const auto &file : desktopFiles) {
    AppInfo info = parseDesktopFile(file);
    if (!info.name.empty()) {
      apps.push_back(std::move(info));
    }
  }

  // Deduplicate and filter
  std::vector<AppInfo> filtered = filterAndDeduplicate(apps);

  callback(filtered);
}

} // namespace ReactNativeInstalledApps
