#include "Panel.h"

namespace app
{
	static wuxm::FontFamily TextFont()
	{
		return wuxm::FontFamily(L"Segoe UI Variable Text, Segoe UI");
	}

	static void FlattenButton(const wuxc::Button& button, wu::Color ink)
	{
		auto tint = [&](uint8_t alpha) { return wuxm::SolidColorBrush(wu::Color{ alpha, ink.R, ink.G, ink.B }); };
		auto resources = button.Resources();
		for (auto name : { L"ButtonBackground", L"ButtonBorderBrush", L"ButtonBorderBrushPointerOver", L"ButtonBorderBrushPressed" })
			resources.Insert(winrt::box_value(name), tint(0));
		resources.Insert(winrt::box_value(L"ButtonBackgroundPointerOver"), tint(20));
		resources.Insert(winrt::box_value(L"ButtonBackgroundPressed"), tint(12));
		for (auto name : { L"ButtonForeground", L"ButtonForegroundPointerOver", L"ButtonForegroundPressed" })
			resources.Insert(winrt::box_value(name), tint(255));
		button.Background(tint(0));
		button.BorderThickness({});
		button.CornerRadius({ 4, 4, 4, 4 });
	}

	static wuxc::FontIcon Glyph(const wchar_t* code, double size)
	{
		wuxc::FontIcon icon;
		icon.FontFamily(wuxm::FontFamily(L"Segoe Fluent Icons, Segoe MDL2 Assets"));
		icon.Glyph(code);
		icon.FontSize(size);
		return icon;
	}

	static wuxc::Grid FindHost(const wux::DependencyObject& element)
	{
		for (auto parent = wuxm::VisualTreeHelper::GetParent(element); parent; parent = wuxm::VisualTreeHelper::GetParent(parent))
			if (auto grid = parent.try_as<wuxc::Grid>(); grid && grid.Name() == L"MainContent")
				return grid;
		return nullptr;
	}

	Panel::Panel(Shell* shell) : _shell(shell)
	{
	}

	wuxm::SolidColorBrush Panel::_Ink(uint8_t alpha) const
	{
		uint8_t channel = IsDarkColor(_shell->Values.StartColor) ? 255 : 0;
		return wuxm::SolidColorBrush(wu::Color{ alpha, channel, channel, channel });
	}

	void Panel::Attach(const wux::FrameworkElement& power)
	{
		auto parent = wuxm::VisualTreeHelper::GetParent(power);
		auto strip = parent ? parent.try_as<wuxc::Panel>() : nullptr;
		if (!strip || !FindHost(power))
			return;

		wuxc::Button entry{ nullptr };
		for (const auto& child : strip.Children())
			if (auto item = child.try_as<wuxc::Button>(); item && item.Name() == L"StyleEntry")
				entry = item;
		if (entry)
			_entry = winrt::make_weak(entry);

		if (entry)
		{
			entry.Visibility(_shell->Values.Enabled ? wux::Visibility::Visible : wux::Visibility::Collapsed);
			FlattenButton(entry, _Ink(255).Color());
			_AttachUpdate(strip);
			if (!_shell->Values.Enabled)
				Close(false);
			return;
		}

		if (!_shell->Values.Enabled)
			return;

		wuxc::Button button;
		button.Name(L"StyleEntry");
		button.Width(40);
		button.Height(40);
		button.Padding({});
		button.HorizontalAlignment(wux::HorizontalAlignment::Right);
		button.VerticalAlignment(wux::VerticalAlignment::Center);
		button.Content(Glyph(L"\uE9E9", 16));
		FlattenButton(button, _Ink(255).Color());
		wux::Automation::AutomationProperties::SetName(button, L"Taskbar and Start settings");
		wux::Automation::AutomationProperties::SetAutomationId(button, L"StyleEntry");
		wuxc::ToolTipService::SetToolTip(button, winrt::box_value(L"Taskbar and Start settings"));
		button.Click(Guard([this](auto&&, auto&&) { Open(); }));
		wuxc::Grid::SetColumnSpan(button, 16);
		wuxc::Grid::SetRowSpan(button, 16);

		strip.Children().Append(button);
		_entry = winrt::make_weak(button);
		_AttachUpdate(strip);
		_Place(power, strip);

		auto places = winrt::make_weak(strip);
		strip.LayoutUpdated(Guard([this, places, weak = winrt::make_weak(power)](auto&&, auto&&)
		{
			auto owner = places.get();
			auto anchor = weak.get();
			if (owner && anchor)
				_Place(anchor, owner);
		}));
	}

	bool Panel::IsAttached() const
	{
		auto entry = _entry.get();
		auto strip = entry ? wuxm::VisualTreeHelper::GetParent(entry) : nullptr;
		if (!strip || entry.ActualWidth() < 1 || entry.Visibility() == wux::Visibility::Collapsed)
			return false;

		auto parent = strip;
		while (auto next = wuxm::VisualTreeHelper::GetParent(parent))
			parent = next;
		auto window = wux::Window::Current();
		auto content = window ? window.Content().try_as<wux::DependencyObject>() : nullptr;
		while (content && content != parent)
			content = wuxm::VisualTreeHelper::GetParent(content);
		return bool(content);
	}

	void Panel::_AttachUpdate(const wuxc::Panel& strip)
	{
		wuxc::Button button{ nullptr };
		for (const auto& child : strip.Children())
			if (auto item = child.try_as<wuxc::Button>(); item && item.Name() == L"StyleUpdate")
				button = item;

		const auto& update = _shell->Update;
		bool isShown = _shell->Values.Enabled && (update.Status == "available" || update.Status == "downloading");
		if (!isShown)
		{
			if (button)
				button.Visibility(wux::Visibility::Collapsed);
			return;
		}

		if (!button)
		{
			button = wuxc::Button();
			button.Name(L"StyleUpdate");
			button.Width(40);
			button.Height(40);
			button.Padding({});
			button.HorizontalAlignment(wux::HorizontalAlignment::Right);
			button.VerticalAlignment(wux::VerticalAlignment::Center);
			wux::Automation::AutomationProperties::SetAutomationId(button, L"StyleUpdate");
			button.Click(Guard([this](auto&&, auto&&)
			{
				_page = 8;
				Open();
			}));
			wuxc::Grid::SetColumnSpan(button, 16);
			wuxc::Grid::SetRowSpan(button, 16);
			strip.Children().Append(button);
		}

		wuxs::Ellipse dot;
		dot.Width(7);
		dot.Height(7);
		dot.Fill(wuxm::SolidColorBrush(AccentColor(_shell->Values)));
		dot.HorizontalAlignment(wux::HorizontalAlignment::Right);
		dot.VerticalAlignment(wux::VerticalAlignment::Top);

		wuxc::Grid face;
		face.Width(22);
		face.Height(22);
		face.Children().Append(Glyph(L"\uE896", 16));
		face.Children().Append(dot);
		button.Content(face);
		FlattenButton(button, _Ink(255).Color());

		auto label = winrt::hstring(L"Update " + Widen(update.Version) + L" is available");
		wux::Automation::AutomationProperties::SetName(button, label);
		wuxc::ToolTipService::SetToolTip(button, winrt::box_value(label));
		button.Visibility(wux::Visibility::Visible);
		_update = winrt::make_weak(button);
	}

	void Panel::_Place(const wux::FrameworkElement& power, const wuxc::Panel& strip)
	{
		auto entry = _entry.get();
		if (!entry)
			return;

		double offset = power.ActualWidth() + 4;
		for (const auto& child : strip.Children())
			if (auto element = child.try_as<wux::FrameworkElement>(); element && element.Name() == L"NavigationPanePlacesListView")
				offset += element.ActualWidth();

		if (std::abs(entry.Margin().Right - offset) > .5)
			entry.Margin({ 0, 0, offset, 0 });
		if (auto update = _update.get(); update && std::abs(update.Margin().Right - offset - 44) > .5)
			update.Margin({ 0, 0, offset + 44, 0 });
	}

