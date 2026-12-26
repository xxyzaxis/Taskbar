#pragma once
#include <string>

namespace app
{
	int RunDesktop(const std::wstring& folder, unsigned long owner);
	bool ReadDesktopIcons(int& isShown);
	void ShowDesktopIcons(int isShown);
	int RestoreDesktop(const std::wstring& folder);
}
