#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <algorithm>
#include "../common/Settings.h"
#include "Groups.h"

namespace app
{
	static std::wstring Lower(std::wstring text)
	{
		CharLowerBuffW(text.data(), DWORD(text.size()));
		return text;
	}

	static std::wstring FileOf(const std::wstring& path)
	{
		return path.substr(path.find_last_of(L'\\') + 1);
	}

	static bool HasAny(const std::wstring& text, std::initializer_list<const wchar_t*> words)
	{
		return std::any_of(words.begin(), words.end(), [&](const wchar_t* word) { return text.find(word) != std::wstring::npos; });
	}

	static bool HasWord(const std::wstring& text, std::initializer_list<const wchar_t*> words)
	{
		return std::any_of(words.begin(), words.end(), [&](const std::wstring& word)
		{
			for (size_t place = text.find(word); place != std::wstring::npos; place = text.find(word, place + 1))
			{
				bool isStart = place == 0 || !iswalnum(text[place - 1]);
				bool isEnd = place + word.size() >= text.size() || !iswalpha(text[place + word.size()]);
				if (isStart && isEnd)
					return true;
			}
			return false;
		});
	}

	const wchar_t* Sorter::Name(int group)
	{
		static const wchar_t* names[] = { L"Games", L"Browsers", L"Chat", L"Videos", L"Photos and design", L"Music", L"Documents", L"Folders", L"Tools", L"Apps", L"System" };
		return names[group];
	}

	unsigned Sorter::Color(int group)
	{
		static const unsigned colors[] = { 0xFF5C7A, 0x4CC2FF, 0x9B8CFF, 0xFF8A3D, 0xFFD23F, 0x5FE08A, 0xE8EDF5, 0xF5B94A, 0x35D0C0, 0x8FA8C8, 0x9AA0A8 };
		return colors[group];
	}

	void Sorter::Refresh()
	{
		_browsers.clear();
		_games.clear();
		for (HKEY hive : { HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER })
		{
			HKEY root = nullptr;
			if (RegOpenKeyExW(hive, L"Software\\Clients\\StartMenuInternet", 0, KEY_READ | KEY_WOW64_64KEY, &root) != ERROR_SUCCESS)
				continue;
			wchar_t name[256]{};
			for (DWORD index = 0; RegEnumKeyW(root, index, name, 256) == ERROR_SUCCESS; index++)
			{
				wchar_t command[1024]{};
				DWORD size = sizeof(command);
				if (RegGetValueW(root, (std::wstring(name) + L"\\shell\\open\\command").c_str(), nullptr, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ, nullptr, command, &size) != ERROR_SUCCESS)
					continue;
				PathRemoveArgsW(command);
				PathUnquoteSpacesW(command);
				_browsers.push_back(Lower(command));
			}
			RegCloseKey(root);
		}

		HKEY root = nullptr;
		if (RegOpenKeyExW(HKEY_CURRENT_USER, L"System\\GameConfigStore\\Children", 0, KEY_READ, &root) == ERROR_SUCCESS)
		{
			wchar_t name[256]{};
			for (DWORD index = 0; index < 2000 && RegEnumKeyW(root, index, name, 256) == ERROR_SUCCESS; index++)
			{
				wchar_t path[1024]{};
				DWORD size = sizeof(path);
				if (RegGetValueW(root, name, L"MatchedExeFullPath", RRF_RT_REG_SZ, nullptr, path, &size) == ERROR_SUCCESS)
					_games.push_back(Lower(path));
			}
			RegCloseKey(root);
		}
	}

