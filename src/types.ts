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
 * Options for getInstalledApps
 */
export type GetInstalledAppsOptions = {
    /**
     * Whether to use Spotlight for discovery on macOS.
     * Default: true
     */
    useSpotlight?: boolean;

    /**
     * Whether to use cached results on Windows.
     * Default: true
     */
    useCache?: boolean;
};
