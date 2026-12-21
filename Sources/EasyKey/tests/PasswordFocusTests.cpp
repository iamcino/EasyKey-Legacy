/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only

Chromium address bar, EV mode: "ww" gave "ưư" and "address bar" stayed
"address bả" at the space. The engine converts both correctly; the hook
resets the typing session between two keys. A browser focus event (the
address bar or the page of a new tab) counts as web content, so the
password-field check probes it, and every probe that says "not a password"
marks the state dirty: the next key starts a new session and the engine
forgets the word it was building.

 1. what a session reset between two keys does to the word (engine);
 2. the password decisions that make a not-password probe reset the
    session (app-core/PasswordState).
-----------------------------------------------------------*/
#include <cstdio>
#include "../engine/Engine.h"
#include "../app-core/PasswordState.h"
#include "../app-core/ExcludedApps.h"
#include <string>
#include <vector>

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

static void key(Uint16 code) {
    vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, code, evConfig(), 0, false);
}
static void fresh() {
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, evConfig());
    startNewSession();
    vStartSentence();
}
//what the hook does when the password state is dirty (resetTypingSessionOnHookThread)
static void hookSessionReset() {
    startNewSession();
    vStartSentence();
}
static bool packetIs(Byte code, int backspaces, int newChars) {
    return hook->code == code && hook->backspaceCount == backspaces && hook->newCharCount == newChars;
}
//charData is stored last character first
static bool lastCharIs(Uint32 unicode) {
    return hook->newCharCount > 0 && (hook->charData[0] & 0xFFFF) == unicode;
}

