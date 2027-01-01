//
//  PasswordState.h
//  EasyKey
//  Copyright (C) 2026 Cino
//  SPDX-License-Identifier: GPL-3.0-only
//
//  Pure pieces of the password-field bypass state machine, extracted from the
//  Win32 layer (EasyKey.cpp): the state word codec and the next-state
//  decisions. The Win32 layer keeps the atomic word, the probe worker thread
//  and the CAS loops, and asks this unit what the next word should be.
//
//  Dirty (the next key resets the typing session) follows a real change of
//  field kind only: entering or leaving a password field. A probe that ends
//  "not a password" leaves the session alone. Chromium sends focus events for
//  the address bar and for a new tab's page that land here as web content; a
//  reset for each of them cut words in half ("ww" gave u+horn twice, EV lost
//  "bar" at the space). Keys that went past the engine while a probe was
//  pending are the hook's business: it resets the session itself before the
//  next key the engine sees.
//
//  A pending timeout with printable keys still held does not bump the probe
//  generation. Those keys stay queued until the answer for that generation
//  is applied (the hold queue's NotPasswordAnswered arm engine-flushes them)
//  or until the queue retires the wait. Bumping at the timeout is what made
//  the late answer stale and flushed the held key raw (the residual-1
//  verdict). An
//  empty queue still bumps, so a late answer for a probe nobody typed
//  through is discarded. The stale-generation comparison itself is unchanged.
//
//  State values are the engine's enum PasswordState (engine/Engine.h):
//  0 = PW_NORMAL, 1 = PW_PASSWORD, 2 = PW_PENDING.
//  Source values are the Win32 layer's PasswordStateSource:
//  0 = none, 1 = Win32, 2 = UIA, 3 = MSAA.
//

#ifndef PasswordState_h
#define PasswordState_h

#include <cstdint>

//how long a probe may stay pending after the worker begins that generation's
//attempt, before the hook thread falls back to normal. Scheduling a probe
//does not start this clock: the deadline stays kPasswordPendingDeadlineUnarmed
//and the generation it belongs to stays kPasswordPendingNoGeneration until
//the worker begins the attempt. Until then only the stall bound below
//(kPasswordPendingStallMs from scheduling) times the pending state out.
//Held keys still leave raw at the hold queue's 250 ms cap if the worker
//never starts the generation. Keys held when this timeout fires are exempt
//from that cap until the answer, or until 250 ms after the timeout.
constexpr uint64_t kPasswordPendingTimeoutMs = 60;
//how soon after a typed key a web-content focus event on the control being
//typed in still counts as typing churn and skips the probe
constexpr uint64_t kPasswordTypingSuppressMs = 150;
//a deadline tick that has not been armed. now >= this is not true for a tick
//GetTickCount64 can return
constexpr uint64_t kPasswordPendingDeadlineUnarmed = ~uint64_t{0};
//no attempt has been started for the current generation
constexpr uint64_t kPasswordPendingNoGeneration = ~uint64_t{0};
//how long a probe may stay pending after it was scheduled (plus its
//debounce), whether or not the worker has begun it. The worker can sit in a
//cross-process UIA/MSAA call for an older generation for seconds, for
//example while a heavy Chromium or Electron app builds its accessibility
//tree right after Windows sign-in. Every new focus event in that app then
//went PENDING with an unarmed deadline and never timed out, so all keys,
//the switch key included, passed raw until the worker came back. Past this
//bound the hook falls back to normal, the same fail-open the 60 ms attempt
//timeout already applies to a probe that started
constexpr uint64_t kPasswordPendingStallMs = 500;

//state values (the engine's enum PasswordState) and source values (the Win32
//layer's enum PasswordStateSource), named here so this unit needs neither
//header; EasyKey.cpp static_asserts that these stay equal to the enums
constexpr int kStateNormal = 0;
constexpr int kStatePassword = 1;
constexpr int kStatePending = 2;
constexpr int kSourceNone = 0;
constexpr int kSourceWin32 = 1;

//state word layout: low byte = state, next byte = source, upper half = the
//low 16 bits of the probe generation the word was written for. The tag makes
//the word itself say which focus it belongs to: the worker's compare-exchange
//then fails when focus moved on between its generation check and the exchange,
//instead of settling the new focus with the old focus's answer
uint32_t makePasswordStateWord(int state, int source, uint64_t generation = 0);
int getPasswordState(uint32_t word);
int getPasswordSource(uint32_t word);

