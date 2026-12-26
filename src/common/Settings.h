#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <functional>
#include <algorithm>

namespace app
{
	struct Settings
	{
		int Enabled = 1;
		int Startup = 1;
		int StartupKnown = 0;
		int Dump = 0;
		int UpdateAuto = 1;
		int UpdateCheck = 0;
		int UpdateInstall = 0;

		std::wstring StartColor = L"#000000";
		int StartOpacity = 100;
		int StartBlur = 0;
		int StartHideBorders = 1;
		int StartTheme = 0;
		int OutlineStart = 0;
		int OutlineMenus = 1;
		int OutlineSize = 1;
		int OutlineStrength = 22;
		std::wstring OutlineColor;
		std::wstring Accent;

		int TaskbarTransparent = 1;
		int TaskbarOpacity = 0;
		int TaskbarBlur = 0;
		int TaskbarHideBorder = 1;
		int TaskbarIndicators = 1;
		int TaskbarSearch = -1;
		int TaskbarTaskView = -1;
		int TaskbarAlign = -1;
		int TaskbarAutoHide = -1;
		int MediaWidget = 0;
		int MediaPlace = 0;
		int MediaWidth = 260;
		int MediaArt = 1;
		int MediaButtons = 1;
		int MediaHidePaused = 0;
		int ScrollEmpty = 0;
		int ScrollTray = 0;
		int ScrollIcons = 0;
		int VolumeStep = 2;
		int DoubleClick = 0;
		int MiddleClick = 0;
		int DockEffect = 0;
		int DockSize = 35;
		int DockReach = 2;
		int IconSize = 0;
		int TrayChevron = 1;
		int TrayBell = 1;
		int NativeSeconds = -1;
		int NativeEndTask = -1;
		int NativeCombine = -1;
		int NativeBadges = -1;
		int NativeFlashing = -1;
		int NativeCorner = -1;
		int NativeTransparency = -1;
		int NativeApps = -1;
		int NativeMonitors = -1;
		int NativeMonitorApps = -1;
		int WindowMotion = -1;
		int EffectMotion = -1;
		int WallpaperFit = -1;
		int DesktopIcons = -1;
		int ReducedMotion = 0;
		int LayoutEdit = 0;
		int LayoutSnap = 1;
		int StartHold = 0;
		int StartSpot = 0;
		int SearchHold = 0;
		int SearchSpot = 0;
		int TaskViewHold = 0;
		int TaskViewSpot = 0;
		int WidgetsHold = 0;
		int WidgetsSpot = 0;
		int AppsHold = 0;
		int AppsSpot = 0;
		int ClockHold = 0;
		int ClockSpot = 0;
		int TrayHold = 0;
		int TraySpot = 0;
		int MediaHold = 0;
		int MediaSpot = 0;
		int MonitorHold = 0;
		int MonitorSpot = 0;
		int ClockJoin = 0;
		int ClockTurn = 0;
		int MediaJoin = 0;
		int MediaTurn = 0;
		int MonitorJoin = 0;
		int MonitorTurn = 0;
		int IconGap = 0;
		int IslandStyle = 0;
		std::wstring IslandColor = L"#000000";
		int IslandOpacity = 70;
		int IslandRadius = 10;
		int IslandInset = 3;
		int IslandOutline = 0;
		int IdleFade = 0;
		int IdleOpacity = 25;
		int MonitorWidget = 0;
		int MonitorCpu = 1;
		int MonitorMemory = 1;
		int MonitorPace = 2;
		int DesktopStyle = 0;
		int DesktopSpeed = 100;
		int DesktopSize = 100;
		int DesktopIcon = 100;
		int DesktopTilt = 22;
		int DesktopSide = 0;
		int DesktopReverse = 0;
		int DesktopNames = 1;
		int DesktopBody = 1;
		int DesktopDelay = 2;
		int DesktopRate = 60;
		int DesktopRun = 0;
		int DesktopGroup = 1;
		int DesktopLegend = 1;
		int DesktopGather = 0;
		std::wstring DesktopColor = L"#4C8DFF";
		int TaskbarShift = 0;
		int TaskbarEdgeLeft = 0;
		int TaskbarEdgeRight = 0;

