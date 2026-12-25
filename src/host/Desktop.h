#pragma once
#include <string>

namespace app
{
	int RunDesktop(const std::wstring& folder, unsigned long owner);
	int RestoreDesktop(const std::wstring& folder);
}
