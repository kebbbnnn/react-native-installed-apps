#include "InstalledAppsModule.h"
#include "pch.h"
#include <codecvt>
#include <map>
#include <sstream>
#include <vector>
#include <windows.h>

// Link with shell32 for CreateProcess
#pragma comment(lib, "shell32.lib")

namespace winrt::ReactNativeInstalledApps {

void InstalledApps::Initialize(
    React::ReactContext const &reactContext) noexcept {
  m_reactContext = reactContext;
}

// Base64 decoding helper
std::string Base64Decode(const std::string &encoded) {
  static const std::string base64_chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                          "abcdefghijklmnopqrstuvwxyz"
                                          "0123456789+/";

  std::string decoded;
  std::vector<int> T(256, -1);
  for (int i = 0; i < 64; i++)
    T[base64_chars[i]] = i;

  int val = 0, valb = -8;
  for (unsigned char c : encoded) {
    if (T[c] == -1)
      break;
    val = (val << 6) + T[c];
    valb += 6;
    if (valb >= 0) {
      decoded.push_back(char((val >> valb) & 0xFF));
      valb -= 8;
    }
  }
  return decoded;
}

std::wstring InstalledApps::RunPowerShellCommand(const std::wstring &command) {
  std::wstring result;

  // Create pipes for stdout
  SECURITY_ATTRIBUTES saAttr;
  saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
  saAttr.bInheritHandle = TRUE;
  saAttr.lpSecurityDescriptor = NULL;

  HANDLE hStdOutRead, hStdOutWrite;
  if (!CreatePipe(&hStdOutRead, &hStdOutWrite, &saAttr, 0)) {
    return result;
  }
  SetHandleInformation(hStdOutRead, HANDLE_FLAG_INHERIT, 0);

  // Set up STARTUPINFO
  STARTUPINFOW si = {sizeof(si)};
  si.dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES;
  si.wShowWindow = SW_HIDE;
  si.hStdOutput = hStdOutWrite;
  si.hStdError = hStdOutWrite;

  PROCESS_INFORMATION pi = {0};

  // Build command line
  std::wstring cmdLine =
      L"powershell.exe -ExecutionPolicy Bypass -NoProfile -Command \"" +
      command + L"\"";

  // Create process
  if (CreateProcessW(NULL, &cmdLine[0], NULL, NULL, TRUE, CREATE_NO_WINDOW,
                     NULL, NULL, &si, &pi)) {
    CloseHandle(hStdOutWrite);
    hStdOutWrite = NULL;

    // Read output
    std::string output;
    char buffer[4096];
    DWORD bytesRead;
    while (
        ReadFile(hStdOutRead, buffer, sizeof(buffer) - 1, &bytesRead, NULL) &&
        bytesRead > 0) {
      buffer[bytesRead] = '\0';
      output += buffer;
    }

    WaitForSingleObject(pi.hProcess, 30000); // 30 second timeout

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    // Convert UTF-8 to wide string
    if (!output.empty()) {
      int wideLen =
          MultiByteToWideChar(CP_UTF8, 0, output.c_str(), -1, NULL, 0);
      if (wideLen > 0) {
        result.resize(wideLen - 1);
        MultiByteToWideChar(CP_UTF8, 0, output.c_str(), -1, &result[0],
                            wideLen);
      }
    }
  }

  if (hStdOutWrite)
    CloseHandle(hStdOutWrite);
  CloseHandle(hStdOutRead);

  return result;
}

std::vector<std::map<std::wstring, std::wstring>>
InstalledApps::ParseAppOutput(const std::wstring &output) {
  std::vector<std::map<std::wstring, std::wstring>> apps;

  std::wstringstream ss(output);
  std::wstring line;

  while (std::getline(ss, line)) {
    // Trim whitespace
    size_t start = line.find_first_not_of(L" \t\r\n");
    if (start == std::wstring::npos)
      continue;
    size_t end = line.find_last_not_of(L" \t\r\n");
    line = line.substr(start, end - start + 1);

    if (line.empty())
      continue;

    // Split by tab
    size_t tabPos = line.find(L'\t');
    if (tabPos == std::wstring::npos)
      continue;

    std::wstring nameB64W = line.substr(0, tabPos);
    std::wstring appIdB64W = line.substr(tabPos + 1);

    // Convert wide string to narrow for base64 decoding
    std::string nameB64(nameB64W.begin(), nameB64W.end());
    std::string appIdB64(appIdB64W.begin(), appIdB64W.end());

    // Decode base64
    std::string nameUtf8 = Base64Decode(nameB64);
    std::string appIdUtf8 = Base64Decode(appIdB64);

    if (nameUtf8.empty() || appIdUtf8.empty())
      continue;

    // Convert back to wide strings
    std::wstring name, appId;
    int wideLen =
        MultiByteToWideChar(CP_UTF8, 0, nameUtf8.c_str(), -1, NULL, 0);
    if (wideLen > 0) {
      name.resize(wideLen - 1);
      MultiByteToWideChar(CP_UTF8, 0, nameUtf8.c_str(), -1, &name[0], wideLen);
    }
    wideLen = MultiByteToWideChar(CP_UTF8, 0, appIdUtf8.c_str(), -1, NULL, 0);
    if (wideLen > 0) {
      appId.resize(wideLen - 1);
      MultiByteToWideChar(CP_UTF8, 0, appIdUtf8.c_str(), -1, &appId[0],
                          wideLen);
    }

    if (!name.empty() && !appId.empty()) {
      std::map<std::wstring, std::wstring> app;
      app[L"name"] = name;
      app[L"identifier"] = appId;
      apps.push_back(app);
    }
  }

  return apps;
}

void InstalledApps::getInstalledApps(
    React::JSValueObject options,
    React::ReactPromise<React::JSValueArray> &&promise) noexcept {
  // Run on background thread
  std::thread([this, options = std::move(options),
               promise = std::move(promise)]() mutable {
    try {
      // Note: On Windows, we use Get-StartApps which returns user-accessible
      // apps. The 'locations' option is acknowledged but Windows doesn't have a
      // clear distinction like macOS. Get-StartApps returns Start Menu apps
      // which corresponds to USER_APPS. For SYSTEM_APPS, we could potentially
      // add Get-AppxPackage for Windows Store apps in the future.

      // PowerShell command to get Start Menu apps with Base64 encoding
      std::wstring command =
          L"Get-StartApps | ForEach-Object { "
          L"$name = $_.Name -replace \\\"`t\\\", \\\" \\\"; "
          L"$id = $_.AppID; "
          L"if ($name -and $id) { "
          L"$nameBase64 = "
          L"[System.Convert]::ToBase64String([System.Text.Encoding]::UTF8."
          L"GetBytes($name)); "
          L"$idBase64 = "
          L"[System.Convert]::ToBase64String([System.Text.Encoding]::UTF8."
          L"GetBytes($id)); "
          L"Write-Output \\\"$($nameBase64)`t$($idBase64)\\\" "
          L"} }";

      std::wstring output = RunPowerShellCommand(command);
      auto apps = ParseAppOutput(output);

      // Convert to JSValueArray
      React::JSValueArray result;
      for (const auto &app : apps) {
        React::JSValueObject obj;

        // Convert wide strings to narrow UTF-8 for JSValue
        std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;

        auto nameIt = app.find(L"name");
        if (nameIt != app.end()) {
          obj["name"] = converter.to_bytes(nameIt->second);
        }

        auto idIt = app.find(L"identifier");
        if (idIt != app.end()) {
          obj["identifier"] = converter.to_bytes(idIt->second);
        }

        result.push_back(std::move(obj));
      }

      promise.Resolve(std::move(result));
    } catch (const std::exception &e) {
      promise.Reject(React::ReactError{"ERROR", e.what()});
    } catch (...) {
      promise.Reject(React::ReactError{"ERROR", "Unknown error occurred"});
    }
  }).detach();
}

} // namespace winrt::ReactNativeInstalledApps