		std::wstring ClockFont = L"Bahnschrift SemiCondensed";
		int ClockWeight = 400;
		int ClockTimeSize = 0;
		int ClockDateSize = 11;
		int ClockSpacing = 15;
		int ClockLineGap = 0;
		int ClockPosition = 0;
		int ClockBell = 0;
		int ClockAnchor = 0;
		int ClockSide = 0;
		int ClockAlign = 0;
		int ClockOffsetX = 0;
		int ClockOffsetY = 0;
		int ClockShowDate = 1;
		int ClockShowTime = 1;
		std::wstring ClockDateFormat = L"d MMMM yyyy";

		int Motion = 1;
		int MotionSpeed = 100;
		int MotionIntensity = 100;
		int MotionStart = 1;
		int OpenStyle = 2;
		int OpenTime = 160;
		int OpenDistance = 16;
		int OpenFade = 1;
		int OpenEasing = 0;
		int OpenPlace = 0;
		int HoverSize = 6;
		int MotionHover = 1;
		int MotionPress = 1;
		int MotionSections = 1;
		int MotionMenus = 1;
		int MotionTaskbar = 1;
		int MotionSearch = 1;

		bool operator==(const Settings&) const = default;
	};

	inline double ClockTimePixels(const Settings& settings)
	{
		return settings.ClockTimeSize ? settings.ClockTimeSize : (settings.ClockDateSize ? settings.ClockDateSize : 12) * 1.2;
	}

	inline double ClockDatePixels(const Settings& settings)
	{
		return settings.ClockDateSize ? settings.ClockDateSize : 12;
	}

	struct IntField
	{
		const char* Key;
		int Settings::* Member;
		int Min;
		int Max;
	};

	struct TextField
	{
		const char* Key;
		std::wstring Settings::* Member;
		bool IsColor;
	};

	struct Block
	{
		const wchar_t* Name;
		int Settings::* Hold;
		int Settings::* Spot;
		int Settings::* Join = nullptr;
		int Settings::* Turn = nullptr;
	};

	enum BlockKind { BlockStart, BlockSearch, BlockTaskView, BlockWidgets, BlockApps, BlockClock, BlockTray, BlockMedia, BlockMonitor, BlockCount };

	inline const std::vector<Block>& Blocks()
	{
		static const std::vector<Block> blocks{
			{ L"Start", &Settings::StartHold, &Settings::StartSpot },
			{ L"Search", &Settings::SearchHold, &Settings::SearchSpot },
			{ L"Task view", &Settings::TaskViewHold, &Settings::TaskViewSpot },
			{ L"Widgets", &Settings::WidgetsHold, &Settings::WidgetsSpot },
			{ L"App icons", &Settings::AppsHold, &Settings::AppsSpot },
			{ L"Clock", &Settings::ClockHold, &Settings::ClockSpot, &Settings::ClockJoin, &Settings::ClockTurn },
			{ L"Tray", &Settings::TrayHold, &Settings::TraySpot },
			{ L"Music widget", &Settings::MediaHold, &Settings::MediaSpot, &Settings::MediaJoin, &Settings::MediaTurn },
			{ L"System monitor", &Settings::MonitorHold, &Settings::MonitorSpot, &Settings::MonitorJoin, &Settings::MonitorTurn },
		};
		return blocks;
	}

	inline void ClearPlace(Settings& settings, const Block& block)
	{
		settings.*block.Hold = settings.*block.Spot = 0;
		if (block.Join)
			settings.*block.Join = settings.*block.Turn = 0;
	}

	inline int JoinOf(const Settings& settings, int kind)
	{
		const auto& block = Blocks()[kind];
		return block.Join && settings.*block.Hold ? settings.*block.Join : 0;
	}

	inline std::vector<int> JoinedAt(const Settings& settings, int zone)
	{
		std::vector<int> kinds;
		for (int kind = 0; kind < int(Blocks().size()); kind++)
			if (JoinOf(settings, kind) == zone)
				kinds.push_back(kind);
		std::stable_sort(kinds.begin(), kinds.end(), [&](int a, int b) { return settings.*Blocks()[a].Turn < settings.*Blocks()[b].Turn; });
		return kinds;
	}

	inline double ResolvePlace(const Settings& settings, int kind, double width, double space)
	{
		int anchor = settings.*Blocks()[kind].Hold;
		double place = settings.*Blocks()[kind].Spot;
		double left = anchor == 1 ? place : anchor == 2 ? (space - width) / 2 + place : space - width - place;
		return std::max(0.0, std::min(left, space - width));
	}

