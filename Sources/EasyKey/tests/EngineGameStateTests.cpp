#include "EngineTestSupport.h"

//Game Mode state machine characterization (plan 3.2, stage 0): these cases lock
//the behavior the Win32 layer had before the extraction, taken from the code,
//docs/DESIGN.md and the 1.0.18-1.0.21 changelogs. Window ids and pids are
//abstract; ticks are GetTickCount64-style milliseconds passed in.
static GameModeState gameArmed() { //bound from the picker, never foregrounded yet
    GameModeState s;
    s.bind(100, 42, false, 1000, false);
    return s;
}
static GameModeState gameInGame() { //bound and foregrounded
    GameModeState s;
    s.bind(100, 42, false, 1000, true);
    return s;
}
void testGameModeState() {
    const uint64_t TTL = GameModeState::kArmedTtlMs;
    {   //binding the foreground window confirms and enters at once
        GameModeState s;
        GameModeEffects fx = s.bind(100, 42, false, 1000, true);
        expectRobust("game: bind foreground confirms and enters", s.confirmed && s.inGame
            && fx.sessionReset && !fx.chatClosed && !fx.chatOpened);
    }
    {   //an armed binding waits, unconfirmed, with its bind tick recorded
        GameModeState s = gameArmed();
        expectRobust("game: armed binding waits unconfirmed", !s.confirmed && !s.inGame
            && s.windowId == 100 && s.processId == 42 && s.lastForegroundTick == 1000);
    }
    {   //the first key event with the armed window in the foreground confirms it
        GameModeState s = gameArmed();
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(2000, true, 100, true);
        expectRobust("game: keyboard check confirms armed binding", s.confirmed && s.inGame
            && c.useForeground && c.effects.sessionReset && s.lastForegroundTick == 2000);
    }
    {   //an armed binding expires at exactly the TTL
        GameModeState s = gameArmed();
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(1000 + TTL, true, 200, false);
        expectRobust("game: armed binding expires at the TTL", s.windowId == 0 && !c.useForeground);
    }
    {   //...and is still alive one millisecond before it
        GameModeState s = gameArmed();
        s.onKeyboardBindingCheck(1000 + TTL - 1, true, 200, false);
        expectRobust("game: armed binding alive at TTL - 1", s.windowId == 100);
    }
    {   //a confirmed binding survives a long absence (the 1.0.21 fix): leaving
        //only leaves the game, and coming back re-enters without a new bind
        GameModeState s = gameInGame();
        GameModeState::BindingCheck away = s.onKeyboardBindingCheck(1000 + 10 * TTL, true, 200, false);
        bool keptOut = s.windowId == 100 && !s.inGame && away.effects.sessionReset;
        GameModeState::BindingCheck back = s.onKeyboardBindingCheck(1000 + 10 * TTL + 5, true, 100, true);
        expectRobust("game: confirmed binding persists across Alt+Tab", keptOut && s.inGame && back.effects.sessionReset);
    }
    {   //a tick that goes backwards expires an armed binding...
        GameModeState s = gameArmed();
        s.onKeyboardBindingCheck(500, true, 200, false);
        expectRobust("game: backwards tick expires armed binding", s.windowId == 0);
    }
    {   //...but never a confirmed one
        GameModeState s = gameInGame();
        s.onKeyboardBindingCheck(2000, true, 200, false); //tab away
        s.onKeyboardBindingCheck(500, true, 100, true);   //back, tick went backwards
        expectRobust("game: backwards tick keeps confirmed binding", s.windowId == 100 && s.inGame);
    }
    {   //a destroyed bound window clears the binding (game crashed)
        GameModeState s = gameArmed();
        s.onKeyboardBindingCheck(2000, false, 0, false);
        expectRobust("game: destroyed window clears binding", s.windowId == 0 && s.processId == 0);
    }
    {   //the foreground window is the bound one but its pid no longer matches
        GameModeState s = gameArmed();
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(2000, true, 100, false);
        expectRobust("game: pid mismatch clears binding and drops the foreground", s.windowId == 0 && !c.useForeground);
    }
    {   //already confirmed and in game: a key event only refreshes the tick
        GameModeState s = gameInGame();
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(3000, true, 100, false);
        expectRobust("game: steady state refreshes the tick only", s.lastForegroundTick == 3000 && !c.effects.any());
    }
    {   //tabbing away with the chat open closes the chat as part of leaving
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false }); //Enter opens the chat
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(2000, true, 200, false);
        expectRobust("game: leaving with chat open closes it", !s.inGame && !s.chatOpen
            && c.effects.chatClosed && c.effects.sessionReset && s.windowId == 100);
    }
    {   //a click can confirm an armed binding whose window is in the foreground
        GameModeState s = gameArmed();
        GameModeEffects fx = s.onMouseBindingCheck(2000, true, 100, true);
        expectRobust("game: click confirms armed binding", s.confirmed && s.inGame && fx.sessionReset);
    }
    {   //a click on another window of the same process rebinds to that window
        GameModeState s = gameArmed();
        s.onMouseBindingCheck(2000, true, 200, true);
        expectRobust("game: click rebinds to a sibling window", s.windowId == 200 && s.confirmed && s.inGame);
    }
    {   //an expired armed binding is cleared by the mouse check too
        GameModeState s = gameArmed();
        s.onMouseBindingCheck(1000 + TTL, true, 200, false);
        expectRobust("game: mouse check expires armed binding", s.windowId == 0);
    }
    {   //a click whose window fails the process checks clears the binding
        GameModeState s = gameArmed();
        s.onMouseBindingCheck(2000, true, 100, false);
        expectRobust("game: click with failing checks clears binding", s.windowId == 0);
    }
    {   //Enter opens the chat with its own effect, flags at token start
        GameModeState s = gameInGame();
        GameModeEffects fx = s.onGameKeyDown({ 0x0D, false });
        expectRobust("game: Enter opens the chat", s.chatOpen && fx.chatOpened
            && !fx.chatClosed && s.chatTokenStart && !s.chatRawCommand);
    }
    {   //Enter again sends and closes; Esc closes without sending semantics
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        GameModeEffects fx = s.onGameKeyDown({ 0x0D, false });
        bool closedByEnter = !s.chatOpen && fx.chatClosed;
        s.onGameKeyDown({ 0x0D, false });
        GameModeEffects fx2 = s.onGameKeyDown({ 0x1B, false });
        expectRobust("game: Enter and Esc close the chat", closedByEnter && !s.chatOpen && fx2.chatClosed);
    }
    {   //Esc with no chat open is a no-op beyond clearing the (already clear) flags
        GameModeState s = gameInGame();
        GameModeEffects fx = s.onGameKeyDown({ 0x1B, false });
        expectRobust("game: Esc outside chat does nothing", !fx.any() && !s.chatOpen);
    }
    {   //Alt+Enter / Ctrl+Enter never toggle the chat; with the chat open the
        //key falls into the token logic instead and just ends the token start
        GameModeState s = gameInGame();
        GameModeEffects fx = s.onGameKeyDown({ 0x0D, true });
        bool stayedClosed = !s.chatOpen && !fx.any();
        s.onGameKeyDown({ 0x0D, false }); //open for real
        s.onGameKeyDown({ 0x0D, true });  //Alt+Enter inside the chat
        expectRobust("game: Alt+Enter does not toggle the chat", stayedClosed && s.chatOpen && !s.chatTokenStart);
    }
    {   //plain game keys change nothing while the chat is closed
        GameModeState s = gameInGame();
        GameModeEffects fx = s.onGameKeyDown({ 0x57, false }); //W
        expectRobust("game: control keys pass through untouched", !fx.any() && s.inGame && !s.chatOpen);
    }
    {   //a / at token start makes the whole command raw until Space
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        s.onGameKeyDown({ 0xBF, false }); // /
        bool raw = s.chatRawCommand && !s.chatTokenStart;
        s.onGameKeyDown({ 0x46, false }); // f
        s.onGameKeyDown({ 0x46, false }); // f
        bool stillRaw = s.chatRawCommand;
        s.onGameKeyDown({ 0x20, false }); // Space ends the command
        expectRobust("game: / command stays raw until Space", raw && stillRaw && !s.chatRawCommand && s.chatTokenStart);
    }
    {   //a / in the middle of a token is just a character
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        s.onGameKeyDown({ 0x41, false }); // a: token start is over
        s.onGameKeyDown({ 0xBF, false }); // /
        expectRobust("game: / mid-token does not start a raw command", !s.chatRawCommand);
    }
    {   //token start: Space restores it, letters end it, Shift/Caps keep it
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        s.onGameKeyDown({ 0x10, false }); // Shift
        bool afterShift = s.chatTokenStart;
        s.onGameKeyDown({ 0x14, false }); // Caps Lock
        bool afterCaps = s.chatTokenStart;
        s.onGameKeyDown({ 0x41, false }); // a
        bool afterLetter = s.chatTokenStart;
        s.onGameKeyDown({ 0x20, false }); // Space
        expectRobust("game: token start rules", afterShift && afterCaps && !afterLetter && s.chatTokenStart);
    }
    {   //a / with Ctrl or Alt held does not start a raw command
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        s.onGameKeyDown({ 0xBF, true });
        expectRobust("game: modified / is not a command", !s.chatRawCommand);
    }
    {   //clicking closes the chat (the Win32 layer gates the button kinds)
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        GameModeEffects fx = s.closeChat();
        expectRobust("game: click-close uses the chat close transition", !s.chatOpen && fx.chatClosed && !fx.sessionReset);
    }
    {   //foreground change away from the game: leaves, binding survives
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        GameModeEffects fx = s.onForegroundChangedAway(2000, true);
        expectRobust("game: foreground away leaves but keeps the binding", !s.inGame && !s.chatOpen
            && fx.chatClosed && fx.sessionReset && s.windowId == 100);
    }
    {   //foreground change away with an expired armed binding clears it too
        GameModeState s = gameArmed();
        s.onForegroundChangedAway(1000 + TTL, true);
        expectRobust("game: foreground away clears an expired armed binding", s.windowId == 0);
    }
    {   //clearing while in game with the chat open runs the full leave first
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        GameModeEffects fx = s.clearBinding();
        expectRobust("game: clear binding resets everything", s.windowId == 0 && s.processId == 0
            && !s.confirmed && s.lastForegroundTick == 0 && !s.inGame && !s.chatOpen
            && fx.chatClosed && fx.sessionReset);
    }
    {   //binding a second window replaces the first binding outright
        GameModeState s = gameArmed();
        s.bind(200, 43, false, 5000, true);
        expectRobust("game: rebind replaces the old binding", s.windowId == 200 && s.processId == 43 && s.confirmed && s.inGame);
    }
}

