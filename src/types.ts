/**
 * AppInfo represents metadata about an installed application.
 * Fields vary by platform:
 * - macOS: includes bundle_id, version, icon, source
 * - Windows: includes appid
 * - Linux: includes categories, desktop_id
 */
export type AppInfo = {
    /** Display name of the application */
    name: string;

    /**
     * Unique identifier for the application.
     * - macOS: CFBundleIdentifier (e.g., "com.apple.Safari")
     * - Windows: AppID from Start Menu or Package Family Name
     * - Linux: desktop_id from .desktop file
     */
    identifier: string;

    /** Full path to the application bundle/executable */
    path?: string;

    /** Application version (macOS only) */
    version?: string;

    /** Path to the application icon file */
    icon?: string;

    /**
     * Application categories from .desktop file (Linux only)
     * e.g., ["Development", "IDE"]
     */
    categories?: string[];

    /**
     * How the app was discovered (macOS only)
     * - "spotlight": Found via mdfind/Spotlight
     * - "scan": Found via filesystem scan
     */
    source?: 'spotlight' | 'scan';

    /** CFBundleExecutable name (macOS only) */
    executable?: string;
};

/**
 * Predefined application locations.
 * These abstract away platform-specific paths.
 */
export enum AppLocation {
    /**
     * User-accessible applications:
     * - macOS: /Applications, ~/Applications
     * - Windows: Start Menu apps
     * - Linux: Standard XDG application directories
     */
    USER_APPS = 'user',

    /**
     * System applications and utilities:
     * - macOS: /System/Applications, /System/Library/CoreServices
     * - Windows: Windows Store apps
     * - Linux: System-wide applications
     */
    SYSTEM_APPS = 'system',
}

/**
 * Options for getInstalledApps
 */
export type GetInstalledAppsOptions = {
    /**
     * Predefined locations to search.
     * Default: [AppLocation.USER_APPS] (only user-accessible apps)
     */
    locations?: AppLocation[];

    /**
     * Additional custom paths to search for applications.
     * These are searched in addition to the locations specified.
     */
    customPaths?: string[];

    /**
     * Whether to use Spotlight for discovery on macOS.
     * Default: true
     */
    useSpotlight?: boolean;
};
