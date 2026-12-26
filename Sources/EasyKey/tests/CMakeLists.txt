cmake_minimum_required(VERSION 3.16)
project(EasyKeyEngineTests CXX)

if(NOT DEFINED CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 23)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(ENGINE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../engine)
set(APP_CORE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../app-core)

add_executable(EngineTests
    EngineTests.cpp
    EngineTestSupport.h
    EngineToneTests.cpp
    EngineMixedTests.cpp
    EngineConversionMacroTests.cpp
    EngineEnglishRestoreTests.cpp
    EngineSyllableSweepTests.cpp
    EngineBypassTests.cpp
    EngineDataTests.cpp
    EngineGameStateTests.cpp
    EngineAppCoreTests.cpp
    EngineRestoreTests.cpp
    ${APP_CORE_DIR}/VersionInfo.cpp
    ${APP_CORE_DIR}/GameModeState.cpp
    ${APP_CORE_DIR}/PasswordState.cpp
    ${APP_CORE_DIR}/AppProfileState.cpp
    ${ENGINE_DIR}/ConvertTool.cpp
    ${ENGINE_DIR}/Engine.cpp
    ${ENGINE_DIR}/Macro.cpp
    ${ENGINE_DIR}/MixedWords.cpp
    ${ENGINE_DIR}/MixedModeDecider.cpp
    ${ENGINE_DIR}/SmartSwitchKey.cpp
    ${ENGINE_DIR}/Vietnamese.cpp
)