//Extended Game Mode cases (plan 3.2, PR 2): long event chains and cross-path
//edges beyond the characterization set.
void testGameModeStateExtended() {
    const uint64_t TTL = GameModeState::kArmedTtlMs;
    {   //a long Alt+Tab chain: the confirmed binding survives every hop, the
        //chat never survives a hop, and re-entry always works
        GameModeState s = gameInGame();
        bool ok = true;
        for (int i = 0; i < 5; i++) {
            uint64_t t = 2000 + (uint64_t)i * 100000;
            s.onGameKeyDown({ 0x0D, false }); //open the chat in game
            s.onKeyboardBindingCheck(t, true, 200, false); //tab away
            ok = ok && !s.inGame && !s.chatOpen && s.windowId == 100 && s.confirmed;
            s.onKeyboardBindingCheck(t + 1, true, 100, true); //tab back
            ok = ok && s.inGame && !s.chatOpen;
        }
        expectRobust("game ext: repeated Alt+Tab keeps the confirmed binding", ok);
    }
    {   //no foreground window at all still leaves the game, binding kept
        GameModeState s = gameInGame();
        s.onKeyboardBindingCheck(2000, true, 0, false);
        expectRobust("game ext: empty foreground leaves the game only", !s.inGame && s.windowId == 100);
    }
    {   //Enter in the middle of a raw command closes the whole chat
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        s.onGameKeyDown({ 0xBF, false }); // /ff...
        s.onGameKeyDown({ 0x46, false });
        GameModeEffects fx = s.onGameKeyDown({ 0x0D, false });
        expectRobust("game ext: Enter ends a raw command with the chat", !s.chatOpen && !s.chatRawCommand && fx.chatClosed);
    }
    {   //Esc in the middle of a raw command closes the whole chat too
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        s.onGameKeyDown({ 0xBF, false });
        GameModeEffects fx = s.onGameKeyDown({ 0x1B, false });
        expectRobust("game ext: Esc ends a raw command with the chat", !s.chatOpen && !s.chatRawCommand && fx.chatClosed);
    }
    {   //after a command ends with Space, a new / starts a fresh raw command
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        s.onGameKeyDown({ 0xBF, false }); // /w
        s.onGameKeyDown({ 0x57, false });
        s.onGameKeyDown({ 0x20, false }); // Space: command over
        s.onGameKeyDown({ 0xBF, false }); // / again
        expectRobust("game ext: a second / command goes raw again", s.chatRawCommand);
    }
    {   //Enter toggling repeatedly alternates the effects and ends closed
        GameModeState s = gameInGame();
        bool ok = true;
        for (int i = 0; i < 3; i++) {
            GameModeEffects open = s.onGameKeyDown({ 0x0D, false });
            GameModeEffects close = s.onGameKeyDown({ 0x0D, false });
            ok = ok && open.chatOpened && !open.chatClosed && close.chatClosed && !close.chatOpened;
        }
        expectRobust("game ext: Enter toggling alternates cleanly", ok && !s.chatOpen);
    }
    {   //the game window dying mid-chat clears everything in one check
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(2000, false, 0, false);
        expectRobust("game ext: window destroyed mid-chat clears all", s.windowId == 0 && !s.inGame
            && !s.chatOpen && c.effects.chatClosed && c.effects.sessionReset);
    }
    {   //the armed TTL boundary holds across event kinds: a mouse check at
        //TTL - 1 keeps the binding, a foreground-away at the TTL clears it
        GameModeState s = gameArmed();
        s.onMouseBindingCheck(1000 + TTL - 1, true, 0, false);
        bool kept = s.windowId == 100;
        s.onForegroundChangedAway(1000 + TTL, true);
        expectRobust("game ext: TTL boundary across mouse and foreground events", kept && s.windowId == 0);
    }
    {   //rebinding to a new foreground window while chatting in the old one
        //closes the chat through the enter transition of the new binding
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false });
        GameModeEffects fx = s.bind(200, 43, true, 9000, true);
        expectRobust("game ext: rebind while chatting closes the chat", s.windowId == 200 && s.inGame
            && !s.chatOpen && fx.chatClosed && fx.sessionReset);
    }
    {   //a click with no foreground window changes nothing
        GameModeState s = gameArmed();
        GameModeEffects fx = s.onMouseBindingCheck(2000, true, 0, false);
        expectRobust("game ext: click with no foreground is a no-op", s.windowId == 100 && !s.inGame && !fx.any());
    }
    {   //a destroyed armed window is cleared by the mouse path as well
        GameModeState s = gameArmed();
        s.onMouseBindingCheck(2000, false, 0, false);
        expectRobust("game ext: mouse check clears a destroyed window", s.windowId == 0);
    }
    {   //huge ticks (GetTickCount64 uptime territory) behave linearly:
        //an armed binding created near 2^42 still expires by plain subtraction
        GameModeState s;
        uint64_t base = (uint64_t)1 << 42;
        s.bind(100, 42, false, base, false);
        s.onKeyboardBindingCheck(base + TTL - 1, true, 200, false);
        bool kept = s.windowId == 100;
        s.onKeyboardBindingCheck(base + TTL, true, 200, false);
        expectRobust("game ext: TTL arithmetic at very large ticks", kept && s.windowId == 0);
    }

    // PR 2 scenarios: Game Mode rebind after Alt+Tab
    {   // Scenario 1: bound HWND destroyed while process is alive -> new foreground window of same process rebinds on first key
        GameModeState s = gameInGame(); // windowId = 100, processId = 42, inGame = true
        s.onForegroundChangedAway(2000, true, true); // tabbed away
        expectRobust("game pr2: tabbing away leaves game but keeps process", !s.inGame && s.processId == 42);

        // HWND 100 destroyed, new HWND 500 foregrounded
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(3000, true /*processAlive*/, false /*boundWindowAlive*/,
                                                               500 /*foregroundId*/, 42 /*foregroundPid*/,
                                                               true /*candidateEligible*/, false /*candidateExeIsGame*/);
        expectRobust("game pr2: rebind to new window on first key",
                     s.inGame && s.confirmed && s.windowId == 500 && s.processId == 42 && c.rebindOccurred && c.useForeground);
    }
    {   // Scenario 2: process terminates -> clears binding completely
        GameModeState s = gameInGame();
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(3000, false /*processAlive*/, false /*boundWindowAlive*/,
                                                               200 /*foregroundId*/, 99 /*foregroundPid*/,
                                                               true /*candidateEligible*/, false /*candidateExeIsGame*/);
        expectRobust("game pr2: process termination clears binding completely",
                     s.windowId == 0 && s.processId == 0 && !s.inGame && !s.confirmed);
    }
    {   // Scenario 3: new process with candidate exe matching gameApps -> rebinds into game
        GameModeState s; // no current game binding
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(4000, true /*processAlive*/, false /*boundWindowAlive*/,
                                                               600 /*foregroundId*/, 777 /*foregroundPid*/,
                                                               true /*candidateEligible*/, true /*candidateExeIsGame*/);
        expectRobust("game pr2: new process with game exe binds into game mode",
                     s.inGame && s.confirmed && s.windowId == 600 && s.processId == 777 && c.rebindOccurred && c.useForeground);
    }
    {   // Scenario 3 calls the check at tick 4000, under the 10 minute TTL, so it
        // never takes the armed-expiry return. A default state and a cleared
        // state both have lastForegroundTick == 0. At the TTL and past it that
        // state is not expired, and the expiry return must not block adoption.
        const uint64_t ttl = GameModeState::kArmedTtlMs;
        const uint64_t later = (uint64_t)1 << 42;

        GameModeState fresh;
        bool expiredBefore = fresh.armedExpired(ttl - 1);
        bool expiredAtTtl = fresh.armedExpired(ttl);
        bool expiredLater = fresh.armedExpired(later);

        GameModeState adopt;
        GameModeState::BindingCheck key = adopt.onKeyboardBindingCheck(
            ttl, true /*processAlive*/, false /*boundWindowAlive*/,
            600 /*foregroundId*/, 777 /*foregroundPid*/,
            true /*candidateEligible*/, true /*candidateExeIsGame*/);
        bool keyboardOk = adopt.inGame && adopt.confirmed && adopt.windowId == 600
            && adopt.processId == 777 && key.rebindOccurred && key.useForeground
            && !key.effects.bindingCleared;

        GameModeState cleared = gameInGame();
        cleared.clearBinding();
        GameModeState::BindingCheck clearedKey = cleared.onKeyboardBindingCheck(
            later, true, false, 800, 99, true, true);
        bool clearedOk = !cleared.armedExpired(later) && cleared.inGame && cleared.confirmed
            && cleared.windowId == 800 && cleared.processId == 99
            && clearedKey.rebindOccurred && !clearedKey.effects.bindingCleared;

        GameModeState mouseState;
        GameModeEffects mouseFx = mouseState.onMouseBindingCheck(
            ttl, true, false, 610, 778, true, true);
        bool mouseOk = mouseState.inGame && mouseState.confirmed && mouseState.windowId == 610
            && mouseState.processId == 778 && !mouseFx.bindingCleared;

        GameModeState away;
        GameModeEffects awayFx = away.onForegroundChangedAway(ttl, true, true);
        bool awayOk = away.windowId == 0 && away.processId == 0 && !away.confirmed
            && !away.armedExpired(ttl) && !awayFx.bindingCleared && !awayFx.any();

        bool neverBoundOk = !expiredBefore && !expiredAtTtl && !expiredLater
            && keyboardOk && clearedOk && mouseOk && awayOk;
        if (!neverBoundOk) {
            printf("FAIL [game: never-bound state at the TTL is not expired and still adopts]"
                   " expiredBefore=%d expiredAtTtl=%d expiredLater=%d"
                   " keyInGame=%d keyConfirmed=%d keyWindow=%llu keyPid=%u keyRebind=%d keyUseFg=%d keyCleared=%d"
                   " clearedInGame=%d clearedWindow=%llu clearedPid=%u clearedRebind=%d clearedCleared=%d"
                   " mouseInGame=%d mouseWindow=%llu mousePid=%u mouseCleared=%d"
                   " awayCleared=%d awayAny=%d\n",
                   expiredBefore ? 1 : 0, expiredAtTtl ? 1 : 0, expiredLater ? 1 : 0,
                   adopt.inGame ? 1 : 0, adopt.confirmed ? 1 : 0,
                   (unsigned long long)adopt.windowId, adopt.processId,
                   key.rebindOccurred ? 1 : 0, key.useForeground ? 1 : 0,
                   key.effects.bindingCleared ? 1 : 0,
                   cleared.inGame ? 1 : 0, (unsigned long long)cleared.windowId, cleared.processId,
                   clearedKey.rebindOccurred ? 1 : 0, clearedKey.effects.bindingCleared ? 1 : 0,
                   mouseState.inGame ? 1 : 0, (unsigned long long)mouseState.windowId, mouseState.processId,
                   mouseFx.bindingCleared ? 1 : 0,
                   awayFx.bindingCleared ? 1 : 0, awayFx.any() ? 1 : 0);
        }
        expectRobust("game: never-bound state at the TTL is not expired and still adopts", neverBoundOk);
    }
    {   // A real arm (lastForegroundTick != 0) still expires at exactly one TTL,
        // including when that check sits at or past 600000. One millisecond
        // earlier the binding is still there, on the keyboard, mouse, and
        // foreground-away paths.
        const uint64_t ttl = GameModeState::kArmedTtlMs;
        GameModeState armed;
        armed.bind(100, 42, false, 1, false);
        GameModeState alive = armed;
        alive.onKeyboardBindingCheck(1 + ttl - 1, true, 200, false);
        bool aliveOk = !armed.armedExpired(ttl) && !armed.armedExpired(1 + ttl - 1)
            && alive.windowId == 100 && alive.processId == 42 && !alive.confirmed;
        expectRobust("game: armed binding alive at TTL - 1 when that tick is past 600000", aliveOk);

        GameModeState dead = armed;
        bool pred = dead.armedExpired(1 + ttl);
        GameModeState::BindingCheck c = dead.onKeyboardBindingCheck(1 + ttl, true, 200, false);
        expectRobust("game: armed binding expires exactly at the TTL",
                     pred && dead.windowId == 0 && dead.processId == 0
                     && !c.useForeground && c.effects.bindingCleared);

        GameModeState mouseArmed;
        mouseArmed.bind(100, 42, false, ttl, false);
        GameModeState mouseAlive = mouseArmed;
        mouseAlive.onMouseBindingCheck(ttl + ttl - 1, true, 200, false);
        bool mouseKept = mouseAlive.windowId == 100;
        bool mousePred = mouseArmed.armedExpired(ttl + ttl);
        mouseArmed.onMouseBindingCheck(ttl + ttl, true, 200, false);
        expectRobust("game: mouse check expires an armed binding exactly at the TTL",
                     mouseKept && mousePred && mouseArmed.windowId == 0);

        GameModeState awayArmed;
        awayArmed.bind(100, 42, false, ttl, false);
        awayArmed.onForegroundChangedAway(ttl + ttl - 1, true);
        bool awayKept = awayArmed.windowId == 100;
        awayArmed.onForegroundChangedAway(ttl + ttl, true);
        expectRobust("game: foreground away expires an armed binding exactly at the TTL",
                     awayKept && awayArmed.windowId == 0);
    }
    {   // A tick that moves backwards still expires an armed binding, and still
        // does not expire a confirmed one. The check tick is the TTL itself.
        const uint64_t ttl = GameModeState::kArmedTtlMs;
        GameModeState armed;
        armed.bind(100, 42, false, ttl + 1000, false);
        bool pred = armed.armedExpired(ttl);
        armed.onKeyboardBindingCheck(ttl, true, 200, false);
        expectRobust("game: backwards tick at the TTL expires an armed binding",
                     pred && armed.windowId == 0 && armed.processId == 0);

        GameModeState confirmed;
        confirmed.bind(100, 42, false, ttl + 1000, true);
        confirmed.onKeyboardBindingCheck(ttl + 2000, true, 200, false);
        confirmed.onKeyboardBindingCheck(ttl, true, 100, true);
        expectRobust("game: backwards tick at the TTL keeps a confirmed binding",
                     confirmed.windowId == 100 && confirmed.processId == 42
                     && confirmed.confirmed && confirmed.inGame);
    }
    {   // Scenario 4: a saved-game window the lobby filter rejects enters combat.
        // Owner policy: the saved exe wins over the filter. A non-game window
        // stays out; the Chrome-shaped case in testTftRollKey covers that.
        GameModeState s;
        s.bind(100, 42, true, 1000, true); // inGame = true
        s.onForegroundChangedAway(2000, true, true); // tab away
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(3000, true /*processAlive*/, true /*boundWindowAlive*/,
                                                               700 /*foregroundId*/, 42 /*foregroundPid*/,
                                                               false /*candidateEligible*/, true /*candidateExeIsGame*/);
        expectRobust("game pr2: saved-game window the filter rejects enters combat",
                     s.inGame && !s.chatOpen && s.windowId == 700 && s.processId == 42
                     && c.rebindOccurred && s.isKeyRawPassThrough({ 0x44, false }));
    }
    {   // Scenario 5: removing game from list clears all binding
        GameModeState s = gameInGame();
        GameModeEffects fx = s.clearBinding();
        expectRobust("game pr2: clearBinding resets all state",
                     s.windowId == 0 && s.processId == 0 && !s.inGame && !s.confirmed && !s.chatOpen && fx.sessionReset);
        // Next key in old PID window with candidateExeIsGame == false does not rebind
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(3000, true, false, 800, 42, true, false);
        expectRobust("game pr2: no rebind after game removed from list",
                     !s.inGame && s.windowId == 0 && s.processId == 0 && !c.rebindOccurred);
    }
    {   // Scenario 6: regular non-game app never enters game mode
        GameModeState s; // clean state
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(3000, true, false,
                                                               900 /*Notepad*/, 1234 /*NotepadPid*/,
                                                               true /*candidateEligible*/, false /*candidateExeIsGame*/);
        expectRobust("game pr2: regular app never enters game mode",
                     !s.inGame && s.windowId == 0 && s.processId == 0 && !c.rebindOccurred);
    }
    {   // Scenario 7 (PR 2 Review Point 3): Bound window exists, but foreground has different PID and exe is not game -> clears binding
        GameModeState s = gameInGame(); // windowId = 100, processId = 42
        // HWND 100 reused by OS for another process PID 999 (or foreground PID mismatch) with non-game exe
        GameModeState::BindingCheck c = s.onKeyboardBindingCheck(3000, true /*processAlive*/, true /*boundWindowAlive*/,
                                                               100 /*foregroundId*/, 999 /*different PID*/,
                                                               true /*candidateEligible*/, false /*candidateExeIsGame*/);
        expectRobust("game pr2: bound window with mismatched PID and non-game exe clears binding",
                     s.windowId == 0 && s.processId == 0 && !s.inGame && !c.useForeground);
    }

    // PR 3 scenarios: In-game Vietnamese chat & raw combat / slash commands
    {   // PR 3.1: Combat mode passes all keys raw
        GameModeState s = gameInGame(); // inGame = true, chatOpen = false
        expectRobust("game pr3: combat passes skill keys raw",
                     s.isKeyRawPassThrough({ 0x57 /*W*/, false }) &&
                     s.isKeyRawPassThrough({ 0x51 /*Q*/, false }) &&
                     s.isKeyRawPassThrough({ 0x57 /*Alt+W*/, true }));
    }
    {   // PR 3.2: Enter opens chat; regular keys in chat are NOT raw (flow to typing engine)
        GameModeState s = gameInGame();
        // Enter passes raw to open in-game chat box
        expectRobust("game pr3: Enter passes raw to game", s.isKeyRawPassThrough({ 0x0D, false }));
        GameModeEffects fx = s.onGameKeyDown({ 0x0D, false });
        expectRobust("game pr3: Enter opens chat", s.chatOpen && fx.chatOpened && s.chatTokenStart && !s.chatRawCommand);

        // Regular character 'T' (0x54) must NOT pass raw (it must flow into typing engine)
        expectRobust("game pr3: typing keys in chat flow to typing engine", !s.isKeyRawPassThrough({ 0x54 /*T*/, false }));
        s.onGameKeyDown({ 0x54, false });
        expectRobust("game pr3: typing key clears token start", !s.chatTokenStart && !s.chatRawCommand);
    }
    {   // PR 3.3: Slash commands (/ff, /w) stay raw until Space, then Vietnamese resumes
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false }); // Open chat
        expectRobust("game pr3: leading / is raw", s.isKeyRawPassThrough({ 0xBF /*/*/, false }));
        s.onGameKeyDown({ 0xBF, false }); // Type '/'
        expectRobust("game pr3: in slash command", s.chatRawCommand && !s.chatTokenStart);

        // Command letters 'f', 'f' are passed raw to game
        expectRobust("game pr3: command letters pass raw",
                     s.isKeyRawPassThrough({ 0x46 /*F*/, false }));
        s.onGameKeyDown({ 0x46, false });
        expectRobust("game pr3: second command letter passes raw",
                     s.isKeyRawPassThrough({ 0x46 /*F*/, false }));
        s.onGameKeyDown({ 0x46, false });

        // Space ends the command token and passes raw
        expectRobust("game pr3: space ends raw command", s.isKeyRawPassThrough({ 0x20 /*Space*/, false }));
        s.onGameKeyDown({ 0x20, false });
        expectRobust("game pr3: after space command is over", !s.chatRawCommand && s.chatTokenStart);

        // Next word after space flows into typing engine (NOT raw)
        expectRobust("game pr3: next word after space is Vietnamese", !s.isKeyRawPassThrough({ 0x58 /*X*/, false }));
    }
    {   // PR 3.4: Enter flows to engine first (not raw); Esc passes raw; both return to combat
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false }); // Open chat
        expectRobust("game pr3: Enter in chat flows to engine", !s.isKeyRawPassThrough({ 0x0D, false }));
        GameModeEffects fx1 = s.onGameKeyDown({ 0x0D, false });
        expectRobust("game pr3: chat closed by Enter returns to combat", !s.chatOpen && fx1.chatClosed);
        expectRobust("game pr3: combat resumed, W is raw again", s.isKeyRawPassThrough({ 0x57, false }));

        s.onGameKeyDown({ 0x0D, false }); // Open chat again
        expectRobust("game pr3: Esc closes chat and passes raw", s.isKeyRawPassThrough({ 0x1B, false }));
        GameModeEffects fx2 = s.onGameKeyDown({ 0x1B, false });
        expectRobust("game pr3: chat closed by Esc returns to combat", !s.chatOpen && fx2.chatClosed);
    }
    {   // PR 3.6: Smart typing (afk -> àk -> afk) and English restore on Enter in game chat
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false }); // Open chat
        expectRobust("game pr3: chat is open", s.chatOpen);
        expectRobust("game pr3: Enter in chat flows to engine", !s.isKeyRawPassThrough({ 0x0D, false }));

        // 1. Smart typing: typing 'afk' in Telex produces 'àk'; pressing Enter restores 'afk'
        vKeyConfig spellCfg = testCfg();
        spellCfg.inputType = vTelex;
        spellCfg.checkSpelling = 1;
        spellCfg.restoreIfWrongSpelling = 1;
        startNewSession();
        wstring text;
        for (char c : string("afk")) {
            Uint16 code = charToKeyCode(c);
            vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, code, spellCfg, 0, false);
            if (pData->code == vWillProcess || pData->code == vRestore || pData->code == vRestoreAndStartNewSession) {
                for (int i = 0; i < pData->backspaceCount && !text.empty(); i++) text.pop_back();
                for (int i = pData->newCharCount - 1; i >= 0; i--) sendKeyCode(text, pData->charData[i]);
            } else if (pData->code == vDoNothing) {
                text += (wchar_t)c;
            }
        }
        expectRobust("game pr3: before Enter, Telex produces àk", text == L"\u00e0k");

        // When Enter arrives, engine restores 'afk'
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_ENTER, spellCfg, 0, false);
        expectRobust("game pr3: engine restores afk on Enter",
                     pData->code == vRestoreAndStartNewSession);
        for (int i = 0; i < pData->backspaceCount && !text.empty(); i++) text.pop_back();
        for (int i = pData->newCharCount - 1; i >= 0; i--) sendKeyCode(text, pData->charData[i]);
        expectRobust("game pr3: text after Enter is restored afk", text == L"afk");

        // 2. Mixed English: 'you see' with Enter restores 'see' (not 'sê')
        vKeyConfig mixedCfg = testCfg();
        mixedCfg.inputType = vTelex;
        mixedCfg.mixedEnglish = 1;
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, mixedCfg);
        startNewSession();
        wstring mixedText;
        for (char c : string("you see")) {
            Uint16 code = charToKeyCode(c);
            vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, code, mixedCfg, 0, false);
            if (pData->code == vWillProcess || pData->code == vRestore || pData->code == vRestoreAndStartNewSession) {
                for (int i = 0; i < pData->backspaceCount && !mixedText.empty(); i++) mixedText.pop_back();
                for (int i = pData->newCharCount - 1; i >= 0; i--) sendKeyCode(mixedText, pData->charData[i]);
            } else if (pData->code == vDoNothing) {
                if (code == KEY_SPACE) mixedText += L' ';
                else mixedText += (wchar_t)c;
            }
        }
        expectRobust("game pr3: before Enter, Telex produces you sê", mixedText == L"you s\u00ea");

        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_ENTER, mixedCfg, 0, false);
        expectRobust("game pr3: engine restores see on Enter",
                     pData->code == vRestoreAndStartNewSession);
        for (int i = 0; i < pData->backspaceCount && !mixedText.empty(); i++) mixedText.pop_back();
        for (int i = pData->newCharCount - 1; i >= 0; i--) sendKeyCode(mixedText, pData->charData[i]);
        expectRobust("game pr3: text after Enter is restored you see", mixedText == L"you see");

        // After engine completes, chat is closed and combat mode resumes
        GameModeEffects fx = s.closeChat();
        expectRobust("game pr3: chat closed after engine finishes", !s.chatOpen && fx.chatClosed);
        expectRobust("game pr3: combat mode active again", s.isKeyRawPassThrough({ 'W', false }));
    }
    {   // PR 3.5: Tabbing away or mouse click closes chat
        GameModeState s = gameInGame();
        s.onGameKeyDown({ 0x0D, false }); // Open chat
        s.onForegroundChangedAway(2000, true, true);
        expectRobust("game pr3: tabbing away closes chat", !s.chatOpen && !s.inGame);

        s = gameInGame();
        s.onGameKeyDown({ 0x0D, false }); // Open chat
        GameModeEffects fx = s.closeChat(); // mouse click simulation
        expectRobust("game pr3: closeChat closes chat", !s.chatOpen && fx.chatClosed);
    }
}

