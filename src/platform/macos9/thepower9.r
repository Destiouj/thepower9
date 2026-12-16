/* Mac OS 9 resources for The Power 9 (Powder Toy v83.0 PPC port). */
#include "Types.r"
#include "Menus.r"
#include "Dialogs.r"
#include "Processes.r"

resource 'SIZE' (-1) {
	dontSaveScreen,
	acceptSuspendResumeEvents,
	enableOptionSwitch,
	canBackground,
	multiFinderAware,
	backgroundAndForeground,
	dontGetFrontClicks,
	ignoreChildDiedEvents,
	is32BitCompatible,
	isHighLevelEventAware,
	onlyLocalHLEvents,
	notStationeryAware,
	dontUseTextEditServices,
	reserved,
	reserved,
	reserved,
	64 * 1024 * 1024,
	48 * 1024 * 1024
};

resource 'MBAR' (128) {
	{ 128, 129 }
};

resource 'MENU' (128) {
	128, textMenuProc, 0x7FFFFFFD, enabled, apple,
	{
		"About The Power 9...", noIcon, noKey, noMark, plain;
		"-", noIcon, noKey, noMark, plain
	}
};

resource 'MENU' (129) {
	129, textMenuProc, allEnabled, enabled, "File",
	{
		"Check for Updates...", noIcon, noKey, noMark, plain;
		"Versions...", noIcon, noKey, noMark, plain;
		"-", noIcon, noKey, noMark, plain;
		"Quit", noIcon, "Q", noMark, plain
	}
};

/* 130: Aura heap OOM */
resource 'ALRT' (130) {
	{0, 0, 110, 360}, 130,
	{
		OK, visible, sound1;
		OK, visible, sound1;
		OK, visible, sound1;
		OK, visible, sound1
	},
	alertPositionMainScreen
};

resource 'DITL' (130) {
	{
		{78, 278, 98, 346}, Button { enabled, "Quit" };
		{12, 70, 70, 346}, StaticText { disabled,
			"The Power 9 ran out of memory (^0 bytes requested) and has to quit. "
			"Give it at least 48 MB in Finder Get Info > Memory." }
	}
};

/* 132: error alert (updater) */
resource 'ALRT' (132) {
	{0, 0, 108, 380}, 132,
	{
		OK, visible, sound1;
		OK, visible, sound1;
		OK, visible, sound1;
		OK, visible, sound1
	},
	alertPositionMainScreen
};

resource 'DITL' (132) {
	{
		{74, 296, 94, 364}, Button { enabled, "OK" };
		{12, 70, 64, 364}, StaticText { disabled, "^0" }
	}
};

/* 137: info note (updater) */
resource 'ALRT' (137) {
	{0, 0, 120, 390}, 137,
	{
		OK, visible, sound1;
		OK, visible, sound1;
		OK, visible, sound1;
		OK, visible, sound1
	},
	alertPositionMainScreen
};

resource 'DITL' (137) {
	{
		{86, 306, 106, 374}, Button { enabled, "OK" };
		{12, 70, 32, 374}, StaticText { disabled, "^0" };
		{36, 70, 78, 374}, StaticText { disabled, "^1" }
	}
};

/* 138: About The Power 9 */
resource 'ALRT' (138) {
	{0, 0, 134, 390}, 138,
	{
		OK, visible, sound1;
		OK, visible, sound1;
		OK, visible, sound1;
		OK, visible, sound1
	},
	alertPositionMainScreen
};

resource 'DITL' (138) {
	{
		{100, 304, 120, 376}, Button { enabled, "OK" };
		{14, 20, 92, 376}, StaticText { disabled,
			"The Power 9 ^0 — The Powder Toy v83.0 for PowerPC Mac OS 9.\r\r"
			"Controls: Click = draw, Cmd+Click = erase/secondary, "
			"Option+Click = eyedropper, [ ] = brush size, Space = pause." }
	}
};

/* 139: Update Available confirmation (1 = Update, 2 = Later) */
resource 'ALRT' (139) {
	{0, 0, 152, 420}, 139,
	{
		OK, visible, sound1;
		OK, visible, sound1;
		OK, visible, sound1;
		OK, visible, sound1
	},
	alertPositionMainScreen
};

resource 'DITL' (139) {
	{
		{118, 326, 138, 404}, Button { enabled, "Update" };
		{118, 240, 138, 316}, Button { enabled, "Later" };
		{12, 70, 52, 404}, StaticText { disabled, "^0" };
		{56, 70, 110, 404}, StaticText { disabled, "^1" }
	}
};

/* 140: Startup OOM */
resource 'ALRT' (140) {
	{0, 0, 112, 360}, 140,
	{
		OK, visible, sound1;
		OK, visible, sound1;
		OK, visible, sound1;
		OK, visible, sound1
	},
	alertPositionMainScreen
};

resource 'DITL' (140) {
	{
		{78, 274, 98, 346}, Button { enabled, "Quit" };
		{14, 20, 68, 346}, StaticText { disabled,
			"The Power 9 ran out of memory at startup. "
			"Give it at least 48 MB in Finder Get Info > Memory." }
	}
};
