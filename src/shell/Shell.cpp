#include "Shell.h"
#include "Panel.h"
#include "Media.h"
#include "Arrange.h"

namespace app
{
	static thread_local Shell* current_shell = nullptr;
	static std::mutex windows_lock;
	static std::vector<HWND> windows;

	static wf::IInspectable Box(double value)
	{
		return winrt::box_value(value);
	}

	static wuxm::SolidColorBrush Solid(wu::Color color)
	{
		return wuxm::SolidColorBrush(color);
	}

	static bool IsSame(const wf::IInspectable& first, const wf::IInspectable& second)
	{
		if (first == second)
			return true;
		if (!first || !second || first == wux::DependencyProperty::UnsetValue())
			return false;

		auto left = first.try_as<wf::IPropertyValue>();
		auto right = second.try_as<wf::IPropertyValue>();
		if (left && right && left.Type() == right.Type())
		{
			if (left.Type() == wf::PropertyType::Double)
				return left.GetDouble() == right.GetDouble();
			if (left.Type() == wf::PropertyType::Int32)
				return left.GetInt32() == right.GetInt32();
			if (left.Type() == wf::PropertyType::String)
				return left.GetString() == right.GetString();
		}

		if (auto a = first.try_as<wux::Thickness>(), b = second.try_as<wux::Thickness>(); a && b)
			return *a == *b;
		if (auto a = first.try_as<wux::Visibility>(), b = second.try_as<wux::Visibility>(); a && b)
			return *a == *b;
		if (auto a = first.try_as<wux::HorizontalAlignment>(), b = second.try_as<wux::HorizontalAlignment>(); a && b)
			return *a == *b;
		return false;
	}

	static wux::DependencyObject FindParent(const wux::DependencyObject& element, std::wstring_view type)
	{
		auto parent = wuxm::VisualTreeHelper::GetParent(element);
		for (int depth = 0; parent && depth < 40; depth++)
		{
			if (winrt::get_class_name(parent) == type)
				return parent;
			parent = wuxm::VisualTreeHelper::GetParent(parent);
		}
		return nullptr;
	}

	static wux::DependencyObject FindTop(const wux::DependencyObject& element)
	{
		wux::DependencyObject top = element;
		while (auto parent = wuxm::VisualTreeHelper::GetParent(top))
			top = parent;
		return top;
	}

	static void Press(std::initializer_list<WORD> keys)
	{
		std::vector<INPUT> inputs;
		auto add = [&](WORD key, DWORD flags)
		{
			INPUT input{};
			input.type = INPUT_KEYBOARD;
			input.ki.wVk = key;
			input.ki.wScan = WORD(MapVirtualKeyW(key, MAPVK_VK_TO_VSC));
			bool isExtended = key == VK_LWIN || key == VK_LEFT || key == VK_RIGHT || (key >= VK_VOLUME_MUTE && key <= VK_MEDIA_PLAY_PAUSE);
			input.ki.dwFlags = flags | (isExtended ? KEYEVENTF_EXTENDEDKEY : 0);
			inputs.push_back(input);
		};

		for (auto key : keys)
			add(key, 0);
		for (auto key = std::rbegin(keys); key != std::rend(keys); ++key)
			add(*key, KEYEVENTF_KEYUP);
		SendInput(UINT(inputs.size()), inputs.data(), sizeof(INPUT));
	}

	static void RunAction(int action)
	{
		switch (action)
		{
		case 1: return Press({ VK_LWIN, 'D' });
		case 2: return Press({ VK_CONTROL, VK_SHIFT, VK_ESCAPE });
		case 3: return Press({ VK_VOLUME_MUTE });
		case 4: return Press({ VK_MEDIA_PLAY_PAUSE });
		case 5: return Press({ VK_MEDIA_NEXT_TRACK });
		case 6: return Press({ VK_MEDIA_PREV_TRACK });
		case 7: return Press({ VK_LWIN, VK_TAB });
		case 8: return Press({ VK_LWIN, VK_SHIFT, 'S' });
		case 9: return Press({ VK_LWIN, 'E' });
		case 10: return Press({ VK_LWIN, 'I' });
		case 11: LockWorkStation(); return;
		case 12: return Press({ VK_LWIN, 'A' });
		case 13: return Press({ VK_LWIN, 'V' });
		case 14: return Press({ VK_LWIN, 'X' });
		}
	}

	std::wstring RootFolder()
	{
		static std::wstring folder = []
		{
			HMODULE module = nullptr;
			GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&RootFolder), &module);

