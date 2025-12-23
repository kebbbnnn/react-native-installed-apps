#import "InstalledApps.h"
#import <AppKit/AppKit.h>
#import <Foundation/Foundation.h>

@implementation InstalledApps

RCT_EXPORT_MODULE()

// Path mappings for location types
static NSArray<NSString *> *userAppDirs(void) {
  NSString *homeDir = NSHomeDirectory();
  return @[
    @"/Applications",
    [homeDir stringByAppendingPathComponent:@"Applications"]
  ];
}

static NSArray<NSString *> *systemAppDirs(void) {
  return @[
    @"/Applications/Utilities", @"/System/Applications",
    @"/System/Applications/Utilities", @"/System/Library/CoreServices"
  ];
}

// Read Info.plist from an .app bundle and extract metadata
- (NSDictionary *)readInfoPlistForAppAtPath:(NSString *)appPath {
  NSMutableDictionary *info = [NSMutableDictionary dictionary];

  NSString *plistPath =
      [appPath stringByAppendingPathComponent:@"Contents/Info.plist"];
  NSDictionary *plist = [NSDictionary dictionaryWithContentsOfFile:plistPath];

  if (!plist) {
    // Fallback: use the app name from the path
    NSString *appName =
        [[appPath lastPathComponent] stringByDeletingPathExtension];
    info[@"name"] = appName;
    return info;
  }

  // Extract name
  NSString *name = plist[@"CFBundleDisplayName"] ?: plist[@"CFBundleName"];
  if (!name) {
    name = [[appPath lastPathComponent] stringByDeletingPathExtension];
  }
  info[@"name"] = name;

  // Extract bundle identifier
  NSString *bundleId = plist[@"CFBundleIdentifier"];
  if (bundleId) {
    info[@"identifier"] = bundleId;
  }

  // Extract version
  NSString *version =
      plist[@"CFBundleShortVersionString"] ?: plist[@"CFBundleVersion"];
  if (version) {
    info[@"version"] = version;
  }

  // Extract executable
  NSString *executable = plist[@"CFBundleExecutable"];
  if (executable) {
    info[@"executable"] = executable;
  }

  // Extract icon
  NSString *iconFile = plist[@"CFBundleIconFile"];
  if (iconFile) {
    if (![iconFile.lowercaseString hasSuffix:@".icns"]) {
      iconFile = [iconFile stringByAppendingString:@".icns"];
    }
    NSString *iconPath =
        [[appPath stringByAppendingPathComponent:@"Contents/Resources"]
            stringByAppendingPathComponent:iconFile];
    if ([[NSFileManager defaultManager] fileExistsAtPath:iconPath]) {
      info[@"icon"] = iconPath;
    }
  }

  return info;
}

// Use Spotlight to find .app bundles, filtered to allowed directories
- (NSArray<NSString *> *)spotlightFindAppsInDirs:
    (NSArray<NSString *> *)allowedDirs {
  NSMutableArray<NSString *> *paths = [NSMutableArray array];

  @try {
    NSTask *task = [[NSTask alloc] init];
    task.launchPath = @"/usr/bin/mdfind";
    task.arguments =
        @[ @"kMDItemContentType == 'com.apple.application-bundle'" ];

    NSPipe *pipe = [NSPipe pipe];
    task.standardOutput = pipe;
    task.standardError = [NSPipe pipe];

    [task launch];
    [task waitUntilExit];

    if (task.terminationStatus == 0) {
      NSData *data = [[pipe fileHandleForReading] readDataToEndOfFile];
      NSString *output = [[NSString alloc] initWithData:data
                                               encoding:NSUTF8StringEncoding];

      for (NSString *line in [output componentsSeparatedByString:@"\n"]) {
        NSString *trimmed =
            [line stringByTrimmingCharactersInSet:
                      [NSCharacterSet whitespaceAndNewlineCharacterSet]];
        if (trimmed.length > 0 && [trimmed hasSuffix:@".app"]) {
          // Filter: only include apps in allowed directories
          for (NSString *allowedDir in allowedDirs) {
            if ([trimmed hasPrefix:allowedDir]) {
              [paths addObject:trimmed];
              break;
            }
          }
        }
      }
    }
  } @catch (NSException *exception) {
    NSLog(@"[InstalledApps] Spotlight search failed: %@", exception);
  }

  return paths;
}

