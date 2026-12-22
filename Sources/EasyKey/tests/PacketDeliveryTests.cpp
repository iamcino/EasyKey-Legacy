/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only

Bug D (Backspace over-deletion). The engine hands the Windows hook a packet:
"send N backspaces, then retype these characters". These tests pin the engine
side of that contract at the three places the hook depends on it:

 1. a plain Backspace tap is never a packet (the hook forwards the tap once);
 2. a word-break key pressed with Ctrl or Alt held still returns a restore
    packet whose backspace count is the whole word;
 3. a mouse click returns the same restore packet, which no one delivers, and
    leaves the old word in the engine buffer;
 4. the hook's own decision (app-core/PacketDelivery.h) not to inject a packet
    while Ctrl, Alt or Win is down.
-----------------------------------------------------------*/
#include <cstdio>
#include <string>
#include "../engine/Engine.h"
#include "../app-core/PacketDelivery.h"

static int total = 0, failures = 0;
static void check(bool ok, const char* label) {
    ++total;
    if (!ok) {
        ++failures;
        std::printf("FAIL [%s]\n", label);
    }
}

static vKeyHookState* hook = nullptr;

static vKeyConfig telexConfig() {
    vKeyConfig cfg;
    cfg.language = 1;
    cfg.inputType = 0; //Telex
    cfg.codeTable = 0; //Unicode
    cfg.checkSpelling = 1;
    cfg.restoreIfWrongSpelling = 1;
    cfg.useModernOrthography = 0;
    cfg.useMacro = 0;
    cfg.mixedEnglish = 0;
    cfg.freeMark = 0;
    cfg.quickTelex = 0;
    cfg.fixRecommendBrowser = 1;
    return cfg;
}

static void key(Uint16 code, bool otherControlKey = false) {
    vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, code, telexConfig(), 0, otherControlKey);
}
static void keys(const char* text) {
    for (const char* p = text; *p; ++p)
        key((Uint16)(*p >= 'a' && *p <= 'z' ? *p - 'a' + 'A' : *p));
}
static void click() {
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, telexConfig());
}
static void fresh() {
    //a click clears the line cache; then drop whatever word is left
    click();
    startNewSession();
}

//a plain Backspace is either forwarded untouched (code 0) or, for a tone that
//has to move, a grammar packet that nets exactly one deleted character
static bool backspaceIsSingleDelete() {
    if (hook->code == vDoNothing)
        return hook->extCode == 2;
    return hook->code == vWillProcess && hook->extCode == 4 &&
           hook->backspaceCount - hook->newCharCount == 1;
}

