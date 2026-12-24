// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#import <AppKit/AppKit.h>

#include "plugin/DawDocument.h"

namespace hum {

std::string dawDocumentPath() {
    @autoreleasepool {
        NSMutableArray<NSWindow*>* windows = [NSMutableArray array];
        if (NSApp.mainWindow != nil) [windows addObject:NSApp.mainWindow];
        if (NSApp.orderedWindows != nil) [windows addObjectsFromArray:NSApp.orderedWindows];
        for (NSWindow* window in windows) {
            NSURL* url = window.representedURL;
            if (url != nil && url.isFileURL && url.path.length > 0) return std::string(url.path.UTF8String);
        }
    }
    return {};
}

}