if(MSVC)
    target_compile_options(EngineTests PRIVATE /utf-8)
    target_compile_definitions(EngineTests PRIVATE _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(EngineTests PRIVATE LINUX)
endif()

#State characterization for plan v2.2 Part B: includes Engine.cpp in its
#own translation unit (probe-style) to assert engine session state at
#event boundaries; Windows-only cells, a no-op elsewhere. Engine.cpp is
#deliberately not a separate source here -- the driver includes it.
add_executable(EngineStateTests
    EngineStateTests.cpp
    ${APP_CORE_DIR}/VersionInfo.cpp
    ${APP_CORE_DIR}/GameModeState.cpp
    ${APP_CORE_DIR}/PasswordState.cpp
    ${APP_CORE_DIR}/AppProfileState.cpp
    ${ENGINE_DIR}/ConvertTool.cpp
    ${ENGINE_DIR}/Macro.cpp
    ${ENGINE_DIR}/MixedWords.cpp
    ${ENGINE_DIR}/MixedModeDecider.cpp
    ${ENGINE_DIR}/SmartSwitchKey.cpp
    ${ENGINE_DIR}/Vietnamese.cpp
)
if(MSVC)
    target_compile_options(EngineStateTests PRIVATE /utf-8)
    target_compile_definitions(EngineStateTests PRIVATE _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(EngineStateTests PRIVATE LINUX)
endif()

#Bug D: the engine/hook packet contract (plain Backspace, modified word break,
#mouse click) and the hook's decision whether a packet may be injected
add_executable(PacketDeliveryTests
    PacketDeliveryTests.cpp
    ${ENGINE_DIR}/ConvertTool.cpp
    ${ENGINE_DIR}/Engine.cpp
    ${ENGINE_DIR}/Macro.cpp
    ${ENGINE_DIR}/MixedWords.cpp
    ${ENGINE_DIR}/MixedModeDecider.cpp
    ${ENGINE_DIR}/SmartSwitchKey.cpp
    ${ENGINE_DIR}/Vietnamese.cpp
)
if(MSVC)
    target_compile_options(PacketDeliveryTests PRIVATE /utf-8)
    target_compile_definitions(PacketDeliveryTests PRIVATE _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(PacketDeliveryTests PRIVATE LINUX)
endif()

#Package 1 (MixedModeDecider): the test-only inspection accessors exist only
#under EASYKEY_TEST, defined for the three engine-bearing test targets and
#never for the app build, so production code cannot call them
target_compile_definitions(EngineTests PRIVATE EASYKEY_TEST)
target_compile_definitions(EngineStateTests PRIVATE EASYKEY_TEST)
target_compile_definitions(PacketDeliveryTests PRIVATE EASYKEY_TEST)

#Auto-capitalize vs mouse caret reposition: a click always disarms sentence
#capitalization (caret may land mid-word); Alt-Tab switch and dot/Enter keep it
add_executable(EngineCapitalTests
    EngineCapitalTests.cpp
    ${ENGINE_DIR}/ConvertTool.cpp
    ${ENGINE_DIR}/Engine.cpp
    ${ENGINE_DIR}/Macro.cpp
    ${ENGINE_DIR}/MixedWords.cpp
    ${ENGINE_DIR}/MixedModeDecider.cpp
    ${ENGINE_DIR}/SmartSwitchKey.cpp
    ${ENGINE_DIR}/Vietnamese.cpp
)
if(MSVC)
    target_compile_options(EngineCapitalTests PRIVATE /utf-8)
    target_compile_definitions(EngineCapitalTests PRIVATE _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(EngineCapitalTests PRIVATE LINUX)
endif()
add_test(NAME EngineCapitalTests COMMAND EngineCapitalTests)

enable_testing()
add_test(NAME EngineTests COMMAND EngineTests)
add_test(NAME EngineStateTests COMMAND EngineStateTests)
add_test(NAME PacketDeliveryTests COMMAND PacketDeliveryTests)

# Shortcut list: the raw-keyboard watchdog's decision while that window is in front
add_executable(OwnWindowInputTests OwnWindowInputTests.cpp)
if(MSVC)
    target_compile_options(OwnWindowInputTests PRIVATE /utf-8)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(OwnWindowInputTests PRIVATE LINUX)
endif()
add_test(NAME OwnWindowInputTests COMMAND OwnWindowInputTests)

# EasyKey text boxes: Enter that confirms an IME composition does not add or save (issue #196)
add_executable(EditEnterTests EditEnterTests.cpp)
if(MSVC)
    target_compile_options(EditEnterTests PRIVATE /utf-8)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(EditEnterTests PRIVATE LINUX)
endif()
add_test(NAME EditEnterTests COMMAND EditEnterTests)

# Shortcut list search box: the query keeps rows whose shortcut or text contains it
add_executable(MacroFilterTests MacroFilterTests.cpp)
if(MSVC)
    target_compile_options(MacroFilterTests PRIVATE /utf-8)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(MacroFilterTests PRIVATE LINUX)
endif()
add_test(NAME MacroFilterTests COMMAND MacroFilterTests)

add_executable(CandidateScoreTests CandidateScoreTests.cpp)
target_include_directories(CandidateScoreTests PRIVATE ${APP_CORE_DIR})
add_test(NAME CandidateScoreTests COMMAND CandidateScoreTests)

#What's New {version} token expansion (pure app-core helper)
add_executable(VersionTokenTests VersionTokenTests.cpp)
target_include_directories(VersionTokenTests PRIVATE ${APP_CORE_DIR})
add_test(NAME VersionTokenTests COMMAND VersionTokenTests)

#Chromium address bar: a browser focus event the password check probes must
#not reset the typing session ("ww" gave two u+horn, EV lost "bar" at the space)
add_executable(PasswordFocusTests
    PasswordFocusTests.cpp
    ${APP_CORE_DIR}/PasswordState.cpp
    ${ENGINE_DIR}/ConvertTool.cpp
    ${ENGINE_DIR}/Engine.cpp
    ${ENGINE_DIR}/Macro.cpp
    ${ENGINE_DIR}/MixedWords.cpp
    ${ENGINE_DIR}/MixedModeDecider.cpp
    ${ENGINE_DIR}/SmartSwitchKey.cpp
    ${ENGINE_DIR}/Vietnamese.cpp
)
if(MSVC)
    target_compile_options(PasswordFocusTests PRIVATE /utf-8)
    target_compile_definitions(PasswordFocusTests PRIVATE _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(PasswordFocusTests PRIVATE LINUX)
endif()
add_test(NAME PasswordFocusTests COMMAND PasswordFocusTests)

#autostart is always the unelevated Run value; the elevated logon task is never
#registered again and any existing one is deleted (S3-B)
add_executable(AutostartPlanTests
    AutostartPlanTests.cpp
)
target_include_directories(AutostartPlanTests PRIVATE ${APP_CORE_DIR})
add_test(NAME AutostartPlanTests COMMAND AutostartPlanTests)

#Tray menu state machine: mode rows, radio checks, chord hint placement
add_executable(TrayMenuModelTests
    TrayMenuModelTests.cpp
    ${APP_CORE_DIR}/TrayMenuModel.cpp
)
target_include_directories(TrayMenuModelTests PRIVATE ${APP_CORE_DIR})
if(MSVC)
    target_compile_options(TrayMenuModelTests PRIVATE /utf-8)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(TrayMenuModelTests PRIVATE LINUX)
endif()
add_test(NAME TrayMenuModelTests COMMAND TrayMenuModelTests)

#Settings group-state persistence: bitmask default, sanitize, toggling
add_executable(SettingsGroupStateTests SettingsGroupStateTests.cpp)
add_executable(UpdateNoticePolicyTests UpdateNoticePolicyTests.cpp)
target_include_directories(SettingsGroupStateTests PRIVATE ${APP_CORE_DIR})
if(MSVC)
    target_compile_options(SettingsGroupStateTests PRIVATE /utf-8)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(SettingsGroupStateTests PRIVATE LINUX)
endif()
add_test(NAME SettingsGroupStateTests COMMAND SettingsGroupStateTests)

#the Windows Text size the Settings window follows: fallback to 100, never wider than the screen
add_executable(UiTextScaleTests UiTextScaleTests.cpp)
target_include_directories(UiTextScaleTests PRIVATE ${APP_CORE_DIR})
if(MSVC)
    target_compile_options(UiTextScaleTests PRIVATE /utf-8)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(UiTextScaleTests PRIVATE LINUX)
endif()
add_test(NAME UiTextScaleTests COMMAND UiTextScaleTests)

#Chromium address bar, EV mode: the mixed-mode context from words typed before a
#Ctrl/Alt chord (Ctrl+T, Ctrl+W, Alt+D) must not steer the first word after it
add_executable(MixedContextTests
    MixedContextTests.cpp
    ${ENGINE_DIR}/ConvertTool.cpp
    ${ENGINE_DIR}/Engine.cpp
    ${ENGINE_DIR}/Macro.cpp
    ${ENGINE_DIR}/MixedWords.cpp
    ${ENGINE_DIR}/MixedModeDecider.cpp
    ${ENGINE_DIR}/SmartSwitchKey.cpp
    ${ENGINE_DIR}/Vietnamese.cpp
)
if(MSVC)
    target_compile_options(MixedContextTests PRIVATE /utf-8)
    target_compile_definitions(MixedContextTests PRIVATE _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(MixedContextTests PRIVATE LINUX)
endif()
add_test(NAME MixedContextTests COMMAND MixedContextTests)

#Chromium address bar, Ctrl+T at full speed: the first key can pass raw while the
#password probe is pending; locks that race and the password-field protection
add_executable(PendingRaceTests
    PendingRaceTests.cpp
    ${APP_CORE_DIR}/PasswordState.cpp
    ${ENGINE_DIR}/ConvertTool.cpp
    ${ENGINE_DIR}/Engine.cpp
    ${ENGINE_DIR}/Macro.cpp
    ${ENGINE_DIR}/MixedWords.cpp
    ${ENGINE_DIR}/MixedModeDecider.cpp
    ${ENGINE_DIR}/SmartSwitchKey.cpp
    ${ENGINE_DIR}/Vietnamese.cpp
)
if(MSVC)
    target_compile_options(PendingRaceTests PRIVATE /utf-8)
    target_compile_definitions(PendingRaceTests PRIVATE _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(PendingRaceTests PRIVATE LINUX)
endif()
add_test(NAME PendingRaceTests COMMAND PendingRaceTests)

#Ctrl+T pending race, hold-and-reinject: while the password probe is pending the
#hook holds plain typing keys and injects them again once the probe settles
add_executable(HeldKeyQueueTests
    HeldKeyQueueTests.cpp
    ${APP_CORE_DIR}/HeldKeyQueue.cpp
)
if(MSVC)
    target_compile_options(HeldKeyQueueTests PRIVATE /utf-8)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(HeldKeyQueueTests PRIVATE LINUX)
endif()
add_test(NAME HeldKeyQueueTests COMMAND HeldKeyQueueTests)

#Hold-and-reinject admit rule: physical keys only, plus (test-only registry switch,
#default OFF) injected keys stamped with the live rig's marker
add_executable(HeldKeyAdmitTests HeldKeyAdmitTests.cpp)
if(MSVC)
    target_compile_options(HeldKeyAdmitTests PRIVATE /utf-8)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(HeldKeyAdmitTests PRIVATE LINUX)
endif()
add_test(NAME HeldKeyAdmitTests COMMAND HeldKeyAdmitTests)

#Stale vk: the modifier and Escape sites, and the six post-flush reads, consume
#the hook-entry copies. A nested overwrite of the live slot must not change them.
add_executable(EntryVkReadTests EntryVkReadTests.cpp)
if(MSVC)
    target_compile_options(EntryVkReadTests PRIVATE /utf-8)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(EntryVkReadTests PRIVATE LINUX)
endif()
add_test(NAME EntryVkReadTests COMMAND EntryVkReadTests)
#Residual 1: the pending-timeout flush of keys still held (characterization,
#then the deferred generation bump). Pure app-core decision, no Win32 layer.
add_executable(Residual1TimeoutFlushTests
    Residual1TimeoutFlushTests.cpp
    ${APP_CORE_DIR}/PasswordState.cpp
    ${APP_CORE_DIR}/HeldKeyQueue.cpp
)
if(MSVC)
    target_compile_options(Residual1TimeoutFlushTests PRIVATE /utf-8)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(Residual1TimeoutFlushTests PRIVATE LINUX)
endif()
add_test(NAME Residual1TimeoutFlushTests COMMAND Residual1TimeoutFlushTests)

#Codex after sign-in: a password probe the worker never begins still ends
#at the stall bound (app-core/PasswordState)
add_executable(PendingStallTests
    PendingStallTests.cpp
    ${APP_CORE_DIR}/PasswordState.cpp
)
if(MSVC)
    target_compile_options(PendingStallTests PRIVATE /utf-8)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(PendingStallTests PRIVATE LINUX)
endif()
add_test(NAME PendingStallTests COMMAND PendingStallTests)

#update: which host and how often a download is tried, when a failed check is repeated
add_executable(UpdateAttemptsTests UpdateAttemptsTests.cpp)
add_test(NAME UpdateAttemptsTests COMMAND UpdateAttemptsTests)

#Windows-only: deleting EasyKey.old.exe after an update (locked, read-only, directory),
#and the updater's Authenticode check against the pinned EasyKey certificate
if(WIN32)
    add_executable(UpdateSignatureTests UpdateSignatureTests.cpp
        ../win32/EasyKey/EasyKey/UpdateSignature.cpp)
    if(MSVC)
        target_compile_options(UpdateSignatureTests PRIVATE /utf-8)
    endif()
    target_compile_definitions(UpdateSignatureTests PRIVATE
        EASYKEY_PUBLIC_CERT=L"${CMAKE_CURRENT_SOURCE_DIR}/../../../docs/signing/EasyKey-codesign.cer")
    target_link_libraries(UpdateSignatureTests PRIVATE wintrust crypt32)
    #signtool carries an embedded RFC 3161 Authenticode signature; Windows system
    #executables may be catalog-signed instead and do not fit here
    file(GLOB SIGNED_SDK_TOOLS "$ENV{ProgramFiles\(x86\)}/Windows Kits/10/bin/*/x64/signtool.exe")
    if(NOT SIGNED_SDK_TOOLS)
        message(FATAL_ERROR "Windows SDK signtool.exe is required for signature tests")
    endif()
    list(SORT SIGNED_SDK_TOOLS ORDER DESCENDING)
    list(GET SIGNED_SDK_TOOLS 0 SIGNED_SDK_TOOL)
    add_test(NAME UpdateSignatureTests COMMAND UpdateSignatureTests "${SIGNED_SDK_TOOL}")

    add_executable(UpdateCleanupTests UpdateCleanupTests.cpp
        ../win32/EasyKey/EasyKey/UpdateCleanup.cpp)
    if(MSVC)
        target_compile_options(UpdateCleanupTests PRIVATE /utf-8)
    endif()
    add_test(NAME UpdateCleanupTests COMMAND UpdateCleanupTests)

    #settings-export.json and update.log: replaced whole, never through a planted junction
    add_executable(OwnFolderFileTests OwnFolderFileTests.cpp
        ../win32/EasyKey/EasyKey/OwnFolderFile.cpp)
    if(MSVC)
        target_compile_options(OwnFolderFileTests PRIVATE /utf-8)
    endif()
    add_test(NAME OwnFolderFileTests COMMAND OwnFolderFileTests)

    add_executable(HttpBodyTests HttpBodyTests.cpp
        ../win32/EasyKey/EasyKey/HttpBody.cpp)
    if(MSVC)
        target_compile_options(HttpBodyTests PRIVATE /utf-8)
    endif()
    add_test(NAME HttpBodyTests COMMAND HttpBodyTests)
endif()

# T0 characterization in the linked Engine.obj mode.
add_executable(GoldenCorpusTests GoldenCorpusTests.cpp
    ${ENGINE_DIR}/ConvertTool.cpp ${ENGINE_DIR}/Engine.cpp
    ${ENGINE_DIR}/Macro.cpp ${ENGINE_DIR}/MixedWords.cpp
    ${ENGINE_DIR}/MixedModeDecider.cpp ${ENGINE_DIR}/SmartSwitchKey.cpp
    ${ENGINE_DIR}/Vietnamese.cpp)
target_compile_definitions(GoldenCorpusTests PRIVATE EASYKEY_TEST)
add_executable(ImeCacheTests ImeCacheTests.cpp)
foreach(target GoldenCorpusTests ImeCacheTests)
    if(MSVC)
        target_compile_options(${target} PRIVATE /utf-8)
        target_compile_definitions(${target} PRIVATE _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
    elseif(UNIX AND NOT APPLE)
        target_compile_definitions(${target} PRIVATE LINUX)
    endif()
    add_test(NAME ${target} COMMAND ${target})
endforeach()

# Compile the production classifier verbatim in an explicit re-entry model.
# Reconfigure on hook edits so the test can never retain the old statement.
set(IME_HOOK_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../win32/EasyKey/EasyKey/EasyKey.cpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${IME_HOOK_SOURCE}")
file(READ "${IME_HOOK_SOURCE}" IME_HOOK_TEXT)
string(REGEX MATCH "bool toggleKey =[^;]+" IME_TOGGLE_STATEMENT "${IME_HOOK_TEXT}")
if(NOT IME_TOGGLE_STATEMENT)
    message(FATAL_ERROR "Cannot find production toggleKey classifier for ImeEntryReadTests")
endif()
# The captured statement excludes its terminating semicolon: a semicolon inside
# a quoted CMake argument is a list separator and would be dropped on write.
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/ImeToggleStatement.inc" "${IME_TOGGLE_STATEMENT};\n")
file(READ "${CMAKE_CURRENT_BINARY_DIR}/ImeToggleStatement.inc" IME_TOGGLE_WRITTEN)
string(FIND "${IME_TOGGLE_WRITTEN}" ";" IME_TOGGLE_SEMI)
if(IME_TOGGLE_SEMI EQUAL -1)
    message(FATAL_ERROR "Generated ImeToggleStatement.inc lost its terminating semicolon")
endif()
add_executable(ImeEntryReadTests ImeEntryReadTests.cpp)
target_include_directories(ImeEntryReadTests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME ImeEntryReadTests COMMAND ImeEntryReadTests)

# T3: both engine linkage modes, sharing the unchanged T0 corpus.
foreach(mode linked included)
    set(bench_sources EngineBench.cpp)
    if(mode STREQUAL linked)
        list(APPEND bench_sources ${ENGINE_DIR}/Engine.cpp)
    endif()
    add_executable(EngineBench_${mode} ${bench_sources}
        ${ENGINE_DIR}/ConvertTool.cpp ${ENGINE_DIR}/Macro.cpp
        ${ENGINE_DIR}/MixedWords.cpp ${ENGINE_DIR}/MixedModeDecider.cpp
        ${ENGINE_DIR}/SmartSwitchKey.cpp ${ENGINE_DIR}/Vietnamese.cpp)
    target_compile_definitions(EngineBench_${mode} PRIVATE EASYKEY_TEST)
    if(mode STREQUAL included)
        target_compile_definitions(EngineBench_${mode} PRIVATE EASYKEY_BENCH_INCLUDED)
    endif()
    if(MSVC)
        target_compile_options(EngineBench_${mode} PRIVATE /utf-8)
        target_compile_options(EngineBench_${mode} PRIVATE /O1 /GL)
        target_link_options(EngineBench_${mode} PRIVATE /LTCG)
        target_compile_definitions(EngineBench_${mode} PRIVATE _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
    elseif(UNIX AND NOT APPLE)
        target_compile_definitions(EngineBench_${mode} PRIVATE LINUX)
    endif()
endforeach()

#Legacy 1.6.0: the remote move-offer switch, the stay/move answer and when Legacy retires
add_executable(MoveOfferTests MoveOfferTests.cpp ${APP_CORE_DIR}/VersionInfo.cpp)
target_include_directories(MoveOfferTests PRIVATE ${APP_CORE_DIR})
add_test(NAME MoveOfferTests COMMAND MoveOfferTests)

#The settings file the new EasyKey can import
add_executable(SettingsExportTests SettingsExportTests.cpp)
target_include_directories(SettingsExportTests PRIVATE ${APP_CORE_DIR})
if(MSVC)
    target_compile_options(SettingsExportTests PRIVATE /utf-8)
endif()
add_test(NAME SettingsExportTests COMMAND SettingsExportTests)

#Legacy 1.6.0: Legacy's names move off "EasyKey" without touching the new EasyKey's
add_executable(LegacyIdentityTests LegacyIdentityTests.cpp)
target_include_directories(LegacyIdentityTests PRIVATE ${APP_CORE_DIR})
add_test(NAME LegacyIdentityTests COMMAND LegacyIdentityTests)

# T4 standalone mutation harness, enabled explicitly for smoke/ASan jobs.
option(EASYKEY_BUILD_FUZZ "Build the engine mutation harness" OFF)
option(EASYKEY_ENABLE_ASAN "Instrument tests and fuzz harness with AddressSanitizer" OFF)
if(EASYKEY_BUILD_FUZZ)
    add_executable(EngineFuzz EngineFuzz.cpp
        ${ENGINE_DIR}/ConvertTool.cpp ${ENGINE_DIR}/Engine.cpp
        ${ENGINE_DIR}/Macro.cpp ${ENGINE_DIR}/MixedWords.cpp
        ${ENGINE_DIR}/MixedModeDecider.cpp ${ENGINE_DIR}/SmartSwitchKey.cpp
        ${ENGINE_DIR}/Vietnamese.cpp)
    target_compile_definitions(EngineFuzz PRIVATE EASYKEY_TEST)
    if(MSVC)
        target_compile_options(EngineFuzz PRIVATE /utf-8)
        target_compile_definitions(EngineFuzz PRIVATE _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
    elseif(UNIX AND NOT APPLE)
        target_compile_definitions(EngineFuzz PRIVATE LINUX)
    endif()
endif()
if(EASYKEY_ENABLE_ASAN)
    get_property(asan_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    foreach(target IN LISTS asan_targets)
        # Allocation benches override new and use /GL; they are measured separately.
        if(target MATCHES "^EngineBench_")
            continue()
        endif()
        if(MSVC)
            target_compile_options(${target} PRIVATE /fsanitize=address /Zi)
            target_link_options(${target} PRIVATE /INCREMENTAL:NO /DEBUG)
        elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
            target_compile_options(${target} PRIVATE -fsanitize=address -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address)
        else()
            message(FATAL_ERROR "No AddressSanitizer flags configured for this compiler")
        endif()
    endforeach()
endif()