	inline const std::vector<IntField>& IntFields()
	{
		static const std::vector<IntField> fields{
			{ "general.enabled", &Settings::Enabled, 0, 1 },
			{ "general.startup", &Settings::Startup, 0, 1 },
			{ "general.startupknown", &Settings::StartupKnown, 0, 1 },
			{ "general.dump", &Settings::Dump, 0, 1000000 },
			{ "update.auto", &Settings::UpdateAuto, 0, 1 },
			{ "update.check", &Settings::UpdateCheck, 0, 1000000 },
			{ "update.install", &Settings::UpdateInstall, 0, 1000000 },
			{ "start.opacity", &Settings::StartOpacity, 0, 100 },
			{ "start.blur", &Settings::StartBlur, 0, 1 },
			{ "start.hideborders", &Settings::StartHideBorders, 0, 1 },
			{ "start.theme", &Settings::StartTheme, 0, 3 },
			{ "outline.start", &Settings::OutlineStart, 0, 1 },
			{ "outline.menus", &Settings::OutlineMenus, 0, 1 },
			{ "outline.size", &Settings::OutlineSize, 1, 3 },
			{ "outline.strength", &Settings::OutlineStrength, 5, 100 },
			{ "taskbar.transparent", &Settings::TaskbarTransparent, 0, 1 },
			{ "taskbar.opacity", &Settings::TaskbarOpacity, 0, 100 },
			{ "taskbar.blur", &Settings::TaskbarBlur, 0, 1 },
			{ "taskbar.hideborder", &Settings::TaskbarHideBorder, 0, 1 },
			{ "taskbar.indicators", &Settings::TaskbarIndicators, 0, 1 },
			{ "taskbar.search", &Settings::TaskbarSearch, -1, 3 },
			{ "taskbar.taskview", &Settings::TaskbarTaskView, -1, 1 },
			{ "taskbar.align", &Settings::TaskbarAlign, -1, 1 },
			{ "taskbar.autohide", &Settings::TaskbarAutoHide, -1, 1 },
			{ "media.enabled", &Settings::MediaWidget, 0, 1 },
			{ "media.place", &Settings::MediaPlace, 0, 2 },
			{ "media.width", &Settings::MediaWidth, 60, 500 },
			{ "media.art", &Settings::MediaArt, 0, 1 },
			{ "media.buttons", &Settings::MediaButtons, 0, 1 },
			{ "media.hidepaused", &Settings::MediaHidePaused, 0, 1 },
			{ "scroll.empty", &Settings::ScrollEmpty, 0, 3 },
			{ "scroll.tray", &Settings::ScrollTray, 0, 3 },
			{ "scroll.icons", &Settings::ScrollIcons, 0, 3 },
			{ "scroll.volumestep", &Settings::VolumeStep, 2, 20 },
			{ "click.double", &Settings::DoubleClick, 0, 14 },
			{ "click.middle", &Settings::MiddleClick, 0, 14 },
			{ "dock.enabled", &Settings::DockEffect, 0, 1 },
			{ "dock.size", &Settings::DockSize, 5, 70 },
			{ "dock.reach", &Settings::DockReach, 1, 5 },
			{ "taskbar.iconsize", &Settings::IconSize, 0, 32 },
			{ "tray.chevron", &Settings::TrayChevron, 0, 1 },
			{ "tray.bell", &Settings::TrayBell, 0, 1 },
			{ "native.seconds", &Settings::NativeSeconds, -1, 1 },
			{ "native.endtask", &Settings::NativeEndTask, -1, 1 },
			{ "native.combine", &Settings::NativeCombine, -1, 2 },
			{ "native.badges", &Settings::NativeBadges, -1, 1 },
			{ "native.flashing", &Settings::NativeFlashing, -1, 1 },
			{ "native.corner", &Settings::NativeCorner, -1, 1 },
			{ "native.transparency", &Settings::NativeTransparency, -1, 1 },
			{ "native.apps", &Settings::NativeApps, -1, 1 },
			{ "native.monitors", &Settings::NativeMonitors, -1, 1 },
			{ "native.monitorapps", &Settings::NativeMonitorApps, -1, 2 },
			{ "native.windows", &Settings::WindowMotion, -1, 1 },
			{ "native.effects", &Settings::EffectMotion, -1, 1 },
			{ "native.wallpaper", &Settings::WallpaperFit, -1, 5 },
			{ "native.icons", &Settings::DesktopIcons, -1, 1 },
			{ "motion.reduced", &Settings::ReducedMotion, 0, 1 },
			{ "layout.edit", &Settings::LayoutEdit, 0, 1000000 },
			{ "layout.snap", &Settings::LayoutSnap, 0, 1 },
			{ "layout.start", &Settings::StartHold, 0, 3 },
			{ "layout.startx", &Settings::StartSpot, -6000, 6000 },
			{ "layout.search", &Settings::SearchHold, 0, 3 },
			{ "layout.searchx", &Settings::SearchSpot, -6000, 6000 },
			{ "layout.taskview", &Settings::TaskViewHold, 0, 3 },
			{ "layout.taskviewx", &Settings::TaskViewSpot, -6000, 6000 },
			{ "layout.widgets", &Settings::WidgetsHold, 0, 3 },
			{ "layout.widgetsx", &Settings::WidgetsSpot, -6000, 6000 },
			{ "layout.apps", &Settings::AppsHold, 0, 3 },
			{ "layout.appsx", &Settings::AppsSpot, -6000, 6000 },
			{ "layout.clock", &Settings::ClockHold, 0, 3 },
			{ "layout.clockx", &Settings::ClockSpot, -6000, 6000 },
			{ "layout.tray", &Settings::TrayHold, 0, 3 },
			{ "layout.trayx", &Settings::TraySpot, -6000, 6000 },
			{ "layout.media", &Settings::MediaHold, 0, 3 },
			{ "layout.mediax", &Settings::MediaSpot, -6000, 6000 },
			{ "layout.monitor", &Settings::MonitorHold, 0, 3 },
			{ "layout.monitorx", &Settings::MonitorSpot, -6000, 6000 },
			{ "layout.clockjoin", &Settings::ClockJoin, 0, 4 },
			{ "layout.clockturn", &Settings::ClockTurn, 0, 9 },
			{ "layout.mediajoin", &Settings::MediaJoin, 0, 4 },
			{ "layout.mediaturn", &Settings::MediaTurn, 0, 9 },
			{ "layout.monitorjoin", &Settings::MonitorJoin, 0, 4 },
			{ "layout.monitorturn", &Settings::MonitorTurn, 0, 9 },
			{ "taskbar.gap", &Settings::IconGap, -8, 40 },
			{ "island.style", &Settings::IslandStyle, 0, 2 },
			{ "island.opacity", &Settings::IslandOpacity, 5, 100 },
			{ "island.radius", &Settings::IslandRadius, 0, 24 },
			{ "island.inset", &Settings::IslandInset, 0, 10 },
			{ "island.outline", &Settings::IslandOutline, 0, 1 },
			{ "idle.fade", &Settings::IdleFade, 0, 1 },
			{ "idle.opacity", &Settings::IdleOpacity, 0, 90 },
			{ "monitor.enabled", &Settings::MonitorWidget, 0, 1 },
			{ "monitor.cpu", &Settings::MonitorCpu, 0, 1 },
			{ "monitor.memory", &Settings::MonitorMemory, 0, 1 },
			{ "monitor.pace", &Settings::MonitorPace, 1, 10 },
			{ "desktop.style", &Settings::DesktopStyle, 0, 8 },
			{ "desktop.speed", &Settings::DesktopSpeed, 10, 300 },
			{ "desktop.size", &Settings::DesktopSize, 40, 150 },
			{ "desktop.icon", &Settings::DesktopIcon, 60, 180 },
			{ "desktop.tilt", &Settings::DesktopTilt, 0, 80 },
			{ "desktop.side", &Settings::DesktopSide, 0, 2 },
			{ "desktop.reverse", &Settings::DesktopReverse, 0, 1 },
			{ "desktop.names", &Settings::DesktopNames, 0, 1 },
			{ "desktop.body", &Settings::DesktopBody, 0, 1 },
			{ "desktop.delay", &Settings::DesktopDelay, 1, 30 },
			{ "desktop.rate", &Settings::DesktopRate, 30, 60 },
			{ "desktop.run", &Settings::DesktopRun, 0, 1 },
			{ "desktop.group", &Settings::DesktopGroup, 0, 1 },
			{ "desktop.legend", &Settings::DesktopLegend, 0, 1 },
			{ "desktop.gather", &Settings::DesktopGather, 0, 1000000 },
			{ "taskbar.shift", &Settings::TaskbarShift, -900, 900 },
			{ "taskbar.edgeleft", &Settings::TaskbarEdgeLeft, 0, 600 },
			{ "taskbar.edgeright", &Settings::TaskbarEdgeRight, 0, 600 },
			{ "clock.anchor", &Settings::ClockAnchor, 0, 2 },
			{ "clock.side", &Settings::ClockSide, 0, 1 },
			{ "clock.weight", &Settings::ClockWeight, 0, 900 },
			{ "clock.timesize", &Settings::ClockTimeSize, 0, 20 },
			{ "clock.datesize", &Settings::ClockDateSize, 0, 16 },
			{ "clock.position", &Settings::ClockPosition, 0, 1 },
			{ "clock.bell", &Settings::ClockBell, 0, 1 },
			{ "clock.align", &Settings::ClockAlign, 0, 2 },
			{ "clock.offsetx", &Settings::ClockOffsetX, -4, 200 },
			{ "clock.offsety", &Settings::ClockOffsetY, -8, 8 },
			{ "clock.spacing", &Settings::ClockSpacing, -50, 200 },
			{ "clock.linegap", &Settings::ClockLineGap, -4, 6 },
			{ "clock.showdate", &Settings::ClockShowDate, 0, 1 },
			{ "clock.showtime", &Settings::ClockShowTime, 0, 1 },
			{ "motion.enabled", &Settings::Motion, 0, 1 },
			{ "motion.speed", &Settings::MotionSpeed, 50, 200 },
			{ "motion.intensity", &Settings::MotionIntensity, 0, 200 },
			{ "motion.start", &Settings::MotionStart, 0, 1 },
			{ "open.style", &Settings::OpenStyle, 0, 8 },
			{ "open.time", &Settings::OpenTime, 40, 800 },
			{ "open.distance", &Settings::OpenDistance, 0, 200 },
			{ "open.fade", &Settings::OpenFade, 0, 1 },
			{ "open.easing", &Settings::OpenEasing, 0, 3 },
			{ "open.place", &Settings::OpenPlace, 0, 1 },
			{ "motion.hoversize", &Settings::HoverSize, 0, 25 },
			{ "motion.hover", &Settings::MotionHover, 0, 1 },
			{ "motion.press", &Settings::MotionPress, 0, 1 },
			{ "motion.sections", &Settings::MotionSections, 0, 1 },
			{ "motion.menus", &Settings::MotionMenus, 0, 1 },
			{ "motion.taskbar", &Settings::MotionTaskbar, 0, 1 },
			{ "motion.search", &Settings::MotionSearch, 0, 1 },
		};
		return fields;
	}

