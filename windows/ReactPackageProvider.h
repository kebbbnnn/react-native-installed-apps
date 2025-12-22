#pragma once

#include "winrt/Microsoft.ReactNative.h"

namespace winrt::ReactNativeInstalledApps::implementation {

struct ReactPackageProvider
    : winrt::implements<ReactPackageProvider,
                        winrt::Microsoft::ReactNative::IReactPackageProvider> {
public:
  void CreatePackage(
      winrt::Microsoft::ReactNative::IReactPackageBuilder const
          &packageBuilder) noexcept;
};

} // namespace winrt::ReactNativeInstalledApps::implementation