	void Panel::_Build(const wuxc::Grid& host)
	{
		_root = wuxc::Grid();
		_root.Name(L"StylePanel");
		_root.Visibility(wux::Visibility::Collapsed);
		_root.CornerRadius({ 7, 7, 7, 7 });
		wux::Automation::AutomationProperties::SetAutomationId(_root, L"StylePanel");
		wuxc::Grid::SetRowSpan(_root, 32);
		wuxc::Grid::SetColumnSpan(_root, 32);
		wuxc::Canvas::SetZIndex(_root, 1000);

		wuxc::RowDefinition head;
		head.Height(wux::GridLengthHelper::FromPixels(76));
		_root.RowDefinitions().Append(head);
		_root.RowDefinitions().Append(wuxc::RowDefinition());

		wuxc::ColumnDefinition rail;
		rail.Width(wux::GridLengthHelper::FromPixels(172));
		_root.ColumnDefinitions().Append(rail);
		_root.ColumnDefinitions().Append(wuxc::ColumnDefinition());

		_rail = wuxc::StackPanel();
		_rail.Margin({ 24, 0, 8, 0 });
		_rail.Spacing(2);
		wuxc::Grid::SetRow(_rail, 1);
		_root.Children().Append(_rail);

		_scroll = wuxc::ScrollViewer();
		_scroll.VerticalScrollBarVisibility(wuxc::ScrollBarVisibility::Auto);
		_scroll.HorizontalScrollBarVisibility(wuxc::ScrollBarVisibility::Disabled);
		wuxc::Grid::SetRow(_scroll, 1);
		wuxc::Grid::SetColumn(_scroll, 1);
		_root.Children().Append(_scroll);

		_body = wuxc::StackPanel();
		_body.Margin({ 16, 0, 40, 32 });
		_scroll.Content(_body);

		host.Children().Append(_root);
	}

	void Panel::Open()
	{
		auto entry = _entry.get();
		auto host = entry ? FindHost(entry) : nullptr;
		if (!host)
			return Log(L"panel host missing");

		if (!_root || wuxm::VisualTreeHelper::GetParent(_root) != host)
			_Build(host);

		_is_open = true;
		_root.Visibility(wux::Visibility::Visible);
		_Paint();
		Show(_page);

		if (_timer && _page == 5)
			_timer.Start();
		if (_shell->IsMotion(&Settings::MotionSections))
			motion::Enter(_root, { 28.f * _shell->Values.MotionIntensity / 100, 0, 0 }, 1, 320, 0, _shell->Values.MotionSpeed / 100.f);
	}

	void Panel::Close(bool isAnimated)
	{
		if (!_root || !_is_open)
			return;

		_is_open = false;
		if (!isAnimated || !_shell->IsMotion(&Settings::MotionSections))
		{
			_root.Visibility(wux::Visibility::Collapsed);
			return;
		}

		auto visual = wuxh::ElementCompositionPreview::GetElementVisual(_root);
		auto compositor = visual.Compositor();
		auto batch = compositor.CreateScopedBatch(wuc::CompositionBatchTypes::Animation);
		auto fade = compositor.CreateScalarKeyFrameAnimation();
		fade.InsertKeyFrame(1, 0);
		fade.Duration(std::chrono::milliseconds(140 * 100 / _shell->Values.MotionSpeed));
		visual.StartAnimation(L"Opacity", fade);
		batch.Completed(Guard([this, visual](auto&&, auto&&)
		{
			if (_is_open)
				return;
			_root.Visibility(wux::Visibility::Collapsed);
			visual.StopAnimation(L"Opacity");
			visual.Opacity(1);
		}));
		batch.End();
	}

	void Panel::Sync()
	{
		if (!_root || !_is_open)
			return;

		if (!_shell->Values.Enabled)
			return Close(false);

		_Paint();
		Show(_page);
	}

	void Panel::_Paint()
	{
		auto color = ParseColor(_shell->Values.StartColor, 255);
		_root.Background(wuxm::SolidColorBrush(color));
		_root.Margin(wux::ThicknessHelper::FromUniformLength(_shell->Values.OutlineStart ? _shell->Values.OutlineSize - 1 : 0));
		_root.RequestedTheme(IsDarkColor(_shell->Values.StartColor) ? wux::ElementTheme::Dark : wux::ElementTheme::Light);

		auto accent = AccentColor(_shell->Values);
		auto resources = _root.Resources();
		for (auto name : { L"ToggleSwitchFillOn", L"ToggleSwitchFillOnPointerOver", L"ToggleSwitchFillOnPressed", L"ToggleSwitchStrokeOn", L"ToggleSwitchStrokeOnPointerOver", L"ToggleSwitchStrokeOnPressed",
			L"SliderTrackValueFill", L"SliderTrackValueFillPointerOver", L"SliderTrackValueFillPressed", L"SliderThumbBackground", L"SliderThumbBackgroundPointerOver", L"SliderThumbBackgroundPressed" })
			resources.Insert(winrt::box_value(name), wuxm::SolidColorBrush(accent));

		for (uint32_t index = _root.Children().Size(); index-- > 0;)
			if (auto item = _root.Children().GetAt(index).as<wux::FrameworkElement>(); item.Name() == L"StyleHead")
				_root.Children().RemoveAt(index);

		wuxc::StackPanel head;
		head.Name(L"StyleHead");
		head.Orientation(wuxc::Orientation::Horizontal);
		head.VerticalAlignment(wux::VerticalAlignment::Center);
		head.Margin({ 24, 0, 0, 0 });
		head.Spacing(8);
		wuxc::Grid::SetColumnSpan(head, 2);

		wuxc::Button back;
		back.Width(36);
		back.Height(36);
		back.Padding({});
		back.Content(Glyph(L"\uE72B", 14));
		FlattenButton(back, _Ink(255).Color());
		wux::Automation::AutomationProperties::SetName(back, L"Back to Start");
		wux::Automation::AutomationProperties::SetAutomationId(back, L"StyleBack");
		back.Click(Guard([this](auto&&, auto&&) { Close(true); }));
		head.Children().Append(back);

		wuxc::TextBlock title;
		title.Text(L"Settings");
		title.FontFamily(wuxm::FontFamily(L"Segoe UI Variable Display, Segoe UI"));
		title.FontSize(20);
		title.FontWeight({ 600 });
		title.Foreground(_Ink(255));
		title.VerticalAlignment(wux::VerticalAlignment::Center);
		head.Children().Append(title);
		_root.Children().Append(head);
	}

