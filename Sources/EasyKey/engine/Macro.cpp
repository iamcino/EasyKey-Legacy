//
//  Macro.cpp
//  OpenKey
//
//  Created by Tuyen on 8/4/19.
//  Copyright © 2019 Tuyen Mai. All rights reserved.
//
//  Part of EasyKey, a modified version of OpenKey (https://github.com/tuyenvm/OpenKey).
//  SPDX-License-Identifier: GPL-3.0-only
//

#include "Macro.h"
#include "Vietnamese.h"
#include "Engine.h"

#include <memory.h>
#include <stdio.h>
#include <limits>
#include <map>
#include <string>
#include <vector>

using namespace std;

//main data
map<vector<Uint32>, MacroData> macroMap;

//local variable
static int c = 0;
static bool _macroFlag = false;
static Uint16 _kChar = 0;
static Uint32 _charBuff;
static int _kMacro;

//Names are always kept in Unicode, whatever table the user types in: the table can
//change with the app in front, and in some tables two names would become one
static const int NAME_TABLE = 0;

static void convert(const string& str, vector<Uint32>& outData, const int& codeTable) {
    outData.clear();
    wstring data = utf8ToWideString(str);
    Uint32 t = 0;
    int kSign = -1;
    int k = 0;
    for (int i = 0; i < data.size(); i++) {
        t = (Uint32)data[i];
        
        //find normal character fist
        if (_characterMap.find(t) != _characterMap.end()) {
            outData.push_back(_characterMap[t]);
            continue;
        }
        
        //find character which has tone/mark
        for (map<Uint32, vector<Uint16>>::iterator it = _codeTable[0].begin(); it != _codeTable[0].end(); ++it) {
            kSign = -1;
            k = 0;
            for (int j = 0; j < it->second.size(); j++) {
                if ((Uint16)t == it->second[j]) {
                    kSign = 0;
                    outData.push_back(_codeTable[codeTable][it->first][k] | CHAR_CODE_MASK);
                    break;
                }//end if
                k++;
            }
            if (kSign != -1)
                break;
        }
        if (kSign != -1)
            continue;
        
        //find other character
        outData.push_back(t | PURE_CHARACTER_MASK); //mark it as pure character
    }
}

static void convertContent(MacroData& data) {
    data.codeTable = vKeyActiveConfig().codeTable;
    convert(data.macroContent, data.macroContentCode, data.codeTable);
}

/**
 * data structure:
 * byte 0 and 1: macro count
 *
 * byte n: macroText size (macroTextSize)
 * byte n + macroTextSize: macroText data
 *
 * byte m, m+1: macroContentSize
 * byte m+1 + macroContentSize: macroContent data
 *
 * ...
 * next macro
 */
void initMacroMap(const Byte* pData, const int& size) {
    macroMap.clear();
    if (!pData)
        return;
    Uint16 macroCount = 0;
    Uint32 cursor = 0;
    if (size >= 2) {
        memcpy(&macroCount, pData + cursor, 2);
        cursor+=2;
    }
    Uint8 macroTextSize;
    Uint16 macroContentSize;
    for (int i = 0; i < macroCount; i++) {
        //corrupt or truncated data: keep the macros that are still whole,
        //drop the cut one and stop (found by the step 3.4 sanitizer sweep)
        if ((int)cursor + 1 > size)
            break;
        macroTextSize = pData[cursor++];
        if ((int)cursor + macroTextSize + 2 > size)
            break;
        string macroText((char*)pData + cursor, macroTextSize);
        cursor += macroTextSize;

        memcpy(&macroContentSize, pData + cursor, 2);
        cursor+=2;
        if ((int)cursor + macroContentSize > size)
            break;
        string macroContent((char*)pData + cursor, macroContentSize);
        cursor += macroContentSize;
        if (macroText.empty()) //addMacro refuses empty names, so skip them here too
            continue;
        
        MacroData data;
        data.macroText = macroText;
        data.macroContent = macroContent;
        
        vector<Uint32> key;
        convert(macroText, key, NAME_TABLE);
        convertContent(data);
        
        macroMap[key] = data;
    }
}

