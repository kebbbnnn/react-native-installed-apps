#pragma once

#include "NativeModules.h"
#include "pch.h"

namespace winrt::ReactNativeInstalledApps {

REACT_MODULE(InstalledApps)
struct InstalledApps {
  REACT_INIT(Initialize)
  void Initialize(React::ReactContext const &reactContext) noexcept;

  REACT_METHOD(getInstalledApps, L"getInstalledApps")
  void
  getInstalledApps(React::JSValueObject options,
                   React::ReactPromise<React::JSValueArray> &&promise) noexcept;

private:
  React::ReactContext m_reactContext;

  // Helper to run PowerShell command and get output
  std::wstring RunPowerShellCommand(const std::wstring &command);

  // Parse PowerShell output into app list
  std::vector<std::map<std::wstring, std::wstring>>
  ParseAppOutput(const std::wstring &output);
};

} // namespace winrt::ReactNativeInstalledApps
