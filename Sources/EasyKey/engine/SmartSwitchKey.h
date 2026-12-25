//
//  SmartSwitchKey.h
//  OpenKey
//
//  Created by Tuyen on 8/13/19.
//  Copyright © 2019 Tuyen Mai. All rights reserved.
//
//  Part of EasyKey, a modified version of OpenKey (https://github.com/tuyenvm/OpenKey).
//  SPDX-License-Identifier: GPL-3.0-only
//

#ifndef SmartSwitchKey_h
#define SmartSwitchKey_h

#include "DataType.h"
#include <string>

using namespace std;

void initSmartSwitchKey(const Byte* pData, const int& size);

/**
 * convert all data to save on disk
 */
void getSmartSwitchKeySaveData(vector<Byte>& outData);

/**
 * every remembered app with its stored packed profile
 */
void getAllAppProfiles(vector<pair<string, Int8>>& apps);

/**
 * find and get language input method, if don't has set @currentInputMethod value for this app
 * return:
 * -1: don't have this bundleId
 * 0: English
 * 1: Vietnamese
 */
int getAppInputMethodStatus(const string& bundleId, const int& currentInputMethod);

/**
 * look up language input method without creating a new entry
 * return:
 * -1: don't have this bundleId
 * other: stored packed profile
 */
int peekAppInputMethodStatus(const string& bundleId);

/**
 * Set default language for this @bundleId
 */
void setAppInputMethodStatus(const string& bundleId, const int& language);

#endif /* SmartSwitchKey_h */
