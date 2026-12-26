#include <windows.h>
#include <unknwn.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <shobjidl.h>
#include <commctrl.h>
#include <sddl.h>
#include <aclapi.h>
#include <userenv.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <restartmanager.h>
#include <dwrite.h>
#include <xamlom.h>
#include <vector>
#include <string>
#include <map>
#include "../common/Settings.h"
#include "Version.h"
#include "Update.h"
#include "Desktop.h"

using namespace app;

namespace
{
	const CLSID tap_id = { 0x6f1d3a52, 0x9c1e, 0x4b7b, { 0xa0, 0x5e, 0x2d, 0x4c, 0x77, 0x19, 0xe8, 0x31 } };
	const wchar_t* targets[] = { L"explorer.exe", L"StartMenuExperienceHost.exe", L"SearchHost.exe" };

	template <typename T>
	T* Import(const wchar_t* library, const char* name)
	{
		HMODULE module = LoadLibraryExW(library, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
		return module ? reinterpret_cast<T*>(GetProcAddress(module, name)) : nullptr;
	}

	std::wstring BaseFolder()
	{
		PWSTR path = nullptr;
		SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &path);
		std::wstring folder = std::wstring(path) + L"\\Programs\\TaskbarStart";
		CoTaskMemFree(path);
		return folder;
	}

	std::wstring SettingsPath() { return BaseFolder() + L"\\data\\settings.ini"; }
	std::wstring InstalledPath() { return BaseFolder() + L"\\TaskbarStart.exe"; }

	std::wstring OwnPath()
	{
		wchar_t path[1024]{};
		GetModuleFileNameW(nullptr, path, 1024);
		return path;
	}

