import NativeInstalledApps from './NativeInstalledApps';
import { AppLocation } from './types';
import type { AppInfo, GetInstalledAppsOptions } from './types';

export { AppLocation };
export type { AppInfo, GetInstalledAppsOptions };

/**
 * Retrieves a list of installed applications on the current platform.
 *
 * Platform-specific behavior:
 * - **macOS**: Uses Spotlight (mdfind) and filesystem scanning, reads Info.plist
 * - **Windows**: Uses PowerShell Get-StartApps or Get-AppxPackage
 * - **Linux**: Parses .desktop files from standard application directories
 *
 * @param options - Optional configuration for app discovery
 * @returns Promise resolving to an array of AppInfo objects
 *
 * @example
 * ```typescript
 * import { getInstalledApps, AppLocation } from 'react-native-installed-apps';
 *
 * // Get only user-accessible apps (default)
 * const userApps = await getInstalledApps();
 *
 * // Get all apps including system utilities
 * const allApps = await getInstalledApps({
 *   locations: [AppLocation.USER_APPS, AppLocation.SYSTEM_APPS]
 * });
 *
 * // Search custom paths
 * const customApps = await getInstalledApps({
 *   customPaths: ['/opt/my-apps']
 * });
 * ```
 */
export async function getInstalledApps(
    options?: GetInstalledAppsOptions,
): Promise<AppInfo[]> {
    // Build native options
    const nativeOptions = {
        locations: options?.locations ?? [AppLocation.USER_APPS],
        customPaths: options?.customPaths ?? [],
        useSpotlight: options?.useSpotlight ?? true,
    };

    const apps = await NativeInstalledApps.getInstalledApps(nativeOptions);
    return apps as AppInfo[];
}

export default {
    getInstalledApps,
    AppLocation,
};