//TFT field report: the roll key (D) becomes d-stroke when it reaches the
//typing engine. Combat returns every key raw while inGame is set and the
//chat is closed. The player switches from the client window to the match
//window. Owner policy: a saved-game window enters combat even when the lobby
//filter rejects it. A non-game window (different pid, exeIsGame false) stays
//out, which is what alt-tab into Chrome looks like. The last check shows
//what Telex does to dd once a key is not raw.
void testTftRollKey() {
    const uint16_t kVkD = 0x44; //the shop roll key

    GameModeState client;
    client.bind(100, 42, true, 1000, true);
    expectRobust("game tft: client bind is combat, so D would roll",
        client.inGame && !client.chatOpen && client.isKeyRawPassThrough({ kVkD, false }));

    //Control: a different process whose window the filter accepts, and whose
    //exe the cache reports as a game, does enter combat. Case B already does.
    GameModeState accepted = client;
    GameModeState::BindingCheck ok = accepted.onKeyboardBindingCheck(
        5000, true, true, 500, 777, true, true);
    expectRobust("game tft: an accepted match window passes D raw",
        accepted.inGame && !accepted.chatOpen && accepted.windowId == 500
        && accepted.processId == 777 && ok.rebindOccurred
        && accepted.isKeyRawPassThrough({ kVkD, false }));

    //Alt-tab into a window that is not a saved game: different pid, both bits
    //false. Those flags stay out of combat.
    GameModeState chrome = client;
    chrome.onKeyboardBindingCheck(5000, true, true, 900, 1234, false, false);
    expectRobust("game tft: rejected non-game flags stay out of combat",
        !chrome.inGame && chrome.windowId == 100 && chrome.processId == 42
        && !chrome.chatOpen && !chrome.isKeyRawPassThrough({ kVkD, false }));

    //The match exe is a saved game and the filter rejects the window. Combat
    //starts, the binding moves to that window, and D is raw.
    GameModeState told = client;
    GameModeState::BindingCheck toldCheck = told.onKeyboardBindingCheck(
        5000, true, true, 500, 777, false, true);
    bool toldRaw = told.inGame && !told.chatOpen && told.windowId == 500
        && told.processId == 777 && told.isKeyRawPassThrough({ kVkD, false });
    if (!toldRaw) {
        printf("FAIL [game tft: saved-game match rejected by the filter still rolls on D] inGame=%d chat=%d window=%llu pid=%u raw=%d rebind=%d\n",
            told.inGame ? 1 : 0, told.chatOpen ? 1 : 0,
            (unsigned long long)told.windowId, told.processId,
            told.isKeyRawPassThrough({ kVkD, false }) ? 1 : 0,
            toldCheck.rebindOccurred ? 1 : 0);
    }
    expectRobust("game tft: saved-game match rejected by the filter still rolls on D", toldRaw);

    //Standalone client: one process for the lobby and the match. Combat is on
    //the lobby window. The match window of that same pid comes to the front
    //with the filter bit clear and the exe reported as a saved game. Owner
    //rule: combat stays, the binding moves onto the match window, and D is raw.
    GameModeState samePid = client;
    GameModeState::BindingCheck sameCheck = samePid.onKeyboardBindingCheck(
        5000, true, true, 500, 42, false, true);
    bool sameRaw = samePid.inGame && !samePid.chatOpen && samePid.windowId == 500
        && samePid.processId == 42 && samePid.isKeyRawPassThrough({ kVkD, false });
    if (!sameRaw) {
        printf("FAIL [game tft: same-pid match the filter rejects stays in combat] inGame=%d chat=%d window=%llu pid=%u raw=%d rebind=%d\n",
            samePid.inGame ? 1 : 0, samePid.chatOpen ? 1 : 0,
            (unsigned long long)samePid.windowId, samePid.processId,
            samePid.isKeyRawPassThrough({ kVkD, false }) ? 1 : 0,
            sameCheck.rebindOccurred ? 1 : 0);
    }
    expectRobust("game tft: same-pid match the filter rejects stays in combat", sameRaw);

    //The two D presses the engine sees once the key is not raw. Telex dd is d-stroke.
    vKeyConfig cfg = testCfg();
    cfg.inputType = vTelex;
    cfg.language = 1;
    wstring composed = typeKeysWith("dd", cfg);
    expectRobust("game tft: engine composes dd into d-stroke", composed == L"\u0111");
}