	inline const std::vector<TextField>& TextFields()
	{
		static const std::vector<TextField> fields{
			{ "start.color", &Settings::StartColor, true },
			{ "island.color", &Settings::IslandColor, true },
			{ "desktop.color", &Settings::DesktopColor, true },
			{ "outline.color", &Settings::OutlineColor, true },
			{ "accent.color", &Settings::Accent, true },
			{ "clock.font", &Settings::ClockFont, false },
			{ "clock.dateformat", &Settings::ClockDateFormat, false },
		};
		return fields;
	}

	inline std::wstring Widen(const std::string& text)
	{
		int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0);
		std::wstring wide(length, L'\0');
		MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), wide.data(), length);
		return wide;
	}

	inline std::string Narrow(const std::wstring& text)
	{
		int length = WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0, nullptr, nullptr);
		std::string narrow(length, '\0');
		WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), narrow.data(), length, nullptr, nullptr);
		return narrow;
	}

	inline bool IsColorText(const std::wstring& text)
	{
		if (text.empty())
			return true;

		if (text.size() != 7 || text[0] != L'#')
			return false;

		return text.find_first_not_of(L"0123456789abcdefABCDEF", 1) == std::wstring::npos;
	}

	inline bool IsDarkColor(const std::wstring& text)
	{
		unsigned color = text.size() == 7 ? wcstoul(text.c_str() + 1, nullptr, 16) : 0;
		return .2126 * ((color >> 16) & 255) + .7152 * ((color >> 8) & 255) + .0722 * (color & 255) < 115;
	}

	inline int WindowsMode(const Settings& settings)
	{
		if (settings.StartTheme == 1)
			return -1;
		if (settings.StartTheme > 1)
			return settings.StartTheme == 2;
		return !IsDarkColor(settings.StartColor);
	}

	inline Settings ParseSettings(const std::string& text)
	{
		Settings settings;

		size_t start = text.rfind("\xEF\xBB\xBF", 0) == 0 ? 3 : 0;
		while (start < text.size())
		{
			size_t end = text.find('\n', start);
			if (end == std::string::npos)
				end = text.size();

			std::string line = text.substr(start, end - start);
			start = end + 1;

			while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
				line.pop_back();

			size_t split = line.find('=');
			if (split == std::string::npos)
				continue;

			std::string key = line.substr(0, split);
			std::string value = line.substr(split + 1);

			for (const auto& field : IntFields())
			{
				if (key != field.Key)
					continue;

				char* rest = nullptr;
				long number = strtol(value.c_str(), &rest, 10);
				if (rest != value.c_str() && *rest == '\0')
					settings.*field.Member = int(number < field.Min ? field.Min : number > field.Max ? field.Max : number);
			}

			for (const auto& field : TextFields())
			{
				if (key != field.Key)
					continue;

				std::wstring wide = Widen(value);
				if (wide.size() <= 128 && (!field.IsColor || IsColorText(wide)))
					settings.*field.Member = wide;
			}
		}

		if (settings.StartColor.empty())
			settings.StartColor = L"#000000";

		return settings;
	}

	inline std::string FormatSettings(const Settings& settings)
	{
		std::string text;

		for (const auto& field : IntFields())
			text += std::string(field.Key) + "=" + std::to_string(settings.*field.Member) + "\r\n";

		for (const auto& field : TextFields())
			text += std::string(field.Key) + "=" + Narrow(settings.*field.Member) + "\r\n";

		return text;
	}

	inline bool ReadAll(const std::wstring& path, std::string& text, size_t limit = 262144)
	{
		HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
		if (file == INVALID_HANDLE_VALUE)
			return false;

		char buffer[4096];
		DWORD count = 0;
		text.clear();
		bool isRead = true;
		while ((isRead = ReadFile(file, buffer, sizeof(buffer), &count, nullptr)) && count && text.size() < limit)
			text.append(buffer, count);

		CloseHandle(file);
		return isRead;
	}

	struct UpdateState
	{
		std::string Status = "none";
		std::string Version;
		std::string Current;

		bool operator==(const UpdateState&) const = default;
	};

	inline std::string FindValue(const std::string& text, const std::string& key)
	{
		for (size_t start = 0; start < text.size();)
		{
			size_t end = std::min(text.find('\n', start), text.size());
			std::string line = text.substr(start, end - start);
			start = end + 1;
			while (!line.empty() && line.back() == '\r')
				line.pop_back();
			if (line.size() > key.size() && line.compare(0, key.size(), key) == 0 && line[key.size()] == '=')
				return line.substr(key.size() + 1);
		}
		return {};
	}

	inline UpdateState LoadUpdateState(const std::wstring& path)
	{
		UpdateState state;
		std::string text;
		if (!ReadAll(path, text, 4096))
			return state;

		state.Status = FindValue(text, "status");
		state.Version = FindValue(text, "version").substr(0, 32);
		state.Current = FindValue(text, "current").substr(0, 32);
		return state;
	}

	inline bool WriteAll(const std::wstring& path, const std::string& text)
	{
		std::wstring draft = path + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
		HANDLE file = CreateFileW(draft.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
		if (file == INVALID_HANDLE_VALUE)
			return false;

		DWORD count = 0;
		bool isWritten = WriteFile(file, text.data(), DWORD(text.size()), &count, nullptr) && count == text.size() && FlushFileBuffers(file);
		CloseHandle(file);

		for (int attempt = 0; isWritten && attempt < 10; attempt++)
		{
			if (MoveFileExW(draft.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
				return true;
			Sleep(20);
		}

		DeleteFileW(draft.c_str());
		return false;
	}

	inline bool TryLoadSettings(const std::wstring& path, Settings& settings)
	{
		std::string text;
		for (int attempt = 0; attempt < 5; attempt++)
		{
			if (ReadAll(path, text) && !text.empty())
			{
				settings = ParseSettings(text);
				return true;
			}
			Sleep(20);
		}
		return false;
	}

	inline Settings LoadSettings(const std::wstring& path)
	{
		Settings settings;
		TryLoadSettings(path, settings);
		return settings;
	}

	inline Settings MergeSettings(const Settings& stored, const Settings& baseline, const Settings& edited)
	{
		Settings merged = stored;

		for (const auto& field : IntFields())
			if (edited.*field.Member != baseline.*field.Member)
				merged.*field.Member = edited.*field.Member;

		for (const auto& field : TextFields())
			if (edited.*field.Member != baseline.*field.Member)
				merged.*field.Member = edited.*field.Member;

		return merged;
	}

	inline bool SaveSettings(const std::wstring& path, const Settings& settings)
	{
		return WriteAll(path, FormatSettings(settings));
	}
}
