import NativeInstalledApps from './NativeInstalledApps';
import type { AppInfo, GetInstalledAppsOptions } from './types';

export type { AppInfo, GetInstalledAppsOptions };

/**
 * Retrieves a list of installed applications on the current platform.
 *
 * Platform-specific behavior:
 * - **macOS**: Uses Spotlight (mdfind) and filesystem scanning, reads Info.plist
 * - **Windows**: Uses PowerShell Get-StartApps or Get-AppxPackage
 * - **Linux**: Parses .desktop files from standard application directories
 *
 * @returns Promise resolving to an array of AppInfo objects
 *
 * @example
 * ```typescript
 * import { getInstalledApps } from 'react-native-installed-apps';
 *
 * const apps = await getInstalledApps();
 * apps.forEach(app => {
 *   console.log(`${app.name} - ${app.identifier}`);
 * });
 * ```
 */
export async function getInstalledApps(
    _options?: GetInstalledAppsOptions,
): Promise<AppInfo[]> {
    const apps = await NativeInstalledApps.getInstalledApps();
    return apps as AppInfo[];
}

export default {
    getInstalledApps,
};
