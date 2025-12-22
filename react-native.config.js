```javascript
module.exports = {
  dependency: {
    platforms: {
      // iOS not supported (macOS only)
      ios: null,

      // Android not supported
      android: null,

      // macOS - uses CocoaPods
      macos: {
        podspecPath: './macos/react-native-installed-apps.podspec',
      },

      // Windows - uses Visual Studio / MSBuild
      windows: {
        sourceDir: './windows',
        solutionFile: 'ReactNativeInstalledApps.sln',
        projects: [
          {
            projectFile: 'ReactNativeInstalledApps.vcxproj',
            directDependency: true,
          },
        ],
      },

      // Linux - not officially supported by React Native
      // Uses CMake for building: cd linux && cmake . && make
      // Integration depends on the specific React Native Linux fork being used
    },
  },
};
```
