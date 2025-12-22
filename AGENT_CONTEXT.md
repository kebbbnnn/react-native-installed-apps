# react-native-installed-apps - Setup & Integration

This is a React Native native module for scanning installed applications on **macOS**, **Windows**, and **Linux**. It was ported from a Python library (installed-apps-scanner).

## Current Status

The core implementation is complete:
- ✅ TypeScript API (`src/index.ts`, `types.ts`, `NativeInstalledApps.ts`)
- ✅ macOS native module (`macos/InstalledApps.mm`) - uses Spotlight + filesystem scan + Info.plist
- ✅ Windows native module (`windows/InstalledAppsModule.cpp`) - uses PowerShell Get-StartApps
- ✅ Linux native module (`linux/InstalledAppsModule.cpp`) - parses .desktop files
- ✅ TypeScript builds successfully

## Tasks To Complete

### 1. Repository Setup
- Initialize git repo
- Set up GitHub repository
- Add CI/CD (GitHub Actions for builds)

### 2. Native Module Registration
The native modules need platform-specific registration code:

**macOS:**
- Verify the podspec works with a real React Native macOS app
- May need to add `RCT_EXTERN_MODULE` exports

**Windows:**
- Create `ReactPackageProvider.cpp` to register the module
- Add Visual Studio project files (`.vcxproj`, `.sln`)
- Register with React Native Windows runtime

**Linux:**
- Linux requires community tooling (react-native-linux)
- May need to create a CMakeLists.txt for building
- Consider Node.js addon fallback

### 3. Example App
Create an example React Native app that:
- Has macOS + Windows targets configured
- Imports and uses `getInstalledApps()`
- Displays results in a list

### 4. Testing
- Test macOS module with real `.app` bundles
- Test Windows module on Windows 10/11
- Test Linux module on Ubuntu/Fedora

### 5. Publishing
- Configure npm publishing
- Add LICENSE file
- Complete README with badges

## API Reference

```typescript
import { getInstalledApps, AppInfo } from 'react-native-installed-apps';

const apps: AppInfo[] = await getInstalledApps();
// Returns: [{ name, identifier, path?, version?, icon?, categories?, source? }]
```

## Key Files

| File | Purpose |
|------|---------|
| `src/index.ts` | Main JS entry point |
| `src/NativeInstalledApps.ts` | TurboModule spec |
| `macos/InstalledApps.mm` | macOS Obj-C++ implementation |
| `windows/InstalledAppsModule.cpp` | Windows C++ implementation |
| `linux/InstalledAppsModule.cpp` | Linux C++ implementation |

## Build Commands

```bash
npm install           # Install dependencies
npm run prepare       # Build TypeScript (uses react-native-builder-bob)
```