	void Panel::Show(int page)
	{
		struct Entry
		{
			const wchar_t* Name;
			int Page;
			bool IsChild;
		};

		const Entry entries[] = { { L"Quick settings", 9, false }, { L"Appearance", 0, false }, { L"Taskbar", 1, false }, { L"Layout", 2, true }, { L"Clock", 3, true }, { L"Widgets", 4, true }, { L"Mouse actions", 6, true }, { L"Animations", 7, false }, { L"Desktop", 5, false }, { L"System", 8, false } };
		bool isChanged = page != _page;
		_page = page;

		_rail.Children().Clear();
		for (const auto& entry : entries)
		{
			bool isChosen = entry.Page == page;
			wuxc::TextBlock label;
			label.Text(entry.Name);
			label.FontFamily(TextFont());
			label.FontSize(entry.IsChild ? 13 : 14);
			label.FontWeight({ uint16_t(isChosen ? 600 : 400) });
			label.Foreground(_Ink(isChosen ? 255 : entry.IsChild ? 130 : 170));

			wuxc::Button item;
			item.HorizontalAlignment(wux::HorizontalAlignment::Stretch);
			item.HorizontalContentAlignment(wux::HorizontalAlignment::Left);
			item.Padding(entry.IsChild ? wux::Thickness{ 26, 6, 8, 7 } : wux::Thickness{ 12, 8, 8, 9 });
			item.Content(label);
			FlattenButton(item, _Ink(255).Color());
			if (isChosen)
			{
				item.Background(_Ink(18));
				item.Resources().Insert(winrt::box_value(L"ButtonBackground"), _Ink(18));
			}
			wux::Automation::AutomationProperties::SetName(item, entry.Name);
			wux::Automation::AutomationProperties::SetAutomationId(item, winrt::hstring(L"StylePage" + std::to_wstring(entry.Page)));
			item.Click(Guard([this, page = entry.Page](auto&&, auto&&) { Show(page); }));
			_rail.Children().Append(item);
		}

		double offset = isChanged ? 0 : _scroll.VerticalOffset();
		_sample = nullptr;
		_body.Children().Clear();
		const auto& values = _shell->Values;

		std::vector<std::pair<int, std::wstring>> native{ { -1, L"Windows setting" }, { 0, L"Off" }, { 1, L"On" } };
		if (page == 9)
		{
			_Section(L"Quick toggles", true);
			_Toggle(L"Transparent taskbar", &Settings::TaskbarTransparent);
			_Toggle(L"Clock beside app icons", &Settings::ClockPosition);
			_Toggle(L"Music widget", &Settings::MediaWidget);
			_Toggle(L"System monitor", &Settings::MonitorWidget);
			_Toggle(L"Magnify icons under the pointer", &Settings::DockEffect);
			_Toggle(L"Animations", &Settings::Motion);
			_Toggle(L"Reduced motion", &Settings::ReducedMotion);
			_Section(L"Choices", true);
			std::vector<std::pair<int, std::wstring>> scenes;
			for (int style = 0; style < SceneCount; style++)
				scenes.push_back({ style, SceneName(style) });
			_Choice(L"Desktop scene", &Settings::DesktopStyle, scenes);
			_Choice(L"Light or dark mode", &Settings::StartTheme, { { 0, L"Match background" }, { 3, L"Dark" }, { 2, L"Light" }, { 1, L"Follow Windows" } });
			_Performance();
		}
		else if (page == 0)
		{
			_Section(L"Background");
			_Color(L"Background", &Settings::StartColor, { L"#000000", L"#0B0B0D", L"#0A1016", L"#120C16", L"#F3F3F3" });
			_Slider(L"Opacity", &Settings::StartOpacity, 0, 100, 5, L"%");
			_Toggle(L"Blur behind", &Settings::StartBlur);
			_Toggle(L"Remove borders and outlines", &Settings::StartHideBorders);
			_Section(L"Outline");
			_Toggle(L"Outline the Start menu", &Settings::OutlineStart, true);
			_Toggle(L"Outline menus and dropdowns", &Settings::OutlineMenus, true);
			bool isOutlined = values.OutlineStart || values.OutlineMenus;
			_Color(L"Outline color", &Settings::OutlineColor, { L"", L"#4CC2FF", L"#6CCB5F", L"#FF99A4", L"#C38BFF" });
			_Slider(L"Outline strength", &Settings::OutlineStrength, 5, 100, 1, L"%", isOutlined);
			_Slider(L"Outline thickness", &Settings::OutlineSize, 1, 3, 1, L" px", isOutlined);
			_Section(L"Colors and theme");
			_Color(L"Accent", &Settings::Accent, { L"", L"#FFFFFF", L"#4CC2FF", L"#6CCB5F", L"#FF99A4" });
			_Choice(L"Light or dark mode", &Settings::StartTheme, { { 0, L"Match background" }, { 3, L"Dark" }, { 2, L"Light" }, { 1, L"Follow Windows" } });
			_Choice(L"App mode", &Settings::NativeApps, { { -1, L"Windows setting" }, { 0, L"Dark" }, { 1, L"Light" } });
			_Section(L"Visual effects");
			_Choice(L"Windows transparency effects", &Settings::NativeTransparency, native);
		}
		else if (page == 1)
		{
			std::vector<std::pair<int, std::wstring>> choices{ { -1, L"Windows setting" }, { 0, L"Off" }, { 1, L"On" } };
			_Section(L"Background");
			_Toggle(L"Fully transparent", &Settings::TaskbarTransparent, true);
			_Slider(L"Opacity", &Settings::TaskbarOpacity, 0, 100, 5, L"%", !values.TaskbarTransparent);
			_Toggle(L"Subtle blur", &Settings::TaskbarBlur);
			_Toggle(L"Remove top border", &Settings::TaskbarHideBorder);
			_Section(L"Floating islands");
			bool isIsland = values.IslandStyle;
			_Choice(L"Style", &Settings::IslandStyle, { { 0, L"Off" }, { 1, L"Behind each group" }, { 2, L"One floating bar" } }, true, true);
			_Color(L"Island color", &Settings::IslandColor, { L"#000000", L"#1C1C1E", L"#0A1016", L"#120C16", L"#F3F3F3" });
			_Slider(L"Island opacity", &Settings::IslandOpacity, 5, 100, 5, L"%", isIsland);
			_Slider(L"Corner radius", &Settings::IslandRadius, 0, 24, 1, L" px", isIsland);
			_Slider(L"Space above and below", &Settings::IslandInset, 0, 10, 1, L" px", isIsland);
			_Toggle(L"Outline", &Settings::IslandOutline, false, isIsland);
			_Section(L"App icons");
			_Choice(L"Icon size", &Settings::IconSize, { { 0, L"Windows default" }, { 16, L"16" }, { 18, L"18" }, { 20, L"20" }, { 22, L"22" }, { 24, L"24" }, { 26, L"26" }, { 28, L"28" }, { 30, L"30" }, { 32, L"32" } });
			_Slider(L"Space between icons", &Settings::IconGap, -8, 40, 1, L" px");
			_Toggle(L"Running app indicators", &Settings::TaskbarIndicators);
			_Choice(L"Labels", &Settings::NativeCombine, { { -1, L"Windows setting" }, { 0, L"Never show" }, { 1, L"Until full" }, { 2, L"Always show" } });
			_Choice(L"Badges", &Settings::NativeBadges, choices);
			_Choice(L"Flashing", &Settings::NativeFlashing, choices);
			_Choice(L"End task in right-click menu", &Settings::NativeEndTask, choices);
			_Section(L"Dock effect");
			_Toggle(L"Magnify icons under the pointer", &Settings::DockEffect, true);
			_Slider(L"Dock size", &Settings::DockSize, 5, 70, 5, L"%", values.DockEffect);
			_Slider(L"Dock reach", &Settings::DockReach, 1, 5, 1, L" icons", values.DockEffect);
			_Section(L"Buttons and tray");
			_Choice(L"Search", &Settings::TaskbarSearch, { { -1, L"Windows setting" }, { 0, L"Hidden" }, { 1, L"Icon" }, { 3, L"Icon and label" }, { 2, L"Search box" } });
			_Choice(L"Task view", &Settings::TaskbarTaskView, { { -1, L"Windows setting" }, { 0, L"Hidden" }, { 1, L"Shown" } });
			_Toggle(L"Hidden icons arrow", &Settings::TrayChevron);
			_Toggle(L"Notification bell", &Settings::TrayBell);
			_Choice(L"Show desktop corner", &Settings::NativeCorner, choices);
			_Section(L"Multiple monitors");
			_Choice(L"Taskbar on every monitor", &Settings::NativeMonitors, native);
			_Choice(L"Show open apps on", &Settings::NativeMonitorApps, { { -1, L"Windows setting" }, { 0, L"All taskbars" }, { 1, L"Main and the one with the window" }, { 2, L"The one with the window" } });
			_Section(L"Visibility");
			_Choice(L"Hide automatically", &Settings::TaskbarAutoHide, choices);
			_Toggle(L"Fade when not in use", &Settings::IdleFade, true);
			_Slider(L"Faded opacity", &Settings::IdleOpacity, 0, 90, 5, L"%", values.IdleFade);
		}
		else if (page == 2)
		{
			_Section(L"Arrange");
			_Action(L"Arrange on the taskbar", L"Drag the clock, music or monitor to the spot it should stick to. Press Esc when done.", [this]
			{
				_Update([](Settings& next) { next.LayoutEdit++; });
				Close(false);
			});
			for (auto [kind, label] : { std::pair{ int(BlockClock), L"Clock sticks to" }, std::pair{ int(BlockMedia), L"Music widget sticks to" }, std::pair{ int(BlockMonitor), L"System monitor sticks to" } })
				_List(label, L"Exact position", { L"Automatic", L"Left edge", L"Left of app icons", L"Right of app icons", L"Tray icons" }, values.*Blocks()[kind].Hold && !JoinOf(values, kind) ? -1 : JoinOf(values, kind), [this, kind = kind](int zone)
				{
					_Update([&](Settings& next)
					{
						const auto& block = Blocks()[kind];
						ClearPlace(next, block);
						int turn = 0;
						for (int other : JoinedAt(next, zone))
							turn = std::max(turn, next.*Blocks()[other].Turn + 1);
						next.*block.Join = zone;
						next.*block.Hold = zone != 0;
						next.*block.Turn = zone ? std::min(turn, 9) : 0;
					});
				});
			_List(L"Preset", L"Choose a preset", { L"Windows default", L"Clock beside icons", L"Start on the left", L"Icons left, clock centered", L"Floating islands", L"Floating bar" }, -1, [this](int preset)
			{
				_Update([&](Settings& next)
				{
					for (const auto& block : Blocks())
						ClearPlace(next, block);
					next.TaskbarShift = next.TaskbarEdgeLeft = next.TaskbarEdgeRight = next.IconGap = 0;
					next.TaskbarAlign = preset == 0 ? -1 : preset != 3;
					next.ClockPosition = preset == 1;
					next.IslandStyle = preset == 4 ? 1 : preset == 5 ? 2 : 0;
					if (preset == 2)
					{
						next.StartHold = next.WidgetsHold = 1;
						next.StartSpot = 8;
						next.WidgetsSpot = 64;
					}
					if (preset == 3)
						next.ClockHold = 2;
					if (preset == 5)
						next.TaskbarEdgeLeft = next.TaskbarEdgeRight = 12;
				});
			});
			_Section(L"Exact position", true);
			std::vector<std::wstring> items;
			std::vector<int> kinds;
			for (int kind = 0; kind < int(Blocks().size()); kind++)
				if (!Blocks()[kind].Join)
				{
					items.push_back(Blocks()[kind].Name);
					kinds.push_back(kind);
				}
			auto chosen = std::find(kinds.begin(), kinds.end(), _block);
			if (chosen == kinds.end())
				_block = *(chosen = kinds.begin());
			_List(L"Item", L"", items, int(chosen - kinds.begin()), [this, kinds](int item) { _block = kinds[item]; });
			const auto& block = Blocks()[_block];
			_Choice(L"Position", block.Hold, { { 0, L"Automatic" }, { 1, L"From left edge" }, { 2, L"From center" }, { 3, L"From right edge" } }, true, true);
			int hold = values.*block.Hold;
			if (hold)
				_Slider(L"Distance", block.Spot, hold == 2 ? -950 : 0, hold == 2 ? 950 : 1900, 1, L" px");
			_Section(L"Spacing and alignment");
			_Choice(L"Alignment", &Settings::TaskbarAlign, { { -1, L"Windows setting" }, { 0, L"Left" }, { 1, L"Center" } });
			_Slider(L"Move icons left or right", &Settings::TaskbarShift, -900, 900, 2, L" px");
			_Slider(L"Distance from left edge", &Settings::TaskbarEdgeLeft, 0, 600, 2, L" px");
			_Slider(L"Distance from right edge", &Settings::TaskbarEdgeRight, 0, 600, 2, L" px");
			_Section(L"Reset");
			_Action(L"Reset layout", L"Puts every item back and clears spacing", [this]
			{
				_Update([](Settings& next)
				{
					for (const auto& block : Blocks())
						ClearPlace(next, block);
					next.TaskbarShift = next.TaskbarEdgeLeft = next.TaskbarEdgeRight = next.IconGap = 0;
				});
				Show(_page);
			});
		}
		else if (page == 3)
		{
			std::vector<std::pair<std::wstring, std::wstring>> fonts{ { L"", L"Windows default" } };
			std::string text;
			if (ReadAll(RootFolder() + L"\\data\\fonts.txt", text))
			{
				std::wstring wide = Widen(text);
				for (size_t start = 0; start < wide.size();)
				{
					size_t end = wide.find(L'\n', start);
					if (end == std::wstring::npos)
						end = wide.size();
					if (end > start)
						fonts.push_back({ wide.substr(start, end - start), wide.substr(start, end - start) });
					start = end + 1;
				}
			}

			std::vector<std::pair<std::wstring, std::wstring>> formats{ { L"", L"Windows default" } };
			for (auto format : { L"d MMMM yyyy", L"d MMM yyyy", L"dddd, d MMMM", L"ddd, d MMM yyyy", L"MMMM d, yyyy", L"yyyy-MM-dd" })
			{
				wchar_t sample[128]{};
				GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, nullptr, format, sample, 128, nullptr);
				formats.push_back({ format, sample });
			}

			_Section(L"Preview");
			wuxc::StackPanel tray;
			tray.Orientation(wuxc::Orientation::Horizontal);
			tray.Height(48);
			tray.Margin({ 0, 0, 0, 0 });
			for (auto code : { L"\uE701", L"\uE767" })
			{
				auto icon = Glyph(code, 16);
				icon.Foreground(_Ink(255));
				icon.Margin({ 0, 0, 8, 0 });
				icon.VerticalAlignment(wux::VerticalAlignment::Center);
				tray.Children().Append(icon);
			}

			_sample = wuxc::StackPanel();
			_sample.VerticalAlignment(wux::VerticalAlignment::Center);
			_time = wuxc::TextBlock();
			_date = wuxc::TextBlock();
			_sample.Children().Append(_time);
			_sample.Children().Append(_date);
			tray.Children().Append(_sample);

			auto bell = Glyph(L"\uEA8F", 16);
			bell.Foreground(_Ink(255));
			bell.Margin({ 9, 0, 0, 0 });
			bell.VerticalAlignment(wux::VerticalAlignment::Center);
			tray.Children().Append(bell);
			_group.Children().Append(tray);
			_Preview();

			_Section(L"Typography");
			_Text(L"Font", &Settings::ClockFont, fonts);
			_Choice(L"Weight", &Settings::ClockWeight, { { 0, L"Windows default" }, { 300, L"Light" }, { 400, L"Regular" }, { 500, L"Medium" }, { 600, L"Semibold" }, { 700, L"Bold" } });
			_Choice(L"Time size", &Settings::ClockTimeSize, { { 0, L"1.2\u00D7 date size" }, { 11, L"11" }, { 12, L"12" }, { 13, L"13" }, { 14, L"14" }, { 15, L"15" }, { 16, L"16" }, { 18, L"18" } });
			_Choice(L"Date size", &Settings::ClockDateSize, { { 9, L"9" }, { 10, L"10" }, { 11, L"11" }, { 12, L"12" }, { 13, L"13" }, { 14, L"14" } });
			_Slider(L"Letter spacing", &Settings::ClockSpacing, -50, 200, 5, L"");
			_Section(L"Position");
			_Choice(L"Clock position", &Settings::ClockPosition, { { 0, L"Beside tray icons" }, { 1, L"Beside app icons" } }, !values.ClockHold, true);
			_Choice(L"Center on screen", &Settings::ClockAnchor, { { 0, L"Icons and clock together" }, { 1, L"Icons only" }, { 2, L"Clock only" } }, values.ClockPosition);
			_Choice(L"Side of the icons", &Settings::ClockSide, { { 0, L"Right" }, { 1, L"Left" } }, values.ClockPosition);
			_Toggle(L"Notification bell beside clock", &Settings::ClockBell, false, values.ClockPosition);
			_Slider(L"Distance from icons", &Settings::ClockOffsetX, -4, 200, 1, L" px");
			_Slider(L"Vertical position", &Settings::ClockOffsetY, -8, 8, 1, L" px");
			_Slider(L"Space between time and date", &Settings::ClockLineGap, -4, 6, 1, L" px");
			_Choice(L"Text alignment", &Settings::ClockAlign, { { 0, L"Left" }, { 1, L"Center" }, { 2, L"Right" } });
			_Section(L"Content");
			_Text(L"Date format", &Settings::ClockDateFormat, formats);
			_Toggle(L"Show date", &Settings::ClockShowDate);
			_Toggle(L"Show time", &Settings::ClockShowTime);
			_Choice(L"Seconds", &Settings::NativeSeconds, { { -1, L"Windows setting" }, { 0, L"Off" }, { 1, L"On" } });
		}
		else if (page == 4)
		{
			_Section(L"Music widget");
			_Toggle(L"Show music widget", &Settings::MediaWidget, true);
			bool isMedia = values.MediaWidget;
			_Choice(L"Widget position", &Settings::MediaPlace, { { 0, L"Left edge" }, { 1, L"Beside tray" }, { 2, L"Beside app icons" } }, isMedia && !values.MediaHold);
			_Slider(L"Widget width", &Settings::MediaWidth, 60, 500, 10, L" px", isMedia);
			_Toggle(L"Album art", &Settings::MediaArt, false, isMedia);
			_Toggle(L"Playback buttons", &Settings::MediaButtons, false, isMedia);
			_Toggle(L"Hide while paused", &Settings::MediaHidePaused, false, isMedia);
			_Section(L"System monitor");
			_Toggle(L"Show system monitor", &Settings::MonitorWidget, true);
			_Toggle(L"Processor use", &Settings::MonitorCpu, false, values.MonitorWidget);
			_Toggle(L"Memory use", &Settings::MonitorMemory, false, values.MonitorWidget);
			_Choice(L"Refresh", &Settings::MonitorPace, { { 1, L"Every second" }, { 2, L"Every 2 seconds" }, { 5, L"Every 5 seconds" }, { 10, L"Every 10 seconds" } }, values.MonitorWidget);
		}
		else if (page == 5)
		{
			bool isOn = values.DesktopStyle;
			_Section(L"Icon scene");
			_Gallery();
			_Section(L"Smart groups", isOn);
			_Toggle(L"Keep similar icons together", &Settings::DesktopGroup, true, isOn);
			_Toggle(L"Show group names", &Settings::DesktopLegend, false, isOn && values.DesktopGroup);
			_Section(L"Look", isOn);
			_Slider(L"Size", &Settings::DesktopSize, 40, 150, 5, L"%", isOn);
			_Slider(L"Icon size", &Settings::DesktopIcon, 60, 180, 5, L"%", isOn);
			_Slider(L"Tilt", &Settings::DesktopTilt, 0, 80, 2, L"\u00B0", isOn);
			_Choice(L"Place", &Settings::DesktopSide, { { 0, L"Center" }, { 1, L"Left" }, { 2, L"Right" } }, isOn);
			_Color(L"Color", &Settings::DesktopColor, { L"#4C8DFF", L"#E8B26A", L"#E0604C", L"#5FBF8F", L"#A779E9" });
			_Toggle(L"Draw the planet and orbits", &Settings::DesktopBody, false, isOn);
			_Toggle(L"Icon names while moving", &Settings::DesktopNames, false, isOn);
			_Section(L"Movement");
			_Slider(L"Speed", &Settings::DesktopSpeed, 10, 300, 10, L"%", isOn);
			_Choice(L"Direction", &Settings::DesktopReverse, { { 0, L"Normal" }, { 1, L"Reversed" } }, isOn);
			_Choice(L"Keep moving", &Settings::DesktopRun, { { 0, L"While you can see the desktop" }, { 1, L"Only while it is in focus" } }, isOn);
			_Choice(L"Start moving after", &Settings::DesktopDelay, { { 1, L"1 second" }, { 2, L"2 seconds" }, { 4, L"4 seconds" }, { 8, L"8 seconds" }, { 15, L"15 seconds" } }, isOn);
			_Choice(L"Frame rate", &Settings::DesktopRate, { { 60, L"60 per second" }, { 30, L"30, saves power" } }, isOn);
			_Section(L"Icons and wallpaper");
			_Choice(L"Desktop icons", &Settings::DesktopIcons, { { -1, L"Windows setting" }, { 0, L"Hidden" }, { 1, L"Shown" } });
			_Choice(L"Wallpaper fit", &Settings::WallpaperFit, { { -1, L"Windows setting" }, { 4, L"Fill" }, { 3, L"Fit" }, { 2, L"Stretch" }, { 0, L"Center" }, { 1, L"Tile" }, { 5, L"Span monitors" } });
			_Action(L"Bring moved icons back into the scene", L"Icons you drag by hand stay where you put them until you do this", [this] { _Update([](Settings& next) { next.DesktopGather++; }); });
			_Action(L"Turn off and put icons back", L"Restores the positions from before you turned this on", [this]
			{
				_Update([](Settings& next) { next.DesktopStyle = 0; });
				Show(_page);
			});
		}
		else if (page == 6)
		{
			std::vector<std::pair<int, std::wstring>> scrolls{ { 0, L"Nothing" }, { 1, L"Change volume" }, { 2, L"Switch virtual desktop" }, { 3, L"Switch window" } };
			std::vector<std::pair<int, std::wstring>> actions{ { 0, L"Nothing" }, { 1, L"Show desktop" }, { 2, L"Task Manager" }, { 3, L"Mute" }, { 4, L"Play or pause" }, { 5, L"Next track" }, { 6, L"Previous track" }, { 7, L"Task view" }, { 8, L"Screenshot" }, { 9, L"File Explorer" }, { 10, L"Windows settings" }, { 11, L"Lock" }, { 12, L"Quick settings" }, { 13, L"Clipboard history" }, { 14, L"Power user menu" } };

			_Section(L"Scroll on the taskbar");
			_Choice(L"Over empty space", &Settings::ScrollEmpty, scrolls, true, true);
			_Choice(L"Over tray and clock", &Settings::ScrollTray, scrolls, true, true);
			_Choice(L"Over app icons", &Settings::ScrollIcons, scrolls, true, true);
			_Slider(L"Volume per scroll step", &Settings::VolumeStep, 2, 20, 2, L"%", values.ScrollEmpty == 1 || values.ScrollTray == 1 || values.ScrollIcons == 1);
			_Section(L"Click empty taskbar space");
			_Choice(L"Double-click", &Settings::DoubleClick, actions);
			_Choice(L"Middle-click", &Settings::MiddleClick, actions);
		}
		else if (page == 7)
		{
			bool isOn = values.Motion;
			_Section(L"Animation");
			_Toggle(L"Animations", &Settings::Motion, true);
			_Toggle(L"Reduced motion", &Settings::ReducedMotion);
			_Slider(L"Speed", &Settings::MotionSpeed, 50, 200, 10, L"%", isOn);
			_Slider(L"Intensity", &Settings::MotionIntensity, 0, 200, 10, L"%", isOn);
			_Section(L"Windows");
			_Choice(L"Minimize and maximize", &Settings::WindowMotion, native);
			_Choice(L"Animation effects in apps", &Settings::EffectMotion, native);
			_Section(L"Opening Start");
			bool isOpening = isOn && values.MotionStart;
			_Toggle(L"Animate opening", &Settings::MotionStart, true, isOn);
			_Choice(L"Style", &Settings::OpenStyle, { { 0, L"Appear instantly" }, { 1, L"Fade in" }, { 2, L"Slide up" }, { 3, L"Slide down" }, { 4, L"Slide from right" }, { 5, L"Slide from left" }, { 6, L"Zoom in" }, { 7, L"Zoom out" }, { 8, L"Windows default" } }, isOpening, true);
			bool isMoving = isOpening && values.OpenStyle > 1 && values.OpenStyle < 8;
			_Toggle(L"Fade while moving", &Settings::OpenFade, false, isMoving);
			_Slider(L"Duration", &Settings::OpenTime, 40, 800, 20, L" ms", isOpening && values.OpenStyle > 0 && values.OpenStyle < 8);
			_Slider(L"Distance or zoom amount", &Settings::OpenDistance, 0, 200, 4, L"", isMoving);
			_Choice(L"Movement", &Settings::OpenEasing, { { 0, L"Smooth" }, { 1, L"Snappy" }, { 2, L"Constant" }, { 3, L"Bounce" } }, isMoving);
			_Action(L"Play it now", L"Shows the opening animation with these settings", [this] { _shell->PlayOpen(); });
			if (_shell->IsTracked(Role::StartPlace))
				_Choice(L"Menu position", &Settings::OpenPlace, { { 0, L"Above taskbar" }, { 1, L"Middle of screen" } });
			_Section(L"Everything else");
			_Toggle(L"Opening search", &Settings::MotionSearch, false, isOn);
			_Toggle(L"Hover", &Settings::MotionHover, true, isOn);
			_Slider(L"Hover size", &Settings::HoverSize, 0, 25, 1, L"%", isOn && values.MotionHover);
			_Toggle(L"Press", &Settings::MotionPress, false, isOn);
			_Toggle(L"Sections and folders", &Settings::MotionSections, false, isOn);
			_Toggle(L"Menus", &Settings::MotionMenus, false, isOn);
			_Toggle(L"Taskbar icons", &Settings::MotionTaskbar, false, isOn);
		}
		else
		{
			_Section(L"Startup");
			_Toggle(L"Start with Windows", &Settings::Startup);
			_Section(L"Updates");
			_Toggle(L"Tell me when an update is available", &Settings::UpdateAuto);
			const auto& update = _shell->Update;
			if (update.Status == "available")
				_Action((L"Update to " + Widen(update.Version)).c_str(), L"Downloads it from GitHub. The taskbar restarts and open folders close.", [this] { _Update([](Settings& next) { next.UpdateInstall++; }); });
			else if (update.Status == "downloading")
				_Action(L"Downloading update", L"The taskbar restarts when it is ready", [] {});
			else
			{
				std::wstring note = update.Status == "checking" ? L"Checking GitHub" : update.Status == "failed" ? L"Could not reach GitHub or check the download. Try again later." : update.Status == "latest" ? L"You have the latest version" : L"Nothing downloads until you choose to update";
				if (!update.Current.empty())
					note = L"Version " + Widen(update.Current) + L". " + note;
				_Action(L"Check for updates", note.c_str(), [this] { _Update([](Settings& next) { next.UpdateCheck++; }); });
			}
			if (_shell->OpenDelay > 0 && _shell->OpenDelay < 60000)
			{
				_Section(L"Speed");
				_Action((L"Start opened in " + std::to_wstring(_shell->OpenDelay) + L" ms").c_str(), L"Time from your last key press or click until Windows showed the menu", [] {});
			}
			_Section(L"Performance");
			_Performance();
			std::string report;
			if (ReadAll(RootFolder() + L"\\data\\layout.txt", report))
			{
				_Section(L"Compatibility");
				std::wstring version = Widen(report.substr(0, report.find_first_of("\r\n")));
				_Action(version.substr(0, version.find(L" monitors")).c_str(), L"Every change is saved with its original value and undone when you turn this off", [] {});
			}
			_Section(L"Help");
			_Action(_is_copied ? L"Copied" : L"Copy taskbar report", _is_copied ? L"Paste it wherever you report the problem" : L"Windows version and taskbar positions only. Nothing is sent.", [this]
			{
				std::string text;
				if (!ReadAll(RootFolder() + L"\\data\\layout.txt", text))
					return;
				winrt::Windows::ApplicationModel::DataTransfer::DataPackage package;
				package.SetText(winrt::hstring(Widen(text)));
				winrt::Windows::ApplicationModel::DataTransfer::Clipboard::SetContent(package);
				winrt::Windows::ApplicationModel::DataTransfer::Clipboard::Flush();
				_is_copied = true;
				Show(_page);
				_is_copied = false;
			});
			_Section(L"Recovery");
			_Action(L"Turn off customization", L"Ctrl+Alt+Shift+U turns it back on", [this] { _Update([](Settings& next) { next.Enabled = 0; }); });
			_Action(L"Reset all settings", L"Returns every option here to its default", [this]
			{
				_Update([](Settings& next)
				{
					int startup = next.Startup;
					int known = next.StartupKnown;
					int dump = next.Dump;
					int edit = next.LayoutEdit;
					int check = next.UpdateCheck;
					int install = next.UpdateInstall;
					next = Settings{};
					next.Startup = startup;
					next.StartupKnown = known;
					next.Dump = dump;
					next.LayoutEdit = edit;
					next.UpdateCheck = check;
					next.UpdateInstall = install;
				});
				_Paint();
				Show(_page);
			});
		}

