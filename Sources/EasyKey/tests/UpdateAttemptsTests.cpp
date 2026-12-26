/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only OR MIT
-----------------------------------------------------------*/
#include <cstdio>
#include <vector>
#include "../app-core/UpdateAttempts.h"

static int total = 0, failures = 0;
static void check(bool ok, const char* label) {
	++total;
	if (!ok) {
		++failures;
		std::printf("FAIL [%s]\n", label);
	}
}

//answers are given in the order the hosts are asked; the last one repeats
struct Script {
	std::vector<int> answers;
	std::vector<int> asked;
	int waits = 0;
	int run(int first) {
		return runUpdateAttempts(first, 2, 3,
			[&](int host) {
				size_t n = asked.size() < answers.size() ? asked.size() : answers.size() - 1;
				asked.push_back(host);
				return answers[n];
			},
			[&](int) { waits++; });
	}
};

int main() {
	Script one{{UPDATE_OK}};
	check(one.run(0) == UPDATE_OK && one.asked.size() == 1 && one.waits == 0, "first host works");

	for (int fault : {UPDATE_NO_CONNECTION, UPDATE_NO_FILE, UPDATE_MISMATCH, UPDATE_BAD_SIGNATURE}) {
		Script second{{fault, UPDATE_OK}};
		check(second.run(1) == UPDATE_OK && second.asked == std::vector<int>({1, 0}) && second.waits == 0,
			"any fault of the first host moves on to the second");
	}

	Script later{{UPDATE_NO_CONNECTION, UPDATE_NO_CONNECTION, UPDATE_OK}};
	check(later.run(0) == UPDATE_OK && later.asked.size() == 3 && later.waits == 1, "a second round after both failed");

	Script offline{{UPDATE_NO_CONNECTION}};
	check(offline.run(0) == UPDATE_NO_CONNECTION && offline.asked.size() == 6 && offline.waits == 2, "three rounds, then give up");

	Script absent{{UPDATE_NO_FILE}};
	check(absent.run(0) == UPDATE_NO_FILE && absent.asked.size() == 2, "no host has the file: no more rounds");

	Script mixed{{UPDATE_BAD_SIGNATURE, UPDATE_NO_CONNECTION}};
	check(mixed.run(0) == UPDATE_BAD_SIGNATURE, "the most telling reason is reported");

	for (int fault : {UPDATE_INSTALL_FAILED, UPDATE_FILE_REMOVED}) {
		Script here{{fault}};
		check(here.run(0) == fault && here.asked.size() == 1, "a fault of this PC is not downloaded again");
	}

	check(updateRecheckDelay(0) == 0 && updateRecheckDelay(1) == 60000 && updateRecheckDelay(2) == 300000 &&
		updateRecheckDelay(3) == 1800000 && updateRecheckDelay(4) == 0, "1, 5, 30 minutes, then the regular interval");

	std::printf("%d/%d update attempt tests passed\n", total - failures, total);
	return failures ? 1 : 0;
}