int main() {
    hook = (vKeyHookState*)vKeyInit();

    //1. plain Backspace taps: never more than one character, also across the
    //word boundary where the saved word comes back
    fresh();
    keys("windows"); //shows as "ưindows": wrong spelling, toned
    key(KEY_DELETE);
    check(hook->code == vDoNothing && hook->extCode == 2, "plain Backspace on a misspelled toned word is forwarded");
    fresh();
    keys("vieejt");
    key(KEY_SPACE);
    keys("hoans");
    bool allSingle = true;
    for (int n = 0; n < 14; n++) {
        key(KEY_DELETE);
        allSingle = allSingle && backspaceIsSingleDelete();
    }
    check(allSingle, "14 Backspace taps over two words each delete one character");

    //Ctrl+Backspace is the user's own word delete: forwarded, never a packet
    fresh();
    keys("windows");
    key(KEY_DELETE, true);
    check(hook->code == vDoNothing, "Ctrl+Backspace is forwarded");

#if defined(_WIN32)
    //Sections 2 and 3 pin the Windows engine returning a whole-word restore
    //packet for a misspelled toned word. The Linux test shim does not reproduce
    //that path (verified on master: the same sequence returns vDoNothing there),
    //and EasyKey ships for Windows only, so these checks run on Windows only.
    //The decision-function checks below run on every platform.
    //2. a word break with Ctrl or Alt held still asks for the whole word to be
    //deleted and retyped. Injected under Ctrl those backspaces are
    //Ctrl+Backspace, one word each; under Alt they are Alt+Backspace (undo)
    fresh();
    keys("windows");
    key(KEY_ENTER, true);
    check(hook->code == vRestoreAndStartNewSession, "Ctrl+Enter on a misspelled toned word returns a restore packet");
    check(hook->backspaceCount == 7 && hook->newCharCount == 7, "the Ctrl+Enter packet deletes and retypes all 7 characters");
    fresh();
    keys("windows");
    key(KEY_TAB, true);
    check(hook->code == vRestoreAndStartNewSession && hook->backspaceCount == 7, "Alt+Tab returns the same 7-backspace packet");
    fresh();
    keys("windows");
    key(KEY_LEFT, true);
    check(hook->code == vRestoreAndStartNewSession && hook->backspaceCount == 7, "Ctrl+Left returns the same 7-backspace packet");
#endif
    //a correctly spelled word gives no packet under Ctrl
    fresh();
    keys("vieejt");
    key(KEY_ENTER, true);
    check(hook->code == vDoNothing, "Ctrl+Enter on a correct word is forwarded");

#if defined(_WIN32)
    //3. a mouse click returns the restore packet too; the mouse hook sends nothing
    fresh();
    keys("windows");
    click();
    check(hook->code == vRestoreAndStartNewSession && hook->backspaceCount == 7, "a click on a misspelled toned word returns an undelivered restore packet");
#endif

    //4. the hook's decision (app-core/PacketDelivery.h): no packet is injected while
    //Ctrl, Alt or Win is down, in any combination; Shift alone never blocks one
    check(canInjectPacket(false, false, false), "no modifier: the packet is injected");
    bool blockedAll = true;
    for (int m = 1; m < 8; m++)
        blockedAll = blockedAll && !canInjectPacket((m & 1) != 0, (m & 2) != 0, (m & 4) != 0);
    check(blockedAll, "Ctrl, Alt or Win down, alone or together: nothing is injected");
#if defined(_WIN32)
    //the packets of section 2 are exactly the ones the decision now stops
    fresh();
    keys("windows");
    key(KEY_ENTER, true);
    check(hook->code != vDoNothing && !canInjectPacket(true, false, false), "the Ctrl+Enter restore packet is not injected");
#endif

    //the Chromium Shift+Left goes out only together with the backspaces that consume it
    check(!canSelectForBackspaces(0, MAX_BUFF), "no backspace: no selection");
    check(canSelectForBackspaces(1, MAX_BUFF) && canSelectForBackspaces(MAX_BUFF - 1, MAX_BUFF), "backspaces sent: selection allowed");
    check(canSelectForBackspaces(MAX_BUFF, MAX_BUFF), "full-window backspaces sent: selection allowed");
    check(!canSelectForBackspaces(255, MAX_BUFF), "backspaces not sent: no selection left behind");

    //browser suggestion fix (issue 134): Chromium selects the last character
    //only in its own controls; pages and unknown focus get plain backspaces.
    //The focus verdict is UIA-based: GUITHREADINFO reports Chrome_WidgetWin_1
    //for page and address bar alike, so the PR 228 focus-window class check
    //never saw a page and the selection kept eating letters in the TikTok
    //LIVE chat on 1.4.0
    check(classifyChromiumFocus(true, false, false) == ChromiumFocus::WebPage,
          "Document ancestor: focus in the page");
    check(classifyChromiumFocus(false, true, true) == ChromiumFocus::BrowserChrome,
          "omnibox class: focus in browser controls");
    check(classifyChromiumFocus(false, false, true) == ChromiumFocus::BrowserChrome,
          "toolbar ancestor: focus in browser controls");
    check(classifyChromiumFocus(false, false, false) == ChromiumFocus::Unknown,
          "no UIA evidence: focus unknown");
    //a page widget with ARIA role="toolbar" is a UIA ToolBar too: an editor
    //inside one is still in the page, so the Document wins over a toolbar
    //(only the omnibox class is browser-only and outranks it)
    check(classifyChromiumFocus(true, false, true) == ChromiumFocus::WebPage,
          "page editor inside an ARIA toolbar: still the page");
    check(browserSuggestionFix(true, true, true, ChromiumFocus::BrowserChrome, 1, MAX_BUFF) == BrowserSuggestionFix::SelectLast,
          "Chromium address bar: select the last character");
    check(browserSuggestionFix(true, true, true, ChromiumFocus::WebPage, 1, MAX_BUFF) == BrowserSuggestionFix::None,
          "Chromium web page: plain backspaces, no selection");
    check(browserSuggestionFix(true, true, true, ChromiumFocus::Unknown, 1, MAX_BUFF) == BrowserSuggestionFix::None,
          "Chromium focus unknown: plain backspaces, never select into a page");
    check(browserSuggestionFix(true, true, true, ChromiumFocus::BrowserChrome, 0, MAX_BUFF) == BrowserSuggestionFix::None,
          "Chromium, nothing to delete: no selection");
    check(browserSuggestionFix(true, true, true, ChromiumFocus::BrowserChrome, 255, MAX_BUFF) == BrowserSuggestionFix::None,
          "Chromium, backspaces not sent: no selection");
    check(browserSuggestionFix(true, true, false, ChromiumFocus::Unknown, 1, MAX_BUFF) == BrowserSuggestionFix::EmptyChar &&
          browserSuggestionFix(true, true, false, ChromiumFocus::WebPage, 0, MAX_BUFF) == BrowserSuggestionFix::EmptyChar,
          "other apps keep the empty character");
    check(browserSuggestionFix(false, true, true, ChromiumFocus::BrowserChrome, 1, MAX_BUFF) == BrowserSuggestionFix::None &&
          browserSuggestionFix(false, true, false, ChromiumFocus::Unknown, 1, MAX_BUFF) == BrowserSuggestionFix::None,
          "fixes off: nothing extra");
    check(browserSuggestionFix(true, false, true, ChromiumFocus::BrowserChrome, 1, MAX_BUFF) == BrowserSuggestionFix::None &&
          browserSuggestionFix(true, false, false, ChromiumFocus::Unknown, 1, MAX_BUFF) == BrowserSuggestionFix::None,
          "unguarded packet: nothing extra");

    //6. harness #134: a Chromium contenteditable controlled surface (the
    //TikTok LIVE chat shape). Its async DOM answers a Backspace that
    //consumes a selection by deleting the selection and one more
    //character. The harness must go red under the pre-#241 delivery
    //(SelectLast inside the page) and stay exact, with zero Shift+Left,
    //under the current verdicts. Typed sequence vs result, shifts counted
    {
        struct ControlledEditor {
            std::wstring text;
            bool selection = false;
            int shifts = 0;
            void deliver(BrowserSuggestionFix fix, int backspaces, const std::wstring& retype) {
                if (fix == BrowserSuggestionFix::SelectLast) {
                    ++shifts;
                    selection = !text.empty();
                }
                if (fix == BrowserSuggestionFix::EmptyChar)
                    text.push_back(L'\u202F'), ++backspaces;
                for (int i = 0; i < backspaces && !text.empty(); ++i) {
                    text.pop_back();
                    if (selection) {
                        selection = false;
                        if (!text.empty())
                            text.pop_back(); //the controlled surface eats one more
                    }
                }
                text += retype;
            }
        };
        //packet: "la" -> "l\u00E0" is one backspace, retype the toned a;
        //the letter before the word must survive every delivery
        auto runPacket = [](ChromiumFocus focus) {
            ControlledEditor ed;
            ed.text = L"Tieng Viet la";
            BrowserSuggestionFix fix = browserSuggestionFix(true, true, true, focus, 1, MAX_BUFF);
            ed.deliver(fix, 1, L"\u00E0");
            return ed;
        };
        ControlledEditor page = runPacket(ChromiumFocus::WebPage);
        check(page.shifts == 0 && page.text == L"Tieng Viet l\u00E0",
              "harness 134: page editor exact, zero Shift+Left");
        ControlledEditor unknown = runPacket(ChromiumFocus::Unknown);
        check(unknown.shifts == 0 && unknown.text == L"Tieng Viet l\u00E0",
              "harness 134: unknown focus exact, zero Shift+Left");
        ControlledEditor preFix;
        preFix.text = L"Tieng Viet la";
        preFix.deliver(BrowserSuggestionFix::SelectLast, 1, L"\u00E0");
        check(preFix.shifts == 1 && preFix.text != L"Tieng Viet l\u00E0",
              "harness 134 goes red under pre-241 SelectLast in the page");
        ControlledEditor chrome = runPacket(ChromiumFocus::BrowserChrome);
        check(chrome.shifts == 1, "harness 134: browser controls keep the selection fix");
    }

    //7. UIA classification walk guard: a cold-tree walk gets a small time
    //budget, past it the verdict is Unknown (plain backspaces); the
    //omnibox class or a Document ends the walk at once
    check(!chromiumFocusWalkExpired(1000, 1000 + kChromiumFocusWalkBudgetMs - 1),
          "walk inside its budget continues");
    check(chromiumFocusWalkExpired(1000, 1000 + kChromiumFocusWalkBudgetMs),
          "walk at its budget stops as Unknown");
    check(!chromiumFocusWalkExpired(1000, 999), "a clock reading before the walk does not expire it");
    check(chromiumFocusWalkDone(true, false) && chromiumFocusWalkDone(false, true) &&
          !chromiumFocusWalkDone(false, false),
          "Document or omnibox ends the walk; a toolbar alone does not");

    //a packet is honored whole or dropped whole, never half (A3-1): the
    //engine's full window is MAX_BUFF, and a count past it cannot be honored
    check(packetHonorable(0, 0, MAX_BUFF) && packetHonorable(MAX_BUFF, MAX_BUFF, MAX_BUFF), "counts inside the window are honored");
    check(!packetHonorable(MAX_BUFF + 1, MAX_BUFF, MAX_BUFF) && !packetHonorable(MAX_BUFF, MAX_BUFF + 1, MAX_BUFF), "a count past the window drops the whole packet");
    check(!packetHonorable(-1, 0, MAX_BUFF) && !packetHonorable(0, -1, MAX_BUFF), "negative counts are not honored");

    //the key retyped after a restore packet follows the engine case rule
    //(Shift XOR CapsLock), not OR (A10-2)
    {
        //Notepad: a packet with a space inside goes out as key presses
        const uint32_t fix[] = {' ', 'S', 'I', ' ', 'S', 'I', 'H', 'T' | CAPS_MASK};
        const uint32_t noSpace[] = {'P', 'E', 'E', 'K'};
        const uint32_t converted[] = {' ', 0xED | CHAR_CODE_MASK, 'H', 'T'};
        const uint32_t symbol[] = {' ', '1' | CAPS_MASK};
        check(packetNeedsKeyPresses(fix, 8, CAPS_MASK, true, false), "Notepad: typed keys with a space go as key presses");
        check(!packetNeedsKeyPresses(fix, 8, CAPS_MASK, false, false), "other apps keep Unicode characters");
        check(!packetNeedsKeyPresses(fix, 8, CAPS_MASK, true, true), "not with Shift held");
        check(!packetNeedsKeyPresses(noSpace, 4, CAPS_MASK, true, false), "no space inside: unchanged");
        check(!packetNeedsKeyPresses(converted, 4, CAPS_MASK, true, false) && !packetNeedsKeyPresses(symbol, 2, CAPS_MASK, true, false), "a converted letter or a symbol: unchanged");
        check(keyPressNeedsShift('T', true, false) && !keyPressNeedsShift('T', false, false) && keyPressNeedsShift('T', false, true) && !keyPressNeedsShift('T', true, true) && !keyPressNeedsShift(' ', false, true), "Shift for a letter against CapsLock");
    }
    check(!restoreKeyIsCaps(false, false) && restoreKeyIsCaps(true, false) && restoreKeyIsCaps(false, true) && !restoreKeyIsCaps(true, true), "restore key case: Shift XOR CapsLock");

#if defined(_WIN32)
    //5. a word of exactly MAX_BUFF inserts restored on Esc: the engine emits
    //backspaceCount == MAX_BUFF, the packet A3-1 is about
    fresh();
    keys("as");
    for (int n = 0; n < 31; n++)
        key((Uint16)'B');
    key(KEY_ESC);
    check(hook->code == vWillProcess && hook->backspaceCount == MAX_BUFF && hook->newCharCount == MAX_BUFF, "Esc on a 32-insert word returns the full-window restore packet");

    //the a-s-s restore packet the hook retypes under Shift+CapsLock (A10-2):
    //capsStatus 0 is the XOR result for both modifiers down, and the packet
    //body carries the lowercase a
    fresh();
    keys("ass");
    check(hook->code == vRestore && hook->backspaceCount == 1 && hook->newCharCount == 1 && hook->charData[0] == KEY_A, "a-s-s returns the restore packet with the lowercase body");
#endif

    std::printf("%d/%d packet delivery tests passed\n", total - failures, total);
    return failures == 0 ? 0 : 1;
}
