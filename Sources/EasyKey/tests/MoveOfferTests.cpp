//Tests for the move offer (Legacy 1.6.0): the remote switch reads as off
//unless it is exactly on, the offer is never asked again after an answer,
//closing it is not an answer, and Legacy retires only once the new
//EasyKey is installed.
#include <cstdio>
#include <string>
#include "../app-core/MoveOffer.h"
#include "../app-core/VersionInfo.h"

static int failures = 0, total = 0;
static void check(const bool& cond, const char* name) {
	total++;
	if (!cond) {
		failures++;
		printf("FAIL %s\n", name);
	}
}

int main() {
	const std::string legacyOnly =
		"{\n\t\"latestWinVersion\": {\n\t\t\"versionName\": \"1.6.0\",\n\t\t\"versionCode\": 62\n\t}\n}\n";
	const std::string offerOff =
		"{\n\t\"latestWinVersion\": {\n\t\t\"versionName\": \"1.6.0\",\n\t\t\"versionCode\": 62\n\t},\n"
		"\t\"moveOffer\": {\n\t\t\"enabled\": false\n\t}\n}\n";
	const std::string offerOn =
		"{\n\t\"latestWinVersion\": {\n\t\t\"versionName\": \"1.6.0\",\n\t\t\"versionCode\": 62\n\t},\n"
		"\t\"moveOffer\": {\n\t\t\"enabled\": true\n\t}\n}\n";

	//the remote switch
	check(!parseMoveOfferEnabled(legacyOnly), "no block reads as off");
	check(!parseMoveOfferEnabled(offerOff), "enabled false reads as off");
	check(parseMoveOfferEnabled(offerOn), "enabled true reads as on");
	check(parseMoveOfferEnabled("{\"moveOffer\":{\"enabled\":true}}"), "compact on");
	check(parseMoveOfferEnabled("{\"moveOffer\": {\"enabled\": true, \"note\": \"x\"}}"), "extra field after");
	check(!parseMoveOfferEnabled(""), "empty body");
	check(!parseMoveOfferEnabled("{\"moveOffer\": true}"), "not an object");
	check(!parseMoveOfferEnabled("{\"moveOffer\": {\"enabled\": \"true\"}}"), "string true is off");
	check(!parseMoveOfferEnabled("{\"moveOffer\": {\"enabled\": 1}}"), "number is off");
	check(!parseMoveOfferEnabled("{\"moveOffer\": {\"enabled\": truex}}"), "trailing junk is off");
	check(!parseMoveOfferEnabled("{\"moveOffer\": {\"enabled\": true"), "unclosed object is off");
	check(!parseMoveOfferEnabled("{\"moveOffer\": {\"enabled\": false, \"enabled\": true}}"), "duplicate key is off");
	check(!parseMoveOfferEnabled("{\"moveOffer\": {\"x\": {\"enabled\": true}}}"), "nested object is off");
	check(!parseMoveOfferEnabled("{\"moveOffer\": {}, \"enabled\": true}"), "enabled outside the block is off");

	//the block must not disturb the update check's anchored parse
	std::string version;
	check(parseLatestVersionName(offerOn, version) && version == "1.6.0", "latestWinVersion still parses with the block");
	check(!parseLatestVersionName("{\"moveOffer\": {\"enabled\": true}}", version), "block alone is no update");

	//the stored answer
	check(moveStateFromInt(0) == MOVE_UNSET, "0 is unset");
	check(moveStateFromInt(1) == MOVE_LEGACY, "1 is legacy");
	check(moveStateFromInt(2) == MOVE_MOVING, "2 is moving");
	check(moveStateFromInt(3) == MOVE_MOVED, "3 is moved");
	check(moveStateFromInt(4) == MOVE_UNSET && moveStateFromInt(-1) == MOVE_UNSET, "unknown is unset");

	//when the offer shows
	check(!shouldShowMoveOffer(MOVE_UNSET, false, false), "switch off: no offer");
	check(shouldShowMoveOffer(MOVE_UNSET, true, false), "switch on, no answer: offer");
	check(!shouldShowMoveOffer(MOVE_UNSET, true, true), "once per run");
	check(!shouldShowMoveOffer(MOVE_LEGACY, true, false), "stayed: never again");
	check(!shouldShowMoveOffer(MOVE_MOVING, true, false), "moving: no second ask");
	check(!shouldShowMoveOffer(MOVE_MOVED, true, false), "moved: no second ask");

	//the new EasyKey was installed without the offer
	check(shouldAskWhichToUse(MOVE_UNSET, true, false), "installed, no answer: ask");
	check(!shouldAskWhichToUse(MOVE_UNSET, true, true), "installed: ask once per run");
	check(!shouldAskWhichToUse(MOVE_UNSET, false, false), "not installed: nothing to ask");
	check(!shouldAskWhichToUse(MOVE_LEGACY, true, false), "stayed: the answer is kept");
	check(!shouldAskWhichToUse(MOVE_MOVING, true, false), "moving: retires instead");
	check(!shouldAskWhichToUse(MOVE_MOVED, true, false), "moved: retires instead");

	//at start
	check(moveStartAction(MOVE_UNSET, true) == MOVE_START_RUN, "no answer: runs even beside the new EasyKey");
	check(moveStartAction(MOVE_LEGACY, true) == MOVE_START_RUN, "stayed: runs even beside the new EasyKey");
	check(moveStartAction(MOVE_MOVING, false) == MOVE_START_RUN, "moving, not installed yet: runs");
	check(moveStartAction(MOVE_MOVING, true) == MOVE_START_RETIRE, "moving, installed: retires");
	check(moveStartAction(MOVE_MOVED, true) == MOVE_START_RETIRE, "moved, installed: retires");
	check(moveStartAction(MOVE_MOVED, false) == MOVE_START_STAY, "moved, uninstalled again: runs and stays");

	printf("%d/%d passed\n", total - failures, total);
	return failures ? 1 : 0;
}