		_scroll.UpdateLayout();
		_scroll.ChangeView(nullptr, wf::IReference<double>(offset), nullptr, true);

		if (isChanged && _shell->IsMotion(&Settings::MotionSections))
			motion::Enter(_body, { 0, 14.f * values.MotionIntensity / 100, 0 }, 1, 240, .4f, values.MotionSpeed / 100.f);
	}

	void Panel::_Preview()
	{
		const auto& values = _shell->Values;
		wchar_t clock[64]{};
		GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, nullptr, nullptr, clock, 64);
		_time.Text(clock);
		_date.Text(winrt::hstring(_shell->FormatDate()));

		for (const auto& [block, size, isShown] : { std::tuple{ _time, ClockTimePixels(values), values.ClockShowTime }, std::tuple{ _date, ClockDatePixels(values), values.ClockShowDate } })
		{
			block.FontFamily(wuxm::FontFamily(values.ClockFont.empty() ? L"Segoe UI Variable Text" : values.ClockFont));
			block.FontWeight({ uint16_t(values.ClockWeight ? values.ClockWeight : 400) });
			block.FontSize(size);
			block.LineStackingStrategy(wux::LineStackingStrategy::BlockLineHeight);
			block.LineHeight(std::round(size * 1.2));
			block.CharacterSpacing(values.ClockSpacing);
			block.Foreground(_Ink(255));
			block.HorizontalAlignment(values.ClockAlign == 0 ? wux::HorizontalAlignment::Left : values.ClockAlign == 1 ? wux::HorizontalAlignment::Center : wux::HorizontalAlignment::Right);
			block.Visibility(isShown ? wux::Visibility::Visible : wux::Visibility::Collapsed);
		}

		_date.Margin({ 0, double(values.ClockLineGap), 0, 0 });
		_sample.Margin({ double(values.ClockOffsetX), 0, 0, 0 });
		wuxm::TranslateTransform shift;
		shift.Y(values.ClockOffsetY);
		_sample.RenderTransform(shift);
	}

	void Panel::_Update(const std::function<void(Settings&)>& change)
	{
		auto next = _shell->Values;
		change(next);
		_shell->Commit(next);
		if (_page == 3 && _sample)
			_Preview();
	}

	void Panel::_Section(const wchar_t* title, bool isOpen)
	{
		std::wstring key = std::to_wstring(_page) + title;
		isOpen = isOpen || !_body.Children().Size() || _page == 8;
		if (auto found = _sections.find(key); found != _sections.end())
			isOpen = found->second;

		wuxc::TextBlock label;
		label.Text(title);
		label.FontFamily(TextFont());
		label.FontSize(14);
		label.FontWeight({ 600 });
		label.Foreground(_Ink(isOpen ? 255 : 190));
		auto arrow = Glyph(isOpen ? L"\uE70E" : L"\uE70D", 11);
		arrow.Foreground(_Ink(150));
		arrow.HorizontalAlignment(wux::HorizontalAlignment::Right);
		arrow.VerticalAlignment(wux::VerticalAlignment::Center);

		wuxc::Grid row;
		row.Children().Append(label);
		row.Children().Append(arrow);

		wuxc::Button head;
		head.HorizontalAlignment(wux::HorizontalAlignment::Stretch);
		head.HorizontalContentAlignment(wux::HorizontalAlignment::Stretch);
		head.Padding({ 12, 8, 12, 9 });
		head.Margin({ -12, _body.Children().Size() ? 4.0 : 0.0, -12, 0 });
		head.Content(row);
		FlattenButton(head, _Ink(255).Color());
		wux::Automation::AutomationProperties::SetName(head, title);
		wux::Automation::AutomationProperties::SetItemStatus(head, isOpen ? L"Expanded" : L"Collapsed");

		_group = wuxc::StackPanel();
		_group.Visibility(isOpen ? wux::Visibility::Visible : wux::Visibility::Collapsed);
		_group.Margin({ 0, 0, 0, 8 });
		head.Click(Guard([this, key, label, arrow, weak = winrt::make_weak(head), group = _group](auto&&, auto&&)
		{
			bool isShown = group.Visibility() == wux::Visibility::Collapsed;
			_sections[key] = isShown;
			group.Visibility(isShown ? wux::Visibility::Visible : wux::Visibility::Collapsed);
			label.Foreground(_Ink(isShown ? 255 : 190));
			arrow.Glyph(isShown ? L"\uE70E" : L"\uE70D");
			if (auto owner = weak.get())
				wux::Automation::AutomationProperties::SetItemStatus(owner, isShown ? L"Expanded" : L"Collapsed");
			if (isShown && _shell->IsMotion(&Settings::MotionSections))
				motion::Enter(group, { 0, -8.f * _shell->Values.MotionIntensity / 100, 0 }, 1, 200, 0, _shell->Values.MotionSpeed / 100.f);
		}));
		_body.Children().Append(head);
		_body.Children().Append(_group);
	}

	void Panel::_Performance()
	{
		_List(L"Performance", L"Choose a level", { L"Full effects", L"Balanced", L"Lightest" }, -1, [this](int level)
		{
			_Update([&](Settings& next)
			{
				next.DesktopRate = level ? 30 : 60;
				next.DesktopRun = level > 0;
				next.MonitorPace = level == 0 ? 2 : level == 1 ? 5 : 10;
				next.StartBlur = level == 2 ? 0 : next.StartBlur;
				next.TaskbarBlur = level == 2 ? 0 : next.TaskbarBlur;
				next.DockEffect = level == 2 ? 0 : next.DockEffect;
				next.IdleFade = level == 2 ? 0 : next.IdleFade;
				next.Motion = level < 2;
				next.DesktopStyle = level == 2 ? 0 : next.DesktopStyle;
			});
		});
	}

	static wuxm::SolidColorBrush Paint(int index, int count)
	{
		const wu::Color colors[] = { { 255, 255, 92, 122 }, { 255, 76, 194, 255 }, { 255, 255, 210, 63 }, { 255, 95, 224, 138 } };
		return wuxm::SolidColorBrush(colors[std::min(3, index * 4 / count)]);
	}

	void Panel::_Gallery()
	{
		_cards.clear();
		wuxc::VariableSizedWrapGrid grid;
		grid.Orientation(wuxc::Orientation::Horizontal);
		grid.ItemWidth(132);
		grid.ItemHeight(112);
		grid.Margin({ -4, 4, -12, 4 });
		auto accent = AccentColor(_shell->Values);
		auto body = ParseColor(_shell->Values.DesktopColor, 255);

		for (int style = 0; style < SceneCount; style++)
		{
			wuxc::Canvas area;
			area.Width(108);
			area.Height(68);
			Card card;
			card.Style = style;
			double size = SceneBody(style) * 31;
			if (size > 1)
			{
				wuxs::Ellipse ball;
				ball.Width(size * 2);
				ball.Height(size * 2);
				wuxm::LinearGradientBrush shade;
				shade.StartPoint({ .2f, .1f });
				shade.EndPoint({ .85f, .95f });
				wuxm::GradientStop light;
				light.Color(body);
				wuxm::GradientStop dark;
				dark.Color({ uint8_t(style == SceneGlobe ? 40 : 255), uint8_t(body.R / 5), uint8_t(body.G / 5), uint8_t(body.B / 5) });
				dark.Offset(1);
				if (style == SceneGlobe)
					light.Color({ 90, body.R, body.G, body.B });
				shade.GradientStops().Append(light);
				shade.GradientStops().Append(dark);
				ball.Fill(shade);
				wuxc::Canvas::SetLeft(ball, 54 - size);
				wuxc::Canvas::SetTop(ball, 34 - size);
				wuxc::Canvas::SetZIndex(ball, 100);
				area.Children().Append(ball);
				const wu::Color paints[] = { { 255, 76, 194, 255 }, { 255, 255, 112, 67 }, { 255, 108, 203, 95 }, { 255, 255, 202, 40 }, { 255, 171, 122, 232 }, { 255, 240, 240, 240 }, { 255, 236, 78, 104 } };
				for (int tile = 0; tile < 40 && (style == ScenePlanet || style == SceneSaturn); tile++)
				{
					wuxs::Rectangle square;
					square.Name(L"StyleDot");
					square.Width(size * .36);
					square.Height(size * .36);
					square.RadiusX(1);
					square.RadiusY(1);
					square.Fill(wuxm::SolidColorBrush(paints[(tile * 3) % 7]));
					square.RenderTransformOrigin({ .5f, .5f });
					square.RenderTransform(wuxm::CompositeTransform());
					wuxc::Canvas::SetZIndex(square, 100);
					area.Children().Append(square);
					card.Tiles.push_back(square);
				}
			}
			int count = style == SceneOff ? 8 : style == SceneAtom ? 9 : style == SceneCarousel ? 10 : 14;
			for (int index = 0; index < count; index++)
			{
				wuxs::Rectangle dot;
				dot.Name(L"StyleDot");
				dot.Width(7);
				dot.Height(7);
				dot.RadiusX(2);
				dot.RadiusY(2);
				dot.Fill(style == SceneOff ? _Ink(90) : _shell->Values.DesktopGroup ? Paint(style == SceneGalaxy ? (index % 2 ? count / 2 + index / 2 : index / 2) : index, count) : wuxm::SolidColorBrush(index % 3 == 0 ? accent : _Ink(index % 3 == 1 ? 235 : 170).Color()));
				dot.RenderTransformOrigin({ .5f, .5f });
				dot.RenderTransform(wuxm::CompositeTransform());
				if (style == SceneOff)
				{
					wuxc::Canvas::SetLeft(dot, 8 + 13 * (index / 4));
					wuxc::Canvas::SetTop(dot, 6 + 15 * (index % 4));
				}
				area.Children().Append(dot);
				card.Dots.push_back(dot);
			}
			if (style != SceneOff)
				_cards.push_back(card);

			wuxc::TextBlock label;
			label.Text(SceneName(style));
			label.FontFamily(TextFont());
			label.FontSize(12);
			label.Foreground(_Ink(style == _shell->Values.DesktopStyle ? 255 : 170));
			label.HorizontalAlignment(wux::HorizontalAlignment::Center);
			wuxc::StackPanel stack;
			stack.Spacing(4);
			stack.Children().Append(area);
			stack.Children().Append(label);

			wuxc::Button button;
			button.Width(124);
			button.Height(104);
			button.Padding({});
			button.Content(stack);
			FlattenButton(button, _Ink(255).Color());
			bool isChosen = style == _shell->Values.DesktopStyle;
			button.Background(_Ink(isChosen ? 22 : 9));
			button.BorderThickness(wux::ThicknessHelper::FromUniformLength(1.5));
			auto edge = isChosen ? wuxm::SolidColorBrush(accent) : _Ink(0);
			button.BorderBrush(edge);
			for (auto name : { L"ButtonBorderBrush", L"ButtonBorderBrushPointerOver", L"ButtonBorderBrushPressed" })
				button.Resources().Insert(winrt::box_value(name), edge);
			wux::Automation::AutomationProperties::SetName(button, SceneName(style));
			button.Click(Guard([this, style](auto&&, auto&&)
			{
				_Update([&](Settings& next) { next.DesktopStyle = style; });
				_shell->Defer([this] { Show(_page); });
			}));
			grid.Children().Append(button);
		}
		_group.Children().Append(grid);
		wuxc::TextBlock hint;
		hint.Text(L"Pauses 2 seconds after a full screen or maximized window covers the desktop.");
		hint.FontFamily(TextFont());
		hint.FontSize(12);
		hint.TextWrapping(wux::TextWrapping::Wrap);
		hint.Foreground(_Ink(140));
		hint.Margin({ 0, 6, 0, 4 });
		_group.Children().Append(hint);
		_Animate();

		if (!_timer)
		{
			_timer = wux::DispatcherTimer();
			_timer.Interval(std::chrono::milliseconds(33));
			_timer.Tick(Guard([this](auto&&, auto&&)
			{
				auto window = wux::Window::Current();
				if (!_is_open || _page != 5)
					return _timer.Stop();
				bool isSeen = window && window.Visible();
				_timer.Interval(std::chrono::milliseconds(isSeen ? 33 : 400));
				if (isSeen)
					_Animate();
			}));
		}
		_timer.Start();
	}

	void Panel::_Animate()
	{
		const auto& values = _shell->Values;
		double time = GetTickCount64() / 1000.0 * .8 * values.DesktopSpeed / 100 * (values.DesktopReverse ? -1 : 1);
		for (auto& card : _cards)
		{
			int used = 0;
			double ball = SceneBody(card.Style) * 31;
			for (int row = 0; row < 5 && !card.Tiles.empty(); row++)
			{
				const int sizes[] = { 5, 9, 12, 9, 5 };
				double down = 3.14159265 * (row + .5) / 5;
				for (int item = 0; item < sizes[row]; item++)
				{
					auto& tile = card.Tiles[used++];
					double angle = 6.2831853 * (item + (row % 2) * .5) / sizes[row] - time * 1.1;
					double depth = std::sin(down) * std::sin(angle);
					auto shift = tile.RenderTransform().as<wuxm::CompositeTransform>();
					shift.TranslateX(54 - ball * .18 + std::sin(down) * std::cos(angle) * ball * .95);
					shift.TranslateY(34 - ball * .18 - std::cos(down) * ball * .95);
					shift.ScaleX(std::max(.1, std::abs(std::sin(angle))));
					shift.ScaleY(std::max(.3, std::sin(down)));
					tile.Opacity(depth <= .05 ? 0 : std::min(1.0, .3 + depth));
				}
			}
			auto points = ScenePlace(card.Style, int(card.Dots.size()), time, values.DesktopTilt);
			double wide = 47 / SceneReach(card.Style);
			for (size_t index = 0; index < points.size(); index++)
			{
				auto shift = card.Dots[index].RenderTransform().as<wuxm::CompositeTransform>();
				double scale = SceneScale(points[index].Z);
				bool isRound = card.Style == ScenePlanet || card.Style == SceneGlobe || card.Style == SceneAtom;
				shift.TranslateX(50.5 + points[index].X * (isRound ? std::min(31.0, wide) : wide));
				shift.TranslateY(30.5 + points[index].Y * 31);
				shift.ScaleX(scale);
				shift.ScaleY(scale);
				card.Dots[index].Opacity(.45 + .55 * (points[index].Z + 1) / 2);
				wuxc::Canvas::SetZIndex(card.Dots[index], 100 + int(points[index].Z * 50) + (points[index].Z >= 0 ? 1 : -1));
			}
		}
	}

	void Panel::_List(const wchar_t* label, const wchar_t* hint, const std::vector<std::wstring>& items, int selected, std::function<void(int)> action)
	{
		wuxc::ComboBox input;
		input.Width(204);
		input.PlaceholderText(hint);
		for (const auto& text : items)
			input.Items().Append(winrt::box_value(winrt::hstring(text)));
		input.SelectedIndex(selected);
		input.SelectionChanged(Guard([=, this](const wf::IInspectable& sender, auto&&)
		{
			int index = sender.as<wuxc::ComboBox>().SelectedIndex();
			if (index < 0)
				return;
			action(index);
			_shell->Defer([this] { Show(_page); });
		}));
		_Row(label, input);
	}

	void Panel::_Row(const std::wstring& label, const wux::FrameworkElement& control, bool isEnabled)
	{
		wuxc::Grid row;
		row.MinHeight(44);
		row.Opacity(isEnabled ? 1 : .4);
		row.ColumnDefinitions().Append(wuxc::ColumnDefinition());
		wuxc::ColumnDefinition side;
		side.Width(wux::GridLengthHelper::Auto());
		row.ColumnDefinitions().Append(side);

		wuxc::TextBlock block;
		block.Text(label);
		block.FontFamily(TextFont());
		block.FontSize(14);
		block.Foreground(_Ink(255));
		block.TextWrapping(wux::TextWrapping::Wrap);
		block.VerticalAlignment(wux::VerticalAlignment::Center);
		block.Margin({ 0, 0, 16, 0 });
		row.Children().Append(block);

		control.VerticalAlignment(wux::VerticalAlignment::Center);
		control.HorizontalAlignment(wux::HorizontalAlignment::Right);
		if (auto input = control.try_as<wuxc::Control>())
			input.IsEnabled(isEnabled);
		wux::Automation::AutomationProperties::SetName(control, winrt::hstring(label));
		wuxc::Grid::SetColumn(control, 1);
		row.Children().Append(control);
		_group.Children().Append(row);
	}

	void Panel::_Toggle(const wchar_t* label, int Settings::* member, bool isRefreshing, bool isEnabled)
	{
		wuxc::ToggleSwitch input;
		input.IsOn(_shell->Values.*member);
		input.OnContent(nullptr);
		input.OffContent(nullptr);
		input.MinWidth(0);
		input.Margin({ 0, 0, -8, 0 });
		input.Toggled(Guard([=, this](const wf::IInspectable& sender, auto&&)
		{
			int value = sender.as<wuxc::ToggleSwitch>().IsOn();
			_Update([&](Settings& next) { next.*member = value; });
			if (isRefreshing)
				Show(_page);
		}));
		_Row(label, input, isEnabled);
	}

	void Panel::_Slider(const wchar_t* label, int Settings::* member, int low, int high, int step, const wchar_t* unit, bool isEnabled)
	{
		wuxc::TextBlock value;
		value.Text(winrt::hstring(std::to_wstring(_shell->Values.*member) + unit));
		value.FontFamily(TextFont());
		value.FontSize(12);
		value.Foreground(_Ink(150));
		value.Width(44);
		value.TextAlignment(wux::TextAlignment::Right);
		value.VerticalAlignment(wux::VerticalAlignment::Center);

		wuxc::Slider input;
		input.Width(168);
		input.Minimum(low);
		input.Maximum(high);
		input.StepFrequency(step);
		input.Value(_shell->Values.*member);
		input.IsThumbToolTipEnabled(false);
		input.IsEnabled(isEnabled);
		wux::Automation::AutomationProperties::SetName(input, label);
		input.ValueChanged(Guard([=, this, text = std::wstring(unit)](auto&&, const wuxcp::RangeBaseValueChangedEventArgs& change)
		{
			int number = int(std::lround(change.NewValue()));
			value.Text(winrt::hstring(std::to_wstring(number) + text));
			_Update([&](Settings& next) { next.*member = number; });
		}));

		wuxc::StackPanel group;
		group.Orientation(wuxc::Orientation::Horizontal);
		group.Spacing(8);
		group.Children().Append(input);
		group.Children().Append(value);
		_Row(label, group, isEnabled);
	}

	void Panel::_Choice(const wchar_t* label, int Settings::* member, const std::vector<std::pair<int, std::wstring>>& choices, bool isEnabled, bool isRefreshing)
	{
		wuxc::ComboBox input;
		input.Width(204);
		std::vector<int> keys;
		for (const auto& [key, text] : choices)
		{
			input.Items().Append(winrt::box_value(winrt::hstring(text)));
			keys.push_back(key);
			if (key == _shell->Values.*member)
				input.SelectedIndex(int(keys.size()) - 1);
		}
		input.SelectionChanged(Guard([=, this](const wf::IInspectable& sender, auto&&)
		{
			int index = sender.as<wuxc::ComboBox>().SelectedIndex();
			if (index >= 0)
				_Update([&](Settings& next) { next.*member = keys[index]; });
			if (isRefreshing)
				_shell->Defer([this] { Show(_page); });
		}));
		_Row(label, input, isEnabled);
	}

	void Panel::_Text(const wchar_t* label, std::wstring Settings::* member, const std::vector<std::pair<std::wstring, std::wstring>>& choices)
	{
		auto items = choices;
		const auto& current = _shell->Values.*member;
		if (std::find_if(items.begin(), items.end(), [&](const auto& item) { return item.first == current; }) == items.end())
			items.push_back({ current, current });

		wuxc::ComboBox input;
		input.Width(232);
		std::vector<std::wstring> keys;
		for (const auto& [key, text] : items)
		{
			input.Items().Append(winrt::box_value(winrt::hstring(text)));
			keys.push_back(key);
			if (key == current)
				input.SelectedIndex(int(keys.size()) - 1);
		}
		input.SelectionChanged(Guard([=, this](const wf::IInspectable& sender, auto&&)
		{
			int index = sender.as<wuxc::ComboBox>().SelectedIndex();
			if (index >= 0)
				_Update([&](Settings& next) { next.*member = keys[index]; });
		}));
		_Row(label, input);
	}

	void Panel::_Color(const wchar_t* label, std::wstring Settings::* member, const std::vector<std::wstring>& swatches)
	{
		wuxc::StackPanel group;
		group.Orientation(wuxc::Orientation::Horizontal);
		group.Spacing(4);

		auto choose = [=, this](const std::wstring& code)
		{
			_Update([&](Settings& next) { next.*member = code; });
			_Paint();
			Show(_page);
		};

		std::wstring current = _shell->Values.*member;
		bool isListed = std::find(swatches.begin(), swatches.end(), current) != swatches.end();
		auto items = swatches;
		if (!isListed)
			items.push_back(current);

		for (const auto& code : items)
		{
			wuxs::Ellipse dot;
			dot.Width(18);
			dot.Height(18);
			dot.Fill(wuxm::SolidColorBrush(code.empty() && member == &Settings::OutlineColor ? _Ink(255).Color() : code.empty() ? wu::ViewManagement::UISettings().GetColorValue(wu::ViewManagement::UIColorType::Accent) : ParseColor(code, 255)));
			dot.Stroke(_Ink(code == current ? 255 : 60));
			dot.StrokeThickness(code == current ? 2 : 1);

			wuxc::Button button;
			button.Width(30);
			button.Height(30);
			button.Padding({});
			button.Content(dot);
			FlattenButton(button, _Ink(255).Color());
			auto name = code.empty() ? std::wstring(member == &Settings::OutlineColor ? L"Automatic" : L"Windows accent") : code;
			wux::Automation::AutomationProperties::SetName(button, winrt::hstring(name));
			wuxc::ToolTipService::SetToolTip(button, winrt::box_value(winrt::hstring(name)));
			button.Click(Guard([=](auto&&, auto&&) { choose(code); }));
			group.Children().Append(button);
		}

		wuxc::ColorPicker picker;
		picker.IsAlphaEnabled(false);
		picker.IsHexInputVisible(false);
		picker.IsColorChannelTextInputVisible(false);
		picker.IsColorSliderVisible(true);
		picker.Color(current.empty() ? AccentColor(_shell->Values) : ParseColor(current, 255));
		picker.ColorChanged(Guard([=, this](auto&&, const wuxc::ColorChangedEventArgs& change)
		{
			auto color = change.NewColor();
			wchar_t code[16];
			swprintf(code, 16, L"#%02X%02X%02X", color.R, color.G, color.B);
			_Update([&](Settings& next) { next.*member = code; });
		}));

		wuxc::Flyout flyout;
		flyout.Content(picker);
		flyout.Closed(Guard([=, this](auto&&, auto&&)
		{
			if (!_is_open)
				return;
			_Paint();
			Show(_page);
		}));

		wuxc::Button more;
		more.Width(30);
		more.Height(30);
		more.Padding({});
		more.Content(Glyph(L"\uE790", 14));
		FlattenButton(more, _Ink(255).Color());
		more.Flyout(flyout);
		wux::Automation::AutomationProperties::SetName(more, L"Custom color");
		wuxc::ToolTipService::SetToolTip(more, winrt::box_value(L"Custom color"));
		group.Children().Append(more);
		_Row(label, group);
	}

	void Panel::_Action(const wchar_t* label, const wchar_t* caption, std::function<void()> action)
	{
		wuxc::TextBlock title;
		title.Text(label);
		title.FontFamily(TextFont());
		title.FontSize(14);
		title.Foreground(_Ink(255));

		wuxc::TextBlock note;
		note.Text(caption);
		note.FontFamily(TextFont());
		note.FontSize(12);
		note.Foreground(_Ink(140));

		wuxc::StackPanel group;
		group.Children().Append(title);
		group.Children().Append(note);

		wuxc::Button button;
		button.HorizontalAlignment(wux::HorizontalAlignment::Stretch);
		button.HorizontalContentAlignment(wux::HorizontalAlignment::Left);
		button.Padding({ 12, 8, 12, 10 });
		button.Margin({ -12, 0, 0, 0 });
		button.Content(group);
		FlattenButton(button, _Ink(255).Color());
		wux::Automation::AutomationProperties::SetName(button, label);
		button.Click(Guard([action](auto&&, auto&&) { action(); }));
		_group.Children().Append(button);
	}
}
