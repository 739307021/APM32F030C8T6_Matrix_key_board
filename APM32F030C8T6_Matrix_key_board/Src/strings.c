
#include "strings.h"

const char* g_strings[LANG_CNT][STRINGS_CNT] =
{
	{
		"Check",        // STRING_CHECK
		"Set IP",       // STRING_SET_IP
		"Restore",      // STRING_RESTORE
		"Language",     // STRING_LANGUAGE
		"Screen Off",   // STRING_SCREEN_OFF
		"Auto Lock",    // STRING_AUTO_LOCK
		"A&V",          // STRING_AV
		"AUDIO",        // STRING_AUDIO
		"SAVE",         // STRING_SAVE
		"CALL",         // STRING_RECALL
		"ALL",          // STRING_ALL
		"P->P",         // STRING_P2P
		"Video Matrix\r",       // STRING_WELCOM
		"Starting...\rPlease wait", // STRING_WAIT
	},
	{
		"选中",         // STRING_CHECK
		"设置IP",       // STRING_SET_IP
		"重置",         // STRING_RESTORE
		"语言",         // STRING_LANGUAGE
		"Screen Off",   // STRING_SCREEN_OFF
		"自动锁定",     // STRING_AUTO_LOCK
		"音视频",       // STRING_AV
		"音频",         // STRING_AUDIO
		"保存",         // STRING_SAVE
		"调取",         // STRING_RECALL
		"所有",         // STRING_ALL
		"顺序",         // STRING_P2P
		"欢迎使用\r视频矩阵\r", // STRING_WELCOM
		"正在启动...\r请稍候"  // STRING_WAIT
	}
};