void getMacroSaveData(vector<Byte>& outData) {
    //same rule as the smart switch save data: an entry the format cannot
    //represent (name over the one-byte length, content over the two-byte
    //length) is skipped instead of truncating its length and corrupting the
    //entries after it (finding F7); the count covers the written entries
    outData.clear();
    vector<Byte> body;
    Uint16 totalMacro = 0;
    for (std::map<vector<Uint32>, MacroData>::iterator it = macroMap.begin(); it != macroMap.end() && totalMacro < 0xFFFF; ++it) {
        if (it->second.macroText.size() > 0xFF || it->second.macroContent.size() > 0xFFFF)
            continue;
        body.push_back((Byte)it->second.macroText.size());
        for (int j = 0; j < it->second.macroText.size(); j++) {
            body.push_back(it->second.macroText[j]);
        }
        
        Uint16 macroContentSize = (Uint16)it->second.macroContent.size();
        body.push_back((Byte)macroContentSize);
        body.push_back(macroContentSize>>8);
        for (int j = 0; j < macroContentSize; j++) {
            body.push_back(it->second.macroContent[j]);
        }
        totalMacro++;
    }
    outData.push_back((Byte)totalMacro);
    outData.push_back((Byte)(totalMacro>>8));
    outData.insert(outData.end(), body.begin(), body.end());
}

static bool modifyCaseUnicode(Uint32& code, const int& codeTable, const bool& isUpperCase) {
    _charBuff = code;
    if (!(code & CHAR_CODE_MASK)) { //for normal char
        code &= isUpperCase ? CAPS_MASK :  ~CAPS_MASK;
        return code != _charBuff;
    }
    
    //for unicode character
    for (map<Uint32, vector<Uint16>>::iterator it = _codeTable[codeTable].begin(); it != _codeTable[codeTable].end(); ++it) {
        for (_kMacro = 0; _kMacro < it->second.size(); _kMacro++) {
            if ((Uint16)code == it->second[_kMacro]) {
                if (_kMacro % 2 == 0 && !isUpperCase)
                    _kMacro++;
                else if (_kMacro % 2 != 0 && isUpperCase)
                    _kMacro--;
                code = _codeTable[codeTable][it->first][_kMacro] | CHAR_CODE_MASK;
                return code != _charBuff;;
            }//end if
        }
    }
    return false;
}

//the table may have changed since the content was converted, by hand or with the app in
//front. Only the shortcut being typed is converted again, as this runs in the keyboard hook
static const vector<Uint32>& contentCode(MacroData& data) {
    if (data.codeTable != vKeyActiveConfig().codeTable)
        convertContent(data);
    return data.macroContentCode;
}

bool findMacro(vector<Uint32>& key, vector<Uint32>& macroContentCode) {
    for (c = 0; c < key.size(); c++) {
        key[c] = getCharacterCode(key[c], NAME_TABLE);
    }
    auto found = macroMap.find(key);
    if (found != macroMap.end()) {
        macroContentCode = contentCode(found->second);
        return true;
    }
    if (vKeyActiveConfig().autoCapsMacro) {
        _macroFlag = false;
        if (key.size() > 1 && modifyCaseUnicode(key[1], NAME_TABLE, false)) {
            _macroFlag = true;
            for (c = 2; c < key.size(); c++) {
                modifyCaseUnicode(key[c], NAME_TABLE, false);
            }
        }
        
        if (key.size() > 0 && modifyCaseUnicode(key[0], NAME_TABLE, false)) {
            found = macroMap.find(key);
            if (found != macroMap.end()) {
                macroContentCode = contentCode(found->second);
                for (c = 0; c < macroContentCode.size(); c++) {
                    if (c == 0 || _macroFlag) {
                        _kChar = keyCodeToCharacter(macroContentCode[c]);
                        if (_kChar != 0) {
                            _kChar = static_cast<Uint16>(toupper(_kChar));
                            macroContentCode[c] = _characterMap[_kChar];
                            continue;
                        }
                        if (macroContentCode[c] & CHAR_CODE_MASK) {
                            modifyCaseUnicode(macroContentCode[c], vKeyActiveConfig().codeTable, true);
                        }
                    }
                }
                return true;
            }
        }
    }
    return false;
}