	void Log(const std::wstring& text)
	{
		SYSTEMTIME time{};
		GetLocalTime(&time);
		wchar_t stamp[64];
		swprintf(stamp, 64, L"%04d-%02d-%02d %02d:%02d:%02d ", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond);

		std::wstring path = BaseFolder() + L"\\data\\host.log";
		WIN32_FILE_ATTRIBUTE_DATA data{};
		bool isLarge = GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) && data.nFileSizeLow > 65536;
		HANDLE file = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, isLarge ? CREATE_ALWAYS : OPEN_ALWAYS, 0, nullptr);
		if (file == INVALID_HANDLE_VALUE)
			return;

		std::string line = Narrow(stamp + text + L"\r\n");
		DWORD count = 0;
		WriteFile(file, line.data(), DWORD(line.size()), &count, nullptr);
		CloseHandle(file);
	}

	std::string ShellImage()
	{
		HRSRC entry = FindResourceW(nullptr, L"SHELL", RT_RCDATA);
		HGLOBAL block = entry ? LoadResource(nullptr, entry) : nullptr;
		return block ? std::string(static_cast<const char*>(LockResource(block)), SizeofResource(nullptr, entry)) : std::string();
	}

	std::wstring ShellPath()
	{
		static std::wstring path = []
		{
			unsigned long long hash = 1469598103934665603ull;
			for (unsigned char value : ShellImage())
				hash = (hash ^ value) * 1099511628211ull;
			wchar_t name[64];
			swprintf(name, 64, L"\\shell\\style-%016llx.dll", hash);
			return BaseFolder() + name;
		}();
		return path;
	}

	std::wstring PackageAccess(const wchar_t* rights)
	{
		std::wstring entries;
		auto derive = Import<decltype(DeriveAppContainerSidFromAppContainerName)>(L"userenv.dll", "DeriveAppContainerSidFromAppContainerName");
		for (auto name : { L"Microsoft.Windows.StartMenuExperienceHost_cw5n1h2txyewy", L"MicrosoftWindows.Client.CBS_cw5n1h2txyewy" })
		{
			PSID id = nullptr;
			if (!derive || FAILED(derive(name, &id)))
				continue;

			PWSTR text = nullptr;
			if (ConvertSidToStringSidW(id, &text))
			{
				entries += std::wstring(L"(A;OICI;") + rights + L";;;" + text + L")";
				LocalFree(text);
			}
			FreeSid(id);
		}
		return entries;
	}

	bool MakeFolder(const std::wstring& path, const std::wstring& access)
	{
		CreateDirectoryW(path.c_str(), nullptr);
		if (access.empty())
			return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;

		HANDLE token = nullptr;
		BYTE buffer[256]{};
		DWORD size = sizeof(buffer);
		PWSTR user = nullptr;
		if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
			return false;
		GetTokenInformation(token, TokenUser, buffer, size, &size);
		CloseHandle(token);
		if (!ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(buffer)->User.Sid, &user))
			return false;

		std::wstring text = std::wstring(L"D:P(A;OICI;FA;;;") + user + L")(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)" + access;
		LocalFree(user);

		PSECURITY_DESCRIPTOR descriptor = nullptr;
		if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(text.c_str(), SDDL_REVISION_1, &descriptor, nullptr))
			return false;

		BOOL isPresent = FALSE;
		BOOL isDefault = FALSE;
		PACL list = nullptr;
		PACL label = nullptr;
		GetSecurityDescriptorDacl(descriptor, &isPresent, &list, &isDefault);
		SECURITY_INFORMATION kind = DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION;
		if (GetSecurityDescriptorSacl(descriptor, &isPresent, &label, &isDefault) && isPresent)
			kind |= LABEL_SECURITY_INFORMATION;

		DWORD status = SetNamedSecurityInfoW(const_cast<PWSTR>(path.c_str()), SE_FILE_OBJECT, kind, nullptr, nullptr, list, label);
		LocalFree(descriptor);
		return status == ERROR_SUCCESS;
	}

	bool PrepareFiles()
	{
		std::wstring base = BaseFolder();
		SHCreateDirectoryExW(nullptr, base.c_str(), nullptr);

		bool isReady = MakeFolder(base + L"\\shell", PackageAccess(L"FRFX"));
		isReady = MakeFolder(base + L"\\data", PackageAccess(L"FRFWFXSD") + L"S:(ML;OICI;NW;;;LW)") && isReady;

		std::wstring shell = ShellPath();
		std::string image = ShellImage();
		std::string current;
		if (!ReadAll(shell, current, image.size() + 1) || current != image)
			isReady = WriteAll(shell, image) && isReady;
		DeleteFileW((base + L"\\TaskbarStart.old.exe").c_str());

		WIN32_FIND_DATAW found{};
		HANDLE search = FindFirstFileW((base + L"\\shell\\*.dll").c_str(), &found);
		if (search != INVALID_HANDLE_VALUE)
		{
			do
			{
				std::wstring path = base + L"\\shell\\" + found.cFileName;
				if (path != shell)
					DeleteFileW(path.c_str());
			} while (FindNextFileW(search, &found));
			FindClose(search);
		}

		if (GetFileAttributesW(SettingsPath().c_str()) == INVALID_FILE_ATTRIBUTES)
			isReady = SaveSettings(SettingsPath(), Settings{}) && isReady;
		return isReady;
	}

	DWORD ShellProcess()
	{
		DWORD id = 0;
		GetWindowThreadProcessId(FindWindowW(L"Shell_TrayWnd", nullptr), &id);
		return id;
	}

	DWORD FindTarget(int index)
	{
		if (index == 0)
			return ShellProcess();

		DWORD session = 0;
		ProcessIdToSessionId(GetCurrentProcessId(), &session);
		HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
		PROCESSENTRY32W entry{ sizeof(entry) };
		DWORD id = 0;
		for (BOOL isFound = Process32FirstW(snapshot, &entry); isFound && !id; isFound = Process32NextW(snapshot, &entry))
		{
			DWORD owner = 0;
			if (_wcsicmp(entry.szExeFile, targets[index]) == 0 && ProcessIdToSessionId(entry.th32ProcessID, &owner) && owner == session)
				id = entry.th32ProcessID;
		}
		CloseHandle(snapshot);
		return id;
	}

	bool IsLoaded(DWORD id, bool isAnyVersion = false)
	{
		HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, id);
		if (!process)
			return false;

		std::vector<HMODULE> modules(2048);
		DWORD size = 0;
		bool isFound = false;
		std::wstring own = isAnyVersion ? L"\\TaskbarStart\\shell\\style-" : ShellPath();
		if (EnumProcessModulesEx(process, modules.data(), DWORD(modules.size() * sizeof(HMODULE)), &size, LIST_MODULES_ALL))
			for (size_t index = 0; index < std::min<size_t>(modules.size(), size / sizeof(HMODULE)) && !isFound; index++)
			{
				wchar_t path[1024]{};
				GetModuleFileNameExW(process, modules[index], path, 1024);
				isFound = StrStrIW(path, own.c_str()) != nullptr;
			}
		CloseHandle(process);
		return isFound;
	}

	int Inject(DWORD id)
	{
		if (IsLoaded(id))
			return 0;

		HMODULE xaml = LoadLibraryExW(L"Windows.UI.Xaml.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
		auto start = xaml ? reinterpret_cast<decltype(&InitializeXamlDiagnosticsEx)>(GetProcAddress(xaml, "InitializeXamlDiagnosticsEx")) : nullptr;
		if (!start)
			return 2;

		HRESULT status = E_FAIL;
		for (int attempt = 0; attempt < 40; attempt++)
		{
			for (int index = 1; index < 200; index++)
			{
				std::wstring name = L"VisualDiagConnection" + std::to_wstring(index);
				status = start(name.c_str(), id, L"", ShellPath().c_str(), tap_id, nullptr);
				if (status != HRESULT_FROM_WIN32(ERROR_NOT_FOUND))
					break;
			}

			if (SUCCEEDED(status))
				break;
			Sleep(500);
		}

		Log(L"inject " + std::to_wstring(id) + L" status " + std::to_wstring(status) + L" loaded " + std::to_wstring(IsLoaded(id)));
		return SUCCEEDED(status) ? 0 : 3;
	}

	HANDLE Launch(const std::wstring& path, const std::wstring& arguments, bool isShellUser = false, const wchar_t* folder = nullptr)
	{
		std::wstring line = L"\"" + path + L"\" " + arguments;
		STARTUPINFOW startup{ sizeof(startup) };
		PROCESS_INFORMATION process{};
		bool isStarted = false;

		HANDLE token = nullptr;
		TOKEN_ELEVATION elevation{};
		DWORD size = sizeof(elevation);
		if (isShellUser && OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
		{
			GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size);
			CloseHandle(token);
		}

		if (elevation.TokenIsElevated)
		{
			HANDLE owner = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, ShellProcess());
			HANDLE source = nullptr;
			HANDLE primary = nullptr;
			if (owner && OpenProcessToken(owner, TOKEN_DUPLICATE, &source) && DuplicateTokenEx(source, TOKEN_QUERY | TOKEN_ASSIGN_PRIMARY | TOKEN_DUPLICATE | TOKEN_ADJUST_DEFAULT | TOKEN_ADJUST_SESSIONID, nullptr, SecurityImpersonation, TokenPrimary, &primary))
				isStarted = CreateProcessWithTokenW(primary, 0, path.c_str(), line.data(), 0, nullptr, folder, &startup, &process);
			for (HANDLE item : { owner, source, primary })
				if (item)
					CloseHandle(item);
		}

		if (!isStarted && !CreateProcessW(path.c_str(), line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, folder, &startup, &process))
			return nullptr;
		CloseHandle(process.hThread);
		return process.hProcess;
	}

	struct NativeValue
	{
		const char* Key;
		const wchar_t* Path;
		const wchar_t* Name;
		int Settings::* Member;
		const wchar_t* Topic;
	};

	const NativeValue native_values[] = {
		{ "search", L"Software\\Microsoft\\Windows\\CurrentVersion\\Search", L"SearchboxTaskbarMode", &Settings::TaskbarSearch, L"TraySettings" },
		{ "taskview", L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"ShowTaskViewButton", &Settings::TaskbarTaskView, L"TraySettings" },
		{ "align", L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarAl", &Settings::TaskbarAlign, L"TraySettings" },
		{ "mode", L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"SystemUsesLightTheme", &Settings::StartTheme, L"ImmersiveColorSet" },
		{ "seconds", L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"ShowSecondsInSystemClock", &Settings::NativeSeconds, L"TraySettings" },
		{ "combine", L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarGlomLevel", &Settings::NativeCombine, L"TraySettings" },
		{ "badges", L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarBadges", &Settings::NativeBadges, L"TraySettings" },
		{ "flashing", L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarFlashing", &Settings::NativeFlashing, L"TraySettings" },
		{ "corner", L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarSd", &Settings::NativeCorner, L"TraySettings" },
		{ "endtask", L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\TaskbarDeveloperSettings", L"TaskbarEndTask", &Settings::NativeEndTask, L"TraySettings" },
		{ "transparency", L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"EnableTransparency", &Settings::NativeTransparency, L"ImmersiveColorSet" },
		{ "apps", L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", &Settings::NativeApps, L"ImmersiveColorSet" },
		{ "monitors", L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MMTaskbarEnabled", &Settings::NativeMonitors, L"TraySettings" },
		{ "monitorapps", L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MMTaskbarMode", &Settings::NativeMonitorApps, L"TraySettings" },
		{ "windows", nullptr, L"windows", &Settings::WindowMotion, L"" },
		{ "effects", nullptr, L"effects", &Settings::EffectMotion, L"" },
		{ "wallpaper", nullptr, L"wallpaper", &Settings::WallpaperFit, L"" },
		{ "icons", nullptr, L"icons", &Settings::DesktopIcons, L"" },
		{ "autohide", nullptr, nullptr, &Settings::TaskbarAutoHide, L"" },
	};

	void SaveFonts()
	{
		std::map<std::wstring, int> names;
		IDWriteFactory* factory = nullptr;
		IDWriteFontCollection* collection = nullptr;
		auto create = Import<decltype(DWriteCreateFactory)>(L"dwrite.dll", "DWriteCreateFactory");
		if (!create || FAILED(create(DWRITE_FACTORY_TYPE_ISOLATED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&factory))))
			return;
		if (SUCCEEDED(factory->GetSystemFontCollection(&collection, TRUE)))
		{
			for (UINT32 index = 0; index < collection->GetFontFamilyCount(); index++)
			{
				IDWriteFontFamily* family = nullptr;
				IDWriteLocalizedStrings* labels = nullptr;
				if (FAILED(collection->GetFontFamily(index, &family)))
					continue;
				if (SUCCEEDED(family->GetFamilyNames(&labels)))
				{
					UINT32 place = 0;
					BOOL isPresent = FALSE;
					labels->FindLocaleName(L"en-us", &place, &isPresent);
					wchar_t name[128]{};
					if (SUCCEEDED(labels->GetString(isPresent ? place : 0, name, 128)))
						names[name] = 1;
					labels->Release();
				}
				family->Release();
			}
			collection->Release();
		}
		factory->Release();

		if (names.contains(L"Bahnschrift"))
			names[L"Bahnschrift SemiCondensed"] = names[L"Bahnschrift Condensed"] = 1;
		if (names.contains(L"Segoe UI Variable"))
			names[L"Segoe UI Variable Text"] = names[L"Segoe UI Variable Small"] = names[L"Segoe UI Variable Display"] = 1;

		std::wstring text;
		for (const auto& [name, ignored] : names)
			text += name + L"\n";

		std::string current;
		std::string next = Narrow(text);
		std::wstring path = BaseFolder() + L"\\data\\fonts.txt";
		if (!ReadAll(path, current) || current != next)
			WriteAll(path, next);
	}

	IDesktopWallpaper* OpenWallpaper()
	{
		IDesktopWallpaper* wallpaper = nullptr;
		CoCreateInstance(CLSID_DesktopWallpaper, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&wallpaper));
		return wallpaper;
	}

	bool ReadNative(const NativeValue& item, int& value)
	{
		std::string key = item.Key;
		if (key == "windows")
		{
			ANIMATIONINFO info{ sizeof(info) };
			bool isRead = SystemParametersInfoW(SPI_GETANIMATION, sizeof(info), &info, 0);
			value = info.iMinAnimate != 0;
			return isRead;
		}
		if (key == "effects")
		{
			BOOL isOn = TRUE;
			bool isRead = SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &isOn, 0);
			value = isOn != 0;
			return isRead;
		}
		if (key == "wallpaper")
		{
			DESKTOP_WALLPAPER_POSITION fit{};
			auto wallpaper = OpenWallpaper();
			bool isRead = wallpaper && SUCCEEDED(wallpaper->GetPosition(&fit));
			if (wallpaper)
				wallpaper->Release();
			value = int(fit);
			return isRead;
		}
		if (key == "icons")
			return ShellProcess() && ReadDesktopIcons(value);
		if (!item.Path)
		{
			if (!ShellProcess())
				return false;
			APPBARDATA bar{ sizeof(bar) };
			value = int(SHAppBarMessage(ABM_GETSTATE, &bar)) & ABS_AUTOHIDE;
			return true;
		}

		DWORD number = 0;
		DWORD size = sizeof(number);
		LSTATUS status = RegGetValueW(HKEY_CURRENT_USER, item.Path, item.Name, RRF_RT_REG_DWORD, nullptr, &number, &size);
		value = status == ERROR_SUCCESS ? int(number) : -1;
		return status == ERROR_SUCCESS || status == ERROR_FILE_NOT_FOUND || status == ERROR_PATH_NOT_FOUND;
	}

	void WriteNative(const NativeValue& item, int value)
	{
		DWORD number = DWORD(value);
		std::string key = item.Key;
		if (key == "windows")
		{
			ANIMATIONINFO info{ sizeof(info), value };
			SystemParametersInfoW(SPI_SETANIMATION, sizeof(info), &info, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
			return;
		}
		if (key == "effects")
		{
			SystemParametersInfoW(SPI_SETCLIENTAREAANIMATION, 0, reinterpret_cast<void*>(INT_PTR(value)), SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
			return;
		}
		if (key == "wallpaper")
		{
			if (auto wallpaper = OpenWallpaper())
			{
				wallpaper->SetPosition(DESKTOP_WALLPAPER_POSITION(value));
				wallpaper->Release();
			}
			return;
		}
		if (key == "icons")
			return ShowDesktopIcons(value);
		if (!item.Path)
		{
			APPBARDATA bar{ sizeof(bar) };
			bar.lParam = LPARAM((SHAppBarMessage(ABM_GETSTATE, &bar) & ~UINT_PTR(ABS_AUTOHIDE)) | number);
			SHAppBarMessage(ABM_SETSTATE, &bar);
		}
		else if (value < 0)
			RegDeleteKeyValueW(HKEY_CURRENT_USER, item.Path, item.Name);
		else
			RegSetKeyValueW(HKEY_CURRENT_USER, item.Path, item.Name, REG_DWORD, &number, sizeof(number));
	}

	bool ApplyNative(const Settings& settings)
	{
		struct Saved
		{
			int Original;
			int Applied;
			bool operator==(const Saved&) const = default;
		};

		std::wstring path = BaseFolder() + L"\\native.ini";
		std::map<std::string, Saved> saved;
		std::string text;
		if (!ReadAll(path, text) && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES)
			return false;

		for (size_t start = 0; start < text.size();)
		{
			size_t end = std::min(text.find('\n', start), text.size());
			std::string line = text.substr(start, end - start);
			size_t split = line.find('=');
			size_t comma = line.find(',');
			if (split != std::string::npos && comma != std::string::npos && comma > split)
				saved[line.substr(0, split)] = { atoi(line.c_str() + split + 1), atoi(line.c_str() + comma + 1) };
			start = end + 1;
		}

		auto store = [&]
		{
			std::string output = "#\n";
			for (const auto& [key, value] : saved)
				output += key + "=" + std::to_string(value.Original) + "," + std::to_string(value.Applied) + "\n";
			return WriteAll(path, output);
		};

		struct Change
		{
			const NativeValue* Item;
			int Value;
			bool IsRestore;
		};

		std::vector<Change> changes;
		auto before = saved;
		for (const auto& item : native_values)
		{
			int wanted = !settings.Enabled ? -1 : item.Member == &Settings::StartTheme ? WindowsMode(settings) : settings.*item.Member;
			if (settings.Enabled && settings.ReducedMotion && (item.Member == &Settings::WindowMotion || item.Member == &Settings::EffectMotion))
				wanted = 0;
			if (wanted < 0 && !saved.contains(item.Key))
				continue;
			int current = 0;
			if (!ReadNative(item, current))
				continue;

			auto found = saved.find(item.Key);
			if (wanted >= 0)
			{
				bool isOwn = found != saved.end() && (current == found->second.Applied || current == found->second.Original);
				saved[item.Key] = { isOwn ? found->second.Original : current, wanted };
				if (current != wanted)
					changes.push_back({ &item, wanted, false });
			}
			else if (found != saved.end())
			{
				if (current == found->second.Applied && current != found->second.Original)
					changes.push_back({ &item, found->second.Original, true });
				else
					saved.erase(found);
			}
		}

		if (saved != before && !store())
		{
			Log(L"original settings could not be saved, nothing changed");
			return false;
		}

		std::map<std::wstring, bool> topics;
		bool isErased = false;
		for (const auto& change : changes)
		{
			WriteNative(*change.Item, change.Value);
			topics[change.Item->Topic] = true;

			int current = 0;
			if (change.IsRestore && ReadNative(*change.Item, current) && current == change.Value)
			{
				saved.erase(change.Item->Key);
				isErased = true;
			}
		}
		if (isErased)
			store();

		for (const auto& [topic, isChanged] : topics)
			if (!topic.empty())
				SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, reinterpret_cast<LPARAM>(topic.c_str()), SMTO_ABORTIFHUNG, 200, nullptr);

		return topics.contains(L"ImmersiveColorSet");
	}

	void ApplyStartup(const Settings& settings)
	{
		std::wstring line = L"\"" + InstalledPath() + L"\" --background";
		const wchar_t* path = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
		if (settings.Startup)
			RegSetKeyValueW(HKEY_CURRENT_USER, path, L"TaskbarStart", REG_SZ, line.c_str(), DWORD((line.size() + 1) * sizeof(wchar_t)));
		else
			RegDeleteKeyValueW(HKEY_CURRENT_USER, path, L"TaskbarStart");
	}

	void PublishUpdate(const std::string& status, const std::string& version)
	{
		WriteAll(BaseFolder() + L"\\data\\update.ini", "status=" + status + "\nversion=" + version + "\ncurrent=" + Narrow(APP_VERSION) + "\n");
	}

	struct Background
	{
		struct Target
		{
			DWORD Id = 0;
			HANDLE Process = nullptr;
			HANDLE Injector = nullptr;
			ULONGLONG InjectedAt = 0;
			int Attempts = 0;
		};

		Target Items[3];
		Settings Values;
		HWND Window = nullptr;
		std::vector<ULONGLONG> Crashes;
		int Searches = 0;
		bool IsRenewalPending = false;
		HANDLE Worker = nullptr;
		bool IsInstalling = false;
		bool IsInstallWaiting = false;
		std::string Available;
		HANDLE Scene = nullptr;
		std::vector<ULONGLONG> SceneExits;

		void RunScene()
		{
			if (Scene)
				return;
			if (!Values.Enabled || !Values.DesktopStyle)
			{
				if (GetFileAttributesW((BaseFolder() + L"\\data\\desktop-original.txt").c_str()) != INVALID_FILE_ATTRIBUTES)
					if (HANDLE process = Launch(OwnPath(), L"--desktop-restore"))
						CloseHandle(process);
				return;
			}
			Scene = Launch(OwnPath(), L"--desktop " + std::to_wstring(GetCurrentProcessId()));
		}

		void OnScene()
		{
			DWORD code = 0;
			GetExitCodeProcess(Scene, &code);
			CloseHandle(Scene);
			Scene = nullptr;
			if (code)
				Log(L"desktop scene exited " + std::to_wstring(code));

			ULONGLONG now = GetTickCount64();
			std::erase_if(SceneExits, [&](ULONGLONG time) { return now - time > 120000; });
			if (code && code != 3)
				SceneExits.push_back(now);
			SetTimer(Window, 4, SceneExits.size() < 4 ? 1500 : 60000, nullptr);
		}

		void RunWorker(bool isInstalling)
		{
			if (Worker)
			{
				IsInstallWaiting = IsInstallWaiting || isInstalling;
				return;
			}

			IsInstalling = isInstalling;
			PublishUpdate(isInstalling ? "downloading" : "checking", Available);
			Worker = Launch(OwnPath(), isInstalling ? L"--update" : L"--check");
			if (!Worker)
				PublishUpdate("failed", Available);
		}

		void OnWorker()
		{
			DWORD code = 1;
			GetExitCodeProcess(Worker, &code);
			CloseHandle(Worker);
			Worker = nullptr;

			if (IsInstalling)
				return PublishUpdate(code ? "failed" : "downloading", Available);

			std::string text;
			Available.clear();
			if (code == 0 && ReadAll(BaseFolder() + L"\\manifest.ini", text, 4096))
				Available = FindValue(text, "version");
			bool isNewer = !Available.empty() && CompareVersions(Available, Narrow(APP_VERSION)) > 0;
			PublishUpdate(isNewer ? "available" : code ? "failed" : "latest", isNewer ? Available : "");
			if (std::exchange(IsInstallWaiting, false) && isNewer)
				RunWorker(true);
		}

		void CheckOnTime()
		{
			if (Values.UpdateAuto)
				RunWorker(false);
			SetTimer(Window, 3, 86400000, nullptr);
		}

		void Scan()
		{
			if (!Values.Enabled)
				return;

			for (int index = 0; index < 3; index++)
			{
				auto& item = Items[index];
				if (item.Process && WaitForSingleObject(item.Process, 0) == WAIT_TIMEOUT)
				{
					bool isIdle = !item.Injector || WaitForSingleObject(item.Injector, 0) == WAIT_OBJECT_0;
					if (!isIdle || item.Attempts >= 3 || IsLoaded(item.Id))
						continue;
				}
				else
				{
					if (item.Process && !Account(index))
						return;
					item.Attempts = 0;
					item.Id = FindTarget(index);
					if (!item.Id)
						continue;
					item.Process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, item.Id);
					if (!item.Process)
						continue;
				}

				if (item.Injector)
					CloseHandle(item.Injector);
				item.Attempts++;
				item.InjectedAt = GetTickCount64();
				item.Injector = Launch(OwnPath(), L"--inject " + std::to_wstring(item.Id));
			}
		}

		void Schedule()
		{
			Searches = 30;
			SetTimer(Window, 1, 1000, nullptr);
			Scan();
		}

		bool Account(int index)
		{
			auto& item = Items[index];
			DWORD code = 0;
			GetExitCodeProcess(item.Process, &code);
			ULONGLONG now = GetTickCount64();
			bool isCrash = code >= 0xC0000000 && code < 0xD0000000 && now - item.InjectedAt < 120000;
			Log(std::wstring(targets[index]) + L" exited " + std::to_wstring(code));
			CloseHandle(item.Process);
			item.Process = nullptr;

			if (!isCrash)
				return true;

			Crashes.push_back(now);
			std::erase_if(Crashes, [&](ULONGLONG time) { return now - time > 600000; });
			if (Crashes.size() < 3)
				return true;

			Crashes.clear();
			Log(L"safe mode entered after repeated crashes");
			auto next = Values;
			next.Enabled = 0;
			SaveSettings(SettingsPath(), next);
			Change(next);
			return false;
		}

		void OnExit(int index)
		{
			if (Items[index].Process && Account(index))
				Schedule();
		}

		void RequestRenewal()
		{
			IsRenewalPending = true;
			SetTimer(Window, 2, 700, nullptr);
		}

		void Renew()
		{
			KillTimer(Window, 2);
			if (!IsRenewalPending)
				return;

			DWORD front = 0;
			GetWindowThreadProcessId(GetForegroundWindow(), &front);
			if (Values.Enabled && (front == Items[1].Id || front == Items[2].Id))
				return;

			IsRenewalPending = false;
			for (int index = 1; index < 3; index++)
				if (DWORD id = FindTarget(index); id && IsLoaded(id, true))
					if (HANDLE process = OpenProcess(PROCESS_TERMINATE, FALSE, id))
					{
						TerminateProcess(process, 0);
						CloseHandle(process);
					}
		}

		void OnSettings()
		{
			Settings next;
			if (TryLoadSettings(SettingsPath(), next))
				Change(next);
		}

		void Change(const Settings& next)
		{
			if (next == Values)
				return;

			if (next.UpdateInstall != Values.UpdateInstall)
				RunWorker(true);
			else if (next.UpdateCheck != Values.UpdateCheck)
				RunWorker(false);

			bool isEnabling = next.Enabled && !Values.Enabled;
			bool isDisabling = !next.Enabled && Values.Enabled;
			if (next.DesktopStyle != Values.DesktopStyle || next.DesktopIcons != Values.DesktopIcons)
				SceneExits.clear();
			Values = next;
			RunScene();
			if (ApplyNative(Values) || isDisabling)
				RequestRenewal();
			ApplyStartup(Values);
			if (!isEnabling)
				return;

			for (auto& item : Items)
				item.Attempts = 0;
			Schedule();
		}
	};

	Background background;
	UINT taskbar_created = 0;

	LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM first, LPARAM second)
	{
		if (message == taskbar_created && taskbar_created)
			background.Schedule();
		else if (message == WM_TIMER && first == 2)
			background.Renew();
		else if (message == WM_TIMER && first == 3)
			background.CheckOnTime();
		else if (message == WM_TIMER && first == 4)
		{
			KillTimer(window, 4);
			background.RunScene();
		}
		else if (message == WM_TIMER)
		{
			if (--background.Searches <= 0)
				KillTimer(window, 1);
			background.Scan();
		}
		else if (message == WM_HOTKEY)
		{
			auto settings = LoadSettings(SettingsPath());
			settings.Enabled = !settings.Enabled;
			SaveSettings(SettingsPath(), settings);
		}
		else if (message == WM_FONTCHANGE)
			SaveFonts();
		else if (message == WM_QUERYENDSESSION)
			return TRUE;
		else if (message == WM_CLOSE)
			PostQuitMessage(0);
		else
			return DefWindowProcW(window, message, first, second);
		return 0;
	}

	void CALLBACK OnForeground(HWINEVENTHOOK, DWORD, HWND window, LONG, LONG, DWORD, DWORD)
	{
		DWORD id = 0;
		GetWindowThreadProcessId(window, &id);
		if (background.IsRenewalPending)
			SetTimer(background.Window, 2, 700, nullptr);
		for (auto& item : background.Items)
			if (item.Id == id && item.Process)
				return background.Scan();

		HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id);
		wchar_t path[1024]{};
		DWORD size = 1024;
		if (process)
		{
			QueryFullProcessImageNameW(process, 0, path, &size);
			CloseHandle(process);
		}
		for (auto target : targets)
			if (StrStrIW(path, target))
				return background.Scan();
	}

	int RunBackground()
	{
		HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\TaskbarStart.Background");
		if (!mutex)
			return 0;
		if (GetLastError() == ERROR_ALREADY_EXISTS)
		{
			CloseHandle(mutex);
			return 0;
		}

		PrepareFiles();
		SaveFonts();
		taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");

		WNDCLASSW definition{};
		definition.lpfnWndProc = Procedure;
		definition.hInstance = GetModuleHandleW(nullptr);
		definition.lpszClassName = L"TaskbarStart.Background";
		RegisterClassW(&definition);
		background.Window = CreateWindowExW(WS_EX_TOOLWINDOW, L"TaskbarStart.Background", L"TaskbarStart", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, definition.hInstance, nullptr);
		ChangeWindowMessageFilterEx(background.Window, taskbar_created, MSGFLT_ALLOW, nullptr);
		ChangeWindowMessageFilterEx(background.Window, WM_CLOSE, MSGFLT_ALLOW, nullptr);

		if (!RegisterHotKey(background.Window, 1, MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_NOREPEAT, 'U'))
			Log(L"hotkey unavailable");

		SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, OnForeground, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);

		HANDLE change = FindFirstChangeNotificationW((BaseFolder() + L"\\data").c_str(), FALSE, FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_LAST_WRITE);
		background.Values = LoadSettings(SettingsPath());
		if (!background.Values.StartupKnown)
		{
			background.Values.StartupKnown = 1;
			background.Values.Startup = 1;
			SaveSettings(SettingsPath(), background.Values);
		}
		if (ApplyNative(background.Values))
			background.RequestRenewal();
		ApplyStartup(background.Values);
		background.Schedule();
		SetTimer(background.Window, 4, 2500, nullptr);
		Log(L"background started " APP_VERSION);
		DeleteFileW((BaseFolder() + L"\\update\\Setup.exe").c_str());
		PublishUpdate("none", "");
		SetTimer(background.Window, 3, 30000, nullptr);

		while (true)
		{
			HANDLE handles[6]{ change };
			int indexes[6]{ -1 };
			DWORD count = 1;
			for (int index = 0; index < 3; index++)
				if (background.Items[index].Process)
				{
					handles[count] = background.Items[index].Process;
					indexes[count++] = index;
				}

			if (background.Worker)
			{
				handles[count] = background.Worker;
				indexes[count++] = 3;
			}
			if (background.Scene)
			{
				handles[count] = background.Scene;
				indexes[count++] = 4;
			}

			DWORD signal = MsgWaitForMultipleObjectsEx(count, handles, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
			if (signal == WAIT_OBJECT_0)
			{
				Sleep(15);
				if (!FindNextChangeNotification(change))
					return 0;
				background.OnSettings();
			}
			else if (signal > WAIT_OBJECT_0 && signal < WAIT_OBJECT_0 + count && indexes[signal - WAIT_OBJECT_0] == 3)
				background.OnWorker();
			else if (signal > WAIT_OBJECT_0 && signal < WAIT_OBJECT_0 + count && indexes[signal - WAIT_OBJECT_0] == 4)
				background.OnScene();
			else if (signal > WAIT_OBJECT_0 && signal < WAIT_OBJECT_0 + count)
				background.OnExit(indexes[signal - WAIT_OBJECT_0]);

			MSG message{};
			while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
			{
				if (message.message == WM_QUIT)
				{
					ReleaseMutex(mutex);
					return 0;
				}
				DispatchMessageW(&message);
			}
			SetProcessWorkingSetSize(GetCurrentProcess(), SIZE_T(-1), SIZE_T(-1));
		}
	}

	bool StopBackground()
	{
		for (int attempt = 0; attempt < 100; attempt++)
		{
			HANDLE mutex = OpenMutexW(SYNCHRONIZE | MUTEX_MODIFY_STATE, FALSE, L"Local\\TaskbarStart.Background");
			if (!mutex && GetLastError() == ERROR_FILE_NOT_FOUND)
			{
				HANDLE scene = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\TaskbarStart.Desktop");
				if (!scene)
					return true;
				CloseHandle(scene);
				Sleep(100);
				continue;
			}
			if (HANDLE held = mutex)
			{
				if (WaitForSingleObject(held, 0) != WAIT_TIMEOUT)
					ReleaseMutex(held);
				CloseHandle(held);
			}
			if (HWND window = FindWindowW(L"TaskbarStart.Background", nullptr))
				PostMessageW(window, WM_CLOSE, 0, 0);
			Sleep(100);
		}
		return false;
	}

	void SetEnabled(int isEnabled)
	{
		if (GetFileAttributesW(InstalledPath().c_str()) == INVALID_FILE_ATTRIBUTES)
			return;

		auto settings = LoadSettings(SettingsPath());
		settings.Enabled = isEnabled;
		SaveSettings(SettingsPath(), settings);
	}

	void SetText(HKEY key, const wchar_t* name, const std::wstring& value)
	{
		RegSetValueExW(key, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()), DWORD((value.size() + 1) * sizeof(wchar_t)));
	}

	std::wstring ShortcutPath()
	{
		PWSTR path = nullptr;
		SHGetKnownFolderPath(FOLDERID_Programs, 0, nullptr, &path);
		std::wstring text = std::wstring(path) + L"\\Taskbar and Start settings.lnk";
		CoTaskMemFree(path);
		return text;
	}

	const wchar_t* uninstall_key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\TaskbarStart";

	void RestartShell()
	{
		for (int index = 1; index < 3; index++)
			if (DWORD id = FindTarget(index); id && IsLoaded(id, true))
				if (HANDLE process = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, id))
				{
					TerminateProcess(process, 0);
					WaitForSingleObject(process, 5000);
					CloseHandle(process);
				}

		DWORD id = ShellProcess();
		if (!id || !IsLoaded(id, true))
			return;

		HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE | PROCESS_TERMINATE, FALSE, id);
		if (!process)
			return;

		FILETIME created{}, ignored{};
		GetProcessTimes(process, &created, &ignored, &ignored, &ignored);

		DWORD session = 0;
		WCHAR key[CCH_RM_SESSION_KEY + 1]{};
		RM_UNIQUE_PROCESS target{ id, created };
		auto begin = Import<decltype(RmStartSession)>(L"rstrtmgr.dll", "RmStartSession");
		auto enlist = Import<decltype(RmRegisterResources)>(L"rstrtmgr.dll", "RmRegisterResources");
		auto stop = Import<decltype(RmShutdown)>(L"rstrtmgr.dll", "RmShutdown");
		auto restart = Import<decltype(RmRestart)>(L"rstrtmgr.dll", "RmRestart");
		auto finish = Import<decltype(RmEndSession)>(L"rstrtmgr.dll", "RmEndSession");
		if (begin && enlist && stop && restart && finish && begin(&session, 0, key) == ERROR_SUCCESS)
		{
			bool isStopped = enlist(session, 0, nullptr, 1, &target, 0, nullptr) == ERROR_SUCCESS && stop(session, RmForceShutdown, nullptr) == ERROR_SUCCESS;
			WaitForSingleObject(process, 10000);
			for (int attempt = 0; attempt < 12 && !ShellProcess(); attempt++)
				Sleep(250);
			if (isStopped && !ShellProcess())
				restart(session, 0, nullptr);
			finish(session);
		}
		CloseHandle(process);

		for (int attempt = 0; attempt < 20 && !ShellProcess(); attempt++)
			Sleep(500);
		if (!ShellProcess())
			ShellExecuteW(nullptr, L"open", L"explorer.exe", nullptr, nullptr, SW_SHOWNORMAL);
	}

	void ImportPrevious()
	{
		std::wstring parent = BaseFolder();
		parent = parent.substr(0, parent.find_last_of(L'\\'));
		std::wstring previous = parent + L"\\Umbra";
		std::wstring program = previous + L"\\Umbra.exe";
		if (GetFileAttributesW(program.c_str()) == INVALID_FILE_ATTRIBUTES)
			return;

		Settings settings;
		bool isKept = TryLoadSettings(previous + L"\\data\\settings.ini", settings);
		if (HANDLE process = Launch(program, L"--uninstall --silent"))
		{
			WaitForSingleObject(process, 60000);
			CloseHandle(process);
		}
		for (int attempt = 0; attempt < 100 && GetFileAttributesW(previous.c_str()) != INVALID_FILE_ATTRIBUTES; attempt++)
			Sleep(200);
		for (int attempt = 0; attempt < 50 && !ShellProcess(); attempt++)
			Sleep(200);

		if (isKept && GetFileAttributesW(SettingsPath().c_str()) == INVALID_FILE_ATTRIBUTES && PrepareFiles())
			SaveSettings(SettingsPath(), settings);
	}

	bool Download(const Manifest& manifest, std::wstring& path)
	{
		std::wstring folder = BaseFolder() + L"\\update";
		SHCreateDirectoryExW(nullptr, folder.c_str(), nullptr);
		path = folder + L"\\Setup.exe";

		std::string image;
		if (!Fetch(manifest.Path, image, 32u << 20) || image.size() != manifest.Size || Hash(image) != manifest.Hash || image.compare(0, 2, "MZ") != 0)
		{
			Log(L"update download rejected " + std::to_wstring(image.size()));
			return false;
		}
		return WriteAll(path, image);
	}

	int CheckUpdate()
	{
		std::string text;
		Manifest manifest;
		if (!FetchManifest(text, manifest))
			return 1;

		Manifest known;
		std::string stored;
		if (ReadAll(BaseFolder() + L"\\manifest.ini", stored, 4096) && ParseManifest(stored, known) && CompareVersions(known.Version, manifest.Version) >= 0)
			return 0;
		return WriteAll(BaseFolder() + L"\\manifest.ini", text) ? 0 : 1;
	}

	int RunUpdate(const std::wstring& arguments, bool isWaiting)
	{
		std::string text;
		std::wstring path;
		Manifest manifest;
		FetchManifest(text, manifest);

		Manifest known;
		std::string stored;
		if (ReadAll(BaseFolder() + L"\\manifest.ini", stored, 4096) && ParseManifest(stored, known) && CompareVersions(known.Version, manifest.Version) > 0)
			manifest = known;
		if (manifest.Path.empty() || CompareVersions(manifest.Version, Narrow(APP_VERSION)) <= 0)
			return 1;

		bool isReady = false;
		for (int attempt = 0; attempt < 4 && !isReady; attempt++)
		{
			if (attempt)
				Sleep(2500);
			isReady = Download(manifest, path);
		}
		if (!isReady)
			return 1;

		HANDLE process = Launch(path, arguments);
		if (!process)
			return 1;

		DWORD code = 0;
		if (isWaiting)
		{
			WaitForSingleObject(process, 180000);
			GetExitCodeProcess(process, &code);
		}
		CloseHandle(process);
		return int(code);
	}

	std::string InstalledVersion()
	{
		wchar_t version[64]{};
		DWORD size = sizeof(version);
		if (GetFileAttributesW(InstalledPath().c_str()) == INVALID_FILE_ATTRIBUTES)
			return {};
		RegGetValueW(HKEY_CURRENT_USER, uninstall_key, L"DisplayVersion", RRF_RT_REG_SZ, nullptr, version, &size);
		return version[0] ? Narrow(version) : "0";
	}

	int Install(bool isStartup, bool isStartupChosen)
	{
		ImportPrevious();
		if (!StopBackground())
			return 5;

		bool isStale = false;
		for (int index = 0; index < 3; index++)
			if (DWORD id = FindTarget(index); id && IsLoaded(id, true) && !IsLoaded(id))
				isStale = true;
		if (isStale)
			RestartShell();

		if (!PrepareFiles())
			Log(L"file preparation incomplete");

		if (_wcsicmp(OwnPath().c_str(), InstalledPath().c_str()) != 0)
		{
			std::wstring old = BaseFolder() + L"\\TaskbarStart.old.exe";
			MoveFileExW(InstalledPath().c_str(), old.c_str(), MOVEFILE_REPLACE_EXISTING);
			if (!CopyFileW(OwnPath().c_str(), InstalledPath().c_str(), FALSE))
			{
				MoveFileExW(old.c_str(), InstalledPath().c_str(), MOVEFILE_REPLACE_EXISTING);
				if (HANDLE process = Launch(InstalledPath(), L"--background", true))
					CloseHandle(process);
				return 4;
			}
			DeleteFileW(old.c_str());
		}

		auto settings = LoadSettings(SettingsPath());
		if (isStartupChosen)
		{
			settings.Enabled = 1;
			settings.Startup = isStartup;
			settings.StartupKnown = 1;
		}
		SaveSettings(SettingsPath(), settings);
		ApplyStartup(settings);

		HKEY key = nullptr;
		if (RegCreateKeyExW(HKEY_CURRENT_USER, uninstall_key, 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr) == ERROR_SUCCESS)
		{
			SetText(key, L"DisplayName", L"Taskbar and Start menu");
			SetText(key, L"DisplayVersion", APP_VERSION);
				SetText(key, L"DisplayIcon", InstalledPath());
			SetText(key, L"InstallLocation", BaseFolder());
			SetText(key, L"UninstallString", L"\"" + InstalledPath() + L"\" --uninstall");
			SetText(key, L"QuietUninstallString", L"\"" + InstalledPath() + L"\" --uninstall --silent");
			DWORD one = 1;
			RegSetValueExW(key, L"NoModify", 0, REG_DWORD, reinterpret_cast<BYTE*>(&one), sizeof(one));
			RegSetValueExW(key, L"NoRepair", 0, REG_DWORD, reinterpret_cast<BYTE*>(&one), sizeof(one));
			RegCloseKey(key);
		}

		IShellLinkW* link = nullptr;
		if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link))))
		{
			link->SetPath(InstalledPath().c_str());
			link->SetDescription(L"Turn taskbar and Start customization on or off");
			IPersistFile* file = nullptr;
			if (SUCCEEDED(link->QueryInterface(IID_PPV_ARGS(&file))))
			{
				file->Save(ShortcutPath().c_str(), TRUE);
				file->Release();
			}
			link->Release();
		}

		if (HANDLE process = Launch(InstalledPath(), L"--background", true))
			CloseHandle(process);
		return 0;
	}

	int Uninstall()
	{
		auto settings = LoadSettings(SettingsPath());
		settings.Enabled = 0;
		settings.Startup = 0;
		SaveSettings(SettingsPath(), settings);
		Sleep(1200);
		if (!StopBackground())
			return 5;
		RestoreDesktop(BaseFolder() + L"\\data");
		ApplyNative(settings);
		ApplyStartup(settings);
		RestartShell();

		RegDeleteTreeW(HKEY_CURRENT_USER, uninstall_key);
		DeleteFileW(ShortcutPath().c_str());

		std::wstring parent = BaseFolder();
		parent = parent.substr(0, parent.find_last_of(L'\\'));
		SetCurrentDirectoryW(parent.c_str());

		wchar_t system[MAX_PATH]{};
		GetSystemDirectoryW(system, MAX_PATH);
		std::wstring line = L"/d /c \"for /l %i in (1,1,20) do @(if exist TaskbarStart (rmdir /s /q TaskbarStart & ping -n 2 127.0.0.1 >nul))\"";
		if (HANDLE process = Launch(std::wstring(system) + L"\\cmd.exe", line, false, parent.c_str()))
			CloseHandle(process);
		return 0;
	}

	int Ask(const wchar_t* title, const wchar_t* content, const std::vector<std::pair<int, const wchar_t*>>& choices, const wchar_t* option, BOOL* isChecked)
	{
		std::vector<TASKDIALOG_BUTTON> buttons;
		for (const auto& [id, text] : choices)
			buttons.push_back({ id, text });

		TASKDIALOGCONFIG config{ sizeof(config) };
		config.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_USE_COMMAND_LINKS | TDF_SIZE_TO_CONTENT | (isChecked && *isChecked ? TDF_VERIFICATION_FLAG_CHECKED : 0);
		config.hInstance = GetModuleHandleW(nullptr);
		config.pszWindowTitle = L"Taskbar and Start menu";
		config.pszMainIcon = MAKEINTRESOURCEW(1);
		config.pszMainInstruction = title;
		config.pszContent = content;
		config.cButtons = UINT(buttons.size());
		config.pButtons = buttons.data();
		config.pszVerificationText = option;
		int button = 0;
		TaskDialogIndirect(&config, &button, nullptr, isChecked);
		return button;
	}
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

	int count = 0;
	PWSTR* list = CommandLineToArgvW(GetCommandLineW(), &count);
	std::vector<std::wstring> arguments(list + 1, list + count);
	LocalFree(list);

	auto has = [&](const wchar_t* name) { return std::find(arguments.begin(), arguments.end(), name) != arguments.end(); };

	if (has(L"--inject") && arguments.size() == 2)
		return Inject(wcstoul(arguments[1].c_str(), nullptr, 10));
	if (has(L"--background"))
		return RunBackground();
	if (has(L"--desktop"))
		return RunDesktop(BaseFolder() + L"\\data", arguments.size() == 2 ? wcstoul(arguments[1].c_str(), nullptr, 10) : 0);
	if (has(L"--desktop-restore"))
		return RestoreDesktop(BaseFolder() + L"\\data");
	if (has(L"--off"))
	{
		SetEnabled(0);
		if (HANDLE process = Launch(InstalledPath(), L"--background", true))
			CloseHandle(process);
		return 0;
	}
	if (has(L"--on"))
	{
		SetEnabled(1);
		if (HANDLE process = Launch(InstalledPath(), L"--background", true))
			CloseHandle(process);
		return 0;
	}
	if (has(L"--check"))
		return CheckUpdate();
	if (has(L"--update"))
		return RunUpdate(L"--install --keep", false);
	if (has(L"--install"))
		return Install(!has(L"--no-startup"), !has(L"--keep"));
	if (has(L"--uninstall"))
	{
		if (!has(L"--silent") && Ask(L"Remove taskbar and Start customization?", L"Your original taskbar and Start menu come back. The taskbar restarts briefly.", { { 10, L"Remove" } }, nullptr, nullptr) != 10)
			return 1;
		return Uninstall();
	}

	std::string installed = InstalledVersion();
	if (installed.empty())
	{
		BOOL isStartup = TRUE;
		int choice = Ask(L"Customize the taskbar and Start menu", L"Transparent taskbar, black Start menu, and settings inside Start.\n\nInstall gets the latest version from GitHub. To turn it off at any time, press Ctrl+Alt+Shift+U.", { { 10, L"Install" } }, L"Start with Windows", &isStartup);
		if (choice != 10)
			return 1;

		if (RunUpdate(isStartup ? L"--install --startup" : L"--install --no-startup", true) == 0)
			return 0;

		int status = Install(isStartup, true);
		if (status)
			Ask(L"Installation did not finish", status == 5 ? L"A running copy did not close. Sign out, sign in, and try again." : L"Windows did not allow the files to be copied. Close any open window of this app and try again.", { { 10, L"Close" } }, nullptr, nullptr);
		return status;
	}

	if (HANDLE process = Launch(InstalledPath(), L"--background", true))
		CloseHandle(process);

	std::string text;
	Manifest manifest;
	std::string own = Narrow(APP_VERSION);
	bool isOnline = FetchManifest(text, manifest);
	bool isOnlineNewer = isOnline && CompareVersions(manifest.Version, installed) > 0;
	bool isOwnNewer = CompareVersions(own, installed) > 0 && (!isOnline || CompareVersions(own, manifest.Version) >= 0);
	bool isEnabled = LoadSettings(SettingsPath()).Enabled;

	std::wstring note = L"Version " + Widen(installed) + (isOnlineNewer || isOwnNewer ? L". An update is available. Updating restarts the taskbar and closes open folders." : isOnline ? L". You have the latest version." : L". GitHub could not be reached to look for updates.") + L"\n\nCtrl+Alt+Shift+U switches it on or off.";
	std::wstring update = L"Update to " + Widen(isOwnNewer ? own : manifest.Version);
	std::vector<std::pair<int, const wchar_t*>> choices;
	if (isOnlineNewer || isOwnNewer)
		choices.push_back({ 12, update.c_str() });
	choices.push_back({ 10, isEnabled ? L"Turn off and restore Windows defaults" : L"Turn on" });
	choices.push_back({ 11, L"Uninstall" });

	int choice = Ask(isEnabled ? L"Customization is on" : L"Customization is off", note.c_str(), choices, nullptr, nullptr);
	if (choice == 10)
		SetEnabled(!isEnabled);
	if (choice == 11)
		return Uninstall();
	if (choice == 12)
	{
		int status = isOwnNewer ? Install(false, false) : RunUpdate(L"--install --keep", _wcsicmp(OwnPath().c_str(), InstalledPath().c_str()) != 0);
		if (status)
			Ask(L"The update did not finish", L"Your current version still works. Check your internet connection and try again.", { { 10, L"Close" } }, nullptr, nullptr);
		return status;
	}
	return 0;
}