	int Sorter::Sort(const std::wstring& key, const std::wstring& name) const
	{
		if (key.starts_with(L"::"))
			return GroupSystem;

		std::wstring path = key;
		std::wstring arguments;
		std::wstring extension = Lower(PathFindExtensionW(key.c_str()));
		if (extension == L".lnk")
		{
			IShellLinkW* link = nullptr;
			IPersistFile* file = nullptr;
			if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link))))
			{
				if (SUCCEEDED(link->QueryInterface(IID_PPV_ARGS(&file))) && SUCCEEDED(file->Load(key.c_str(), STGM_READ)))
				{
					wchar_t raw[1024]{};
					wchar_t full[1024]{};
					link->GetPath(raw, 1024, nullptr, SLGP_RAWPATH);
					ExpandEnvironmentStringsW(raw, full, 1024);
					path = full;
					wchar_t text[1024]{};
					if (SUCCEEDED(link->GetArguments(text, 1024)))
						arguments = Lower(text);
				}
				if (file)
					file->Release();
				link->Release();
			}
			extension = Lower(PathFindExtensionW(path.c_str()));
		}

		std::wstring title = Lower(name);
		std::wstring place = Lower(path);
		if (extension == L".url")
		{
			wchar_t address[1024]{};
			GetPrivateProfileStringW(L"InternetShortcut", L"URL", L"", address, 1024, path.c_str());
			std::wstring link = Lower(address);
			if (HasAny(link, { L"steam://", L"com.epicgames.launcher://", L"uplay://", L"origin://", L"origin2://", L"battlenet://", L"goggalaxy://", L"roblox", L"riotclient" }))
				return GroupGames;
			return GroupBrowsers;
		}

		bool isLocal = place.size() > 2 && place[1] == L':' && GetDriveTypeW(place.substr(0, 3).c_str()) == DRIVE_FIXED;
		DWORD attributes = isLocal ? GetFileAttributesW(path.c_str()) : INVALID_FILE_ATTRIBUTES;
		if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY))
			return GroupFolders;
		if (place.starts_with(L"\\\\") && extension.empty())
			return GroupFolders;

		bool isApp = extension.empty() || extension == L".exe" || extension == L".appref-ms" || extension == L".bat" || extension == L".cmd" || extension == L".msc" || extension == L".cpl" || extension == L".lnk";
		if (!isApp)
		{
			PERCEIVED perceived = PERCEIVED_TYPE_UNKNOWN;
			PERCEIVEDFLAG flag = PERCEIVEDFLAG_UNDEFINED;
			AssocGetPerceivedType(extension.c_str(), &perceived, &flag, nullptr);
			if (perceived == PERCEIVED_TYPE_VIDEO || HasAny(extension, { L".mkv", L".webm", L".mov", L".prproj", L".drp" }))
				return GroupVideos;
			if (perceived == PERCEIVED_TYPE_IMAGE || HasAny(extension, { L".psd", L".xcf", L".svg", L".webp", L".heic", L".kra", L".blend", L".fig" }))
				return GroupPhotos;
			if (perceived == PERCEIVED_TYPE_AUDIO || HasAny(extension, { L".flac", L".ogg", L".flp", L".als" }))
				return GroupMusic;
			if (HasAny(extension, { L".rbxl", L".rbxlx" }))
				return GroupGames;
			return GroupDocuments;
		}

		std::wstring file = Lower(FileOf(path));
		std::wstring clue = title + L" " + file + L" " + arguments;
		if (std::find(_browsers.begin(), _browsers.end(), place) != _browsers.end())
			return GroupBrowsers;
		if (std::find(_games.begin(), _games.end(), place) != _games.end())
			return GroupGames;
		if (HasAny(place, { L"\\steamapps\\", L"\\epic games\\", L"\\riot games\\", L"\\xboxgames\\", L"\\gog games\\", L"\\ea games\\", L"\\origin games\\", L"\\ubisoft game launcher\\", L"\\battle.net\\", L"\\rockstar games\\", L"\\roblox\\", L"\\games\\", L"\\.minecraft", L"\\bloxstrap\\", L"\\steam\\" }))
			return GroupGames;
		if (HasWord(clue, { L"steam", L"epic games", L"epicgameslauncher", L"battle.net", L"riot client", L"riotclientservices", L"valorant", L"league of legends", L"roblox", L"robloxplayerbeta", L"robloxstudiobeta", L"minecraft", L"fortnite", L"gog galaxy", L"galaxyclient", L"ea app", L"eadesktop", L"ubisoft connect", L"playnite", L"xbox", L"genshin impact", L"counter-strike", L"grand theft auto", L"rockstar", L"prism launcher", L"curseforge", L"modrinth", L"retroarch" }))
			return GroupGames;
		if (HasWord(clue, { L"chrome", L"firefox", L"edge", L"msedge", L"brave", L"opera", L"vivaldi", L"tor browser", L"arc", L"waterfox", L"librewolf", L"zen browser", L"duckduckgo", L"chrome_proxy" }))
			return GroupBrowsers;
		if (HasWord(clue, { L"discord", L"slack", L"teams", L"whatsapp", L"telegram", L"signal", L"skype", L"zoom", L"messenger", L"teamspeak", L"ts3client", L"outlook", L"thunderbird", L"mail" }))
			return GroupChat;
		if (HasWord(clue, { L"spotify", L"itunes", L"apple music", L"tidal", L"deezer", L"foobar2000", L"winamp", L"musicbee", L"fl studio", L"fl64", L"ableton", L"audacity", L"voicemeeter", L"sound recorder" }))
			return GroupMusic;
		if (HasWord(clue, { L"vlc", L"obs", L"obs studio", L"obs64", L"premiere", L"davinci", L"resolve", L"capcut", L"after effects", L"afterfx", L"handbrake", L"mpc-hc64", L"mpv", L"netflix", L"plex", L"kodi", L"streamlabs", L"medal", L"clipchamp", L"media player", L"wmplayer", L"kdenlive", L"shotcut", L"vegas" }))
			return GroupVideos;
		if (HasWord(clue, { L"photoshop", L"illustrator", L"lightroom", L"gimp", L"krita", L"paint", L"mspaint", L"paint.net", L"figma", L"canva", L"blender", L"photos", L"affinity", L"inkscape", L"sharex", L"lightshot", L"snipping", L"aseprite", L"indesign" }))
			return GroupPhotos;
		if (HasWord(clue, { L"word", L"winword", L"excel", L"powerpoint", L"powerpnt", L"onenote", L"notion", L"obsidian", L"acrobat", L"acrord32", L"reader", L"libreoffice", L"soffice", L"notepad", L"wordpad", L"sumatrapdf", L"docs", L"sheets" }))
			return GroupDocuments;
		if (HasWord(clue, { L"visual studio", L"visual studio code", L"code", L"devenv", L"cursor", L"rider", L"rider64", L"pycharm", L"pycharm64", L"intellij", L"idea64", L"webstorm", L"android studio", L"github", L"git", L"docker", L"terminal", L"powershell", L"cmd", L"command prompt", L"postman", L"sublime text", L"unity", L"unity hub", L"unreal", L"godot", L"filezilla", L"putty", L"virtualbox", L"vmware", L"claude" }))
			return GroupTools;
		if (HasAny(place, { L"\\windows\\", L"%windir%", L"%systemroot%" }))
			return GroupSystem;
		return GroupApps;
	}
}