int main() {
    hook = (vKeyHookState*)vKeyInit();

    //1. the engine side
    fresh();
    key(KEY_W);
    check(packetIs(vWillProcess, 0, 1) && lastCharIs(0x01B0), "w alone gives u+horn");
    key(KEY_W);
    check(packetIs(vWillProcess, 1, 1), "a second w in the same session undoes it: one backspace, retype w");

    fresh();
    key(KEY_W);
    hookSessionReset();
    key(KEY_W);
    check(packetIs(vWillProcess, 0, 1) && lastCharIs(0x01B0), "a session reset between the two w makes the second one u+horn too: ww shows as u+horn twice");

    //"bar" alone is "bả" (Vietnamese first, 2026-12-21); after the clear
    //English "is" the space gives it back
    fresh();
    key(KEY_I); key(KEY_S); key(KEY_SPACE);
    key(KEY_B); key(KEY_A); key(KEY_R);
    check(packetIs(vWillProcess, 1, 1), "bar mid-word: r is the hoi tone on a");
    key(KEY_SPACE);
    check((hook->code == vRestore || hook->code == vRestoreAndStartNewSession) && hook->backspaceCount == 2 && hook->newCharCount == 3,
          "EV: the space gives bar back (two backspaces, retype b a r)");

    fresh();
    key(KEY_B); key(KEY_A); key(KEY_R);
    key(KEY_SPACE);
    check(hook->code == vDoNothing, "EV: bar alone keeps the hoi tone (Vietnamese first)");

    fresh();
    key(KEY_B); key(KEY_A); key(KEY_R);
    hookSessionReset();
    key(KEY_SPACE);
    check(hook->code == vDoNothing, "a session reset before the space: nothing to give back, the hoi tone stays");

    //2. the password-field decisions after the fix: only entering or leaving a
    //password field is dirty; a probe that says "not a password" is not
    //a browser focus event on the address bar while the state is normal: the probe is scheduled
    check(passwordOnProbeScheduled(kStateNormal, true, 1000).schedule, "an address-bar focus event schedules a probe");
    check(!passwordScheduleMarksDirty(kStateNormal), "fixed: going pending from normal does not mark the state dirty");
    PasswordTransition notPassword = passwordAfterProbeResult(kStatePending, false, 2);
    check(notPassword.changesWord && notPassword.nextState == kStateNormal && !notPassword.markDirty,
          "fixed: a not-password probe result does not mark the state dirty");
    PasswordTransition timeout = passwordAfterPendingTimeout(kStatePending, 1060, 1060);
    check(timeout.changesWord && timeout.nextState == kStateNormal && !timeout.markDirty && timeout.bumpGeneration,
          "fixed: a pending probe that times out does not mark the state dirty");
    bool addressBarResets = passwordScheduleMarksDirty(kStateNormal) || notPassword.markDirty;
    check(!addressBarResets, "fixed: a focus event that turns out not to be a password field keeps the typing session");
    check(!passwordFocusLeaveMarksDirty(kStatePending), "fixed: focus leaving to a plain control while pending keeps the session");
    PasswordTransition pendingToPassword = passwordAfterProbeResult(kStatePending, true, 2);
    check(pendingToPassword.markDirty, "fixed: a pending probe that settles as password resets the session (entering a password field)");
    //Chromium's focus round-trip back to the address bar: no probe while the state is not password
    check(passwordFocusReturnsToTypingField(kStatePending, false, false, true, true),
          "focus back on the field last typed in, no navigation: no probe, pending dropped");
    check(passwordFocusReturnsToTypingField(kStateNormal, false, false, true, true),
          "focus back on the field last typed in while normal: no probe");
    check(!passwordFocusReturnsToTypingField(kStatePassword, false, false, true, true),
          "a password state is never left by the fast path");
    check(!passwordFocusReturnsToTypingField(kStateNormal, true, false, true, true),
          "a foreground change always probes");
    check(!passwordFocusReturnsToTypingField(kStateNormal, false, true, true, true),
          "Tab, Enter, arrows or a click before the focus event always probe");
    check(!passwordFocusReturnsToTypingField(kStateNormal, false, false, false, true),
          "non-web focus does not take the fast path");
    check(!passwordFocusReturnsToTypingField(kStateNormal, false, false, true, false),
          "a different field always probes");
    uint64_t recorded = passwordFastPathNotPasswordGeneration(5);
    check(recorded == 6, "fast path records the generation it just bumped to");
    check(passwordResolution(kStateNormal, recorded, recorded) == PasswordResolution::NotPasswordAnswered,
          "held keys across that drop go through the engine");
    check(passwordResolution(kStateNormal, 5, recorded) == PasswordResolution::NormalUnconfirmed,
          "without that record the bumped generation is unconfirmed and the held keys stay raw");
    check(passwordResolution(kStatePassword, recorded, recorded) == PasswordResolution::Password,
          "recording a generation never turns a password state into a not-password answer");

    //unchanged by the fix: leaving a password field always resets, a pending
    //state that is pending again does not, and a password result is password
    check(passwordScheduleMarksDirty(kStatePassword), "leaving a password field for a new probe resets the session");
    check(!passwordScheduleMarksDirty(kStatePending), "a probe rescheduled while pending is not dirty again");
    check(passwordFocusLeaveMarksDirty(kStatePassword), "focus leaving a password field resets the session");
    check(!passwordFocusLeaveMarksDirty(kStateNormal), "focus moving between plain controls does not reset the session");
    PasswordTransition isPassword = passwordAfterProbeResult(kStatePending, true, 2);
    check(isPassword.changesWord && isPassword.nextState == kStatePassword && isPassword.nextSource == 2,
          "a password probe result settles pending as password");

    //3. continuous typing suppresses the probe only for the control the last
    //typed key went to. A script that moves focus to a different control in
    //the same host window (auto-advance into a password field) is not churn:
    //the new control is probed (A5-1)
    check(passwordSuppressProbeForTyping(true, false, false, true, 1000, 900),
          "focus churn on the control being typed in: no probe");
    check(!passwordSuppressProbeForTyping(false, false, false, true, 1000, 900),
          "script moved focus to a different control while typing: probe it");
    check(!passwordSuppressProbeForTyping(true, false, false, true, 1000 + kPasswordTypingSuppressMs, 1000),
          "the typing window has closed: probe");
    check(passwordSuppressProbeForTyping(true, false, false, true, 1000 + kPasswordTypingSuppressMs - 1, 1000),
          "inside the typing window: no probe");
    check(!passwordSuppressProbeForTyping(true, true, false, true, 1000, 900),
          "a foreground change always probes");
    check(!passwordSuppressProbeForTyping(true, false, true, true, 1000, 900),
          "Tab, Enter, arrows or a click before the focus event always probe");
    check(!passwordSuppressProbeForTyping(true, false, false, false, 1000, 900),
          "non-web focus is never suppressed by typing");
    check(!passwordSuppressProbeForTyping(true, false, false, true, 1000, 0),
          "no typed key yet: probe");
    check(!passwordSuppressProbeForTyping(true, false, false, true, 900, 1000),
          "a clock reading before the last key does not suppress");

    //4. web context grades. Chromium only tags focus events with DOM element
    //ids once its accessibility tree is active, and the tree activates when
    //a UIA/MSAA client queries the browser. The probe is that client, so a
    //bare container focus (no DOM ids yet) must still be probe-grade or a
    //cold browser is never probed at all. Suppression-grade stays the old
    //DOM-id rule: only those events identify the control well enough for
    //the typing-field comparisons above
    PasswordWebContext coldContainer = passwordWebContext(false, true, true, false, false);
    check(!coldContainer.suppressionGrade && coldContainer.probeGrade,
          "cold container focus: probe it, but do not trust it for typing comparisons");
    PasswordWebContext warmContainer = passwordWebContext(false, true, true, true, false);
    check(warmContainer.suppressionGrade && warmContainer.probeGrade,
          "container focus with a DOM object id: full web context");
    PasswordWebContext warmChild = passwordWebContext(false, true, true, false, true);
    check(warmChild.suppressionGrade && warmChild.probeGrade,
          "container focus with a DOM child id: full web context");
    PasswordWebContext contentWidget = passwordWebContext(true, false, true, false, false);
    check(contentWidget.suppressionGrade && contentWidget.probeGrade,
          "dedicated content widget: full web context without DOM ids");
    PasswordWebContext unaccepted = passwordWebContext(false, true, false, true, true);
    check(!unaccepted.suppressionGrade && !unaccepted.probeGrade,
          "an object id the focus path does not accept is not web context");
    PasswordWebContext unrelated = passwordWebContext(false, false, true, true, true);
    check(!unrelated.suppressionGrade && !unrelated.probeGrade,
          "a window that is neither content widget nor browser container is not web context");

    //5. probe outcomes. The first UIA query into a cold Chromium activates
    //its accessibility tree but answers with the top-level window element,
    //which reads as a definitive not-password. A window-level answer with
    //no DOM target is a cold tree, not an answer: probe again once the
    //tree exists. An element-level answer, or an MSAA answer for a DOM
    //child, is definitive
    check(passwordProbeOutcome(true, true, false, false, false, false) == PasswordProbeOutcome::Password,
          "UIA says password: password");
    check(passwordProbeOutcome(false, false, false, true, true, false) == PasswordProbeOutcome::Password,
          "MSAA says protected: password");
    check(passwordProbeOutcome(true, false, false, true, false, false) == PasswordProbeOutcome::NotPassword,
          "UIA answered for a real element: not a password");
    check(passwordProbeOutcome(true, false, true, true, false, true) == PasswordProbeOutcome::NotPassword,
          "MSAA answered for a DOM child: not a password even if UIA saw the window");
    check(passwordProbeOutcome(false, false, false, true, false, true) == PasswordProbeOutcome::NotPassword,
          "MSAA answered for a DOM child while UIA failed: not a password");
    check(passwordProbeOutcome(true, false, true, true, false, false) == PasswordProbeOutcome::RetryColdTree,
          "UIA saw only the window and MSAA had no DOM child: cold tree, probe again");
    check(passwordProbeOutcome(true, false, true, false, false, false) == PasswordProbeOutcome::RetryColdTree,
          "UIA saw only the window and MSAA failed: cold tree, probe again");
    check(passwordProbeOutcome(false, false, false, true, false, false) == PasswordProbeOutcome::RetryColdTree,
          "MSAA answered for the window only: cold tree, probe again");
    check(passwordProbeOutcome(false, false, false, false, false, false) == PasswordProbeOutcome::RetryError,
          "both queries failed: retry as an error");

    //6. unknown focus fails safe raw. A probe whose attempts all end in a
    //retry outcome (cold tree that never warmed, or both queries erroring
    //on a custom surface exposing no IsPassword) has no not-password
    //answer to publish: it settles raw until focus moves. A definitive
    //element-level answer stays trusted either way
    check(passwordProbeFinalDecision(PasswordProbeOutcome::RetryError, true) == PasswordProbeFinal::UnknownFailSafe,
          "both queries erroring with no attempts left: fail safe raw, never compose");
    check(passwordProbeFinalDecision(PasswordProbeOutcome::RetryColdTree, true) == PasswordProbeFinal::UnknownFailSafe,
          "cold tree that never warmed: fail safe raw");
    check(passwordProbeFinalDecision(PasswordProbeOutcome::RetryError, false) == PasswordProbeFinal::Retry,
          "attempts remain: retry, do not settle yet");
    check(passwordProbeFinalDecision(PasswordProbeOutcome::RetryColdTree, false) == PasswordProbeFinal::Retry,
          "cold tree with attempts remain: retry once the tree exists");
    check(passwordProbeFinalDecision(PasswordProbeOutcome::NotPassword, true) == PasswordProbeFinal::NotPassword,
          "a definitive not-password answer is trusted");
    check(passwordProbeFinalDecision(PasswordProbeOutcome::Password, false) == PasswordProbeFinal::Password,
          "a password answer stands at once");

    //7. exclusion list: small named credential surfaces built in, the user
    //adds their own, a built-in can be switched off. No per-app shim table
    {
        std::vector<std::string> none;
        check(defaultExcludedExeCount() == 4, "built-in exclusion list stays small and named");
        check(isExcludedApp("KeePassXC.exe", none, none) && isExcludedApp("keepass.exe", none, none),
              "credential surfaces are excluded case-insensitively");
        check(!isExcludedApp("chrome.exe", none, none) && !isExcludedApp("", none, none),
              "ordinary apps and an empty exe are not excluded");
        std::vector<std::string> user = {"MyVault.exe"};
        check(isExcludedApp("myvault.EXE", user, none), "a user-added exclusion applies");
        std::vector<std::string> off = {"Bitwarden.exe"};
        check(!isExcludedApp("Bitwarden.exe", none, off), "a built-in can be switched off");
        check(isExcludedApp("Bitwarden.exe", off, off),
              "a saved copy of a built-in stays excluded, same rule as default games");
    }

    std::printf("%d/%d password focus tests passed\n", total - failures, total);
    return failures == 0 ? 0 : 1;
}
