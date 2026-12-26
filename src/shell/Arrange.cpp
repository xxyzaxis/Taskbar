#include "Arrange.h"

namespace app
{
	static wuxm::SolidColorBrush Paint(wu::Color color, uint8_t alpha)
	{
		color.A = alpha;
		return wuxm::SolidColorBrush(color);
	}

	static void Dress(wuxc::TextBlock block, double size, uint8_t alpha, bool isLight)
	{
		uint8_t channel = isLight ? 0 : 255;
		block.FontFamily(wuxm::FontFamily(L"Segoe UI Variable Text, Segoe UI"));
		block.FontSize(size);
		block.Foreground(wuxm::SolidColorBrush({ alpha, channel, channel, channel }));
	}

	Arrange::Arrange(Shell* shell, HWND window) : _shell(shell), _window(window)
	{
	}

	bool Arrange::IsEditing() const
	{
		return _is_editing;
	}

	Arrange::Board& Arrange::_Board(const wux::FrameworkElement& strip, const wuxc::Grid& root)
	{
		for (auto& board : _boards)
			if (!board.Strip.get() && board.Root.get())
				_Clear(board);
		std::erase_if(_boards, [](const Board& board) { return !board.Strip.get() || !board.Root.get(); });
		for (auto& board : _boards)
			if (board.Strip.get() == strip)
				return board;

		Board board;
		board.Strip = winrt::make_weak(strip);
		board.Root = winrt::make_weak(root);

		board.Monitor = wuxc::StackPanel();
		board.Monitor.Name(L"StyleMonitor");
		board.Monitor.HorizontalAlignment(wux::HorizontalAlignment::Left);
		board.Monitor.VerticalAlignment(wux::VerticalAlignment::Center);
		board.Monitor.Width(72);
		board.Monitor.Visibility(wux::Visibility::Collapsed);
		board.Monitor.IsHitTestVisible(false);
		wuxc::Grid::SetColumnSpan(board.Monitor, 16);
		wuxc::Grid::SetRowSpan(board.Monitor, 16);
		wuxc::Canvas::SetZIndex(board.Monitor, 50);
		wux::Automation::AutomationProperties::SetName(board.Monitor, L"System monitor");
		for (int index = 0; index < 2; index++)
			board.Monitor.Children().Append(wuxc::TextBlock());
		root.Children().Append(board.Monitor);

		_is_idle = false;
		_boards.push_back(board);
		return _boards.back();
	}

	void Arrange::_Clear(Board& board)
	{
		try
		{
			auto root = board.Root.get();
			uint32_t index = 0;
			if (root && root.Children().IndexOf(board.Monitor, index))
				root.Children().RemoveAt(index);
			if (root && board.Cover && root.Children().IndexOf(board.Cover, index))
				root.Children().RemoveAt(index);
		}
		catch (...)
		{
		}
	}

	void Arrange::Apply()
	{
		const auto& values = _shell->Values;
		if (_is_editing && !values.Enabled)
			Stop();
		if (!values.Enabled)
			for (const auto& board : _boards)
				if (auto strip = board.Strip.get())
					Hide(strip);

		if (values.Enabled && values.MonitorWidget)
		{
			SetTimer(_window, 15, values.MonitorPace * 1000, nullptr);
			if (!_total_time)
				Measure();
		}
		else
			KillTimer(_window, 15);

		if (values.Enabled && values.IdleFade)
			SetTimer(_window, 14, 400, nullptr);
		else
		{
			KillTimer(_window, 14);
			_SetIdle(false);
		}
	}

