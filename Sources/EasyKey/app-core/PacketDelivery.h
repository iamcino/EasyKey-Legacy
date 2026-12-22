//
//  PacketDelivery.h
//  EasyKey
//  Copyright (C) 2026 Cino
//  SPDX-License-Identifier: GPL-3.0-only
//
//  Whether the Windows hook may inject an engine packet (backspaces, then the
//  retyped characters). Pure decisions, no Win32 calls, so the tests can
//  exercise them.
//
//  A packet's backspaces are plain key events. The application combines them
//  with the modifiers that are down at that moment: with Ctrl down every
//  injected Backspace is Ctrl+Backspace (delete the whole word before the
//  caret), with Alt down it is Alt+Backspace (undo), and the Shift+Left the
//  Chromium fix sends first becomes Ctrl+Shift+Left (select the whole word) or
//  Win+Shift+Left (move the window). A packet of N backspaces then removes up
//  to N words instead of N characters, and its retyped characters are dropped
//  as shortcuts. So with Ctrl, Alt or Win down a packet is never injected.
//

#ifndef PacketDelivery_h
#define PacketDelivery_h

#include <cstdint>

//true when a packet may be injected with these modifiers physically down
inline bool canInjectPacket(bool ctrlDown, bool altDown, bool winDown) {
    return !ctrlDown && !altDown && !winDown;
}

//the Chromium fix selects the last character (Shift+Left) so that the first
//backspace takes the browser's suggestion with it. That selection is only
//safe when the backspaces that consume it are really sent: the same range
//the hook's backspace loop uses. Outside it the selection would stay behind
//for the next key to delete.
inline bool canSelectForBackspaces(int backspaceCount, int maxBackspaces) {
    return backspaceCount > 0 && backspaceCount <= maxBackspaces;
}

//a packet is honored whole or dropped whole, never half. The engine's window
//is MAX_BUFF inserts, so a count of exactly MAX_BUFF is a real packet (a
//full-window word restored on Esc) and the hook sends its backspaces like any
//other. A count past the window cannot be honored: sending the replacement
//text without its backspaces would append the new word after the old one, so
//the hook drops the packet and forgets the session instead.
inline bool packetHonorable(int backspaceCount, int newCharCount, int maxBuff) {
    return backspaceCount >= 0 && backspaceCount <= maxBuff &&
           newCharCount >= 0 && newCharCount <= maxBuff;
}

//how a packet guards against a browser's suggestion before its backspaces.
//Chromium browsers (Chrome, Edge, Brave and forks that run as chrome.exe,
//such as Helium) select the last character with Shift+Left; other apps get
//an empty character (U+202F) and one more backspace.
//
//Inside a web page Chromium sends nothing extra: some page editors (the
//TikTok LIVE chat, issue 134) delete the selection and then one more
//character on that Backspace, so every packet ate the letter before the word
//("Tiếng Việt là" came out "iếngiệt à"). Pages handle plain
//backspaces; the suggestion the fix is for is the address bar's.
//
//Where focus sits inside Chromium cannot be read from the focus window:
//GUITHREADINFO reports the top-level Chrome_WidgetWin_1 for the page and the
//address bar alike, and Chrome_RenderWidgetHostHWND is a child that never
//takes keyboard focus, so a class check on the focus window never sees a
//page (the first fix for issue 134, PR 228, was dead for this reason). The
//verdict comes from the UIA focused element instead, read on the probe
//worker and cached for the hook: a Document ancestor means the page, the
//omnibox class or a toolbar ancestor means the browser's own controls.
//Unknown focus gets plain backspaces too: selecting into a page eats
//letters, while a plain backspace in the address bar only risks the
//suggestion the selection was guarding against.
enum class ChromiumFocus {
    Unknown,       //no verdict yet for this focus
    WebPage,       //focused element is inside the page document
    BrowserChrome  //focused element is a browser control (address bar)
};