// Scan directories for .app bundles
- (NSArray<NSString *> *)scanDirectoriesForApps:
    (NSArray<NSString *> *)directories {
  NSMutableArray<NSString *> *paths = [NSMutableArray array];
  NSFileManager *fm = [NSFileManager defaultManager];

  for (NSString *baseDir in directories) {
    if (![fm fileExistsAtPath:baseDir]) {
      continue;
    }

    NSDirectoryEnumerator *enumerator = [fm enumeratorAtPath:baseDir];
    NSString *relativePath;

    while ((relativePath = [enumerator nextObject])) {
      if ([relativePath hasSuffix:@".app"]) {
        NSString *fullPath =
            [baseDir stringByAppendingPathComponent:relativePath];
        [paths addObject:fullPath];
        // Don't descend into .app bundles
        [enumerator skipDescendants];
      }
    }
  }

  return paths;
}

// Build search directories from options
- (NSArray<NSString *> *)buildSearchDirsFromOptions:(NSDictionary *)options {
  NSMutableArray<NSString *> *dirs = [NSMutableArray array];

  // Get locations array
  NSArray<NSString *> *locations = options[@"locations"];
  if (locations) {
    for (NSString *location in locations) {
      if ([location isEqualToString:@"user"]) {
        [dirs addObjectsFromArray:userAppDirs()];
      } else if ([location isEqualToString:@"system"]) {
        [dirs addObjectsFromArray:systemAppDirs()];
      }
    }
  }

  // Add custom paths
  NSArray<NSString *> *customPaths = options[@"customPaths"];
  if (customPaths) {
    [dirs addObjectsFromArray:customPaths];
  }

  return dirs;
}

RCT_EXPORT_METHOD(getInstalledApps : (NSDictionary *)options resolve : (
    RCTPromiseResolveBlock)resolve reject : (RCTPromiseRejectBlock)reject) {
  dispatch_async(
      dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
        @try {
          NSMutableArray<NSDictionary *> *apps = [NSMutableArray array];
          NSMutableSet<NSString *> *seen = [NSMutableSet set];

          // Build search directories from options
          NSArray<NSString *> *searchDirs =
              [self buildSearchDirsFromOptions:options];

          // Check if Spotlight should be used
          BOOL useSpotlight = YES;
          if (options[@"useSpotlight"] != nil) {
            useSpotlight = [options[@"useSpotlight"] boolValue];
          }

          NSMutableArray<NSString *> *allPaths = [NSMutableArray array];
          NSSet<NSString *> *spotlightSet = nil;

          // 1. Use Spotlight if enabled
          if (useSpotlight) {
            NSArray<NSString *> *spotlightPaths =
                [self spotlightFindAppsInDirs:searchDirs];
            spotlightSet = [NSSet setWithArray:spotlightPaths];
            [allPaths addObjectsFromArray:spotlightPaths];
          }

          // 2. Scan directories
          NSArray<NSString *> *scannedPaths =
              [self scanDirectoriesForApps:searchDirs];
          [allPaths addObjectsFromArray:scannedPaths];

          // Process each app
          for (NSString *path in allPaths) {
            NSString *normalizedPath = [path stringByStandardizingPath];

            if ([seen containsObject:normalizedPath]) {
              continue;
            }
            [seen addObject:normalizedPath];

            NSMutableDictionary *appInfo =
                [[self readInfoPlistForAppAtPath:normalizedPath] mutableCopy];
            appInfo[@"path"] = normalizedPath;

            // Set identifier if not already set
            if (!appInfo[@"identifier"]) {
              appInfo[@"identifier"] = [[normalizedPath lastPathComponent]
                  stringByDeletingPathExtension];
            }

            // Set source
            if (spotlightSet && [spotlightSet containsObject:path]) {
              appInfo[@"source"] = @"spotlight";
            } else {
              appInfo[@"source"] = @"scan";
            }

            [apps addObject:appInfo];
          }

          // Sort by name
          [apps sortUsingComparator:^NSComparisonResult(NSDictionary *a,
                                                        NSDictionary *b) {
            NSString *nameA = [a[@"name"] lowercaseString] ?: @"";
            NSString *nameB = [b[@"name"] lowercaseString] ?: @"";
            return [nameA compare:nameB];
          }];

          resolve(apps);
        } @catch (NSException *exception) {
          reject(@"ERROR", exception.reason, nil);
        }
      });
}

// Required for RCTBridgeModule
+ (BOOL)requiresMainQueueSetup {
  return NO;
}

@end
