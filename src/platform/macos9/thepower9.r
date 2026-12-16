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
		"Quit", noIcon, "Q", noMark, plain
	}
};

resource 'ALRT' (138) {
	{0, 0, 128, 380}, 138,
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
		{94, 294, 114, 366}, Button { enabled, "OK" };
		{14, 20, 86, 366}, StaticText { disabled,
			"The Power 9 — The Powder Toy v83.0 for PowerPC Mac OS 9.\r\r"
			"Controls: Click = draw, Cmd+Click = erase/secondary, "
			"Option+Click = eyedropper, [ ] = brush size, Space = pause." }
	}
};

resource 'ALRT' (139) {
	{0, 0, 112, 360}, 139,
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
		{78, 274, 98, 346}, Button { enabled, "Quit" };
		{14, 20, 68, 346}, StaticText { disabled,
			"The Power 9 ran out of memory at startup. "
			"Give it at least 48 MB in Finder Get Info > Memory." }
	}
};