bool hasMacro(const string& macroName) {
    vector<Uint32> key;
    convert(macroName, key, NAME_TABLE);
    return (macroMap.find(key) != macroMap.end());
}

void getAllMacro(vector<vector<Uint32>>& keys, vector<string>& macroTexts, vector<string>& macroContents) {
    keys.clear();
    macroTexts.clear();
    macroContents.clear();
    for (std::map<vector<Uint32>, MacroData>::iterator it = macroMap.begin(); it != macroMap.end(); ++it) {
        keys.push_back(it->first);
        macroTexts.push_back(it->second.macroText);
        macroContents.push_back(it->second.macroContent);
    }
}

bool addMacro(const string& macroText, const string& macroContent) {
    //refuse what the binary format cannot store, so getMacroSaveData never
    //has to drop an entry the user just added
    if (macroText.empty() || macroText.size() > (std::numeric_limits<Uint8>::max)() ||
        macroContent.size() > (std::numeric_limits<Uint16>::max)())
        return false;
    vector<Uint32> key;
    convert(macroText, key, NAME_TABLE);
    if (macroMap.find(key) == macroMap.end()) { //add new macro
        if (macroMap.size() >= (std::numeric_limits<Uint16>::max)())
            return false;
        MacroData data;
        data.macroText = macroText;
        data.macroContent = macroContent;
        convertContent(data);
        macroMap[key] = data;
    } else { //edit this macro
        macroMap[key].macroContent = macroContent;
        convertContent(macroMap[key]);
    }
    return true;
}

bool deleteMacro(const string& macroText) {
    vector<Uint32> key;
    convert(macroText, key, NAME_TABLE);
    if (macroMap.find(key) != macroMap.end()) {
        macroMap.erase(key);
        return true;
    }
    return false;
}

bool saveToFile(const string& path) {
#ifdef _WIN32
    FILE* myfile = NULL;
    if (_wfopen_s(&myfile, utf8ToWideString(path).c_str(), L"w") != 0 || !myfile)
        return false;
#else
    FILE* myfile = fopen(path.c_str(), "w");
    if (!myfile)
        return false;
#endif

    fputs(";Compatible OpenKey Macro Data file for UniKey*** version=1 ***\n", myfile);
    for (std::map<vector<Uint32>, MacroData>::iterator it = macroMap.begin(); it != macroMap.end(); ++it) {
        fputs(it->second.macroText.c_str(), myfile);
        fputc(':', myfile);
        fputs(it->second.macroContent.c_str(), myfile);
        fputc('\n', myfile);
    }
    //a full disk shows up here: the writes above only fill a buffer
    const bool written = ferror(myfile) == 0;
    return fclose(myfile) == 0 && written;
}

//The byte a character stands for in a Windows code page: 1252 (Western) or 1258
//(Vietnamese), -1 if it has none. Bytes the code page leaves empty come through
//Windows as the control character of the same number
static int codePageByte(const Uint32& ch, const bool& vietnamese) {
    static const Uint16 high[32] = {
        0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
        0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178
    };
    static const struct { Uint8 byte; Uint16 ch; } only1258[] = {
        { 0x8A, 0x008A }, { 0x8E, 0x008E }, { 0x9A, 0x009A }, { 0x9E, 0x009E }, { 0xC3, 0x0102 }, { 0xCC, 0x0300 },
        { 0xD0, 0x0110 }, { 0xD2, 0x0309 }, { 0xD5, 0x01A0 }, { 0xDD, 0x01AF }, { 0xDE, 0x0303 }, { 0xE3, 0x0103 },
        { 0xEC, 0x0301 }, { 0xF0, 0x0111 }, { 0xF2, 0x0323 }, { 0xF5, 0x01A1 }, { 0xFD, 0x01B0 }, { 0xFE, 0x20AB }
    };
    if (ch < 0x80)
        return (int)ch;
    int byte = ch >= 0xA0 && ch <= 0xFF ? (int)ch : -1;
    for (int n = 0; n < 32 && byte < 0; n++)
        if (high[n] == ch)
            byte = 0x80 + n;
    if (vietnamese) {
        for (const auto& own : only1258) {
            if (own.ch == ch)
                return own.byte;
            if (own.byte == byte)
                return -1; //1258 has another character there
        }
    }
    return byte;
}