//whether a probe answer for resultGeneration may change this word
bool passwordWordAcceptsAnswer(uint32_t word, uint64_t resultGeneration);

//a decided transition of the state word; fields the decision does not touch
//stay false/zero
struct PasswordTransition {
    bool changesWord = false;   //the caller should store nextState/nextSource
    int nextState = 0;
    int nextSource = 0;
    bool markDirty = false;     //set the dirty flag (a session reset follows)
    bool bumpGeneration = false; //invalidate any probe result still in flight
    //timeout cleared PENDING while keys are held for this generation. The
    //bump waits; the hold queue keeps those keys until the answer or until
    //HeldKeyQueue::kAnswerRetirementMs after this timeout
    bool answerStillInFlight = false;
};

//a probe result arrived for the current focus: from PW_PENDING it settles the
//state (password keeps the probe's source and is dirty, not-password resets to
//none and is not); from PW_NORMAL a password result upgrades (dirty), a
//not-password result changes nothing; PW_PASSWORD is sticky and never
//downgrades here
PasswordTransition passwordAfterProbeResult(int currentState, bool isPassword, int source);

//the hook thread noticed a pending probe whose armed deadline has passed:
//fall back to normal (not dirty). keysHeldForProbe means printable keys are
//still held for this generation: the word changes, the generation bump waits
//(answerStillInFlight), and a late answer can still be applied. Otherwise the
//generation bumps now and a late result is discarded. An unarmed deadline
//does not pass. The default keeps every existing caller on the bump path.
PasswordTransition passwordAfterPendingTimeout(int currentState, uint64_t now, uint64_t deadline,
                                               bool keysHeldForProbe = false);

//same decision, and the deadline must have been armed for this probe
//generation. A deadline armed for an older generation, or not armed at all,
//does not time the current one out
PasswordTransition passwordAfterPendingTimeoutForAttempt(int currentState, uint64_t now, uint64_t deadline,
                                                         uint64_t deadlineGeneration, uint64_t probeGeneration,
                                                         bool keysHeldForProbe = false);

struct PasswordSchedule {
    bool schedule = false;      //false only for the sticky-password case below
    uint64_t deadline = 0;      //kPasswordPendingDeadlineUnarmed until the worker begins the attempt
};

//a probe is about to be scheduled for a focus: a sticky PW_PASSWORD on the
//same focus is kept unless forced; anything else goes PW_PENDING. The
//deadline is not armed here. `now` is unused; the worker arms
//now + kPasswordPendingTimeoutMs when it begins the attempt
PasswordSchedule passwordOnProbeScheduled(int currentState, bool force, uint64_t now);

//the worker began the UIA/MSAA attempt for the current generation: the
//pending state expires at this tick
uint64_t passwordPendingDeadlineOnAttemptStart(uint64_t now);

//a probe was scheduled at `now` with a debounce of preDelayMs: the pending
//state of that generation expires at this tick even if the worker never
//begins its attempt (kPasswordPendingStallMs)
uint64_t passwordStallDeadlineOnSchedule(uint64_t now, uint64_t preDelayMs);

//the hook thread checks a pending probe against the stall bound armed when
//it was scheduled. Same outcome as passwordAfterPendingTimeout, and only for
//the generation the bound was armed for; a bound for another generation, or
//none, changes nothing
PasswordTransition passwordAfterPendingStall(int currentState, uint64_t now, uint64_t stallDeadline,
                                             uint64_t stallGeneration, uint64_t probeGeneration,
                                             bool keysHeldForProbe = false);

//the UIA source was disabled in settings: pending states and UIA/MSAA-sourced
//password states reset to normal; a Win32-sourced password state survives
bool passwordResetWhenUiaDisabled(int state, int source);

//a probe was just scheduled and the word went to PW_PENDING from
//previousState: whether that marks the state dirty (the next key resets the
//typing session). Only leaving a password field does; from normal the probe
//may well say "not a password" and the word being typed must survive it
bool passwordScheduleMarksDirty(int previousState);

//focus moved to a control that is neither a Win32 password box nor web
//content and the word went to PW_NORMAL from previousState: whether the
//typing session resets. Only leaving a password field does
bool passwordFocusLeaveMarksDirty(int previousState);

