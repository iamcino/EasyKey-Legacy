//
//  Macro.h
//  OpenKey
//
//  Created by Tuyen on 8/4/19.
//  Copyright © 2019 Tuyen Mai. All rights reserved.
//
//  Part of EasyKey, a modified version of OpenKey (https://github.com/tuyenvm/OpenKey).
//  SPDX-License-Identifier: GPL-3.0-only
//

#ifndef Macro_h
#define Macro_h

#include <vector>
#include <map>
#include <string>
#include "DataType.h"

using namespace std;

struct MacroData {
    string macroText; //ex: "ms"
    string macroContent; //ex: "millisecond"
    vector<Uint32> macroContentCode; //converted of macroContent
};

/**
 * Call when you need to load macro data from disk
 */
void initMacroMap(const Byte* pData, const int& size);

/**
 * convert all macro data to save on disk
 */
void getMacroSaveData(vector<Byte>& outData);

/**
 * Use to find full text by macro
 */
bool findMacro(vector<Uint32>& key, vector<Uint32>& macroContentCode);

/**
 * check has this macro or not
 */
bool hasMacro(const string& macroName);

/**
 * Get all macro to show on macro table
 */
void getAllMacro(vector<vector<Uint32>>& keys, vector<string>& macroTexts, vector<string>& macroContents);

/**
 * Add or update a macro. Returns false if the name is empty, its UTF-8 size
 * exceeds 255 bytes, the content exceeds 65535 bytes, or the table is full.
 */
bool addMacro(const string& macroText, const string& macroContent);

/**
 * The five shortcuts a new install starts with
 */
void addStarterMacros();

/**
 * Versions 1.3.6 to 1.6.7 stored those five with broken letters ("khÃ´ng" for
 * "không"). Puts them right where the user has not changed them; true if any was.
 */
bool repairStarterMacros();

/**
 * delete macro from memory
 */
bool deleteMacro(const string& macroText);

/**
 * When table code changed, we have to call this function to reload all macroContentCode
 */
void onTableCodeChange();

/**
 * Save all macro data to disk. Returns false if the file could not be written.
 */
bool saveToFile(const string& path);

/**
 * Load macro data from disk
 */
void readFromFile(const string& path, const bool& append=true);

#endif /* Macro_h */