	void Arrange::Measure()
	{
		FILETIME idle{}, kernel{}, user{};
		GetSystemTimes(&idle, &kernel, &user);
		auto number = [](const FILETIME& time) { return (ULONGLONG(time.dwHighDateTime) << 32) | time.dwLowDateTime; };
		ULONGLONG rest = number(idle);
		ULONGLONG total = number(kernel) + number(user);
		if (_total_time && total > _total_time)
			_cpu = int(std::lround(100.0 * (1 - double(rest - _idle_time) / double(total - _total_time))));
		_cpu = std::max(0, std::min(100, _cpu));
		_idle_time = rest;
		_total_time = total;

		MEMORYSTATUSEX memory{};
		memory.dwLength = sizeof(memory);
		GlobalMemoryStatusEx(&memory);
		_memory = int(memory.dwMemoryLoad);

		const auto& values = _shell->Values;
		bool isLight = WindowsMode(values) == 1;
		for (auto& board : _boards)
		{
			try
			{
				auto first = board.Monitor.Children().GetAt(0).as<wuxc::TextBlock>();
				auto second = board.Monitor.Children().GetAt(1).as<wuxc::TextBlock>();
				auto write = [](const wuxc::TextBlock& block, const std::wstring& text)
				{
					if (block.Text() != text)
						block.Text(winrt::hstring(text));
				};
				write(first, L"CPU  " + std::to_wstring(_cpu) + L"%");
				write(second, L"RAM  " + std::to_wstring(_memory) + L"%");
				int shade = isLight + values.MonitorCpu * 2 + values.MonitorMemory * 4;
				if (winrt::unbox_value_or<int>(board.Monitor.Tag(), -1) == shade)
					continue;
				board.Monitor.Tag(winrt::box_value(shade));
				Dress(first, 12, 255, isLight);
				Dress(second, 12, values.MonitorCpu ? 170 : 255, isLight);
				first.Visibility(values.MonitorCpu ? wux::Visibility::Visible : wux::Visibility::Collapsed);
				second.Visibility(values.MonitorMemory ? wux::Visibility::Visible : wux::Visibility::Collapsed);
			}
			catch (...)
			{
			}
		}
	}

	double Arrange::PlaceMonitor(const wux::FrameworkElement& strip, const wuxc::Grid& root, double limit, double last, double goal)
	{
		const auto& values = _shell->Values;
		auto& board = _Board(strip, root);
		bool isShown = values.Enabled && values.MonitorWidget && (values.MonitorCpu || values.MonitorMemory) && (goal > -2 ? goal >= 0 : limit - 80 > last);
		auto visibility = isShown ? wux::Visibility::Visible : wux::Visibility::Collapsed;
		if (board.Monitor.Visibility() != visibility)
		{
			board.Monitor.Visibility(visibility);
			if (isShown)
				Measure();
		}
		if (!isShown)
			return -1;

		double left = goal >= 0 ? goal : limit - 80;
		if (std::abs(board.Monitor.Margin().Left - left) > .5)
			board.Monitor.Margin({ left, 0, 0, 0 });
		return left;
	}

	void Arrange::Update(const wux::FrameworkElement& strip, const wuxc::Grid& root, const wux::FrameworkElement& tray, const std::vector<Spot>& spots, double space)
	{
		auto& board = _Board(strip, root);
		if (tray)
			board.Tray = winrt::make_weak(tray);
		board.Spots = spots;
		board.Space = space;
		std::vector<double> shape;
		for (const auto& spot : spots)
			if (spot.Kind == BlockStart || spot.Kind == BlockApps)
				shape.insert(shape.end(), { spot.Left, spot.Width });
		bool isChanged = shape.size() != board.Shape.size();
		for (size_t index = 0; !isChanged && index < shape.size(); index++)
			isChanged = std::abs(shape[index] - board.Shape[index]) > 2;
		if (isChanged)
		{
			if (_is_editing && _held < 0 && !board.Shape.empty())
				board.Quiet = GetTickCount64() + 550;
			board.Shape = shape;
		}
		_PlaceIslands(board);
		_PlaceHandles(board);
	}

	void Arrange::Hide(const wux::FrameworkElement& strip)
	{
		for (auto& board : _boards)
		{
			if (board.Strip.get() != strip)
				continue;

			board.Spots.clear();
			board.Monitor.Visibility(wux::Visibility::Collapsed);
			for (auto& island : board.Islands)
				island.Visibility(wux::Visibility::Collapsed);
			if (board.Cover)
				board.Cover.Visibility(wux::Visibility::Collapsed);
		}
	}