//a web-content focus event names the field the engine last took a typed key
//in while the state was normal (sameFieldAsNormalTyping), with no foreground
//change and no fresh navigation (Tab, Enter, arrows, a click) behind it:
//focus came back to a field already known not to be a password, as Chromium
//does for the address bar when a tab opens. No probe then, and a pending one
//is dropped. A password state is never left this way
bool passwordFocusReturnsToTypingField(int currentState, bool foregroundChange, bool freshNavigation,
                                       bool webInputContext, bool sameFieldAsNormalTyping);

//a web-content focus event landed while the user is typing: suppress the
//probe only when the event names the very control the last typed key went
//to (sameControlAsLastChar). Chromium fires churn events for the field
//being typed in, and probing each one would cut words. A script that moves
//focus to a different control in the same host window (auto-advance into a
//password field) is not churn: that control is probed, or it stays
//unprobed for the whole stay (A5-1)
bool passwordSuppressProbeForTyping(bool sameControlAsLastChar, bool foregroundChange,
                                    bool freshNavigation, bool webInputContext,
                                    uint64_t now, uint64_t lastCharTick);

//how the hook resolves keys held across a probe, from the state word and the
//generation whose probe answered "not a password". Pending and password are
//themselves. Normal is that answer only when resolvedNotPasswordGen is the
//current probe generation; every other normal (a timeout, a stale answer, a
//dropped probe, UIA off) is unconfirmed, and held keys then go raw
enum class PasswordResolution {
    Pending,
    Password,
    NotPasswordAnswered,
    NormalUnconfirmed
};

PasswordResolution passwordResolution(int state, uint64_t resolvedNotPasswordGen, uint64_t probeGen);

//the fast path won the compare-exchange that clears PENDING and bumped the
//probe generation. generationBeforeBump is the value fetch_add returned.
//The generation to record as a not-password answer is the one just bumped
//to, so keys held across the drop flush through the engine. The predicate
//passwordFocusReturnsToTypingField has already required that this field is
//not a password
uint64_t passwordFastPathNotPasswordGeneration(uint64_t generationBeforeBump);

//how far a focus event on a browser window can be trusted. Chromium tags
//focus events with DOM element ids only once its accessibility tree is
//active, and the tree activates when a UIA/MSAA client queries the browser.
//The probe is that client: a bare container focus with no DOM ids yet must
//still be probe-grade, or a cold browser is never probed and its password
//fields stay unprotected until some other client warms the tree.
//Suppression-grade is the older, stricter rule (content widget, or a
//container event carrying a DOM object or child id): only those events
//identify the control well enough for the typing-field comparisons, which
//compare focus keys that are all identical while the tree is cold
struct PasswordWebContext {
    bool suppressionGrade = false;
    bool probeGrade = false;
};

PasswordWebContext passwordWebContext(bool contentWidgetClass, bool containerClass,
                                      bool acceptedObjectId, bool domObjectId, bool domChildId);

//what one UIA/MSAA probe attempt decided. The first UIA query into a cold
//Chromium activates its accessibility tree but answers with the top-level
//window element, which reads as a definitive not-password; a window-level
//answer with no DOM target is a cold tree, not an answer, and the worker
//probes again once the tree exists. An element-level UIA answer, or an
//MSAA answer for a DOM child, is definitive. Both queries failing is a
//plain error retry
enum class PasswordProbeOutcome {
    Password,
    NotPassword,
    RetryColdTree,
    RetryError
};

PasswordProbeOutcome passwordProbeOutcome(bool uiaOk, bool uiaIsPass, bool uiaFocusedWindowLevel,
                                          bool msaaOk, bool msaaIsPass, bool targetDomIds);

//what the worker applies after an attempt: a definitive answer stands, a
//retry outcome retries while attempts remain, and a retry outcome with no
//attempts left is unknown focus. Unknown focus fails safe raw: it settles
//as password (source UIA, so disabling UIA resets it) until focus moves,
//instead of publishing a not-password answer nobody gave. A custom
//password surface that exposes no IsPassword and no protected state is
//exactly this case when the queries cannot answer for the element; an
//element-level not-password answer stays definitive and trusted
enum class PasswordProbeFinal {
    Password,
    NotPassword,
    UnknownFailSafe,
    Retry
};

PasswordProbeFinal passwordProbeFinalDecision(PasswordProbeOutcome outcome, bool attemptsExhausted);

#endif /* PasswordState_h */