//one character of UTF-8 text from pos on, which moves past it; false if the bytes are not UTF-8
static bool nextUtf8(const string& text, size_t& pos, Uint32& ch) {
    const Uint8 lead = (Uint8)text[pos++];
    const int more = lead < 0x80 ? 0 : lead >= 0xC2 && lead <= 0xDF ? 1 : (lead & 0xF0) == 0xE0 ? 2 : lead >= 0xF0 && lead <= 0xF4 ? 3 : -1;
    if (more < 0 || pos + more > text.size())
        return false;
    ch = more == 0 ? lead : lead & (0x3F >> more);
    for (int n = 0; n < more; n++) {
        const Uint8 next = (Uint8)text[pos++];
        if ((next & 0xC0) != 0x80)
            return false;
        ch = (ch << 6) | (next & 0x3F);
    }
    return more < 2 || (ch >= (more == 2 ? 0x800u : 0x10000u) && ch <= 0x10FFFF && (ch < 0xD800 || ch > 0xDFFF));
}

static bool isVietnameseLetter(const Uint32& ch) {
    static const Uint16 letters[] = {
        0xC0, 0xC1, 0xC2, 0xC3, 0xC8, 0xC9, 0xCA, 0xCC, 0xCD, 0xD2, 0xD3, 0xD4, 0xD5, 0xD9, 0xDA, 0xDD,
        0x102, 0x110, 0x128, 0x168, 0x1A0, 0x1AF
    };
    if (ch >= 0x1EA0 && ch <= 0x1EF9)
        return true;
    for (const Uint16& letter : letters)
        if (ch == letter || ch == (letter < 0x100 ? letter + 0x20u : letter + 1u))
            return true;
    return false;
}

//Undoes UTF-8 that was once read as a Windows code page and saved as UTF-8
//again: "khÃ´ng" is "không". Lists passed from one typing program or
//editor to another arrive like that. A row is only touched when all of it reads
//as such text and Vietnamese letters come out, otherwise it is returned as it is
static string undoDoubleUtf8(const string& text) {
    for (int page = 0; page < 2; page++) {
        string bytes;
        Uint32 ch;
        bool good = true;
        for (size_t pos = 0; good && pos < text.size();) {
            const int byte = nextUtf8(text, pos, ch) ? codePageByte(ch, page == 1) : -1;
            good = byte >= 0;
            bytes.push_back((char)byte);
        }
        bool letters = false;
        for (size_t pos = 0; good && pos < bytes.size();) {
            good = nextUtf8(bytes, pos, ch);
            letters = letters || (good && isVietnameseLetter(ch));
            //a capital A with tilde before an ellipsis or a quote is real text, not a broken letter
            if (good && ch >= 0xC0 && ch < 0x600 && !isVietnameseLetter(ch) && !(ch >= 0x300 && ch < 0x370))
                good = false;
        }
        if (good && letters)
            return bytes;
    }
    return text;
}

static const char* const _starterMacros[][2] = {
    { "ko", "không" }, { "dc", "được" }, { "vs", "với" }, { "mn", "mọi người" }, { "ntn", "như thế nào" }
};

void addStarterMacros() {
    for (const auto& starter : _starterMacros)
        addMacro(starter[0], starter[1]);
}

bool repairStarterMacros() {
    bool repaired = false;
    for (const auto& starter : _starterMacros) {
        vector<Uint32> key;
        convert(starter[0], key, NAME_TABLE);
        auto it = macroMap.find(key);
        if (it != macroMap.end() && it->second.macroContent != starter[1] && undoDoubleUtf8(it->second.macroContent) == starter[1])
            repaired = addMacro(it->second.macroText, starter[1]) || repaired;
    }
    return repaired;
}

//Hands out a shortcut file as UTF-8 bytes: skips a byte order mark and turns UTF-16,
//which Notepad calls Unicode, into UTF-8
class MacroFileReader {
public:
    explicit MacroFileReader(FILE* source) : file(source) {
        const int first = fgetc(file), second = first == EOF ? EOF : fgetc(file);
        if ((first == 0xFF && second == 0xFE) || (first == 0xFE && second == 0xFF)) {
            wide = true;
            bigEndian = first == 0xFE;
            return;
        }
        const int third = second == EOF ? EOF : fgetc(file);
        if (first == 0xEF && second == 0xBB && third == 0xBF)
            return;
        for (const int& byte : { first, second, third })
            if (byte != EOF)
                pending.push_back((char)byte);
    }