	std::wstring Arrange::Describe() const
	{
		std::wstring text = std::wstring(L"blocks edit ") + (_is_editing ? L"1" : L"0") + L" bar " + (_bar && _bar.IsOpen() ? L"1" : L"0");
		static const wchar_t* keys[] = { L"start", L"search", L"taskview", L"widgets", L"apps", L"clock", L"tray", L"media", L"monitor" };
		for (const auto& board : _boards)
			for (const auto& spot : board.Spots)
				text += std::wstring(L" ") + keys[spot.Kind] + L" " + std::to_wstring(int(std::lround(spot.Left))) + L" " + std::to_wstring(int(std::lround(spot.Width)));
		return text;
	}

	void Arrange::_PlaceIslands(Board& board)
	{
		const auto& values = _shell->Values;
		std::vector<std::pair<double, double>> ranges;
		if (values.Enabled && values.IslandStyle == 2)
			ranges.push_back({ 6, board.Space - 6 });
		else if (values.Enabled && values.IslandStyle == 1)
		{
			auto spots = board.Spots;
			std::sort(spots.begin(), spots.end(), [](const Spot& a, const Spot& b) { return a.Left < b.Left; });
			for (const auto& spot : spots)
			{
				double left = std::max(2.0, spot.Left - 6);
				auto tray = spot.Kind == BlockTray ? board.Tray.get() : nullptr;
				double right = std::min(board.Space - 2, spot.Left + std::max(spot.Width, tray ? tray.ActualWidth() - 10 : 0) + 6);
				if (!ranges.empty() && left <= ranges.back().second + 8)
					ranges.back().second = std::max(ranges.back().second, right);
				else
					ranges.push_back({ left, right });
			}
		}

		auto strip = board.Strip.get();
		auto host = strip ? wuxm::VisualTreeHelper::GetParent(strip).try_as<wuxc::Panel>() : nullptr;
		uint32_t index = 0;
		while (host && board.Islands.size() < ranges.size() && host.Children().IndexOf(strip, index))
		{
			wuxc::Border island;
			island.Name(L"StyleIsland");
			island.HorizontalAlignment(wux::HorizontalAlignment::Left);
			island.VerticalAlignment(wux::VerticalAlignment::Stretch);
			island.IsHitTestVisible(false);
			wuxc::Grid::SetColumnSpan(island, 16);
			wuxc::Grid::SetRowSpan(island, 16);
			host.Children().InsertAt(index, island);
			board.Islands.push_back(island);
			_is_idle = false;
		}

		auto color = ParseColor(values.IslandColor.empty() ? L"#000000" : values.IslandColor, uint8_t(values.IslandOpacity * 255 / 100));
		for (size_t item = 0; item < board.Islands.size(); item++)
		{
			auto& island = board.Islands[item];
			if (item >= ranges.size())
			{
				island.Visibility(wux::Visibility::Collapsed);
				continue;
			}

			island.Visibility(wux::Visibility::Visible);
			wux::Thickness margin{ std::round(ranges[item].first), double(values.IslandInset), 0, double(values.IslandInset) };
			double width = std::round(ranges[item].second - ranges[item].first);
			auto old = island.Margin();
			if (std::abs(old.Left - margin.Left) > .5 || old.Top != margin.Top)
				island.Margin(margin);
			if (std::isnan(island.Width()) || std::abs(island.Width() - width) > .5)
				island.Width(width);
			auto brush = island.Background().try_as<wuxm::SolidColorBrush>();
			if (!brush || brush.Color() != color)
				island.Background(wuxm::SolidColorBrush(color));
			if (island.CornerRadius().TopLeft != values.IslandRadius)
				island.CornerRadius(wux::CornerRadiusHelper::FromUniformRadius(values.IslandRadius));
			double line = values.IslandOutline ? values.OutlineSize : 0;
			if (island.BorderThickness().Left != line)
				island.BorderThickness(wux::ThicknessHelper::FromUniformLength(line));
			if (line)
				island.BorderBrush(_shell->OutlineBrush());
		}
	}

