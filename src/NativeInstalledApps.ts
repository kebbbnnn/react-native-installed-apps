import type { TurboModule } from 'react-native';
import { TurboModuleRegistry } from 'react-native';

/**
 * Options passed to native getInstalledApps
 */
export interface NativeGetInstalledAppsOptions {
    locations: string[];
    customPaths: string[];
    useSpotlight: boolean;
}

/**
 * Native module spec for InstalledApps.
 * This defines the interface that native code must implement.
 */
export interface Spec extends TurboModule {
    /**
     * Retrieves a list of installed applications on the current platform.
     *
     * @param options - Search options
     * @returns Promise resolving to an array of app info objects
     */
    getInstalledApps(
        options: NativeGetInstalledAppsOptions,
    ): Promise<
        Array<{
            name: string;
            identifier: string;
            path?: string;
            version?: string;
            icon?: string;
            categories?: string[];
            source?: string;
            executable?: string;
        }>
    >;
}

export default TurboModuleRegistry.getEnforcing<Spec>('InstalledApps');