    int next() {
        if (at < pending.size())
            return (Uint8)pending[at++];
        if (!wide)
            return fgetc(file);
        int unit = nextUnit();
        if (unit == EOF)
            return EOF;
        Uint32 ch = (Uint32)unit;
        if (ch >= 0xD800 && ch <= 0xDBFF) {
            unit = nextUnit();
            ch = unit >= 0xDC00 && unit <= 0xDFFF ? 0x10000 + ((ch - 0xD800) << 10) + (unit - 0xDC00) : 0xFFFD;
        } else if (ch >= 0xDC00 && ch <= 0xDFFF) {
            ch = 0xFFFD;
        }
        if (ch < 0x80)
            return (int)ch;
        pending.clear();
        at = 1;
        const int more = ch < 0x800 ? 1 : ch < 0x10000 ? 2 : 3;
        pending.push_back((char)(((0xFF00 >> (more + 1)) & 0xFF) | (ch >> (6 * more))));
        for (int n = more - 1; n >= 0; n--)
            pending.push_back((char)(0x80 | ((ch >> (6 * n)) & 0x3F)));
        return (Uint8)pending[0];
    }

private:
    FILE* file;
    bool wide = false, bigEndian = false;
    string pending;
    size_t at = 0;

    int nextUnit() {
        const int a = fgetc(file), b = a == EOF ? EOF : fgetc(file);
        return b == EOF ? EOF : bigEndian ? (a << 8) | b : (b << 8) | a;
    }
};

void readFromFile(const string& path, const bool& append) {
#ifdef _WIN32
    FILE* myfile = NULL;
    if (_wfopen_s(&myfile, utf8ToWideString(path).c_str(), L"rb") != 0 || !myfile)
        return;
#else
    FILE* myfile = fopen(path.c_str(), "rb");
    if (!myfile)
        return;
#endif

    if (!append) {
        macroMap.clear();
    }

    auto parseLine = [](int lineNum, const string& row) {
        //the line UniKey, OpenKey and EasyKey start a file with; a list written by hand has none
        if (lineNum <= 1 && row.find("***") != string::npos && row.find("version=") != string::npos)
            return;
        const string line = undoDoubleUtf8(row);
        size_t pos = line.find(":");
        if (string::npos != pos) {
            string name = line.substr(0, pos);
            string content = line.substr(pos + 1);
            while (name.empty() && !content.empty()) {
                pos = content.find(":");
                if (string::npos != pos) {
                    name += ":";
                    name += content.substr(0, pos);
                    content = content.substr(pos + 1);
                } else {
                    break;
                }
            }

            if (name.empty())
                return;
            //a shortcut already there stays, unless an earlier import left it garbled
            vector<Uint32> key;
            convert(name, key, NAME_TABLE);
            const auto existing = macroMap.find(key);
            if (existing == macroMap.end() || undoDoubleUtf8(existing->second.macroContent) != existing->second.macroContent)
                addMacro(name, content);
        }
    };

    MacroFileReader reader(myfile);
    string line;
    int k = 0;
    int ch;
    //a valid row holds at most a 255-byte name and 65535-byte content, so a
    //line far beyond that is refused without being stored: the rest of the
    //line is consumed and skipped, and later rows still parse
    const size_t maxLineBytes = 128 * 1024;
    bool lineTooLong = false;
    while ((ch = reader.next()) != EOF) {
        if (ch == '\n') {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            k++;
            if (!lineTooLong)
                parseLine(k, line);
            line.clear();
            lineTooLong = false;
        } else if (!lineTooLong) {
            if (line.size() >= maxLineBytes) {
                lineTooLong = true;
                line.clear();
                line.shrink_to_fit();
            } else {
                line.push_back((char)ch);
            }
        }
    }
    if (!line.empty() && !lineTooLong) {
        if (line.back() == '\r') {
            line.pop_back();
        }
        k++;
        parseLine(k, line);
    }
    fclose(myfile);
}