			wchar_t path[1024]{};
			GetModuleFileNameW(module, path, 1024);
			std::wstring text = path;
			text = text.substr(0, text.find_last_of(L'\\'));
			return text.substr(0, text.find_last_of(L'\\'));
		}();
		return folder;
	}

	std::wstring SettingsPath()
	{
		return RootFolder() + L"\\data\\settings.ini";
	}

	Host CurrentHost()
	{
		static Host host = []
		{
			wchar_t path[1024]{};
			GetModuleFileNameW(nullptr, path, 1024);
			std::wstring name = path;
			name = name.substr(name.find_last_of(L'\\') + 1);
			if (_wcsicmp(name.c_str(), L"explorer.exe") == 0)
				return Host::Explorer;
			if (_wcsicmp(name.c_str(), L"StartMenuExperienceHost.exe") == 0)
				return Host::Start;
			if (_wcsicmp(name.c_str(), L"SearchHost.exe") == 0)
				return Host::Search;
			return Host::Other;
		}();
		return host;
	}

	void Log(const std::wstring& text)
	{
		OutputDebugStringW((L"[TaskbarStart] " + text).c_str());

		std::wstring path = RootFolder() + L"\\data\\shell-" + std::to_wstring(int(CurrentHost())) + L".log";
		WIN32_FILE_ATTRIBUTE_DATA data{};
		bool isLarge = GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) && data.nFileSizeLow > 65536;

		HANDLE file = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, isLarge ? CREATE_ALWAYS : OPEN_ALWAYS, 0, nullptr);
		if (file == INVALID_HANDLE_VALUE)
			return;

		SYSTEMTIME time{};
		GetLocalTime(&time);
		wchar_t stamp[64];
		swprintf(stamp, 64, L"%04d-%02d-%02d %02d:%02d:%02d ", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond);

		std::string line = Narrow(stamp + text + L"\r\n");
		DWORD count = 0;
		WriteFile(file, line.data(), DWORD(line.size()), &count, nullptr);
		CloseHandle(file);
	}

	wu::Color ParseColor(const std::wstring& text, uint8_t alpha)
	{
		unsigned value = text.size() == 7 ? wcstoul(text.c_str() + 1, nullptr, 16) : 0;
		return { alpha, uint8_t(value >> 16), uint8_t(value >> 8), uint8_t(value) };
	}

	wu::Color AccentColor(const Settings& settings)
	{
		if (!settings.Accent.empty())
			return ParseColor(settings.Accent, 255);
		return wu::ViewManagement::UISettings().GetColorValue(wu::ViewManagement::UIColorType::Accent);
	}

	Shell* Shell::Current()
	{
		return current_shell;
	}

	Shell* Shell::Ensure()
	{
		if (!current_shell)
			current_shell = new Shell();
		return current_shell;
	}

	void Shell::Broadcast()
	{
		std::lock_guard guard(windows_lock);
		for (HWND window : windows)
			PostMessageW(window, WM_APP + 1, 0, 0);
	}

	Shell::Shell()
	{
		Values = LoadSettings(SettingsPath());
		_baseline = Values;
		Update = LoadUpdateState(RootFolder() + L"\\data\\update.ini");
		_last_dump = Values.Dump;
		_last_edit = Values.LayoutEdit;

		WNDCLASSW definition{};
		definition.lpfnWndProc = _Procedure;
		definition.hInstance = GetModuleHandleW(nullptr);
		definition.lpszClassName = L"TaskbarStart.Shell";
		RegisterClassW(&definition);

		_window = CreateWindowExW(0, L"TaskbarStart.Shell", nullptr, 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, definition.hInstance, nullptr);
		if (!_window)
		{
			Log(L"message window failed " + std::to_wstring(GetLastError()));
			return;
		}

		SetWindowLongPtrW(_window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
		std::lock_guard guard(windows_lock);
		windows.push_back(_window);
	}

	LRESULT CALLBACK Shell::_Procedure(HWND window, UINT message, WPARAM first, LPARAM second)
	{
		auto shell = reinterpret_cast<Shell*>(GetWindowLongPtrW(window, GWLP_USERDATA));
		if (!shell)
			return DefWindowProcW(window, message, first, second);

		try
		{
			if (message == WM_APP + 1)
				shell->Reload();
			else if (message == WM_APP + 2)
			{
				std::vector<InstanceHandle> handles;
				handles.swap(shell->_releases);
				std::sort(handles.begin(), handles.end());
				handles.erase(std::unique(handles.begin(), handles.end()), handles.end());
				for (auto handle : handles)
					static_cast<IDiagnosticsRegistry*>(shell->_registry)->UnregisterInstance(handle);
			}
			else if (message == WM_NCDESTROY)
			{
				std::lock_guard guard(windows_lock);
				std::erase(windows, window);
				SetWindowLongPtrW(window, GWLP_USERDATA, 0);
			}
			else if (message == WM_APP + 5)
			{
				if (shell->_media)
					shell->_media->Refresh();
			}
			else if (message == WM_APP + 6)
				shell->_CenterClocks();
			else if (message == WM_HOTKEY && first == 13)
			{
				if (shell->_arrange)
					shell->_arrange->Stop();
			}
			else if (message == WM_TIMER && first >= 13 && first <= 15)
			{
				if (!shell->_arrange)
					KillTimer(window, first);
				else if (first == 13)
					shell->_arrange->Tick();
				else if (first == 14)
					shell->_arrange->CheckIdle();
				else
					shell->_arrange->Measure();
			}
			else if (message == WM_TIMER && first == 17)
			{
				KillTimer(window, 17);
				shell->_Verify();
			}
			else if (message == WM_TIMER && first == 16)
			{
				if (!shell->Values.Enabled || !shell->IsArranged())
					KillTimer(window, 16);
				else if (!shell->_arrange || !shell->_arrange->IsEditing())
				{
					shell->_CenterClocks();
					shell->_Verify();
				}
			}
			else if (message == WM_TIMER && first == 11)
			{
				if (shell->_media)
					shell->_media->CommitSeek();
			}
			else if (message == WM_TIMER && first == 10)
			{
				if (shell->_media)
					shell->_media->Tick();
			}
			else if (message == WM_APP + 4)
			{
				std::vector<std::function<void()>> actions;
				actions.swap(shell->_deferred);
				for (const auto& action : actions)
					action();
			}
			else if (message == WM_APP + 3)
			{
				auto items = shell->_tracked;
				for (auto& item : items)
					if (item.Kind == Role::PowerButton)
						shell->Apply(item);
			}
			else if (message == WM_TIMER && (first == 5 || first == 6))
			{
				KillTimer(window, first);
				if (first == 6)
					shell->_AttachMedia();
				shell->_CenterClocks();
				shell->_Settle();
				shell->_Verify();
				if (first == 6)
					shell->_WriteReport();
			}
#ifdef TEST_TRAY_INSIDE
			else if (message == WM_TIMER && first == 12)
			{
				KillTimer(window, 12);
				shell->_MoveTrayInside();
			}
#endif
			else if (message == WM_TIMER && first == 8)
			{
				POINT point{};
				GetCursorPos(&point);
				wchar_t name[64]{};
				GetClassNameW(GetAncestor(WindowFromPoint(point), GA_ROOT), name, 64);
				if (shell->Values.DockEffect && !shell->Values.ReducedMotion && (wcscmp(name, L"Shell_TrayWnd") == 0 || wcscmp(name, L"Shell_SecondaryTrayWnd") == 0))
					return 0;

				KillTimer(window, 8);
				for (const auto& item : shell->_tracked)
					if (auto strip = item.Kind == Role::TaskbarStrip ? item.Element.get() : nullptr)
					{
						shell->_is_magnified = true;
						shell->_Magnify(strip, -1);
					}
			}
			else if (message == WM_TIMER && first == 7)
			{
				if (++shell->_attach_attempts > 25 || (shell->_panel && shell->_panel->IsAttached()))
					KillTimer(window, 7);

				auto items = shell->_tracked;
				for (auto& item : items)
					if (item.Kind == Role::PowerButton)
						shell->Apply(item);

				bool isMissing = !shell->_panel || !shell->_panel->IsAttached();
				auto front = wux::Window::Current();
				if (isMissing && shell->_attach_attempts % 5 == 0 && front && front.Content())
				{
					std::function<void(const wux::DependencyObject&)> search = [&](const wux::DependencyObject& node)
					{
						for (int index = 0; index < wuxm::VisualTreeHelper::GetChildrenCount(node); index++)
						{
							auto child = wuxm::VisualTreeHelper::GetChild(node, index);
							if (winrt::get_class_name(child) == L"StartDocked.PowerOptionsView")
								shell->Track(child.as<wux::FrameworkElement>(), Role::PowerButton);
							else
								search(child);
						}
					};
					search(front.Content());
				}
			}
			else if (message == WM_TIMER && first == 2)
			{
				KillTimer(window, 2);
				shell->Refresh();
			}
			else if (message == WM_TIMER && first == 1)
			{
				KillTimer(window, 1);
				shell->_Save();
			}
			else
				return DefWindowProcW(window, message, first, second);
		}
		catch (...)
		{
			Log(L"message failed " + std::to_wstring(winrt::to_hresult()));
		}
		return 0;
	}

	void Shell::Reload()
	{
		auto update = LoadUpdateState(RootFolder() + L"\\data\\update.ini");
		if (CurrentHost() == Host::Start && update != Update)
		{
			Update = update;
			PostMessageW(_window, WM_APP + 3, 0, 0);
			if (_panel)
				_panel->Sync();
		}

		if (_is_save_pending)
			return;

		Settings next;
		if (!TryLoadSettings(SettingsPath(), next))
			return;

		_baseline = next;
		if (next == Values)
			return;

		auto same = next;
		same.Dump = Values.Dump;
		if (same == Values)
		{
			Values = next;
			_last_dump = Values.Dump;
			return _DumpAll();
		}

		bool isDisabling = Values.Enabled && !next.Enabled;
		bool isEditing = next.LayoutEdit != _last_edit;
		_last_edit = next.LayoutEdit;
		Values = next;
		if (isDisabling && CurrentHost() == Host::Explorer)
			SetTimer(_window, 2, 350, nullptr);
		else
			Refresh();
		if (isEditing && _arrange)
			_arrange->Toggle();

		if (_panel)
			_panel->Sync();

		if (Values.Dump == _last_dump)
			return;

		_last_dump = Values.Dump;
		_DumpAll();
	}

	void Shell::Forget(IUnknown* registry, InstanceHandle handle)
	{
		if (!handle || !_window)
			return;

		_registry = registry;
		if (_releases.empty())
			PostMessageW(_window, WM_APP + 2, 0, 0);
		_releases.push_back(handle);
	}

	void Shell::_Save()
	{
		_is_save_pending = false;

		Settings stored;
		if (!TryLoadSettings(SettingsPath(), stored))
			stored = _baseline;

		auto merged = MergeSettings(stored, _baseline, Values);
		if (merged != stored && !SaveSettings(SettingsPath(), merged))
			Log(L"save failed " + std::to_wstring(GetLastError()));

		_baseline = merged;
		if (merged == Values)
			return;

		Values = merged;
		Refresh();
		if (_panel)
			_panel->Sync();
	}

	void Shell::Commit(const Settings& settings)
	{
		Values = settings;
		if (!_is_save_pending)
			SetTimer(_window, 1, 50, nullptr);
		_is_save_pending = true;
		Refresh();
	}

	void Shell::Refresh()
	{
		_Prune();

		if (!Values.Enabled)
		{
			auto active = _overrides;
			for (const auto& [key, entry] : active)
			{
				try
				{
					if (auto target = entry.Target.get())
						Unset(target, entry.Property);
				}
				catch (...)
				{
					Log(L"restore failed " + std::to_wstring(winrt::to_hresult()));
				}
			}

			for (const auto& item : _tracked)
				if (auto element = item.Element.get(); element && _scaled.contains(item.Key))
					if (auto icon = FindIcon(element, item.Kind))
						motion::ScaleTo(icon, 1, 1, 1);
			_scaled.clear();
		}

		auto items = _tracked;
		for (auto& item : items)
		{
			try
			{
				Apply(item);
			}
			catch (...)
			{
				Log(L"apply failed " + std::to_wstring(int(item.Kind)) + L" " + std::to_wstring(winrt::to_hresult()));
			}
		}

		if (CurrentHost() == Host::Explorer)
		{
			if (_arrange)
				_arrange->Apply();
			_nudges.clear();
			_doubts.clear();
			_CenterClocks();
			if (Values.Enabled && IsArranged())
				SetTimer(_window, 16, 1000, nullptr);
		}
	}

	void Shell::_Prune()
	{
		std::erase_if(_tracked, [](const Tracked& item) { return !item.Element.get(); });
		std::erase_if(_overrides, [](const auto& entry) { return !entry.second.Target.get(); });
		std::set<void*> live;
		for (const auto& item : _tracked)
			live.insert(item.Key);
		std::erase_if(_scaled, [&](void* key) { return !live.contains(key); });
		std::erase_if(_sections, [&](void* key) { return !live.contains(key); });
		_prune_mark = std::max<size_t>(256, _tracked.size() * 2);
	}

	void Shell::Set(const wux::DependencyObject& target, const wux::DependencyProperty& property, const wf::IInspectable& value)
	{
		std::pair<void*, void*> key{ winrt::get_abi(target), winrt::get_abi(property) };

		auto found = _overrides.find(key);
		if (found != _overrides.end() && !found->second.Target.get())
		{
			_overrides.erase(found);
			found = _overrides.end();
		}

		if (found == _overrides.end())
		{
			Override entry;
			entry.Target = winrt::make_weak(target);
			entry.Property = property;
			entry.Original = target.ReadLocalValue(property);
			entry.Token = target.RegisterPropertyChangedCallback(property, [this, key](const wux::DependencyObject& sender, const wux::DependencyProperty& changed)
			{
				if (_is_applying || !Values.Enabled)
					return;

				auto active = _overrides.find(key);
				if (active == _overrides.end())
					return;

				_is_applying = true;
				try
				{
					auto local = sender.ReadLocalValue(changed);
					if (!IsSame(local, active->second.Value))
						active->second.Original = local;
					sender.SetValue(changed, active->second.Value);
				}
				catch (...)
				{
				}
				_is_applying = false;
			});
			found = _overrides.emplace(key, entry).first;
		}

		found->second.Value = value;
		bool wasApplying = std::exchange(_is_applying, true);
		try
		{
			target.SetValue(property, value);
		}
		catch (...)
		{
			_is_applying = wasApplying;
			throw;
		}
		_is_applying = wasApplying;
	}

	void Shell::Unset(const wux::DependencyObject& target, const wux::DependencyProperty& property)
	{
		auto found = _overrides.find({ winrt::get_abi(target), winrt::get_abi(property) });
		if (found == _overrides.end())
			return;

		auto entry = found->second;
		_overrides.erase(found);

		if (!entry.Target.get())
			return;

		target.UnregisterPropertyChangedCallback(property, entry.Token);
		if (entry.Original == wux::DependencyProperty::UnsetValue())
			target.ClearValue(property);
		else
			target.SetValue(property, entry.Original);
	}

	bool Shell::IsMotion(int Settings::* toggle) const
	{
		return Values.Enabled && Values.Motion && !Values.ReducedMotion && Values.*toggle && Values.MotionIntensity > 0;
	}

	wuxm::Brush Shell::StartBrush() const
	{
		auto color = ParseColor(Values.StartColor, 255);
		if (Values.StartBlur)
		{
			wuxm::AcrylicBrush brush;
			brush.BackgroundSource(wuxm::AcrylicBackgroundSource::HostBackdrop);
			brush.TintColor(color);
			brush.TintOpacity(Values.StartOpacity / 100.0);
			brush.TintLuminosityOpacity(Values.StartOpacity / 100.0);
			brush.FallbackColor(color);
			return brush;
		}

		color.A = uint8_t(Values.StartOpacity * 255 / 100);
		return Solid(color);
	}

	wuxm::Brush Shell::OutlineBrush() const
	{
		auto color = ParseColor(Values.OutlineColor.empty() ? IsDarkColor(Values.StartColor) ? L"#FFFFFF" : L"#000000" : Values.OutlineColor, uint8_t(Values.OutlineStrength * 255 / 100));
		return Solid(color);
	}

	std::wstring Shell::FormatDate() const
	{
		wchar_t text[128]{};
		if (!GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, nullptr, Values.ClockDateFormat.c_str(), text, 128, nullptr))
			GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_SHORTDATE, nullptr, nullptr, text, 128, nullptr);
		return text;
	}

	void Shell::OnAdded(const wux::FrameworkElement& element, std::wstring_view type, std::wstring_view name)
	{
		auto host = CurrentHost();

		if (host == Host::Explorer && (type.ends_with(L".MenuFlyoutPresenter") || type.ends_with(L".FlyoutPresenter")))
			return;

		if (host == Host::Explorer)
		{
			if (name == L"BackgroundFill" || name == L"BackgroundStroke")
			{
				auto background = FindParent(element, L"Taskbar.TaskbarBackground").try_as<wux::FrameworkElement>();
				if (background && background.Name() != L"HoverFlyoutBackgroundControl")
					Track(element, name == L"BackgroundFill" ? Role::TaskbarFill : Role::TaskbarStroke);
			}
			else if (name == L"BackgroundElement" && (FindParent(element, L"SearchUx.SearchUI.SearchBoxButton") || FindParent(element, L"Taskbar.SearchBoxButton")))
				Track(element, Role::TaskbarField);
			else if (type == L"SearchUx.SearchUI.SearchButtonControl" || type == L"Taskbar.SearchBoxButton")
				Track(element, Role::TaskbarSearch);
			else if (name == L"SearchBoxTextBlock")
				Track(element, Role::FieldText);
			else if (type == L"SystemTray.ChevronIconView")
				Track(element, Role::TrayChevron);
			else if (name == L"Icon" && (FindParent(element, L"Taskbar.TaskListButton") || FindParent(element, L"Taskbar.ExperienceToggleButton")))
				Track(element, Role::TaskbarIcon);
			else if (name == L"TaskbarFrameRepeater")
				Track(element, Role::TaskbarStrip);
			else if (type == L"SystemTray.SystemTrayFrame")
				Track(element, Role::TaskbarTray);
			else if (name == L"RunningIndicator")
				Track(element, Role::TaskbarIndicator);
			else if (name == L"DateInnerTextBlock")
				Track(element, Role::ClockDate);
			else if (name == L"TimeInnerTextBlock")
				Track(element, Role::ClockTime);
			else if (type == L"Taskbar.TaskListButton" || type == L"Taskbar.ExperienceToggleButton")
				Track(element, Role::TaskbarItem);
			return;
		}

		_WatchWindow();

		if (name == L"PlaceholderText")
			return Track(element, Role::FieldText);
		if (name == L"SearchTextBox")
			return Track(element, Role::FieldInput);

		if (host == Host::Start && (name == L"MainMenu" || name == L"RootContent"))
			return Track(element, Role::StartBody);
		if (host == Host::Start && name == L"FrameRoot" && FindParent(element, L"StartMenu.StartBlendedFlexFrame") && !FindParent(element, L"StartMenu.StartInnerFrame"))
			return Track(element, Role::StartPlace);

		if (name == L"QueryFormulationRoot")
			Track(element, Role::SearchBody);
		else if (name == L"AcrylicBorder" || name == L"AppBorder" || name == L"AccentAppBorder")
			Track(element, Role::Surface);
		else if (name == L"TaskbarSearchBackground")
			Track(element, Role::FieldBorder);
		else if (type.ends_with(L".Border") && name.empty())
		{
			auto parent = wuxm::VisualTreeHelper::GetParent(element);
			auto owner = parent ? wuxm::VisualTreeHelper::GetParent(parent) : nullptr;
			auto kind = owner ? winrt::get_class_name(owner) : winrt::hstring();
			auto direct = parent ? winrt::get_class_name(parent) : winrt::hstring();
			if (std::wstring_view(direct).ends_with(L"FlyoutPresenter"))
				Track(element, Role::Menu);
			else if (kind == L"StartMenu.CategoryControl")
				Track(element, Role::Card);
			else if (kind == L"StartMenu.FolderModal" || kind == L"StartMenu.ExpandedFolderList" || direct == L"StartMenu.FolderModal")
				Track(element, Role::Dropdown);
		}
		else if (name == L"PopupBorder" && host == Host::Start)
			Track(element, Role::Dropdown);
		else if (name == L"AcrylicOverlay" || name == L"LayerBorder" || name == L"AccentLayerBorder")
			Track(element, Role::Outline);
		else if (name == L"RootGridDropShadow" || name == L"StartDropShadow" || name == L"RightCompanionDropShadow" || name == L"DropShadow" || name == L"dropshadow")
			Track(element, Role::Shadow);
		else if (name == L"BorderElement" && (FindParent(element, L"StartMenu.SearchBoxToggleButton") || FindParent(element, L"StartDocked.SearchBoxToggleButton")))
			Track(element, Role::FieldBorder);
		else if (type.ends_with(L".Rectangle") && name.empty() && host == Host::Start && FindParent(element, L"StartDocked.LauncherFrame"))
			Track(element, Role::Divider);
		else if (type.ends_with(L".GridViewItem") || type == L"StartDocked.AppListViewItem" || type == L"StartDocked.AllAppsGridListViewItem" || type == L"StartDocked.NavigationPaneButton" || type == L"StartMenu.CategoryControl")
			Track(element, Role::Tile);
		else if (type == L"StartMenu.FolderModal" || type == L"StartMenu.ExpandedFolderList" || type == L"StartDocked.AllAppsPane")
			Track(element, Role::Section);
		else if (type == L"StartDocked.PowerOptionsView")
			Track(element, Role::PowerButton);
	}

	void Shell::Track(const wux::FrameworkElement& element, Role role)
	{
		void* key = winrt::get_abi(element);
		for (auto& item : _tracked)
		{
			if (item.Key != key)
				continue;
			if (item.Element.get())
				return Apply(item);
			item.Kind = Role::None;
			item.Key = nullptr;
		}

		if (_tracked.size() > _prune_mark)
			_Prune();

		Tracked item;
		item.Key = key;
		item.Kind = role;
		item.Element = winrt::make_weak(element);
		_Prepare(item, element);
		_tracked.push_back(item);
		Apply(item);
	}

	void Shell::_Prepare(Tracked& item, const wux::FrameworkElement& element)
	{
		if (item.Kind == Role::ClockTime)
		{
			element.Loaded(Guard([this](const wf::IInspectable& sender, auto&&) { _PlaceClock(sender.as<wux::FrameworkElement>()); }));
			element.RegisterPropertyChangedCallback(wuxc::TextBlock::TextProperty(), Guard([this](auto&&, auto&&)
			{
				auto items = _tracked;
				for (auto& tracked : items)
					if (tracked.Kind == Role::ClockDate)
						Apply(tracked);
			}));
		}

		if (item.Kind == Role::ClockDate || item.Kind == Role::ClockTime || item.Kind == Role::TaskbarItem)
		{
			element.SizeChanged(Guard([this](auto&&, auto&&)
			{
				if (Values.Enabled && IsArranged())
					_Recheck();
			}));
		}

		if (item.Kind == Role::TaskbarStrip)
		{
			element.Loaded(Guard([this](const wf::IInspectable& sender, auto&&) { _Listen(sender.as<wux::FrameworkElement>()); }));
			element.LayoutUpdated(Guard([this](auto&&, auto&&)
			{
				if (!Values.Enabled || !IsArranged())
					return;

#ifdef TEST_TRAY_INSIDE
				if (Values.ClockLineGap == 5)
					return;
#endif
				auto before = _arrangement;
				_CenterClocks();
				if (before != _arrangement)
					_Recheck();
			}));
		}

		if (item.Kind == Role::StartPlace)
		{
			element.SizeChanged(Guard([this](const wf::IInspectable& sender, auto&&)
			{
				if (Values.OpenPlace)
					_PlaceStart(sender.as<wux::FrameworkElement>());
			}));
		}

		if (item.Kind == Role::Menu)
		{
			element.Loaded(Guard([this](const wf::IInspectable& sender, auto&&)
			{
				if (IsMotion(&Settings::MotionMenus))
					motion::Enter(sender.as<wux::UIElement>(), { 0, 6.f * Values.MotionIntensity / 100, 0 }, 1 - .03f * Values.MotionIntensity / 100, 200, 0, Values.MotionSpeed / 100.f);
			}));
		}

		if (item.Kind == Role::TaskbarTray)
			element.Loaded(Guard([this](auto&&, auto&&) { _Recheck(); }));

		if (item.Kind == Role::TaskbarFill)
		{
			element.ActualThemeChanged(Guard([this, key = item.Key](auto&&, auto&&)
			{
				auto items = _tracked;
				for (auto& tracked : items)
					if (tracked.Key == key)
						Apply(tracked);
			}));
		}

		if (item.Kind == Role::PowerButton)
		{
			_attach_attempts = 0;
			SetTimer(_window, 7, 80, nullptr);
		}

		if (item.Kind == Role::PowerButton || item.Kind == Role::FieldText)
		{
			element.Loaded(Guard([this, key = item.Key](auto&&, auto&&)
			{
				auto items = _tracked;
				for (auto& tracked : items)
					if (tracked.Key == key)
						Apply(tracked);
			}));
		}

		if (item.Kind != Role::Tile && item.Kind != Role::TaskbarItem)
			return;

		auto react = [this, kind = item.Kind](int Settings::* toggle, float change, int milliseconds)
		{
			return wux::Input::PointerEventHandler(Guard([=, this](const wf::IInspectable& sender, auto&&)
			{
				auto owner = sender.as<wux::FrameworkElement>();
				void* key = winrt::get_abi(owner);
				bool isAllowed = IsMotion(toggle) && (kind != Role::TaskbarItem || (Values.MotionTaskbar && !(Values.DockEffect && !Values.ReducedMotion)));
				float size = change == 1 ? Values.HoverSize / 100.f : change;
				float amount = isAllowed ? size * Values.MotionIntensity / 100 : 0;
				if (amount == 0 && !_scaled.contains(key))
					return;

				auto icon = FindIcon(owner, kind);
				if (!icon)
					return;

				if (amount == 0)
					_scaled.erase(key);
				else
					_scaled.insert(key);
				motion::ScaleTo(icon, 1 + amount, milliseconds, Values.MotionSpeed / 100.f);
			}));
		};

		auto enter = react(&Settings::MotionHover, 1, 220);
		auto leave = react(&Settings::MotionHover, 0, 260);

		element.AddHandler(wux::UIElement::PointerEnteredEvent(), winrt::box_value(enter), true);
		element.AddHandler(wux::UIElement::PointerExitedEvent(), winrt::box_value(leave), true);
		element.AddHandler(wux::UIElement::PointerCanceledEvent(), winrt::box_value(leave), true);
		if (item.Kind == Role::TaskbarItem)
			return;

		element.AddHandler(wux::UIElement::PointerPressedEvent(), winrt::box_value(react(&Settings::MotionPress, -.06f, 100)), true);
		element.AddHandler(wux::UIElement::PointerReleasedEvent(), winrt::box_value(enter), true);
	}

	wux::UIElement Shell::FindIcon(const wux::FrameworkElement& element, Role role) const
	{
		std::function<wux::UIElement(const wux::DependencyObject&, int)> find = [&](const wux::DependencyObject& node, int depth) -> wux::UIElement
		{
			for (int index = 0; index < wuxm::VisualTreeHelper::GetChildrenCount(node); index++)
			{
				auto child = wuxm::VisualTreeHelper::GetChild(node, index);
				if (auto item = child.try_as<wux::FrameworkElement>())
				{
					auto name = item.Name();
					bool isIcon = role == Role::TaskbarItem ? name == L"IconPanel" || name == L"ExperienceToggleButtonRootPanel" : name == L"LogoContainer" || name == L"UserTileIcon" || child.try_as<wuxc::FontIcon>() || child.try_as<wuxc::Image>();
					if (isIcon)
						return item;
				}
				if (depth < 14)
					if (auto found = find(child, depth + 1))
						return found;
			}
			return nullptr;
		};
		return find(element, 0);
	}

	void Shell::Apply(Tracked& item)
	{
		auto element = item.Element.get();
		if (!element)
			return;

		auto choose = [&](bool isActive, const wux::DependencyProperty& property, auto&& make)
		{
			if (Values.Enabled && isActive)
				Set(element, property, make());
			else
				Unset(element, property);
		};

		switch (item.Kind)
		{
		case Role::TaskbarFill:
			choose(true, wuxs::Shape::FillProperty(), [&]() -> wf::IInspectable
			{
				bool isLight = element.ActualTheme() == wux::ElementTheme::Light;
				uint8_t channel = isLight ? 255 : 0;
				uint8_t alpha = Values.TaskbarTransparent ? 0 : uint8_t(Values.TaskbarOpacity * 255 / 100);
				if (!Values.TaskbarBlur)
					return Solid({ alpha, channel, channel, channel });

				wuxm::AcrylicBrush brush;
				brush.BackgroundSource(wuxm::AcrylicBackgroundSource::HostBackdrop);
				brush.TintColor({ 255, channel, channel, channel });
				brush.TintOpacity(alpha / 255.0);
				brush.TintLuminosityOpacity(alpha / 255.0);
				brush.FallbackColor({ alpha, channel, channel, channel });
				return brush;
			});
			break;

		case Role::TaskbarStroke:
			choose(Values.TaskbarHideBorder, wux::UIElement::OpacityProperty(), [] { return Box(0); });
			break;

		case Role::TaskbarSearch:
			choose(WindowsMode(Values) >= 0, wux::FrameworkElement::RequestedThemeProperty(), [&] { return winrt::box_value(WindowsMode(Values) ? wux::ElementTheme::Light : wux::ElementTheme::Dark); });
			break;

		case Role::FieldText:
			choose(WindowsMode(Values) >= 0, wuxc::TextBlock::ForegroundProperty(), [&]
			{
				uint8_t channel = WindowsMode(Values) ? 0 : 255;
				return Solid({ 200, channel, channel, channel });
			});
			if (CurrentHost() == Host::Explorer)
				_PlaceSearchIcon(element);
			break;

		case Role::FieldInput:
			choose(WindowsMode(Values) >= 0, wuxc::Control::ForegroundProperty(), [&]
			{
				uint8_t channel = WindowsMode(Values) ? 0 : 255;
				return Solid({ 255, channel, channel, channel });
			});
			break;

		case Role::TaskbarIcon:
			choose(Values.IconSize >= 12, wux::FrameworkElement::WidthProperty(), [&] { return Box(Values.IconSize); });
			choose(Values.IconSize >= 12, wux::FrameworkElement::HeightProperty(), [&] { return Box(Values.IconSize); });
			break;

		case Role::TrayChevron:
			choose(!Values.TrayChevron, wux::UIElement::VisibilityProperty(), [] { return winrt::box_value(wux::Visibility::Collapsed); });
			break;

		case Role::TaskbarStrip:
			if (!_arrange)
			{
				_arrange = new Arrange(this, _window);
				_arrange->Apply();
			}
			_Listen(element);
			_AttachMedia();
			if (!(Values.DockEffect && !Values.ReducedMotion) || !Values.Enabled)
				_Magnify(element, -1);
			break;

		case Role::TaskbarTray:
			_AttachMedia();
			choose(Values.TaskbarEdgeRight > 0 && !FindParent(element, L"Microsoft.UI.Xaml.Controls.ItemsRepeater"), wux::FrameworkElement::MarginProperty(), [&] { return winrt::box_value(wux::Thickness{ 0, 0, double(Values.TaskbarEdgeRight), 0 }); });
			_Recheck();
			break;

		case Role::TaskbarField:
			choose(Values.TaskbarTransparent, wuxc::Border::BackgroundProperty(), [] { return Solid({}); });
			choose(Values.TaskbarTransparent, wuxc::Border::BorderBrushProperty(), [] { return Solid({}); });
			break;

		case Role::TaskbarIndicator:
			choose(!Values.TaskbarIndicators, wux::UIElement::OpacityProperty(), [] { return Box(0); });
			choose(!Values.Accent.empty(), wuxs::Shape::FillProperty(), [&] { return Solid(AccentColor(Values)); });
			break;

		case Role::ClockDate:
			choose(!Values.ClockDateFormat.empty(), wuxc::TextBlock::TextProperty(), [&] { return winrt::box_value(winrt::hstring(FormatDate())); });
			[[fallthrough]];

		case Role::ClockTime:
		{
			bool isShown = item.Kind == Role::ClockDate ? Values.ClockShowDate : Values.ClockShowTime;
			choose(!isShown, wux::UIElement::VisibilityProperty(), [] { return winrt::box_value(wux::Visibility::Collapsed); });
			choose(!Values.ClockFont.empty(), wuxc::TextBlock::FontFamilyProperty(), [&] { return wuxm::FontFamily(Values.ClockFont); });
			choose(Values.ClockWeight > 0, wuxc::TextBlock::FontWeightProperty(), [&] { return winrt::box_value(wu::Text::FontWeight{ uint16_t(Values.ClockWeight) }); });
			double size = item.Kind == Role::ClockDate ? ClockDatePixels(Values) : ClockTimePixels(Values);
			choose(true, wuxc::TextBlock::FontSizeProperty(), [&] { return Box(size); });
			choose(true, wuxc::TextBlock::LineStackingStrategyProperty(), [] { return winrt::box_value(wux::LineStackingStrategy::BlockLineHeight); });
			choose(true, wuxc::TextBlock::LineHeightProperty(), [&] { return Box(std::round(size * 1.2)); });
			choose(true, wuxc::TextBlock::CharacterSpacingProperty(), [&] { return winrt::box_value(Values.ClockSpacing); });
			choose(true, wux::FrameworkElement::HorizontalAlignmentProperty(), [&] { return winrt::box_value(Values.ClockAlign == 0 ? wux::HorizontalAlignment::Left : Values.ClockAlign == 1 ? wux::HorizontalAlignment::Center : wux::HorizontalAlignment::Right); });
			choose(item.Kind == Role::ClockDate, wux::FrameworkElement::MarginProperty(), [&] { return winrt::box_value(wux::Thickness{ 0, double(Values.ClockLineGap), 0, 0 }); });
			if (item.Kind == Role::ClockTime)
				_PlaceClock(element);
			break;
		}

		case Role::Surface:
		{
			choose(true, wuxc::Border::BackgroundProperty(), [&] { return StartBrush(); });
			choose(Values.OutlineStart || Values.StartHideBorders, wuxc::Border::BorderBrushProperty(), [&]() -> wf::IInspectable
			{
				if (Values.OutlineStart)
					return OutlineBrush();
				return Solid({});
			});
			choose(Values.OutlineStart || Values.StartHideBorders, wuxc::Border::BorderThicknessProperty(), [&] { return winrt::box_value(wux::ThicknessHelper::FromUniformLength(Values.OutlineStart ? Values.OutlineSize : 0)); });
			break;
		}

		case Role::Outline:
			choose(true, wuxc::Border::BackgroundProperty(), [&] { return Solid({}); });
			choose(Values.StartHideBorders, wuxc::Border::BorderBrushProperty(), [&] { return Solid({}); });
			break;

		case Role::Card:
			choose(true, wuxc::Border::BackgroundProperty(), [] { return Solid({}); });
			choose(Values.StartHideBorders, wuxc::Border::BorderBrushProperty(), [] { return Solid({}); });
			break;

		case Role::Shadow:
			choose(Values.StartHideBorders, wux::UIElement::OpacityProperty(), [] { return Box(0); });
			break;

		case Role::Divider:
			choose(Values.StartHideBorders, wux::UIElement::OpacityProperty(), [] { return Box(0); });
			break;

		case Role::FieldBorder:
			choose(true, wuxc::Border::BackgroundProperty(), [&]
			{
				uint8_t channel = IsDarkColor(Values.StartColor) ? 255 : 0;
				return Solid({ 18, channel, channel, channel });
			});
			choose(Values.StartHideBorders, wuxc::Border::BorderBrushProperty(), [&] { return Solid({}); });
			break;

		case Role::Menu:
		case Role::Dropdown:
			choose(true, wuxc::Border::BackgroundProperty(), [&] { return Solid(ParseColor(Values.StartColor, 255)); });
			choose(Values.OutlineMenus, wuxc::Border::BorderBrushProperty(), [&] { return OutlineBrush(); });
			choose(Values.OutlineMenus, wuxc::Border::BorderThicknessProperty(), [&] { return winrt::box_value(wux::ThicknessHelper::FromUniformLength(Values.OutlineSize)); });
			break;

		case Role::Section:
			if (IsMotion(&Settings::MotionSections))
			{
				motion::AttachImplicit(element, 180, Values.MotionSpeed / 100.f);
				_sections.insert(item.Key);
			}
			else if (_sections.erase(item.Key))
				motion::DetachImplicit(element);
			break;

		case Role::StartPlace:
			_PlaceStart(element);
			break;

		case Role::StartBody:
			SetNativeMotion(!Values.Enabled || (IsMotion(&Settings::MotionStart) && Values.OpenStyle == 8));
			break;

		case Role::SearchBody:
			if (IsMotion(&Settings::MotionSearch))
			{
				motion::AttachImplicit(element, 160, Values.MotionSpeed / 100.f);
				_sections.insert(item.Key);
			}
			else if (_sections.erase(item.Key))
				motion::DetachImplicit(element);
			break;

		case Role::PowerButton:
			if (!_panel)
				_panel = new Panel(this);
			_panel->Attach(element);
			break;

		default:
			break;
		}
	}

	void Shell::_PlaceClock(const wux::FrameworkElement& time)
	{
		auto stack = wuxm::VisualTreeHelper::GetParent(time).try_as<wuxc::StackPanel>();
		auto frame = stack ? wuxm::VisualTreeHelper::GetParent(stack).try_as<wuxc::Grid>() : nullptr;
		auto button = frame ? FindParent(frame, L"SystemTray.OmniButton").try_as<wux::FrameworkElement>() : nullptr;

		auto choose = [this](const wux::DependencyObject& target, const wux::DependencyProperty& property, const wf::IInspectable& value)
		{
			if (Values.Enabled)
				Set(target, property, value);
			else
				Unset(target, property);
		};

		if (stack)
		{
			wuxm::TranslateTransform shift;
			shift.Y(Values.ClockOffsetY);
			choose(stack, wux::FrameworkElement::MarginProperty(), winrt::box_value(wux::Thickness{}));
			choose(stack, wux::UIElement::RenderTransformProperty(), shift);
		}

		if (frame)
			choose(frame, wuxc::Grid::PaddingProperty(), winrt::box_value(wux::Thickness{}));

		if (button && !Values.ClockPosition)
			choose(button, wux::FrameworkElement::MarginProperty(), winrt::box_value(wux::Thickness{ double(Values.ClockOffsetX - 4), 0, 0, 0 }));

		_CenterClocks();
	}

	bool Shell::IsArranged() const
	{
		if (_arrange && _arrange->IsEditing())
			return true;
		for (const auto& block : Blocks())
			if (Values.*block.Hold)
				return true;
		return Values.IconGap || Values.IslandStyle || Values.MonitorWidget || Values.IdleFade || Values.MediaWidget || Values.ClockPosition || Values.TaskbarShift || Values.TaskbarEdgeLeft || Values.TaskbarEdgeRight;
	}

	void Shell::_Listen(const wux::FrameworkElement& strip)
	{
		auto root = FindTop(strip).try_as<wux::UIElement>();
		if (!root || root == strip)
			return;

		std::erase_if(_listening, [](const auto& item) { return !item.get(); });
		for (const auto& item : _listening)
			if (item.get() == root)
				return;
		_listening.push_back(winrt::make_weak(root));

		_AttachMedia();
		auto zone = [](const wf::IInspectable& source)
		{
			for (auto node = source.try_as<wux::DependencyObject>(); node; node = wuxm::VisualTreeHelper::GetParent(node))
			{
				if (auto element = node.try_as<wux::FrameworkElement>(); element && (element.Name() == L"StyleMedia" || element.Name() == L"StyleCover"))
					return 1;
				auto kept = winrt::get_class_name(node);
				std::wstring_view name = kept;
				if (name.starts_with(L"SystemTray.") && name != L"SystemTray.SystemTrayFrame")
					return 1;
				if (name == L"Taskbar.TaskListButton" || name == L"Taskbar.ExperienceToggleButton" || name == L"Taskbar.AugmentedEntryPointButton" || name.starts_with(L"SearchUx."))
					return 2;
			}
			return 0;
		};

		root.AddHandler(wux::UIElement::PointerWheelChangedEvent(), winrt::box_value(wux::Input::PointerEventHandler(Guard([this, zone](const wf::IInspectable& sender, const wux::Input::PointerRoutedEventArgs& event)
		{
			int place = zone(event.OriginalSource());
			int action = !Values.Enabled ? 0 : place == 1 ? Values.ScrollTray : place == 2 ? Values.ScrollIcons : Values.ScrollEmpty;
			if (!action || event.Handled())
				return;

			event.Handled(true);
			int delta = event.GetCurrentPoint(sender.as<wux::UIElement>()).Properties().MouseWheelDelta();
			if ((delta > 0) != (_wheel > 0))
				_wheel = 0;
			_wheel += delta;

			while (std::abs(_wheel) >= WHEEL_DELTA)
			{
				bool isUp = _wheel > 0;
				_wheel -= isUp ? WHEEL_DELTA : -WHEEL_DELTA;
				if (action == 1)
					for (int count = 0; count < Values.VolumeStep / 2; count++)
						Press({ WORD(isUp ? VK_VOLUME_UP : VK_VOLUME_DOWN) });
				else if (action == 2)
					Press({ VK_LWIN, VK_CONTROL, WORD(isUp ? VK_LEFT : VK_RIGHT) });
				else if (isUp)
					Press({ VK_MENU, VK_SHIFT, VK_ESCAPE });
				else
					Press({ VK_MENU, VK_ESCAPE });
			}
		}))), true);

		root.AddHandler(wux::UIElement::DoubleTappedEvent(), winrt::box_value(wux::Input::DoubleTappedEventHandler(Guard([this, zone](auto&&, const wux::Input::DoubleTappedRoutedEventArgs& event)
		{
			if (Values.Enabled && Values.DoubleClick && zone(event.OriginalSource()) == 0)
				RunAction(Values.DoubleClick);
		}))), true);

		root.AddHandler(wux::UIElement::PointerPressedEvent(), winrt::box_value(wux::Input::PointerEventHandler(Guard([this, zone](const wf::IInspectable& sender, const wux::Input::PointerRoutedEventArgs& event)
		{
			if (Values.Enabled && Values.MiddleClick && event.GetCurrentPoint(sender.as<wux::UIElement>()).Properties().IsMiddleButtonPressed() && zone(event.OriginalSource()) == 0)
				RunAction(Values.MiddleClick);
		}))), true);

		auto weak = winrt::make_weak(strip);
		root.AddHandler(wux::UIElement::PointerMovedEvent(), winrt::box_value(wux::Input::PointerEventHandler(Guard([this, weak, zone](auto&&, const wux::Input::PointerRoutedEventArgs& event)
		{
			auto owner = weak.get();
			if (Values.IdleFade && _arrange)
				_arrange->Wake();
			if (!owner || !Values.Enabled || !(Values.DockEffect && !Values.ReducedMotion))
				return;
			_Magnify(owner, zone(event.OriginalSource()) == 1 ? -1 : event.GetCurrentPoint(owner).Position().X);
		}))), true);
	}

	void Shell::_Magnify(const wux::FrameworkElement& strip, double x)
	{
		if (x < 0 && !_is_magnified)
			return;

		bool isNear = false;
		for (int index = 0; index < wuxm::VisualTreeHelper::GetChildrenCount(strip); index++)
		{
			auto item = wuxm::VisualTreeHelper::GetChild(strip, index).try_as<wux::FrameworkElement>();
			if (!item || item.ActualWidth() < 1 || item.ActualOffset().x < -1000)
				continue;

			auto name = winrt::get_class_name(item);
			if (name != L"Taskbar.TaskListButton" && name != L"Taskbar.ExperienceToggleButton")
				continue;

			auto icon = FindIcon(item, Role::TaskbarItem);
			if (!icon)
				continue;

			auto placed = item.RenderTransform().try_as<wuxm::TranslateTransform>();
			double distance = std::abs(item.ActualOffset().x + (placed ? placed.X() : 0) + item.ActualWidth() / 2 - x);
			double reach = 44.0 * (Values.DockReach + .5);
			float scale = 1;
			if (x >= 0 && distance < reach)
			{
				scale += float(Values.DockSize / 100.0 * (1 + std::cos(distance / reach * 3.14159265)) / 2);
				isNear = true;
			}
			motion::MagnifyTo(icon, scale, x < 0 || !isNear ? 220 : 90);
		}
		_is_magnified = isNear;
		if (isNear)
			SetTimer(_window, 8, 120, nullptr);
	}

	wuxc::Grid Shell::_FindRoot(const wux::FrameworkElement& strip) const
	{
		if (!strip)
			return nullptr;

		auto frame = FindParent(strip, L"Taskbar.TaskbarFrame");
		auto parent = frame ? wuxm::VisualTreeHelper::GetParent(frame) : nullptr;
#ifdef TEST_TRAY_INSIDE
		parent = nullptr;
#endif
		auto root = parent ? parent.try_as<wuxc::Grid>() : nullptr;
		for (auto node = wuxm::VisualTreeHelper::GetParent(strip); node && !root; node = wuxm::VisualTreeHelper::GetParent(node))
			root = node.try_as<wuxc::Grid>();
		return root;
	}

	void Shell::_Still(const std::vector<wux::FrameworkElement>& parts, bool isStill)
	{
		std::erase_if(_slides, [](const auto& item) { return !item.first.get(); });
		if (!isStill)
		{
			for (const auto& [part, moves] : _slides)
				if (auto element = part.get())
					wux::Hosting::ElementCompositionPreview::GetElementVisual(element).ImplicitAnimations(moves);
			_slides.clear();
			return;
		}

		for (const auto& part : parts)
		{
			auto visual = wux::Hosting::ElementCompositionPreview::GetElementVisual(part);
			auto moves = visual.ImplicitAnimations();
			if (!moves || !moves.HasKey(L"Offset"))
				continue;

			auto rest = visual.Compositor().CreateImplicitAnimationCollection();
			for (const auto& item : moves)
				if (item.Key() != L"Offset")
					rest.Insert(item.Key(), item.Value());
			std::erase_if(_slides, [&](const auto& item) { return item.first.get() == part; });
			_slides.push_back({ winrt::make_weak(part), moves });
			visual.ImplicitAnimations(rest);
		}
	}

	void Shell::_Shift(const wux::FrameworkElement& element, double x)
	{
		if (std::abs(x) < .5)
			return Unset(element, wux::UIElement::RenderTransformProperty());

		auto placed = element.RenderTransform().try_as<wuxm::TranslateTransform>();
		bool isOwn = _overrides.contains({ winrt::get_abi(element), winrt::get_abi(wux::UIElement::RenderTransformProperty()) });
		if (placed && isOwn)
		{
			if (std::abs(placed.X() - x) > .4)
				placed.X(x);
			return;
		}

		wuxm::TranslateTransform move;
		move.X(x);
		Set(element, wux::UIElement::RenderTransformProperty(), move);
	}

	void Shell::_FitPlate(const wux::FrameworkElement& button, double left, double width, bool isFitted)
	{
		wuxc::Border plate{ nullptr };
		std::function<void(const wux::DependencyObject&, int)> search = [&](const wux::DependencyObject& node, int depth)
		{
			for (int index = 0; index < wuxm::VisualTreeHelper::GetChildrenCount(node) && !plate && depth < 3; index++)
			{
				auto child = wuxm::VisualTreeHelper::GetChild(node, index);
				if (auto border = child.try_as<wuxc::Border>(); border && border.Name() == L"BackgroundBorder")
					plate = border;
				else
					search(child, depth + 1);
			}
		};
		search(button, 0);

		if (!isFitted || !Values.Enabled)
		{
			if (plate)
			{
				Unset(plate, wux::FrameworkElement::WidthProperty());
				Unset(plate, wux::FrameworkElement::MarginProperty());
				Unset(plate, wux::FrameworkElement::HorizontalAlignmentProperty());
			}
			return;
		}

		double start = std::max(0.0, left - 6);
		double full = std::min(button.ActualWidth(), left + width + 6) - start;
		if (!plate)
			return;
		if (std::isnan(plate.Width()) || std::abs(plate.Width() - full) > .5 || std::abs(plate.Margin().Left - start) > .5)
		{
			auto margin = plate.Margin();
			Set(plate, wux::FrameworkElement::HorizontalAlignmentProperty(), winrt::box_value(wux::HorizontalAlignment::Left));
			Set(plate, wux::FrameworkElement::MarginProperty(), winrt::box_value(wux::Thickness{ start, margin.Top, 0, margin.Bottom }));
			Set(plate, wux::FrameworkElement::WidthProperty(), Box(full));
			_Recheck();
		}
	}

	void Shell::_Settle()
	{
		if (!Values.Enabled || !(Values.ClockPosition || Values.ClockHold))
			return;

		auto items = _tracked;
		for (const auto& item : items)
		{
			auto time = item.Kind == Role::ClockTime ? item.Element.get() : nullptr;
			if (!time)
				continue;
			for (wux::DependencyObject node = time; node; node = wuxm::VisualTreeHelper::GetParent(node))
				if (auto part = node.try_as<wux::UIElement>())
				{
					wux::Hosting::ElementCompositionPreview::GetElementVisual(part);
					part.InvalidateMeasure();
					part.InvalidateArrange();
				}
			time.UpdateLayout();
		}
	}

	void Shell::_Verify()
	{
		if (!Values.Enabled || !IsArranged() || (_arrange && _arrange->IsEditing()))
			return;

		bool isWrong = false;
		auto items = _tracked;
		for (const auto& item : items)
		{
			auto strip = item.Kind == Role::TaskbarStrip ? item.Element.get() : nullptr;
			auto top = strip ? FindTop(strip).try_as<wux::FrameworkElement>() : nullptr;
			auto root = top ? _FindRoot(strip) : nullptr;
			if (!root || top.ActualHeight() > top.ActualWidth())
				continue;

			auto place = [&](const wux::FrameworkElement& element) { return double(element.TransformToVisual(top).TransformPoint({ 0, 0 }).X); };
			std::vector<std::pair<double, double>> icons;
			for (int index = 0; index < wuxm::VisualTreeHelper::GetChildrenCount(strip); index++)
			{
				auto part = wuxm::VisualTreeHelper::GetChild(strip, index).try_as<wux::FrameworkElement>();
				if (!part || part.ActualWidth() < 1 || part.ActualOffset().x < -1000 || part.Visibility() == wux::Visibility::Collapsed)
					continue;
				if (auto holder = part.try_as<wuxc::ContentControl>(); holder && holder.Content() && winrt::get_class_name(holder.Content()) == L"SystemTray.SystemTrayFrame")
					continue;
				double left = place(part);
				icons.push_back({ left, left + part.ActualWidth() });
			}
			if (icons.empty())
				continue;

			std::vector<std::tuple<int, double, double>> spans;
			for (const auto& other : items)
				if (auto time = other.Kind == Role::ClockTime && (Values.ClockPosition || Values.ClockHold) ? other.Element.get() : nullptr; time && FindTop(time) == top)
					if (auto stack = wuxm::VisualTreeHelper::GetParent(time).try_as<wux::FrameworkElement>(); stack && stack.ActualWidth() > 1)
						spans.push_back({ BlockClock, place(stack), place(stack) + stack.ActualWidth() });
			for (const auto& child : root.Children())
				if (auto widget = child.try_as<wux::FrameworkElement>(); widget && widget.Visibility() == wux::Visibility::Visible && widget.ActualWidth() > 1 && (widget.Name() == L"StyleMedia" || widget.Name() == L"StyleMonitor"))
					spans.push_back({ widget.Name() == L"StyleMedia" ? BlockMedia : BlockMonitor, place(widget), place(widget) + widget.ActualWidth() });

			for (const auto& [kind, left, right] : spans)
			{
				double middle = (left + right) / 2;
				double before = -1e9;
				double after = 1e9;
				for (const auto& [start, end] : icons)
					if ((start + end) / 2 < middle)
						before = std::max(before, end);
					else
						after = std::min(after, start);

				double wanted = 0;
				if (left < before - 1)
					wanted = before + 8 - left;
				else if (right > after + 1)
					wanted = after - 8 - right;
				auto key = std::pair{ winrt::get_abi(strip), kind };
				double current = _nudges.contains(key) ? _nudges[key] : 0;
				if (!wanted && current > 0 && left - before > 12)
					wanted = -std::min(current, left - before - 8);
				if (!wanted && current < 0 && after - right > 12)
					wanted = std::min(-current, after - right - 8);
				if (std::abs(wanted) < 1 || std::abs(current + wanted) > 900)
				{
					_doubts.erase(key);
					continue;
				}

				uint64_t now = GetTickCount64();
				auto doubt = _doubts.find(key);
				if (doubt == _doubts.end() || std::abs(doubt->second.Left - left) > .5 || std::abs(doubt->second.Before - before) > .5 || std::abs(doubt->second.After - after) > .5)
				{
					_doubts[key] = { left, before, after, now };
					SetTimer(_window, 17, 300, nullptr);
					continue;
				}
				if (now - doubt->second.Time < 250)
					continue;

				_doubts.erase(key);
				_nudges[key] = std::abs(current + wanted) < 1 ? 0 : current + wanted;
				isWrong = true;
				if (_corrections++ < 20)
					Log(L"corrected item " + std::to_wstring(kind) + L" by " + std::to_wstring(int(wanted)) + L" at " + std::to_wstring(int(left)) + L" " + std::to_wstring(int(right)));
			}
		}
		if (!isWrong)
			return;

		_CenterClocks();
		SetTimer(_window, 5, 200, nullptr);
	}

	void Shell::Rearrange()
	{
		_CenterClocks();
	}

	void Shell::_AttachMedia()
	{
		if (CurrentHost() != Host::Explorer || (!_media && !Values.MediaWidget))
			return;
		if (!_media)
			_media = new Media(this, _window);

		auto items = _tracked;
		for (const auto& item : items)
		{
			auto strip = item.Kind == Role::TaskbarStrip ? item.Element.get() : nullptr;
			auto frame = strip ? FindParent(strip, L"Taskbar.TaskbarFrame").try_as<wux::FrameworkElement>() : nullptr;
			auto root = _FindRoot(strip);
			if (!root)
				continue;

			for (const auto& other : items)
				if (auto tray = other.Kind == Role::TaskbarTray ? other.Element.get() : nullptr; tray && FindTop(tray) == FindTop(strip))
					_media->Attach(root, frame, strip, tray);
		}
		_media->Apply();
	}

