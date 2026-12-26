/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only

Auto-capitalize first letter (upperCaseFirstChar) vs mouse caret
reposition. Field report 2026-12-11 (Codex app, not Messenger):
clicking back into a sentence to insert text capitalizes the first
inserted letter; a genuine sentence start sometimes does not.

Mechanism: a foreground commit (CommitApp/CommitGame in the hook)
arms sentence capitalization via vStartSentence. The mouse hook
sends a Mouse event for both button-down and button-up, and the
foreground commit lands between them, so the click that switched
windows used to be exempted from clearing the armed status. That
exemption also kept the status armed when the click only moved the
caret inside existing text (click-switch into a window, or a fresh
commit produced by an in-app click), capitalizing mid-sentence.

Rule pinned here: a mouse click always disarms sentence
capitalization - the caret position after a click is unknown, it
may be mid-word. Window switches without a click (Alt-Tab) keep
the armed status, and true sentence starts (dot/question/exclaim
+ space, Enter) keep capitalizing.
-----------------------------------------------------------*/
#include <cstdio>
#include <string>
#include "../engine/Engine.h"

static int total = 0, failures = 0;
static vKeyHookState* hook = nullptr;
static std::wstring screen;

static vKeyConfig cfg(bool upper) {
    vKeyConfig c;
    c.language = 1;
    c.inputType = 0; //Telex
    c.codeTable = 0; //Unicode
    c.checkSpelling = 1;
    c.restoreIfWrongSpelling = 1;
    c.useModernOrthography = 1;
    c.useMacro = 0;
    c.mixedEnglish = 0;
    c.freeMark = 0;
    c.quickTelex = 0;
    c.upperCaseFirstChar = upper ? 1 : 0;
    return c;
}
static bool g_upper = true;

static Uint16 keyOf(char ch) {
    switch (ch) {
        case 'a': return KEY_A; case 'c': return KEY_C; case 'h': return KEY_H;
        case 'i': return KEY_I; case 'n': return KEY_N; case 'o': return KEY_O;
        case 'x': return KEY_X; case ' ': return KEY_SPACE; case '.': return KEY_DOT;
    }
    return 0;
}

//apply the engine packet the way the hook does, for the keys used here
static void applyPacket(Uint16 code) {
    if (hook->code == vDoNothing) {
        if (code == KEY_SPACE) screen += L' ';
        else if (code == KEY_DOT) screen += L'.';
        else if (code == KEY_ENTER) screen += L'\n';
        else {
            wchar_t ch = (wchar_t)keyCodeToCharacter(code);
            screen += ch ? ch : L'?';
        }
    } else if (hook->code == vWillProcess || hook->code == vRestore ||
               hook->code == vRestoreAndStartNewSession) {
        for (int i = 0; i < hook->backspaceCount && !screen.empty(); i++)
            screen.pop_back();
        for (int i = hook->newCharCount - 1; i >= 0; i--) {
            Uint32 d = hook->charData[i];
            if (d & CHAR_CODE_MASK) screen += (wchar_t)(Uint16)d;
            else {
                wchar_t ch = (wchar_t)keyCodeToCharacter(d);
                screen += ch ? ch : L'?';
            }
        }
        if (hook->code == vRestore || hook->code == vRestoreAndStartNewSession) {
            wchar_t ch = (wchar_t)keyCodeToCharacter(code);
            screen += ch ? ch : L'?';
        }
        if (hook->code == vRestoreAndStartNewSession)
            startNewSession();
    }
}
static void key(Uint16 code) {
    vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, code, cfg(g_upper), 0, false);
    applyPacket(code);
}
static void type(const char* text) {
    for (int i = 0; text[i]; i++) key(keyOf(text[i]));
}
static void click() { //one Mouse event; the hook sends one for down and one for up
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, cfg(g_upper));
}
//what the hook does on a foreground commit (CommitApp/CommitGame)
static void foregroundCommit() {
    vKeySetConfig(cfg(g_upper));
    startNewSession();
    vStartSentence();
}
static void fresh(bool upper = true) {
    g_upper = upper;
    vKeySetConfig(cfg(g_upper));
    click();
    startNewSession();
    screen.clear();
}
static std::string utf8(const std::wstring& s) {
    std::string out;
    for (wchar_t wc : s) {
        unsigned c = (unsigned)wc;
        if (c < 0x80) out += (char)c;
        else if (c < 0x800) { out += (char)(0xC0 | (c >> 6)); out += (char)(0x80 | (c & 0x3F)); }
        else { out += (char)(0xE0 | (c >> 12)); out += (char)(0x80 | ((c >> 6) & 0x3F)); out += (char)(0x80 | (c & 0x3F)); }
    }
    return out;
}
static void expect(const char* label, const std::wstring& want) {
    ++total;
    if (screen != want) {
        ++failures;
        std::printf("FAIL [%s] expected \"%s\" got \"%s\"\n", label, utf8(want).c_str(), utf8(screen).c_str());
    } else {
        std::printf("ok   [%s]\n", label);
    }
}

