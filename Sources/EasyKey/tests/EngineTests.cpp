#include "EngineTestSupport.h"

int main(int argc, char** argv) {
    pData = (vKeyHookState*)vKeyInit();
    if (argc > 1 && strcmp(argv[1], "--render") == 0)
        return renderWords();
    testTelex();
    testMixed();
    testMixedChar();
    testTrailingW();
    testVNI();
    testConvert();
    testUtf8Conversion();
    testMacroSerialization();
    testMacroFileIO();
    testMacroBoundary();
    testMacroApostrophe();
    testEnglishRestore();
    testSyllableSweep();
    testBackspaceKeys();
    testGameMode();
    testPasswordField();
    testVersionInfo();
    testParserRobustness();
    testParserTruncation();
    testQuickEndConsonant();
    testQuickStartConsonantCap();
    testLiteralK();
    testCapsLock();
    runBugC2Tests();
    testCodeTableInvariants();
    testMixedWordsParser();
    testSaveDataLimits();
    testGameModeState();
    testGameModeStateExtended();
    testTftRollKey();
    testPasswordState();
    testConfigIndependence();
    testConfigStoredCopy();
    testAppProfileState();
    testImeGate();
    testCmdLineToken();
    testDebugLogTtl();
    testDefaultGames();
    testFreeMarkEquivalence();
    testVniRepeatedTone();
    testToneCorrection();
    testEnglishByPunctuation();
    printf("%d/%d engine tests passed\n", total - failures, total);
    return failures == 0 ? 0 : 1;
}
