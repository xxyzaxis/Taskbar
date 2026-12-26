#pragma once
#include <string>
#include <vector>

namespace app
{
	enum IconGroup { GroupGames, GroupBrowsers, GroupChat, GroupVideos, GroupPhotos, GroupMusic, GroupDocuments, GroupFolders, GroupTools, GroupApps, GroupSystem, GroupCount };

	class Sorter
	{
	public:
		void Refresh();
		int Sort(const std::wstring& key, const std::wstring& name) const;
		static const wchar_t* Name(int group);
		static unsigned Color(int group);

	private:
		std::vector<std::wstring> _browsers;
		std::vector<std::wstring> _games;
	};
}