//A Document ancestor outranks a toolbar: a page widget with ARIA
//role="toolbar" is a UIA ToolBar as well, and an editor inside one is still
//in the page (selecting into it is what ate letters in issue 134). Only the
//omnibox class is browser-only, and the browser's toolbars never sit under a
//Document.
inline ChromiumFocus classifyChromiumFocus(bool documentAncestor, bool omniboxClass,
                                           bool toolbarAncestor) {
    if (omniboxClass)
        return ChromiumFocus::BrowserChrome;
    if (documentAncestor)
        return ChromiumFocus::WebPage;
    if (toolbarAncestor)
        return ChromiumFocus::BrowserChrome;
    return ChromiumFocus::Unknown;
}

//the classification walk is up to 12 ancestors with two cross-process
//property reads each, on the probe worker. First focus into a cold
//Chromium activates its accessibility tree and those reads can stall for
//seconds; the worker then answers late for every focus behind it. The walk
//gets a small time budget: past it the verdict is Unknown, which already
//fails safe to plain backspaces, instead of a late BrowserChrome that
//could select into a page the user has since moved to. The omnibox class
//is browser-only and outranks a Document, so seeing it ends the walk at
//once; a Document ends it too, nothing above the page root is page content
constexpr uint64_t kChromiumFocusWalkBudgetMs = 20;

inline bool chromiumFocusWalkExpired(uint64_t startTick, uint64_t nowTick) {
    return nowTick >= startTick && (nowTick - startTick) >= kChromiumFocusWalkBudgetMs;
}

inline bool chromiumFocusWalkDone(bool documentAncestor, bool omniboxClass) {
    return documentAncestor || omniboxClass;
}

enum class BrowserSuggestionFix {
    None,        //send the packet's backspaces only
    SelectLast,  //Shift+Left first; the backspaces consume the selection
    EmptyChar    //send U+202F, then one more backspace than the packet's
};

// fixOn: the browser fixes are on (vFixBrowserOff is 0).
// packetGuarded: the packet takes the fix (its extCode is not 4).
// chromiumBrowser: the front app is a Chromium browser (_chromiumBrowser).
// focus: where focus sits inside Chromium (classifyChromiumFocus).
inline BrowserSuggestionFix browserSuggestionFix(bool fixOn, bool packetGuarded, bool chromiumBrowser,
                                                 ChromiumFocus focus, int backspaceCount, int maxBackspaces) {
    if (!fixOn || !packetGuarded)
        return BrowserSuggestionFix::None;
    if (!chromiumBrowser)
        return BrowserSuggestionFix::EmptyChar;
    if (focus != ChromiumFocus::BrowserChrome || !canSelectForBackspaces(backspaceCount, maxBackspaces))
        return BrowserSuggestionFix::None;
    return BrowserSuggestionFix::SelectLast;
}

//the key retyped after a restore packet takes the case the engine used for
//the word: Shift XOR CapsLock. OR would retype it uppercase under
//Shift+CapsLock, where the keyboard and the engine both say lowercase.
inline bool restoreKeyIsCaps(bool shiftDown, bool capsLockOn) {
    return shiftDown != capsLockOn;
}

//The Windows 11 Notepad reads injected Unicode characters (VK_PACKET) late:
//past the first space of a burst every one of them comes out as the last one
//sent, so "thí is" fixed to "this is " became eight spaces. Real key presses
//carry their own character and are not affected. A packet with a space inside
//(a fix of the word before, Esc after a space) only holds typed keys, so it can
//go out as key presses. Letters, digits and spaces only: everything else depends
//on the keyboard layout. Not with Shift held, it would change every key.
//data: the packet's characters, plain key codes plus capsMask; anything with
//another bit set is a converted character.
inline bool packetNeedsKeyPresses(const uint32_t* data, int count, uint32_t capsMask, bool notepad, bool shiftDown) {
    if (!notepad || shiftDown)
        return false;
    bool space = false;
    for (int n = 0; n < count; n++) {
        const uint32_t key = data[n] & ~capsMask;
        const bool letter = key >= 'A' && key <= 'Z';
        const bool digit = key >= '0' && key <= '9' && !(data[n] & capsMask);
        if (key == ' ')
            space = true;
        else if (!letter && !digit)
            return false;
    }
    return space;
}

//a letter sent as a key press needs Shift when its case is not what CapsLock gives
inline bool keyPressNeedsShift(uint32_t key, bool caps, bool capsLockOn) {
    return key >= 'A' && key <= 'Z' && caps != capsLockOn;
}

#endif /* PacketDelivery_h */