//Password-field state decisions (plan 3.3): state values mirror the engine's
//enum PasswordState (0 normal, 1 password, 2 pending); sources 0 none,
//1 Win32, 2 UIA, 3 MSAA.
void testPasswordState() {
    //the word codec round-trips every state/source pair and masks to bytes
    bool roundtrip = true;
    for (int state = 0; state <= 2; state++)
        for (int source = 0; source <= 3; source++) {
            uint32_t w = makePasswordStateWord(state, source);
            roundtrip = roundtrip && getPasswordState(w) == state && getPasswordSource(w) == source && (w >> 16) == 0;
        }
    expectRobust("password: state word round-trips and stays in two bytes", roundtrip
        && makePasswordStateWord(0x100 + 1, 3) == makePasswordStateWord(1, 3));
    {   //the word names the probe generation it was written for: an answer for the
        //field just left must not settle the field focus moved to, although both
        //words are "pending, no source"
        uint32_t left = makePasswordStateWord(2, 0, 7), entered = makePasswordStateWord(2, 0, 8);
        expectRobust("password: a pending word of another generation is another word", left != entered
            && getPasswordState(entered) == 2 && getPasswordSource(entered) == 0);
        expectRobust("password: only the word's own generation may answer", passwordWordAcceptsAnswer(left, 7)
            && !passwordWordAcceptsAnswer(entered, 7) && passwordWordAcceptsAnswer(entered, 8));
        //the tag holds 16 bits; the generation itself is checked separately
        expectRobust("password: the generation tag wraps with the counter",
            passwordWordAcceptsAnswer(makePasswordStateWord(1, 2, 0x10003), 0x10003)
            && getPasswordState(makePasswordStateWord(1, 2, 0x10003)) == 1
            && getPasswordSource(makePasswordStateWord(1, 2, 0x10003)) == 2);
    }
    {   //a probe result settles a pending state; only the password outcome is dirty
        //(entering a password field), a not-password outcome keeps the session
        PasswordTransition pass = passwordAfterProbeResult(2, true, 2);
        PasswordTransition fail = passwordAfterProbeResult(2, false, 2);
        expectRobust("password: pending settles on the probe result", pass.changesWord && pass.nextState == 1
            && pass.nextSource == 2 && pass.markDirty
            && fail.changesWord && fail.nextState == 0 && fail.nextSource == 0 && !fail.markDirty);
    }
    {   //from normal, a password result upgrades (dirty); a plain result is ignored
        PasswordTransition pass = passwordAfterProbeResult(0, true, 3);
        PasswordTransition fail = passwordAfterProbeResult(0, false, 3);
        expectRobust("password: normal upgrades on password only", pass.changesWord && pass.nextState == 1
            && pass.nextSource == 3 && pass.markDirty && !fail.changesWord);
    }
    {   //a confirmed password state is sticky: no probe result downgrades it
        expectRobust("password: password state never downgrades on probe results",
            !passwordAfterProbeResult(1, true, 2).changesWord && !passwordAfterProbeResult(1, false, 2).changesWord);
    }
    {   //the pending timeout fires at the deadline, not before, and only from pending;
        //falling back to normal is not dirty
        PasswordTransition early = passwordAfterPendingTimeout(2, 1059, 1060);
        PasswordTransition onTime = passwordAfterPendingTimeout(2, 1060, 1060);
        expectRobust("password: pending timeout at the deadline", !early.changesWord
            && onTime.changesWord && onTime.nextState == 0 && !onTime.markDirty && onTime.bumpGeneration
            && !passwordAfterPendingTimeout(0, 9999, 1060).changesWord
            && !passwordAfterPendingTimeout(1, 9999, 1060).changesWord);
    }
    {   //scheduling: sticky password is kept unless forced; anything else goes
        //pending with the deadline unarmed. The worker arms it when the attempt
        //starts, and a deadline for another generation does not fire
        PasswordSchedule sticky = passwordOnProbeScheduled(1, false, 5000);
        PasswordSchedule forced = passwordOnProbeScheduled(1, true, 5000);
        PasswordSchedule normal = passwordOnProbeScheduled(0, false, 5000);
        PasswordSchedule repending = passwordOnProbeScheduled(2, false, 5000);
        uint64_t armed = passwordPendingDeadlineOnAttemptStart(5000);
        expectRobust("password: probe scheduling leaves the deadline unarmed until the worker starts", !sticky.schedule
            && forced.schedule && forced.deadline == kPasswordPendingDeadlineUnarmed
            && normal.schedule && normal.deadline == kPasswordPendingDeadlineUnarmed
            && repending.schedule && repending.deadline == kPasswordPendingDeadlineUnarmed
            && armed == 5000 + kPasswordPendingTimeoutMs
            && !passwordAfterPendingTimeoutForAttempt(2, armed, kPasswordPendingDeadlineUnarmed, kPasswordPendingNoGeneration, 1).changesWord
            && passwordAfterPendingTimeoutForAttempt(2, armed, armed, 1, 1).changesWord
            && !passwordAfterPendingTimeoutForAttempt(2, armed, armed, 1, 2).changesWord);
    }
    {   //disabling UIA resets pending and UIA/MSAA password states, keeps Win32 ones
        expectRobust("password: UIA-off reset rule", passwordResetWhenUiaDisabled(2, 0)
            && passwordResetWhenUiaDisabled(1, 2) && passwordResetWhenUiaDisabled(1, 3)
            && !passwordResetWhenUiaDisabled(1, 1) && !passwordResetWhenUiaDisabled(0, 2));
    }
    //exe name equality is case-insensitive and exact; callers pass base names,
    //so a full path never equals a bare name (locked current behavior)
    expectRobust("exe names: case-insensitive exact match", isSameExe("Game.EXE", "game.exe")
        && isSameExe("", "") && !isSameExe("game.exe", "game2.exe")
        && !isSameExe("game.exe", "game.ex") && !isSameExe("C:\\games\\game.exe", "game.exe"));
}

