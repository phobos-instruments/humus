// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#import <AppKit/AppKit.h>

#import <objc/message.h>
#import <objc/runtime.h>

#define JUCE_CORE_INCLUDE_OBJC_HELPERS 1
#include <juce_gui_extra/juce_gui_extra.h>

#include "gui/plugins/clap/ClapNativeParent.h"

namespace hum::claphost {

namespace {

struct ParentViewClass : juce::ObjCClass<NSView> {
    ParentViewClass() : ObjCClass("HumusClapParentView_") {
        addMethod(@selector(isFlipped), [](id, SEL) -> BOOL { return YES; });
        registerClass();
    }
};

Class parentViewClass() {
    static ParentViewClass made;
    return made.cls;
}

class CocoaParent : public NativeParent {
public:
    CocoaParent() {
        NSView* view = [[parentViewClass() alloc] initWithFrame:NSMakeRect(0, 0, 100, 100)];
        host_.setView((__bridge void*) view);
        [view release];
    }
    ~CocoaParent() override { host_.setView(nullptr); }

    juce::Component& component() override { return host_; }
    clap_window_t window() override {
        clap_window_t w{};
        w.api = CLAP_WINDOW_API_COCOA;
        w.cocoa = host_.getView();
        return w;
    }
    void settle() override {
        juce::Component::SafePointer<juce::Component> safe(&host_);
        juce::MessageManager::callAsync([safe] {
            auto* nvc = dynamic_cast<juce::NSViewComponent*>(safe.getComponent());
            if (nvc == nullptr) return;
            NSView* view = (__bridge NSView*) nvc->getView();
            const NSRect frame = view.frame;
            [view setFrame:NSMakeRect(frame.origin.x, frame.origin.y, frame.size.width, frame.size.height + 1)];
            [view setFrame:frame];
        });
    }

private:
    juce::NSViewComponent host_;
};
}

std::unique_ptr<NativeParent> NativeParent::make() { return std::make_unique<CocoaParent>(); }

}