#ifdef TEST_TRAY_INSIDE
	void Shell::_MoveTrayInside()
	{
		auto items = _tracked;
		for (const auto& item : items)
		{
			auto strip = item.Kind == Role::TaskbarStrip ? item.Element.get() : nullptr;
			for (const auto& other : items)
			{
				auto tray = strip && other.Kind == Role::TaskbarTray ? other.Element.get() : nullptr;
				auto host = tray ? wuxm::VisualTreeHelper::GetParent(tray).try_as<wuxc::Grid>() : nullptr;
				uint32_t index = 0;
				if (strip && tray && !host && tray.ActualWidth() < 1)
				{
					auto slot = wuxm::VisualTreeHelper::GetParent(wuxm::VisualTreeHelper::GetParent(tray)).try_as<wux::UIElement>();
					if (slot)
						slot.InvalidateMeasure();
					strip.InvalidateArrange();
					strip.UpdateLayout();
					SetTimer(_window, 12, 500, nullptr);
				}
				if (!host || FindTop(tray) != FindTop(strip) || !host.Children().IndexOf(tray, index))
					continue;
				SetTimer(_window, 12, 500, nullptr);

				wuxc::ContentControl slot{ nullptr };
				if (auto provider = wux::Application::Current().try_as<wux::Markup::IXamlMetadataProvider>())
					if (auto type = provider.GetXamlType(L"Taskbar.TaskbarExtensionElement"))
						slot = type.ActivateInstance().try_as<wuxc::ContentControl>();
				if (!slot)
					slot = wuxc::ContentControl();

				host.Children().RemoveAt(index);
				slot.Height(strip.ActualHeight());
				slot.Content(tray);
				strip.as<wuxc::Panel>().Children().Append(slot);
				slot.HorizontalAlignment(wux::HorizontalAlignment::Left);
				slot.VerticalAlignment(wux::VerticalAlignment::Top);
				strip.LayoutUpdated([strip, tray, slot, count = 0](auto&&, auto&&) mutable
				{
					auto panel = wuxm::VisualTreeHelper::GetChildrenCount(tray) ? wuxm::VisualTreeHelper::GetChild(tray, 0) : nullptr;
					int total = panel ? wuxm::VisualTreeHelper::GetChildrenCount(panel) : 0;
					auto end = total ? wuxm::VisualTreeHelper::GetChild(panel, total - 1).try_as<wux::FrameworkElement>() : nullptr;
					if (!end)
						return;

					double width = end.ActualOffset().x + end.ActualWidth();
					auto offset = slot.ActualOffset();
					auto margin = slot.Margin();
					double left = margin.Left + strip.ActualWidth() - width - offset.x;
					double top = margin.Top - offset.y;
					if (count++ < 6)
						Log(L"slot " + std::to_wstring(offset.x) + L" width " + std::to_wstring(width) + L" tray " + std::to_wstring(tray.ActualWidth()) + L" margin " + std::to_wstring(margin.Left));
					if (width < 1 || (std::abs(left - margin.Left) < .5 && std::abs(top - margin.Top) < .5 && std::abs(slot.Width() - width) < .5))
						return;
					slot.Width(width);
					slot.Margin({ left, top, -left - width, -top - 48 });
				});
				Log(L"tray moved inside as " + std::wstring(winrt::get_class_name(slot)));
				auto glide = wux::Hosting::ElementCompositionPreview::GetElementVisual(slot);
				auto maker = glide.Compositor();
				auto slide = maker.CreateVector3KeyFrameAnimation();
				slide.InsertExpressionKeyFrame(1, L"this.FinalValue");
				slide.Duration(std::chrono::milliseconds(400));
				slide.Target(L"Offset");
				auto set = maker.CreateImplicitAnimationCollection();
				set.Insert(L"Offset", slide);
				glide.ImplicitAnimations(set);
				if (auto provider = wux::Application::Current().try_as<wux::Markup::IXamlMetadataProvider>())
					if (auto type = provider.GetXamlType(L"Microsoft.UI.Xaml.Controls.ItemsRepeater"))
						for (auto name : { L"Animator", L"ItemTransitionProvider", L"Layout" })
						{
							std::wstring line = L"probe repeater " + std::wstring(name);
							try
							{
								auto member = type.GetMember(name);
								auto value = member ? member.GetValue(strip) : nullptr;
								line += member ? L" member " : L" no member ";
								line += value ? std::wstring(winrt::get_class_name(value)) : L"null";
							}
							catch (const winrt::hresult_error& error)
							{
								line += L" error " + std::wstring(error.message());
							}
							Log(line);
						}
				for (int item = 0; item < wuxm::VisualTreeHelper::GetChildrenCount(strip); item++)
					if (auto part = wuxm::VisualTreeHelper::GetChild(strip, item).try_as<wux::FrameworkElement>())
					{
						auto visual = wux::Hosting::ElementCompositionPreview::GetElementVisual(part);
						auto moves = visual.ImplicitAnimations();
						Log(L"probe child " + std::wstring(winrt::get_class_name(part)) + L" implicit " + (moves ? std::to_wstring(moves.Size()) : L"none") + L" transitions " + (part.Transitions() ? std::to_wstring(part.Transitions().Size()) : L"none"));
					}
			}
		}
	}
