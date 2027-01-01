//
//  PasswordState.cpp
//  EasyKey
//  Copyright (C) 2026 Cino
//  SPDX-License-Identifier: GPL-3.0-only
//

#include "PasswordState.h"

//the kState*/kSource* values live in PasswordState.h; EasyKey.cpp
//static_asserts them against the real enums

uint32_t makePasswordStateWord(int state, int source, uint64_t generation) {
    return (static_cast<uint32_t>(state) & 0xFF) | ((static_cast<uint32_t>(source) & 0xFF) << 8) |
           (static_cast<uint32_t>(generation & 0xFFFF) << 16);
}

bool passwordWordAcceptsAnswer(uint32_t word, uint64_t resultGeneration) {
    return (word >> 16) == static_cast<uint32_t>(resultGeneration & 0xFFFF);
}

int getPasswordState(uint32_t word) {
    return static_cast<int>(word & 0xFF);
}

int getPasswordSource(uint32_t word) {
    return static_cast<int>((word >> 8) & 0xFF);
}

PasswordTransition passwordAfterProbeResult(int currentState, bool isPassword, int source) {
    PasswordTransition t;
    if (currentState == kStatePending) {
        t.changesWord = true;
        t.nextState = isPassword ? kStatePassword : kStateNormal;
        t.nextSource = isPassword ? source : kSourceNone;
        t.markDirty = isPassword;
    } else if (currentState == kStateNormal && isPassword) {
        t.changesWord = true;
        t.nextState = kStatePassword;
        t.nextSource = source;
        t.markDirty = true;
    }
    return t;
}

PasswordTransition passwordAfterPendingTimeout(int currentState, uint64_t now, uint64_t deadline,
                                               bool keysHeldForProbe) {
    PasswordTransition t;
    if (currentState == kStatePending && now >= deadline) {
        t.changesWord = true;
        t.nextState = kStateNormal;
        t.nextSource = kSourceNone;
        // A bump here is what drops the answer the held keys are waiting for.
        // The queue retires that wait, and the bump happens then.
        t.bumpGeneration = !keysHeldForProbe;
        t.answerStillInFlight = keysHeldForProbe;
    }
    return t;
}

PasswordTransition passwordAfterPendingTimeoutForAttempt(int currentState, uint64_t now, uint64_t deadline,
                                                         uint64_t deadlineGeneration, uint64_t probeGeneration,
                                                         bool keysHeldForProbe) {
    if (deadlineGeneration != probeGeneration)
        return PasswordTransition{};
    return passwordAfterPendingTimeout(currentState, now, deadline, keysHeldForProbe);
}

PasswordSchedule passwordOnProbeScheduled(int currentState, bool force, uint64_t) {
    PasswordSchedule s;
    if (!force && currentState == kStatePassword)
        return s; //sticky password on the same focus: do not downgrade
    s.schedule = true;
    s.deadline = kPasswordPendingDeadlineUnarmed;
    return s;
}

uint64_t passwordPendingDeadlineOnAttemptStart(uint64_t now) {
    return now + kPasswordPendingTimeoutMs;
}

uint64_t passwordStallDeadlineOnSchedule(uint64_t now, uint64_t preDelayMs) {
    return now + preDelayMs + kPasswordPendingStallMs;
}

PasswordTransition passwordAfterPendingStall(int currentState, uint64_t now, uint64_t stallDeadline,
                                             uint64_t stallGeneration, uint64_t probeGeneration,
                                             bool keysHeldForProbe) {
    if (stallGeneration == kPasswordPendingNoGeneration || stallGeneration != probeGeneration ||
        stallDeadline == kPasswordPendingDeadlineUnarmed)
        return PasswordTransition{};
    return passwordAfterPendingTimeout(currentState, now, stallDeadline, keysHeldForProbe);
}

bool passwordResetWhenUiaDisabled(int state, int source) {
    return state == kStatePending || (state == kStatePassword && source != kSourceWin32);
}

bool passwordScheduleMarksDirty(int previousState) {
    return previousState == kStatePassword;
}

bool passwordFocusLeaveMarksDirty(int previousState) {
    return previousState == kStatePassword;
}

bool passwordFocusReturnsToTypingField(int currentState, bool foregroundChange, bool freshNavigation,
                                       bool webInputContext, bool sameFieldAsNormalTyping) {
    return currentState != kStatePassword && !foregroundChange && !freshNavigation &&
           webInputContext && sameFieldAsNormalTyping;
}

bool passwordSuppressProbeForTyping(bool sameControlAsLastChar, bool foregroundChange,
                                    bool freshNavigation, bool webInputContext,
                                    uint64_t now, uint64_t lastCharTick) {
    return sameControlAsLastChar && !foregroundChange && !freshNavigation && webInputContext &&
           lastCharTick != 0 && now >= lastCharTick &&
           (now - lastCharTick) < kPasswordTypingSuppressMs;
}

PasswordResolution passwordResolution(int state, uint64_t resolvedNotPasswordGen, uint64_t probeGen) {
    if (state == kStatePending)
        return PasswordResolution::Pending;
    if (state == kStatePassword)
        return PasswordResolution::Password;
    if (resolvedNotPasswordGen == probeGen)
        return PasswordResolution::NotPasswordAnswered;
    return PasswordResolution::NormalUnconfirmed;
}

uint64_t passwordFastPathNotPasswordGeneration(uint64_t generationBeforeBump) {
    return generationBeforeBump + 1;
}

PasswordWebContext passwordWebContext(bool contentWidgetClass, bool containerClass,
                                      bool acceptedObjectId, bool domObjectId, bool domChildId) {
    PasswordWebContext ctx;
    if (!acceptedObjectId)
        return ctx;
    ctx.probeGrade = contentWidgetClass || containerClass;
    ctx.suppressionGrade = contentWidgetClass || (containerClass && (domObjectId || domChildId));
    return ctx;
}

PasswordProbeOutcome passwordProbeOutcome(bool uiaOk, bool uiaIsPass, bool uiaFocusedWindowLevel,
                                          bool msaaOk, bool msaaIsPass, bool targetDomIds) {
    if (uiaIsPass || msaaIsPass)
        return PasswordProbeOutcome::Password;
    if (uiaOk && !uiaFocusedWindowLevel)
        return PasswordProbeOutcome::NotPassword;
    if (msaaOk && targetDomIds)
        return PasswordProbeOutcome::NotPassword;
    if (!uiaOk && !msaaOk)
        return PasswordProbeOutcome::RetryError;
    return PasswordProbeOutcome::RetryColdTree;
}

PasswordProbeFinal passwordProbeFinalDecision(PasswordProbeOutcome outcome, bool attemptsExhausted) {
    switch (outcome) {
    case PasswordProbeOutcome::Password:
        return PasswordProbeFinal::Password;
    case PasswordProbeOutcome::NotPassword:
        return PasswordProbeFinal::NotPassword;
    case PasswordProbeOutcome::RetryColdTree:
    case PasswordProbeOutcome::RetryError:
        return attemptsExhausted ? PasswordProbeFinal::UnknownFailSafe
                                 : PasswordProbeFinal::Retry;
    }
    return PasswordProbeFinal::UnknownFailSafe;
}