	void Arrange::Toggle()
	{
		if (_is_editing)
			return Stop();
		if (!_shell->Values.Enabled)
			return;

		DWORD id = 0;
		GetWindowThreadProcessId(GetForegroundWindow(), &id);
		wchar_t path[1024]{};
		DWORD size = 1024;
		if (HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id))
		{
			QueryFullProcessImageNameW(process, 0, path, &size);
			CloseHandle(process);
		}
		if (wcsstr(path, L"StartMenuExperienceHost") || wcsstr(path, L"SearchHost"))
		{
			INPUT keys[2]{};
			for (auto& key : keys)
			{
				key.type = INPUT_KEYBOARD;
				key.ki.wVk = VK_ESCAPE;
			}
			keys[1].ki.dwFlags = KEYEVENTF_KEYUP;
			SendInput(2, keys, sizeof(INPUT));
		}

		else
			_front = GetForegroundWindow();

		_is_editing = true;
		_history.clear();
		_held = -1;
		_since = GetTickCount64();
		_SetIdle(false);
		SetTimer(_window, 13, 100, nullptr);
		RegisterHotKey(_window, 13, MOD_NOREPEAT, VK_ESCAPE);
		PostMessageW(_window, WM_APP + 6, 0, 0);
	}

	void Arrange::Stop()
	{
		if (!_is_editing)
			return;

		if (std::exchange(_held, -1) >= 0 && _is_moved)
			_shell->Commit(_shell->Values);
		_is_editing = false;
		KillTimer(_window, 13);
		UnregisterHotKey(_window, 13);
		for (auto& board : _boards)
			try
			{
				if (board.Cover)
					board.Cover.Visibility(wux::Visibility::Collapsed);
			}
			catch (...)
			{
			}
		try
		{
			if (_bar)
				_bar.Hide();
		}
		catch (...)
		{
		}
		_bar = nullptr;
		_note = nullptr;
		wchar_t name[64]{};
		GetClassNameW(_front, name, 64);
		SetForegroundWindow(IsWindow(_front) && !wcsstr(name, L"TrayWnd") ? _front : GetShellWindow());
		_front = nullptr;
		PostMessageW(_window, WM_APP + 6, 0, 0);
	}

	void Arrange::Tick()
	{
		for (auto& board : _boards)
			if (_is_editing && board.Quiet)
			{
				if (GetTickCount64() >= board.Quiet)
					board.Quiet = 0;
				_PlaceHandles(board);
			}

		if (!_is_editing)
		{
			KillTimer(_window, 13);
			return;
		}

		ULONGLONG age = GetTickCount64() - _since;
		bool isEscape = GetAsyncKeyState(VK_ESCAPE) & 0x8001;
		if (age > 900 && isEscape)
			return Stop();
		if (age > 500 && _held < 0 && (!_bar || !_bar.IsOpen()))
			_OpenBar();
	}

	wuxc::Button Arrange::_Button(const wchar_t* text, std::function<void()> action)
	{
		bool isLight = WindowsMode(_shell->Values) == 1;
		uint8_t channel = isLight ? 0 : 255;
		wuxc::TextBlock label;
		label.Text(text);
		Dress(label, 13, 255, isLight);

		wuxc::Button button;
		button.Content(label);
		button.Padding({ 12, 5, 12, 6 });
		button.CornerRadius({ 4, 4, 4, 4 });
		button.BorderThickness({});
		button.Background(wuxm::SolidColorBrush({ 24, channel, channel, channel }));
		button.IsTabStop(false);
		wux::Automation::AutomationProperties::SetName(button, text);
		button.Click(Guard([action](auto&&, auto&&) { action(); }));
		return button;
	}

	void Arrange::_OpenBar()
	{
		wux::FrameworkElement target{ nullptr };
		for (auto& board : _boards)
			if (!target && board.Cover && board.Cover.Visibility() == wux::Visibility::Visible)
				target = board.Cover;
		if (!target)
			return;

		const auto& values = _shell->Values;
		_note = wuxc::TextBlock();
		Dress(_note, 13, 200, WindowsMode(values) == 1);
		_note.VerticalAlignment(wux::VerticalAlignment::Center);
		_note.Width(380);
		_note.TextTrimming(wux::TextTrimming::CharacterEllipsis);
		_Describe(-1);

		wuxc::StackPanel row;
		row.Orientation(wuxc::Orientation::Horizontal);
		row.Spacing(8);
		row.Children().Append(_note);
		row.Children().Append(_Button(L"Undo", [this]
		{
			if (_history.empty())
				return;
			auto next = _shell->Values;
			const auto& old = _history.back();
			for (const auto& block : Blocks())
			{
				next.*block.Hold = old.*block.Hold;
				next.*block.Spot = old.*block.Spot;
				if (block.Join)
				{
					next.*block.Join = old.*block.Join;
					next.*block.Turn = old.*block.Turn;
				}
			}
			_history.pop_back();
			_shell->Commit(next);
		}));
		row.Children().Append(_Button(L"Reset", [this]
		{
			_history.push_back(_shell->Values);
			auto next = _shell->Values;
			for (const auto& block : Blocks())
				ClearPlace(next, block);
			_shell->Commit(next);
		}));
		row.Children().Append(_Button(L"Done", [this] { _shell->Defer([this] { Stop(); }); }));

		wux::Style style{ winrt::xaml_typename<wuxc::FlyoutPresenter>() };
		auto set = [&](const wux::DependencyProperty& property, const wf::IInspectable& value) { style.Setters().Append(wux::Setter(property, value)); };
		set(wuxc::Control::BackgroundProperty(), wuxm::SolidColorBrush(ParseColor(values.StartColor, 255)));
		set(wuxc::Control::BorderBrushProperty(), _shell->OutlineBrush());
		set(wuxc::Control::BorderThicknessProperty(), winrt::box_value(wux::ThicknessHelper::FromUniformLength(1)));
		set(wuxc::Control::PaddingProperty(), winrt::box_value(wux::Thickness{ 16, 10, 10, 10 }));
		set(wux::FrameworkElement::MaxWidthProperty(), winrt::box_value(900.0));
		set(wux::FrameworkElement::MinHeightProperty(), winrt::box_value(0.0));

		_bar = wuxc::Flyout();
		_bar.Content(row);
		_bar.FlyoutPresenterStyle(style);
		_bar.ShouldConstrainToRootBounds(false);
		_bar.OverlayInputPassThroughElement(target);
		_bar.Closing(Guard([this](const wf::IInspectable& sender, const wuxcp::FlyoutBaseClosingEventArgs& event)
		{
			if (_is_editing && _bar && sender == _bar)
				event.Cancel(true);
		}));

		wuxcp::FlyoutShowOptions options;
		options.Placement(wuxcp::FlyoutPlacementMode::Top);
		options.ShowMode(wuxcp::FlyoutShowMode::Transient);
		_bar.ShowAt(target, options);
	}

	void Arrange::_Describe(int kind)
	{
		if (!_note)
			return;
		if (kind < 0)
			return _note.Text(L"Drag the clock or a widget to a side, the icons or the tray");

		if (Blocks()[kind].Join)
		{
			static const wchar_t* names[] = { L"automatic", L"left edge", L"left of app icons", L"right of app icons", L"beside tray icons" };
			int zone = JoinOf(_shell->Values, kind);
			std::wstring line = std::wstring(Blocks()[kind].Name) + L": " + (_shell->Values.*Blocks()[kind].Hold && !zone ? L"exact position" : names[zone]);
			return _note.Text(winrt::hstring(line));
		}

		int anchor = _shell->Values.*Blocks()[kind].Hold;
		int place = _shell->Values.*Blocks()[kind].Spot;
		std::wstring text = std::wstring(Blocks()[kind].Name) + L": ";
		text += anchor == 0 ? L"automatic" : anchor == 2 && place == 0 ? L"centered" : std::to_wstring(std::abs(place)) + (anchor == 1 ? L" px from left" : anchor == 3 ? L" px from right" : place < 0 ? L" px left of center" : L" px right of center");
		_note.Text(winrt::hstring(text));
	}

	void Arrange::_BuildCover(Board& board)
	{
		auto root = board.Root.get();
		board.Cover = wuxc::Canvas();
		board.Cover.Name(L"StyleCover");
		board.Cover.Background(wuxm::SolidColorBrush({ 60, 0, 0, 0 }));
		wuxc::Grid::SetColumnSpan(board.Cover, 16);
		wuxc::Grid::SetRowSpan(board.Cover, 16);
		wuxc::Canvas::SetZIndex(board.Cover, 200);
		wux::Automation::AutomationProperties::SetName(board.Cover, L"Arrange taskbar");
		board.Cover.RightTapped(Guard([](auto&&, const wux::Input::RightTappedRoutedEventArgs& event) { event.Handled(true); }));
		board.Cover.PointerWheelChanged(Guard([](auto&&, const wux::Input::PointerRoutedEventArgs& event) { event.Handled(true); }));

		void* key = winrt::get_abi(board.Strip.get());
		auto accent = AccentColor(_shell->Values);
		for (int kind = 0; kind < BlockCount; kind++)
		{
			wuxc::Border handle;
			handle.Height(44);
			handle.CornerRadius({ 6, 6, 6, 6 });
			handle.BorderThickness(wux::ThicknessHelper::FromUniformLength(1.5));
			handle.BorderBrush(Paint(accent, 255));
			handle.Background(Paint(accent, 45));
			handle.Visibility(wux::Visibility::Collapsed);
			wuxc::Canvas::SetTop(handle, 2);
			wux::Automation::AutomationProperties::SetName(handle, Blocks()[kind].Name);
			wuxc::ToolTipService::SetToolTip(handle, winrt::box_value(Blocks()[kind].Name));

			handle.PointerEntered(Guard([this, kind](auto&&, auto&&)
			{
				if (_held < 0)
					_Describe(kind);
			}));
			handle.PointerPressed(Guard([this, kind](const wf::IInspectable& sender, const wux::Input::PointerRoutedEventArgs& event)
			{
				auto item = sender.as<wuxc::Border>();
				if (_held >= 0 || !item.CapturePointer(event.Pointer()))
					return;
				_held = kind;
				for (auto& other : _boards)
					other.Rest = other.Spots;
				_is_moved = false;
				_grip = event.GetCurrentPoint(item).Position().X - (kind == BlockClock || kind == BlockMonitor ? 6 : 0);
				_Describe(kind);
				event.Handled(true);
			}));
			handle.PointerMoved(Guard([this, kind, key, cover = winrt::make_weak(board.Cover), begin = winrt::make_weak(handle)](auto&&, const wux::Input::PointerRoutedEventArgs& event)
			{
				auto area = cover.get();
				auto item = begin.get();
				if (_held != kind || !area || !item)
					return;
				double left = event.GetCurrentPoint(area).Position().X - _grip;
				if (!_is_moved && std::abs(left - wuxc::Canvas::GetLeft(item) - (kind == BlockClock || kind == BlockMonitor ? 6 : 0)) < 4)
					return;
				if (!_is_moved)
					_history.push_back(_shell->Values);
				_is_moved = true;
				_Drag(key, kind, event.GetCurrentPoint(area).Position().X);
				event.Handled(true);
			}));
			auto finish = Guard([this, kind](auto&&, auto&&)
			{
				if (_held != kind)
					return;
				_held = -1;
				for (auto& item : _boards)
					if (item.Guide)
						item.Guide.Visibility(wux::Visibility::Collapsed);
				if (_is_moved)
					_shell->Commit(_shell->Values);
			});
			handle.PointerReleased(Guard([this, finish, kind, key, cover = winrt::make_weak(board.Cover)](const wf::IInspectable& sender, const wux::Input::PointerRoutedEventArgs& event)
			{
				if (auto area = cover.get(); area && _held == kind && _is_moved)
					_Drag(key, kind, event.GetCurrentPoint(area).Position().X);
				finish(sender, event);
				sender.as<wuxc::Border>().ReleasePointerCaptures();
				event.Handled(true);
			}));
			handle.PointerCaptureLost(finish);
			handle.DoubleTapped(Guard([this, kind](auto&&, const wux::Input::DoubleTappedRoutedEventArgs& event)
			{
				_history.push_back(_shell->Values);
				auto next = _shell->Values;
				ClearPlace(next, Blocks()[kind]);
				_shell->Commit(next);
				_Describe(kind);
				event.Handled(true);
			}));

			board.Cover.Children().Append(handle);
			board.Handles.push_back(handle);
		}

		board.Guide = wuxs::Rectangle();
		board.Guide.Width(2);
		board.Guide.Height(48);
		board.Guide.Fill(wuxm::SolidColorBrush({ 255, 255, 255, 255 }));
		board.Guide.IsHitTestVisible(false);
		wuxc::Canvas::SetZIndex(board.Guide, 6000);
		board.Guide.Visibility(wux::Visibility::Collapsed);
		board.Cover.Children().Append(board.Guide);
		root.Children().Append(board.Cover);
	}

	void Arrange::_PlaceHandles(Board& board)
	{
		if (!_is_editing)
		{
			if (board.Cover && board.Cover.Visibility() == wux::Visibility::Visible)
				board.Cover.Visibility(wux::Visibility::Collapsed);
			return;
		}
		if (!board.Cover)
			_BuildCover(board);

		board.Cover.Visibility(wux::Visibility::Visible);
		double strength = _held < 0 && GetTickCount64() < board.Quiet ? 0 : 1;
		for (int kind = 0; kind < BlockCount; kind++)
		{
			auto found = std::find_if(board.Spots.begin(), board.Spots.end(), [&](const Spot& spot) { return spot.Kind == kind; });
			auto& handle = board.Handles[kind];
			if (!Blocks()[kind].Join || found == board.Spots.end() || found->Width < 4)
			{
				handle.Visibility(wux::Visibility::Collapsed);
				continue;
			}
			handle.Visibility(wux::Visibility::Visible);
			if (handle.Opacity() != strength)
				handle.Opacity(strength);
			double pad = kind == BlockClock || kind == BlockMonitor ? 6 : 0;
			if (std::isnan(handle.Width()) || std::abs(handle.Width() - found->Width - 2 * pad) > .5)
				handle.Width(found->Width + 2 * pad);
			wuxc::Canvas::SetZIndex(handle, 5000 - int(found->Width));
			if (std::abs(wuxc::Canvas::GetLeft(handle) - found->Left + pad) > .5)
				wuxc::Canvas::SetLeft(handle, found->Left - pad);
		}
	}

	void Arrange::_Drag(void* key, int kind, double middle)
	{
		for (auto& board : _boards)
		{
			auto strip = board.Strip.get();
			if (!strip || winrt::get_abi(strip) != key)
				continue;

			auto& values = _shell->Values;
			double width = 0;
			double first = 1e9;
			double last = -1e9;
			double tray = board.Space;
			std::map<int, Spot> spots;
			for (const auto& spot : board.Rest)
			{
				if (spot.Kind == kind)
					width = spot.Width;
				if (spot.Kind == BlockTray)
					tray = spot.Left;
				if (Blocks()[spot.Kind].Join)
					spots[spot.Kind] = spot;
				bool isRow = values.AppsHold ? spot.Kind == BlockApps : spot.Kind <= BlockApps && spot.Kind != BlockWidgets && !(values.*Blocks()[spot.Kind].Hold);
				if (isRow)
				{
					first = std::min(first, spot.Left);
					last = std::max(last, spot.Left + spot.Width);
				}
			}

			int zone = 0;
			size_t turn = 0;
			double best = 1e9;
			std::vector<int> others[5];
			for (int place = 1; place <= 4; place++)
			{
				for (int other : JoinedAt(values, place))
					if (other != kind && spots.contains(other))
						others[place].push_back(other);
				if ((place == 2 || place == 3) && last < first)
					continue;
				bool isAfter = place == 1 || place == 3;
				double edge = place == 1 ? values.TaskbarEdgeLeft : place == 2 ? first : place == 3 ? last : tray;
				for (size_t index = 0; index <= others[place].size(); index++)
				{
					double line = edge;
					if (isAfter && index > 0)
						line = spots[others[place][index - 1]].Left + spots[others[place][index - 1]].Width;
					if (!isAfter && index < others[place].size())
						line = spots[others[place][index]].Left;
					double center = isAfter ? line + 8 + width / 2 : line - 8 - width / 2;
					if (center < 0 || center > board.Space || std::abs(center - middle) >= best)
						continue;
					best = std::abs(center - middle);
					zone = place;
					turn = index;
				}
			}
			if (!zone)
				return;

			auto row = others[zone];
			row.insert(row.begin() + turn, kind);
			bool isSame = JoinedAt(values, zone) == row;
			for (size_t index = 0; index < row.size(); index++)
				values.*Blocks()[row[index]].Turn = int(index);
			values.*Blocks()[kind].Join = zone;
			values.*Blocks()[kind].Hold = 1;
			values.*Blocks()[kind].Spot = 0;
			_Describe(kind);
			if (!isSame)
				_shell->Rearrange();
			return;
		}
	}

	void Arrange::Wake()
	{
		_left_at = 0;
		_SetIdle(false);
	}

	void Arrange::CheckIdle()
	{
		POINT point{};
		GetCursorPos(&point);
		wchar_t name[64]{};
		GetClassNameW(GetAncestor(WindowFromPoint(point), GA_ROOT), name, 64);
		wchar_t front[64]{};
		GetClassNameW(GetForegroundWindow(), front, 64);
		bool isNear = wcsstr(name, L"TrayWnd") || wcsstr(front, L"TrayWnd") || wcsstr(front, L"CoreWindow") || wcsstr(front, L"XamlExplorerHost") || _is_editing;
		if (isNear)
			return Wake();
		if (!_left_at)
			_left_at = GetTickCount64();
		if (GetTickCount64() - _left_at > 1200)
			_SetIdle(true);
	}

	void Arrange::_SetIdle(bool isIdle)
	{
		if (_is_idle == isIdle)
			return;

		_is_idle = isIdle;
		for (auto& board : _boards)
		try
		{
			std::vector<wux::FrameworkElement> parts{ board.Strip.get(), board.Tray.get(), board.Monitor };
			parts.insert(parts.end(), board.Islands.begin(), board.Islands.end());
			if (auto root = board.Root.get())
				for (const auto& child : root.Children())
					if (auto item = child.try_as<wux::FrameworkElement>(); item && item.Name() == L"StyleMedia")
						parts.push_back(item);
			for (auto& part : parts)
			{
				if (!part)
					continue;
				if (part == board.Tray.get() && isIdle)
				{
					bool isInside = false;
					for (wux::DependencyObject node = part; node; node = wuxm::VisualTreeHelper::GetParent(node))
						isInside = isInside || node == board.Strip.get();
					if (isInside)
						continue;
				}
				double before = part.Opacity();
				if (isIdle)
					_shell->Set(part, wux::UIElement::OpacityProperty(), winrt::box_value(_shell->Values.IdleOpacity / 100.0));
				else
					_shell->Unset(part, wux::UIElement::OpacityProperty());
				if (std::abs(before - part.Opacity()) < .01)
					continue;

				wuxm::Animation::DoubleAnimation fade;
				fade.From(before);
				fade.To(part.Opacity());
				fade.FillBehavior(wuxm::Animation::FillBehavior::Stop);
				fade.Duration(wux::DurationHelper::FromTimeSpan(std::chrono::milliseconds(isIdle ? 300 : 140)));
				wuxm::Animation::Storyboard story;
				story.Children().Append(fade);
				wuxm::Animation::Storyboard::SetTarget(fade, part);
				wuxm::Animation::Storyboard::SetTargetProperty(fade, L"Opacity");
				story.Begin();
			}
		}
		catch (...)
		{
		}
	}
}