int main() {
    hook = (vKeyHookState*)vKeyInit();

    //a) type a sentence, click back into it, type: stays lowercase
    fresh();
    type("xin chao");
    click();
    type("x");
    expect("a mouse-after-sentence lowercase", L"xin chaox");

    //b) vStartSentence (window switch, no click), type: capitalizes
    fresh();
    foregroundCommit();
    type("xin");
    expect("b start-sentence capitalizes", L"Xin");

    //c) defect sequence: foreground commit arms, then the click's Mouse
    //event, then type mid-sentence: must stay lowercase (red on master)
    fresh();
    type("xin ");
    foregroundCommit(); //CommitApp produced by the click
    click();            //the same click's button-up Mouse event
    type("chao");
    expect("c commit+click mid-sentence lowercase", L"xin chao");

    //c2) same defect, click lands mid-word
    fresh();
    type("xin");
    foregroundCommit();
    click();
    type("x");
    expect("c2 commit+click mid-word lowercase", L"xinx");

    //d) dot + space + letter capitalizes
    fresh();
    type("xin. chao");
    expect("d dot-space capitalizes", L"xin. Chao");

    //e) Enter + letter capitalizes
    fresh();
    type("xin");
    key(KEY_ENTER);
    type("chao");
    expect("e enter capitalizes", L"xin\nChao");

    //e2) Enter, then a click back into the sentence above: the Enter is old news
    fresh();
    type("xin");
    key(KEY_ENTER);
    click();
    type("chao");
    expect("e2 click-after-enter lowercase", L"xin\nchao");

    //f) Mouse after dot (status 1): click disarms, no capital after space
    fresh();
    type("xin.");
    click();
    type(" chao");
    expect("f mouse-after-dot lowercase", L"xin. chao");

    //g) click-switch into another window with existing text: no capital,
    //the caret may be anywhere in that text
    fresh();
    click();            //button-down in the other window
    foregroundCommit(); //CommitApp for that window
    click();            //button-up
    type("chao");
    expect("g click-switch lowercase", L"chao");

    //h) Alt-Tab switch (foreground commit, no mouse): still capitalizes
    fresh();
    foregroundCommit();
    type("chao");
    expect("h alt-tab-switch capitalizes", L"Chao");

    //i) upperCaseFirstChar OFF: nothing capitalizes anywhere
    fresh(false);
    foregroundCommit();
    type("xin. chao");
    key(KEY_ENTER);
    type("chao");
    expect("i off unchanged", L"xin. chao\nchao");

    //j) OFF then click sequence also unchanged
    fresh(false);
    foregroundCommit();
    click();
    type("xin");
    expect("j off commit+click lowercase", L"xin");

    //k) Password-probe / raw-bypass session reset mid-sentence or during fast typing:
    //startNewSession() alone (without vStartSentence) must not re-arm capitalization
    fresh();
    type("xin ");
    click();
    startNewSession();
    type("chao");
    expect("k click+session-reset lowercase", L"xin chao");

    //k2) Fast typing while probe is pending: first key passes raw ('a'), probe settles,
    //session resets without vStartSentence(), next key ('c') stays lowercase
    fresh();
    screen += L'a';
    startNewSession();
    type("c");
    expect("k2 pending-raw+session-reset lowercase", L"ac");

    std::printf("%d/%d passed\n", total - failures, total);
    return failures ? 1 : 0;
}
