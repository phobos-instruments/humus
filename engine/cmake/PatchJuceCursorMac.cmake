# macOS shows its resize arrows a few points outside a resizable window's
# edge, where no JUCE component sits; JUCE answered every mouse move there by
# setting the plain arrow, so the resize cursor never stayed on screen. The
# patch leaves the pointer alone on that band. Idempotent; by hand:
#   cmake -DJUCE_SOURCE_DIR=engine/build/_deps/juce-src -P <this file>

if(NOT DEFINED JUCE_SOURCE_DIR)
  message(FATAL_ERROR "pass -DJUCE_SOURCE_DIR=<juce checkout>")
endif()

set(_f "${JUCE_SOURCE_DIR}/modules/juce_gui_basics/native/juce_NSViewComponentPeer_mac.mm")
if(NOT EXISTS "${_f}")
  message(FATAL_ERROR "not a JUCE tree: ${_f} missing")
endif()

file(READ "${_f}" _src)

if(_src MATCHES "HUMUS-PATCH")
  message(STATUS "JUCE macOS resize cursor patch already applied")
  return()
endif()

macro(hum_replace old new what)
  string(FIND "${_src}" "${old}" _at)
  if(_at EQUAL -1)
    message(FATAL_ERROR "${what} anchor not found - JUCE version changed, revisit this patch")
  endif()
  string(REPLACE "${old}" "${new}" _src "${_src}")
endmacro()

set(_old_up "        sendMouseEvent (ev);
        showArrowCursorIfNeeded();
    }")
set(_new_up "        sendMouseEvent (ev);

        if (! isOnResizeBand (ev))
            showArrowCursorIfNeeded();
    }")
hum_replace("${_old_up}" "${_new_up}" "redirectMouseUp")

set(_old_move "                              getMousePressure (ev), MouseInputSource::defaultOrientation, getMouseTime (ev));

        showArrowCursorIfNeeded();
    }")
set(_new_move "                              getMousePressure (ev), MouseInputSource::defaultOrientation, getMouseTime (ev));

        if (! isOnResizeBand (ev))
            showArrowCursorIfNeeded();
    }

    // HUMUS-PATCH: AppKit shows its resize arrows on a band around a resizable
    // window's frame, mostly outside the content view, where no component is
    // under the mouse; setting the arrow there hid them. See
    // engine/cmake/PatchJuceCursorMac.cmake.
    static bool isOnResizeBand (NSEvent* ev)
    {
        NSWindow* window = [ev window];

        if (window == nil || ([window styleMask] & NSWindowStyleMaskResizable) == 0)
            return false;

        const NSPoint windowPos = [ev locationInWindow];
        const NSPoint screenPos = [window convertRectToScreen: NSMakeRect (windowPos.x, windowPos.y, 1.0f, 1.0f)].origin;
        const CGFloat band = 6.0;
        const NSRect frame = [window frame];

        return NSPointInRect (screenPos, NSInsetRect (frame, -band, -band))
            && ! NSPointInRect (screenPos, NSInsetRect (frame, band, band));
    }")
hum_replace("${_old_move}" "${_new_move}" "redirectMouseMove")

file(WRITE "${_f}" "${_src}")
message(STATUS "JUCE macOS resize cursor patch applied (no arrow on a window's resize band)")
