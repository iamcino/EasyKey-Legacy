/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only

Chromium address bar, EV mode, after the password-probe fix: "address bar"
still kept "bả" at the space in about half of the live tries, with no
session reset anywhere inside the word. The mixed English/Vietnamese
decision reads the language of the words before the one that just ended.
That context survives a Ctrl/Alt chord (Ctrl+T, Ctrl+W, Ctrl+L, Alt+D...),
which only forgets the last word; only a mouse click forgets everything.
So Vietnamese-looking words typed in an earlier tab ("ưw.", "ađress")
still steer "bar" in a new tab's address bar, and the space leaves the
hoi tone in place.

The key sequences below are the engine's input in the live run
(omnibox-live/step10-p2-keylog.txt): new tab, words, close tab, new tab,
words. Where a key went past the engine while the password probe was
pending, the hook reset the session before the next key; that is
replayed as startNewSession + vStartSentence, which is what the hook does.
-----------------------------------------------------------*/
#include <cstdio>
#include "../engine/Engine.h"

static int total = 0, failures = 0;
static void check(bool ok, const char* label) {
    ++total;
    if (!ok) {
        ++failures;
        std::printf("FAIL [%s]\n", label);
    }
}

static vKeyHookState* hook = nullptr;

//Telex, Unicode, EV (mixed English-Vietnamese) on: the reporter's settings
static vKeyConfig evConfig() {
    vKeyConfig cfg;
    cfg.language = 1;
    cfg.mixedEnglish = 1;
    cfg.inputType = 0;
    cfg.codeTable = 0;
    cfg.checkSpelling = 1;
    cfg.restoreIfWrongSpelling = 1;
    cfg.useModernOrthography = 0;
    cfg.useMacro = 0;
    cfg.freeMark = 0;
    cfg.quickTelex = 0;
    cfg.fixRecommendBrowser = 1;
    return cfg;
}

static Uint16 keyOf(char c) {
    switch (c) {
        case 'a': return KEY_A;
        case 'b': return KEY_B;
        case 'd': return KEY_D;
        case 'e': return KEY_E;
        case 'r': return KEY_R;
        case 's': return KEY_S;
        case 'w': return KEY_W;
        case ' ': return KEY_SPACE;
        case '.': return KEY_DOT;
    }
    return 0;
}
static void type(const char* text) {
    for (int i = 0; text[i]; i++)
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, keyOf(text[i]), evConfig(), 0, false);
}
//a Ctrl (or Alt) chord: the hook hands the engine the letter with otherControlKey set
static void chord(Uint16 code) {
    vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, code, evConfig(), 0, true);
}
static void click() {
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, evConfig());
}
static void fresh() {
    click();
    startNewSession();
    vStartSentence();
}
//what the hook does when the password state is dirty (resetTypingSessionOnHookThread)
static void hookSessionReset() {
    startNewSession();
    vStartSentence();
}
static bool barRestored() {
    return (hook->code == vRestore || hook->code == vRestoreAndStartNewSession) &&
           hook->backspaceCount == 2 && hook->newCharCount == 3;
}
static bool barKeptHoiTone() {
    return hook->code == vDoNothing;
}

//live tab 1 and tab 2 of step10-p2 d0: the first key of "address" passed raw
static void earlierTabs() {
    fresh();
    chord(KEY_T); type("www.");
    chord(KEY_W); chord(KEY_T); hookSessionReset(); type("ddress bar ");
    chord(KEY_W); chord(KEY_T); hookSessionReset(); type("ww.");
}

int main() {
    hook = (vKeyHookState*)vKeyInit();

    //1. the engine alone: one fresh field
    fresh();
    type("address bar");
    type(" ");
    check(barRestored(), "a fresh field: the space gives bar back");

    fresh();
    chord(KEY_T);
    type("address bar ");
    check(barRestored(), "Ctrl+T then address bar: the space gives bar back");

    fresh();
    hookSessionReset();
    type("ddress bar ");
    check(barRestored(), "a raw-missed a (session starts at dd): the space still gives bar back");

    //2. the live sequence: earlier tabs, then a new tab
    earlierTabs();
    chord(KEY_W); chord(KEY_T); hookSessionReset();
    type("ddress bar");
    type(" ");
    check(barRestored(), "fixed: the new tab's chords forget the closed tabs' words, the space gives bar back");

    earlierTabs();
    chord(KEY_W); chord(KEY_T);
    type("address bar");
    type(" ");
    check(barRestored(), "fixed: same with address typed whole (no raw-missed key)");

    //3. a click forgets the context: the same words, then a click into the new field
    earlierTabs();
    chord(KEY_W); chord(KEY_T); click(); hookSessionReset();
    type("ddress bar ");
    check(barRestored(), "unchanged: a mouse click before the new field forgets the earlier words");

    //4. inside one field the words before still count: no chord, no click between them
    //("tooi" is Vietnamese; "ddress" would itself count as English, it spells no Vietnamese word)
    earlierTabs();
    type(" tooi bar");
    type(" ");
    check(barKeptHoiTone(), "unchanged: in the same field the words before still steer bar");

    std::printf("MixedContextTests: %d/%d passed\n", total - failures, total);
    return failures == 0 ? 0 : 1;
}