#endif

	void Shell::_Recheck()
	{
#ifdef TEST_TRAY_INSIDE
		SetTimer(_window, 12, 1200, nullptr);
#endif
		SetTimer(_window, 5, 150, nullptr);
		SetTimer(_window, 6, 900, nullptr);
	}

	void Shell::_CenterClocks()
	{
		_arrangement.clear();
		auto items = _tracked;
		for (const auto& item : items)
		{
			auto strip = item.Kind == Role::TaskbarStrip ? item.Element.get() : nullptr;
			if (!strip)
				continue;

			auto top = FindTop(strip);
			wux::FrameworkElement time{ nullptr };
			wux::FrameworkElement tray{ nullptr };
			for (const auto& other : items)
			{
				if (other.Kind != Role::ClockTime && other.Kind != Role::TaskbarTray)
					continue;
				auto element = other.Element.get();
				if (!element || FindTop(element) != top)
					continue;
				if (other.Kind == Role::TaskbarTray)
					tray = element;
				else if (FindParent(element, L"SystemTray.OmniButton"))
					time = element;
			}
			_CenterClock(strip, tray, time);
		}
	}

	void Shell::_CenterClock(const wux::FrameworkElement& strip, const wux::FrameworkElement& tray, const wux::FrameworkElement& time)
	{
		auto button = time ? FindParent(time, L"SystemTray.OmniButton").try_as<wux::FrameworkElement>() : nullptr;
		auto root = FindTop(strip).try_as<wux::UIElement>();
		if (!root || root == strip)
			return;

		wux::DependencyObject slot{ nullptr };
		for (wux::DependencyObject node = tray; node; node = wuxm::VisualTreeHelper::GetParent(node))
			if (wuxm::VisualTreeHelper::GetParent(node) == strip)
				slot = node;

		wux::DependencyObject cell = time;
		for (auto parent = cell ? wuxm::VisualTreeHelper::GetParent(cell) : nullptr; parent && !parent.try_as<wuxc::ItemsPresenter>(); parent = wuxm::VisualTreeHelper::GetParent(parent))
		{
			auto row = parent.try_as<wuxc::StackPanel>();
			auto owner = row ? wuxm::VisualTreeHelper::GetParent(row) : nullptr;
			if (owner && owner.try_as<wuxc::ItemsPresenter>())
			{
				for (const auto& child : row.Children())
				{
					if (child == cell)
						continue;
					if (Values.Enabled && (Values.ClockPosition || Values.ClockHold ? !Values.ClockBell : !Values.TrayBell))
						Set(child, wux::UIElement::VisibilityProperty(), winrt::box_value(wux::Visibility::Collapsed));
					else
						Unset(child, wux::UIElement::VisibilityProperty());
				}
				break;
			}
			cell = parent;
		}

		bool isLoose = Values.ClockHold;
		bool isBeside = Values.Enabled && (Values.ClockPosition || isLoose);
		if (!isBeside && button)
			Unset(button, wux::UIElement::RenderTransformProperty());

		auto layout = [](const wux::DependencyObject& element, const wux::DependencyObject& ancestor)
		{
			double x = 0;
			for (auto node = element; node && node != ancestor; node = wuxm::VisualTreeHelper::GetParent(node))
				if (auto part = node.try_as<wux::UIElement>())
					x += part.ActualOffset().x;
			return x;
		};

		std::vector<wux::FrameworkElement> children;
		for (int index = 0; index < wuxm::VisualTreeHelper::GetChildrenCount(strip); index++)
			if (auto item = wuxm::VisualTreeHelper::GetChild(strip, index).try_as<wux::FrameworkElement>(); item && item != slot)
				children.push_back(item);

		double width = button ? button.ActualWidth() : 0;
		wux::FrameworkElement body{ nullptr };
		for (wux::DependencyObject node = time; node && node != button; node = wuxm::VisualTreeHelper::GetParent(node))
			if (auto part = node.try_as<wuxc::ContentPresenter>(); part && part.Name() == L"ContentPresenter")
				body = part;
		if (isBeside && body && body.DesiredSize().Width >= 1)
			width = body.DesiredSize().Width;
		double space = root.as<wux::FrameworkElement>().ActualWidth();
		if (!Values.Enabled || !IsArranged() || root.as<wux::FrameworkElement>().ActualHeight() > space)
		{
			_Still({}, false);
			Unset(strip, wux::FrameworkElement::MarginProperty());
			if (button)
				Unset(button, wux::UIElement::RenderTransformProperty());
			for (const auto& item : children)
				Unset(item, wux::UIElement::RenderTransformProperty());
			if (tray)
				Unset(tray, wux::UIElement::RenderTransformProperty());
			if (_media)
				_media->Place(strip, 0, 0, -1, -1, 0, {}, -1, 0, 0);
			if (_arrange)
				_arrange->Hide(strip);
			return;
		}
		if (strip.ActualWidth() < 1 || space < 1)
			return;

		_Still(children, true);
		if (auto holder = slot.try_as<wux::FrameworkElement>())
			_Still({ holder }, true);

		struct Part
		{
			wux::FrameworkElement Element{ nullptr };
			int Kind = BlockApps;
			double Left = 0;
			double Width = 0;
			double Goal = 0;
		};

		std::vector<Part> parts;
		double base = layout(strip, root);
		for (const auto& item : children)
		{
			double place = item.ActualOffset().x;
			if (item.Visibility() == wux::Visibility::Collapsed || item.ActualWidth() < 1 || place < -1000)
				continue;

			Part part;
			part.Element = item;
			part.Left = part.Goal = base + place;
			part.Width = item.ActualWidth();
			auto kept = winrt::get_class_name(item);
			std::wstring_view name = kept;
			auto id = wux::Automation::AutomationProperties::GetAutomationId(item);
			if (name == L"Taskbar.AugmentedEntryPointButton")
				part.Kind = BlockWidgets;
			else if (id == L"StartButton")
				part.Kind = BlockStart;
			else if (id == L"TaskViewButton")
				part.Kind = BlockTaskView;
			else if (name.starts_with(L"SearchUx.") || name == L"Taskbar.SearchBoxButton")
				part.Kind = BlockSearch;
			else if (name == L"Taskbar.TaskbarExtensionElement")
			{
				auto holder = item.try_as<wuxc::ContentControl>();
				auto inner = holder ? holder.Content() : nullptr;
				auto label = inner ? winrt::get_class_name(inner) : winrt::hstring();
				std::wstring_view kind = label;
				if (kind.starts_with(L"SearchUx.") || kind.starts_with(L"ComposerTaskbarUX."))
					part.Kind = BlockSearch;
			}
			parts.push_back(part);
		}
		std::sort(parts.begin(), parts.end(), [](const Part& a, const Part& b) { return a.Left < b.Left; });

		auto stack = time ? wuxm::VisualTreeHelper::GetParent(time).try_as<wux::FrameworkElement>() : nullptr;
		bool isReady = stack && stack.ActualWidth() >= 1 && width >= 1;
		double inset = isReady ? layout(stack, button) : 0;
		double content = !isReady ? 0 : isBeside && Values.ClockBell ? width - inset : stack.ActualWidth();
		double gap = 8 + Values.ClockOffsetX;
		bool isMedia = _media && _media->IsShown();
		bool isMonitor = Values.MonitorWidget && (Values.MonitorCpu || Values.MonitorMemory);
		double spare = space - (tray ? tray.ActualWidth() : 0) - (isBeside && isReady ? content + (isLoose ? 0 : gap) : 0) - (isMonitor ? 80 : 0) - (isMedia ? 52 : 0);
		int slots = 0;
		for (const auto& part : parts)
		{
			spare -= part.Width;
			slots += part.Kind != BlockWidgets;
		}
		double spread = slots > 1 ? std::min(double(Values.IconGap), std::max(0.0, spare / (slots - 1))) : 0;

		auto isFree = [this](int kind) { return Values.*Blocks()[kind].Hold != 0; };
		double natural_first = 1e9;
		double natural_last = -1e9;
		double cursor = 0;
		double flow = 0;
		double cluster = 0;
		bool hasFlow = false;
		bool hasApps = false;
		for (auto& part : parts)
		{
			if (part.Kind == BlockWidgets)
				continue;
			natural_first = std::min(natural_first, part.Left);
			natural_last = std::max(natural_last, part.Left + part.Width);
			if (part.Kind == BlockApps && isFree(BlockApps))
			{
				part.Goal = cluster;
				cluster += part.Width + spread;
				hasApps = true;
			}
			else if (!isFree(part.Kind))
			{
				part.Goal = flow;
				flow += part.Width + spread;
				hasFlow = true;
			}
		}
		if (natural_last < natural_first)
			return;
		flow -= hasFlow ? spread : 0;
		cluster -= hasApps ? spread : 0;

		DWORD isCentered = 1;
		DWORD size = sizeof(isCentered);
		RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarAl", RRF_RT_REG_DWORD, nullptr, &isCentered, &size);

		double start = isCentered ? (natural_first + natural_last - flow) / 2 : natural_first;
		double group = hasApps ? ResolvePlace(Values, BlockApps, cluster, space) : 0;
		for (auto& part : parts)
		{
			if (part.Kind == BlockApps && hasApps)
				part.Goal += group;
			else if (part.Kind != BlockWidgets && !isFree(part.Kind))
				part.Goal += start;
			else if (isFree(part.Kind))
				part.Goal = ResolvePlace(Values, part.Kind, part.Width, space);
		}

		double media_size = isMedia ? Values.MediaWidth : 0;
		double monitor_size = isMonitor ? 72 : 0;
		auto measured = [&](int kind) { return kind == BlockClock ? (isReady ? content : 0) : kind == BlockMedia ? media_size : monitor_size; };
		auto chain = [&](int zone)
		{
			double total = 0;
			for (int kind : JoinedAt(Values, zone))
				if (double wide = measured(kind); wide >= 1)
					total += wide + (kind == BlockClock ? gap : 8);
			return total;
		};

		double first = hasApps ? group : start;
		double last = hasApps ? group + cluster : start + flow;

		bool isGrouped = isBeside && !isLoose && !hasApps && isReady;
		double block = isGrouped ? content + gap : 0;
		double side = Values.ClockSide ? -1 : 1;

		double reserve = (isLoose && isReady ? content + 8 : 0) + (isBeside && !isLoose && isReady && (isCentered || hasApps || !Values.ClockSide) ? content + gap : 0) + (isMonitor ? 80 : 0) + (isMedia ? 52 : 0);
		double left = Values.TaskbarEdgeLeft;
		double right = 0;
		if (isCentered)
		{
			double move = Values.TaskbarShift + (hasApps ? 0 : (chain(2) - chain(3)) / 2);
			if (isGrouped && Values.ClockAnchor == 0)
				move -= side * (block + 10) / 2;
			if (isGrouped && Values.ClockAnchor == 2)
				move -= side * ((last - first) / 2 + gap + content / 2);

			for (auto& part : parts)
				if (part.Kind != BlockWidgets && !isFree(part.Kind))
					part.Goal += move;
			start += move;
			if (!hasApps)
			{
				first += move;
				last += move;
			}
			right = left;
			left += reserve / 2;
			right += reserve / 2;
		}
		else
		{
			left += std::max(0, Values.TaskbarShift) + (isGrouped && Values.ClockSide ? block : 0);
			right += reserve;
		}

		auto margin = strip.Margin();
		for (auto& part : parts)
			if (part.Kind == BlockWidgets && !isFree(BlockWidgets))
				part.Goal = isCentered ? part.Left - (margin.Left - Values.TaskbarEdgeLeft) : part.Left + margin.Right;
		if (std::abs(margin.Left - left) > .5 || std::abs(margin.Right - right) > .5)
		{
			Set(strip, wux::FrameworkElement::MarginProperty(), winrt::box_value(wux::Thickness{ left, 0, right, 0 }));
			_Recheck();
		}

		double tray_left = space;
		double tray_width = tray ? tray.ActualWidth() : 0;
		double tray_rest = tray ? layout(tray, root) : 0;
		if (tray)
			tray_left = isFree(BlockTray) ? ResolvePlace(Values, BlockTray, tray_width, space) : tray_rest + (slot ? right - Values.TaskbarEdgeRight : 0);

		struct Body
		{
			int Kind = BlockApps;
			Part* Owner = nullptr;
			double Want = 0;
			double Width = 0;
			double Weight = 1;
			double Order = 0;
			double Left = 0;
		};

		std::vector<Body> bodies;
		auto add = [&](int kind, Part* owner, double want, double width, double weight)
		{
			if (width < 1)
				return;
			Body body{ kind, owner, want, width, weight };
			body.Order = want + width / 2;
			bodies.push_back(body);
		};
		double extra = isBeside && !isLoose && isReady ? content + gap : 0;
		double before = side < 0 ? extra : 0;
		auto build = [&]
		{
			bodies.clear();
			double lead = chain(2);
			double tail = chain(3);
			double beside = chain(4);
			double edge = chain(1);
			if (edge > 0)
			{
				add(BlockCount + 1, nullptr, Values.TaskbarEdgeLeft + 8, edge - 8, 100000);
				bodies.back().Order = -1e9;
			}
			if (hasFlow || !hasApps)
			{
				add(BlockCount, nullptr, start - (hasApps ? 0 : before + lead), flow + (hasApps ? 0 : extra + lead + tail), 100);
				if (!bodies.empty() && bodies.back().Kind == BlockCount)
					bodies.back().Order = isCentered ? space / 2 + Values.TaskbarShift : start + 22;
			}
			if (hasApps)
			{
				add(BlockApps, nullptr, group - before - lead, cluster + extra + lead + tail, 100);
				if (!bodies.empty() && bodies.back().Kind == BlockApps)
					bodies.back().Order = Values.AppsHold == 1 ? Values.AppsSpot + 22 : Values.AppsHold == 2 ? space / 2 + Values.AppsSpot : space - Values.AppsSpot - 22;
			}
			for (auto& part : parts)
				if (part.Kind == BlockWidgets || (part.Kind != BlockApps && isFree(part.Kind)))
					add(part.Kind, &part, part.Goal, part.Width, isFree(part.Kind) ? 10 : 5);
			add(BlockTray, nullptr, tray_left - beside, tray_width + beside, isFree(BlockTray) ? 10 : 1000000);
			if (!bodies.empty() && bodies.back().Kind == BlockTray)
				bodies.back().Order = tray_left + tray_width / 2;
			if (isLoose && isReady && !JoinOf(Values, BlockClock))
				add(BlockClock, nullptr, ResolvePlace(Values, BlockClock, content, space), content, 4);
			if (isMonitor && isFree(BlockMonitor) && !JoinOf(Values, BlockMonitor))
				add(BlockMonitor, nullptr, ResolvePlace(Values, BlockMonitor, 72, space), monitor_size, 3);
			if (isMedia && isFree(BlockMedia) && !JoinOf(Values, BlockMedia))
				add(BlockMedia, nullptr, ResolvePlace(Values, BlockMedia, Values.MediaWidth, space) + (Values.MediaWidth - media_size) / 2, media_size, 2);
			std::stable_sort(bodies.begin(), bodies.end(), [](const Body& a, const Body& b) { return a.Order < b.Order; });
		};

		double between = 8;
		auto measure = [&]
		{
			double total = 0;
			for (const auto& body : bodies)
				total += body.Width + between;
			return total - between;
		};
		auto tighten = [&]
		{
			between = 0;
			between = bodies.size() > 1 ? std::max(0.0, std::min(8.0, (space - measure()) / (bodies.size() - 1))) : 8;
		};
		build();
		if (double excess = measure() - space; excess > 0 && media_size > 44 && isFree(BlockMedia))
		{
			media_size = std::max(44.0, media_size - excess);
			build();
		}
		tighten();
		if (measure() > space + .01 && isFree(BlockMedia))
		{
			media_size = 0;
			build();
			tighten();
		}
		if (measure() > space + .01 && isFree(BlockMonitor))
		{
			monitor_size = 0;
			build();
			tighten();
		}

		struct Pool
		{
			double Sum = 0;
			double Weight = 0;
			size_t Count = 0;
		};

		std::vector<Pool> pools;
		double offset = 0;
		for (const auto& body : bodies)
		{
			pools.push_back({ (body.Want - offset) * body.Weight, body.Weight, 1 });
			offset += body.Width + between;
			while (pools.size() > 1 && pools[pools.size() - 2].Sum / pools[pools.size() - 2].Weight > pools.back().Sum / pools.back().Weight)
			{
				auto tail = pools.back();
				pools.pop_back();
				pools.back().Sum += tail.Sum;
				pools.back().Weight += tail.Weight;
				pools.back().Count += tail.Count;
			}
		}
		double room = std::max(0.0, space - measure());
		offset = 0;
		size_t position = 0;
		double clock_goal = -1;
		double monitor_goal = -1;
		double media_goal = -1;
		double media_width = 0;
		for (const auto& pool : pools)
			for (size_t count = 0; count < pool.Count; count++)
			{
				auto& body = bodies[position++];
				body.Left = std::max(0.0, std::min(room, pool.Sum / pool.Weight)) + offset;
				offset += body.Width + between;
				double delta = body.Left - body.Want;
				auto line = [&](int zone, double from)
				{
					for (int kind : JoinedAt(Values, zone))
					{
						double wide = measured(kind);
						if (wide < 1)
							continue;
						double pad = kind == BlockClock ? gap : 8;
						double place = zone == 3 ? from + pad : from;
						if (kind == BlockClock)
							clock_goal = place;
						else if (kind == BlockMonitor)
							monitor_goal = place;
						else
						{
							media_goal = place;
							media_width = wide;
						}
						from += wide + pad;
					}
				};
				if (body.Kind == BlockCount + 1)
					line(1, body.Left);
				if (body.Kind == BlockTray)
					line(4, body.Left);
				if (body.Kind == (hasApps ? BlockApps : BlockCount) && !body.Owner)
				{
					line(2, body.Left);
					line(3, body.Left + body.Width - chain(3));
				}
				if (body.Owner)
					body.Owner->Goal = body.Left;
				else if (body.Kind == BlockTray)
					tray_left = body.Left + chain(4);
				else if (body.Kind == BlockClock)
					clock_goal = body.Left;
				else if (body.Kind == BlockMonitor)
					monitor_goal = body.Left;
				else if (body.Kind == BlockMedia)
				{
					media_goal = body.Left;
					media_width = body.Width;
				}
				else if (body.Kind == BlockCount || body.Kind == BlockApps)
				{
					bool isApps = body.Kind == BlockApps;
					for (auto& part : parts)
						if (isApps ? part.Kind == BlockApps : part.Kind != BlockWidgets && !isFree(part.Kind))
							part.Goal += delta;
					if (isApps == hasApps)
					{
						first += delta;
						last += delta;
					}
				}
			}
		for (const auto& part : parts)
			_Shift(part.Element, part.Goal - part.Left);
		if (tray)
			_Shift(tray, tray_left - tray_rest);

		auto nudge = [&](int kind)
		{
			auto found = _nudges.find({ winrt::get_abi(strip), kind });
			return found == _nudges.end() ? 0.0 : found->second;
		};
#ifdef TEST_TRAY_INSIDE
		if (Values.ClockLineGap == 6)
			last -= 26;
#endif
		double clock_left = -1;
		double next = 0;
		if (isBeside && isReady)
		{
			if (std::abs(button.Margin().Right + width) > .5)
			{
				Set(button, wux::FrameworkElement::MarginProperty(), winrt::box_value(wux::Thickness{ 0, 0, -width, 0 }));
				_Recheck();
			}
			clock_left = isLoose ? clock_goal : Values.ClockSide ? first - gap - content : last + gap;
			clock_left = std::max(0.0, std::min(space - content, clock_left + nudge(BlockClock)));
			next = std::round(clock_left - inset - (tray_left + layout(button, tray ? tray : root.as<wux::DependencyObject>())));
		}
		else if (isReady)
			clock_left = tray_left + layout(button, tray ? tray : root.as<wux::DependencyObject>()) + inset;

		std::vector<Spot> spots;
		for (const auto& part : parts)
		{
			if (!spots.empty() && part.Kind == BlockApps && spots.back().Kind == BlockApps)
			{
				double end = std::max(spots.back().Left + spots.back().Width, part.Goal + part.Width);
				spots.back().Left = std::min(spots.back().Left, part.Goal);
				spots.back().Width = end - spots.back().Left;
			}
			else
				spots.push_back({ part.Kind, part.Goal, part.Width });
		}
		if (isReady)
			spots.push_back({ BlockClock, clock_left, content });
		if (tray_width >= 1)
			spots.push_back({ BlockTray, tray_left, isReady && !isBeside ? clock_left - tray_left - 4 : tray_width });

		if (media_goal >= 0)
			spots.push_back({ BlockMedia, media_goal, media_width });
		double limit = space;
		for (bool isMoved = true; isMoved;)
		{
			isMoved = false;
			for (const auto& spot : spots)
				if (spot.Kind != BlockApps && spot.Left > last - .5 && spot.Left < limit && spot.Left + std::max(spot.Width, spot.Kind == BlockTray ? tray_width : 0) > limit - 80)
				{
					limit = spot.Left;
					isMoved = true;
				}
		}
		auto board = _FindRoot(strip);
		if (_arrange && board)
		{
			double monitor = _arrange->PlaceMonitor(strip, board, limit + nudge(BlockMonitor), last, isFree(BlockMonitor) && monitor_goal >= 0 ? std::max(0.0, monitor_goal + nudge(BlockMonitor)) : isFree(BlockMonitor) ? monitor_goal : -2);
			if (monitor >= 0)
			{
				spots.push_back({ BlockMonitor, monitor, 72 });
				if (!isFree(BlockMonitor))
					limit = monitor;
			}
		}
		if (_media)
		{
			std::vector<std::pair<double, double>> taken;
			for (const auto& spot : spots)
				if (spot.Kind != BlockMedia)
					taken.push_back({ spot.Left, spot.Left + (spot.Kind == BlockTray ? tray_width : spot.Width) });
			auto [place, wide] = _media->Place(strip, first, last, isBeside && !isLoose ? clock_left : -1, clock_left + content, limit, taken, isFree(BlockMedia) ? media_goal : -2, media_width, nudge(BlockMedia));
			if (wide > 0 && media_goal < 0)
				spots.push_back({ BlockMedia, place, wide });
		}
		if (_arrange && board)
			_arrange->Update(strip, board, tray, spots, space);

		_arrangement += std::wstring(_arrangement.empty() ? L"icons " : L" | icons ") + std::to_wstring(int(first)) + L" " + std::to_wstring(int(last));
		if (isBeside && isReady)
			_arrangement += L" clock " + std::to_wstring(int(std::round(clock_left))) + L" " + std::to_wstring(int(std::round(clock_left + content)));
		_arrangement += L" screen " + std::to_wstring(int(space));
		if (isReady)
			_FitPlate(button, inset, stack.ActualWidth(), isBeside ? !Values.ClockBell : !Values.TrayBell);
		if (!isBeside || !isReady)
			return;

		auto current = button.RenderTransform().try_as<wuxm::TranslateTransform>();
		double shown = current ? current.X() : 0;
		double shift = current ? winrt::unbox_value<double>(current.GetAnimationBaseValue(wuxm::TranslateTransform::XProperty())) : 0;
		if (current && std::abs(next - shift) < .5)
			return;

		_Recheck();
		if (!current)
		{
			current = wuxm::TranslateTransform();
			current.X(next);
			Set(button, wux::UIElement::RenderTransformProperty(), current);
			return;
		}

		current.X(next);
		bool isLeaving = isLoose || (Values.ClockSide ? next < shown : next > shown);
		if (isLeaving || !IsMotion(&Settings::MotionTaskbar) || std::abs(next - shown) > 300 || (_arrange && _arrange->IsEditing()))
			return;

		wuxm::Animation::CubicEase ease;
		ease.EasingMode(wuxm::Animation::EasingMode::EaseOut);
		wuxm::Animation::DoubleAnimation slide;
		slide.From(shown);
		slide.To(next);
		slide.EasingFunction(ease);
		slide.FillBehavior(wuxm::Animation::FillBehavior::Stop);
		slide.Duration(wux::DurationHelper::FromTimeSpan(std::chrono::milliseconds(240 * 100 / Values.MotionSpeed)));
		wuxm::Animation::Storyboard story;
		story.Children().Append(slide);
		wuxm::Animation::Storyboard::SetTarget(slide, current);
		wuxm::Animation::Storyboard::SetTargetProperty(slide, L"X");
		story.Begin();
	}


	void Shell::_PlaceSearchIcon(const wux::FrameworkElement& label)
	{
		auto parent = wuxm::VisualTreeHelper::GetParent(label);
		auto strip = parent ? parent.try_as<wuxc::Grid>() : nullptr;
		if (!strip)
			return;

		wux::FrameworkElement icon{ nullptr };
		wuxc::FontIcon glyph{ nullptr };
		for (const auto& child : strip.Children())
		{
			auto item = child.try_as<wux::FrameworkElement>();
			if (item && item.Name() == L"Icon")
				icon = item;
			else if (item && item.Name() == L"StyleSearchIcon")
				glyph = item.try_as<wuxc::FontIcon>();
		}
		if (!icon)
			return;

		DWORD isLightApps = 1;
		DWORD size = sizeof(isLightApps);
		RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &isLightApps, &size);

		int mode = WindowsMode(Values);
		if (!Values.Enabled || mode < 0 || bool(mode) == bool(isLightApps))
		{
			Unset(icon, wux::UIElement::OpacityProperty());
			if (glyph)
				glyph.Visibility(wux::Visibility::Collapsed);
			return;
		}

		if (!glyph)
		{
			glyph = wuxc::FontIcon();
			glyph.Name(L"StyleSearchIcon");
			glyph.Glyph(L"\uE721");
			glyph.FontFamily(wuxm::FontFamily(L"Segoe Fluent Icons, Segoe MDL2 Assets"));
			glyph.FontSize(15);
			glyph.IsHitTestVisible(false);
			glyph.HorizontalAlignment(icon.HorizontalAlignment());
			glyph.VerticalAlignment(wux::VerticalAlignment::Center);
			glyph.Margin(icon.Margin());
			wuxc::Grid::SetColumn(glyph, wuxc::Grid::GetColumn(icon));
			wuxc::Grid::SetRow(glyph, wuxc::Grid::GetRow(icon));
			strip.Children().Append(glyph);
		}

		uint8_t channel = mode ? 0 : 255;
		glyph.Foreground(Solid({ 255, channel, channel, channel }));
		glyph.Visibility(wux::Visibility::Visible);
		Set(icon, wux::UIElement::OpacityProperty(), Box(0));
	}

	void Shell::_WatchWindow()
	{
		if (_is_window_watched)
			return;

		auto window = wux::Window::Current();
		if (!window)
			return;

		_is_window_watched = true;
		window.VisibilityChanged(Guard([this](auto&&, const wu::Core::VisibilityChangedEventArgs& change)
		{
			if (change.Visible())
			{
				if (CurrentHost() == Host::Search)
					return;

				LASTINPUTINFO input{ sizeof(input) };
				if (GetLastInputInfo(&input))
				{
					OpenDelay = int(GetTickCount() - input.dwTime);
					if (OpenDelay > 500 && OpenDelay < 60000)
						Log(L"start opened " + std::to_wstring(OpenDelay) + L" ms after the last input");
				}

				PlayOpen();
				PostMessageW(_window, WM_APP + 3, 0, 0);
				_attach_attempts = 0;
				SetTimer(_window, 7, 80, nullptr);
			}
			else if (_panel)
				_panel->Close(false);
		}));
	}

	void Shell::Defer(std::function<void()> action)
	{
		_deferred.push_back(std::move(action));
		PostMessageW(_window, WM_APP + 4, 0, 0);
	}

	bool Shell::IsTracked(Role role) const
	{
		return std::any_of(_tracked.begin(), _tracked.end(), [role](const Tracked& item) { return item.Kind == role && item.Element.get(); });
	}

	void Shell::PlayOpen()
	{
		wux::UIElement body{ nullptr };
		for (const auto& item : _tracked)
			if (item.Kind == Role::StartBody)
				if (auto element = item.Element.get(); element && element.ActualWidth() > 0)
					body = element;
		if (!body)
			return;

		if (!IsMotion(&Settings::MotionStart) || Values.OpenStyle == 0 || Values.OpenStyle == 8)
			return motion::Rest(body);

		float amount = Values.MotionIntensity / 100.f;
		float distance = Values.OpenDistance * amount;
		wfn::float3 offset{ 0, 0, 0 };
		float scale = 1;
		if (Values.OpenStyle == 2)
			offset.y = distance;
		else if (Values.OpenStyle == 3)
			offset.y = -distance;
		else if (Values.OpenStyle == 4)
			offset.x = distance;
		else if (Values.OpenStyle == 5)
			offset.x = -distance;
		else if (Values.OpenStyle == 6)
			scale = std::max(.5f, 1 - distance / 300);
		else if (Values.OpenStyle == 7)
			scale = 1 + distance / 300;

		motion::Enter(body, offset, scale, Values.OpenTime, Values.OpenFade || Values.OpenStyle == 1 ? 0.f : 1.f, Values.MotionSpeed / 100.f, Values.OpenEasing);
	}

	void Shell::_PlaceStart(const wux::FrameworkElement& element)
	{
		auto parent = wuxm::VisualTreeHelper::GetParent(element).try_as<wux::FrameworkElement>();
		if (!Values.Enabled || !Values.OpenPlace || !parent)
			return Unset(element, wux::UIElement::RenderTransformProperty());

		double space = parent.ActualHeight();
		double height = element.ActualHeight();
		if (space < 1 || height < 1)
			return;

		auto current = element.RenderTransform().try_as<wuxm::TranslateTransform>();
		double top = element.ActualOffset().y;
		double next = std::round((space - height) / 2 - top);
		if (current && std::abs(current.Y() - next) < .5)
			return;

		wuxm::TranslateTransform moved;
		moved.Y(next);
		Set(element, wux::UIElement::RenderTransformProperty(), moved);
	}


	void Shell::_WriteReport()
	{
		if (CurrentHost() != Host::Explorer)
			return;

		auto read = [](const wchar_t* name)
		{
			wchar_t text[64]{};
			DWORD number = 0;
			DWORD type = 0;
			DWORD size = sizeof(text);
			const wchar_t* folder = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";
			if (RegGetValueW(HKEY_LOCAL_MACHINE, folder, name, RRF_RT_REG_SZ, nullptr, text, &size) == ERROR_SUCCESS)
				return std::wstring(text);
			size = sizeof(number);
			RegGetValueW(HKEY_LOCAL_MACHINE, folder, name, RRF_RT_REG_DWORD, &type, &number, &size);
			return std::to_wstring(number);
		};
		auto measure = [](const wux::FrameworkElement& element)
		{
			auto offset = element.ActualOffset();
			return std::wstring(winrt::get_class_name(element)) + L" x " + std::to_wstring(int(offset.x)) + L" w " + std::to_wstring(int(element.ActualWidth())) + L" h " + std::to_wstring(int(element.ActualHeight()));
		};

		std::wstring text = L"Windows " + read(L"DisplayVersion") + L" " + read(L"CurrentBuild") + L"." + read(L"UBR") + L" monitors " + std::to_wstring(GetSystemMetrics(SM_CMONITORS)) + L"\r\n";
		text += L"clock " + std::to_wstring(Values.ClockPosition) + L" widget " + std::to_wstring(Values.MediaWidget) + L" place " + std::to_wstring(Values.MediaPlace) + (_media ? L" " + _media->Describe() : L"") + L"\r\n" + _arrangement + L"\r\n";

		auto items = _tracked;
		for (const auto& item : items)
		{
			auto element = item.Element.get();
			if (!element || (item.Kind != Role::TaskbarStrip && item.Kind != Role::TaskbarTray))
				continue;

			text += item.Kind == Role::TaskbarStrip ? L"row\r\n" : L"tray\r\n";
			for (wux::DependencyObject node = element; node; node = wuxm::VisualTreeHelper::GetParent(node))
				if (auto part = node.try_as<wux::FrameworkElement>())
					text += L"  in " + measure(part) + L"\r\n";
			auto inner = item.Kind == Role::TaskbarTray && wuxm::VisualTreeHelper::GetChildrenCount(element) ? wuxm::VisualTreeHelper::GetChild(element, 0) : element;
			for (int index = 0; index < wuxm::VisualTreeHelper::GetChildrenCount(inner); index++)
				if (auto part = wuxm::VisualTreeHelper::GetChild(inner, index).try_as<wux::FrameworkElement>())
					text += L"  has " + measure(part) + (part.RenderTransform().try_as<wuxm::TranslateTransform>() ? L" moved " + std::to_wstring(int(part.RenderTransform().as<wuxm::TranslateTransform>().X())) : L"") + (part.Visibility() == wux::Visibility::Visible ? L"" : L" hidden") + L" at " + std::to_wstring(int(part.TransformToVisual(nullptr).TransformPoint({ 0, 0 }).X)) + L"\r\n";
		}

		text += L"corrections " + std::to_wstring(_corrections) + L"\r\n";
		std::string log;
		if (ReadAll(RootFolder() + L"\\data\\shell-0.log", log, 4 << 20))
		{
			std::vector<std::string> lines;
			for (size_t start = 0; start < log.size();)
			{
				size_t end = std::min(log.find('\n', start), log.size());
				auto line = log.substr(start, end - start);
				if (line.find("failed") != std::string::npos || line.find("corrected") != std::string::npos)
					lines.push_back(line);
				start = end + 1;
			}
			for (size_t index = lines.size() > 8 ? lines.size() - 8 : 0; index < lines.size(); index++)
				text += Widen(lines[index]) + L"\n";
		}

		if (text == _report)
			return;
		_report = text;
		WriteAll(RootFolder() + L"\\data\\layout.txt", Narrow(text));
	}

	void Shell::_DumpAll()
	{
		DeleteFileW((RootFolder() + L"\\data\\tree-" + std::to_wstring(int(CurrentHost())) + L"-" + std::to_wstring(GetCurrentThreadId()) + L".txt").c_str());

		if (!_arrangement.empty())
			Log(_arrangement);
		if (_arrange)
			Log(_arrange->Describe());
		for (const auto& item : _tracked)
		{
			auto strip = CurrentHost() == Host::Explorer && item.Kind == Role::TaskbarStrip ? item.Element.get() : nullptr;
			auto top = strip ? FindTop(strip).try_as<wux::UIElement>() : nullptr;
			if (!top)
				continue;

			auto place = [&](const wux::FrameworkElement& element) { return double(element.TransformToVisual(top).TransformPoint({ 0, 0 }).X); };
			double first = 1e9;
			double last = -1e9;
			for (int index = 0; index < wuxm::VisualTreeHelper::GetChildrenCount(strip); index++)
			{
				auto part = wuxm::VisualTreeHelper::GetChild(strip, index).try_as<wux::FrameworkElement>();
				if (!part || part.ActualWidth() < 1 || part.ActualOffset().x < -1000 || part.Visibility() == wux::Visibility::Collapsed)
					continue;
				auto name = winrt::get_class_name(part);
				if (name != L"Taskbar.TaskListButton" && name != L"Taskbar.ExperienceToggleButton")
					continue;
				first = std::min(first, place(part));
				last = std::max(last, place(part) + part.ActualWidth());
			}
			std::wstring text = L"actual icons " + std::to_wstring(int(first)) + L" " + std::to_wstring(int(last));
			for (const auto& other : _tracked)
				if (auto time = other.Kind == Role::ClockTime ? other.Element.get() : nullptr; time && FindTop(time) == top)
					if (auto stack = wuxm::VisualTreeHelper::GetParent(time).try_as<wux::FrameworkElement>())
						text += L" clock " + std::to_wstring(int(place(stack))) + L" " + std::to_wstring(int(place(stack) + stack.ActualWidth()));
			if (auto root = _FindRoot(strip))
				for (const auto& child : root.Children())
					if (auto widget = child.try_as<wux::FrameworkElement>(); widget && widget.Name() == L"StyleMedia" && widget.Visibility() == wux::Visibility::Visible)
						text += L" media " + std::to_wstring(int(place(widget))) + L" " + std::to_wstring(int(place(widget) + widget.ActualWidth()));
			Log(text);
		}
		Log(L"tracked " + std::to_wstring(_tracked.size()) + L" overrides " + std::to_wstring(_overrides.size()));

		std::vector<void*> seen;
		for (auto& item : _tracked)
		{
			auto element = item.Element.get();
			if (!element)
				continue;

			auto top = FindTop(element);
			void* key = winrt::get_abi(top);
			if (std::find(seen.begin(), seen.end(), key) != seen.end())
				continue;

			seen.push_back(key);
			Dump(top, L"root");
		}
	}

	void Shell::Dump(const wux::DependencyObject& root, const std::wstring& label)
	{
		std::wstring text = L"== " + label + L"\r\n";

		auto describe = [](const wf::IInspectable& value) -> std::wstring
		{
			if (!value)
				return L"-";
			if (auto solid = value.try_as<wuxm::SolidColorBrush>())
			{
				auto color = solid.Color();
				wchar_t code[32];
				swprintf(code, 32, L"#%02X%02X%02X%02X*%.2f", color.A, color.R, color.G, color.B, solid.Opacity());
				return code;
			}
			return std::wstring(winrt::get_class_name(value));
		};

		std::function<void(const wux::DependencyObject&, int)> walk = [&](const wux::DependencyObject& node, int depth)
		{
			text += std::wstring(depth, L' ') + std::wstring(winrt::get_class_name(node));
			if (auto element = node.try_as<wux::FrameworkElement>())
			{
				if (!element.Name().empty())
					text += L"#" + std::wstring(element.Name());
				text += L" " + std::to_wstring(int(element.ActualWidth())) + L"x" + std::to_wstring(int(element.ActualHeight()));
				if (element.Visibility() == wux::Visibility::Collapsed)
					text += L" collapsed";
				auto spaced = [&](const wchar_t* label, wux::Thickness value)
				{
					if (value.Left || value.Top || value.Right || value.Bottom)
						text += std::wstring(L" ") + label + L"=" + std::to_wstring(int(value.Left)) + L"," + std::to_wstring(int(value.Top)) + L"," + std::to_wstring(int(value.Right)) + L"," + std::to_wstring(int(value.Bottom));
				};
				spaced(L"margin", element.Margin());
				if (auto grid = element.try_as<wuxc::Grid>())
					spaced(L"padding", grid.Padding());
				if (auto control = element.try_as<wuxc::Control>())
					spaced(L"padding", control.Padding());
				if (auto stack = element.try_as<wuxc::StackPanel>(); stack && stack.Spacing())
					text += L" spacing=" + std::to_wstring(stack.Spacing());
				if (element.MinWidth())
					text += L" minwidth=" + std::to_wstring(int(element.MinWidth()));
				if (element.Opacity() != 1)
					text += L" opacity=" + std::to_wstring(element.Opacity());
				auto id = wux::Automation::AutomationProperties::GetAutomationId(element);
				if (!id.empty())
					text += L" id=" + std::wstring(id);
				if (depth && element.RequestedTheme() != wux::ElementTheme::Default)
					text += L" theme=" + std::to_wstring(int(element.RequestedTheme()));
			}
			if (auto border = node.try_as<wuxc::Border>())
				text += L" bg=" + describe(border.Background()) + L" line=" + describe(border.BorderBrush());
			else if (auto control = node.try_as<wuxc::Control>())
				text += L" bg=" + describe(control.Background());
			else if (auto panel = node.try_as<wuxc::Panel>())
				text += L" bg=" + describe(panel.Background());
			else if (auto shape = node.try_as<wuxs::Shape>())
				text += L" fill=" + describe(shape.Fill());
			else if (auto block = node.try_as<wuxc::TextBlock>())
				text += L" ink=" + describe(block.Foreground()) + L" text=" + std::wstring(block.Text());
			text += L"\r\n";

			for (int index = 0; index < wuxm::VisualTreeHelper::GetChildrenCount(node); index++)
				walk(wuxm::VisualTreeHelper::GetChild(node, index), depth + 1);
		};
		walk(root, 0);

		std::wstring path = RootFolder() + L"\\data\\tree-" + std::to_wstring(int(CurrentHost())) + L"-" + std::to_wstring(GetCurrentThreadId()) + L".txt";
		std::string data = Narrow(text);
		HANDLE file = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr);
		if (file == INVALID_HANDLE_VALUE)
			return;
		DWORD count = 0;
		WriteFile(file, data.data(), DWORD(data.size()), &count, nullptr);
		CloseHandle(file);
	}
}
