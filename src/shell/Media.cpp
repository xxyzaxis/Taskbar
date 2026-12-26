#include "Media.h"

namespace app
{
	static wuxm::FontFamily TextFont()
	{
		return wuxm::FontFamily(L"Segoe UI Variable Text, Segoe UI");
	}

	static std::wstring FormatTime(int64_t ticks)
	{
		int64_t seconds = std::max<int64_t>(0, ticks / 10000000);
		wchar_t text[32];
		if (seconds >= 3600)
			swprintf(text, 32, L"%lld:%02lld:%02lld", seconds / 3600, seconds / 60 % 60, seconds % 60);
		else
			swprintf(text, 32, L"%lld:%02lld", seconds / 60, seconds % 60);
		return text;
	}

	Media::Media(Shell* shell, HWND window) : _shell(shell), _window(window)
	{
	}

	wuxm::SolidColorBrush Media::_Ink(uint8_t alpha) const
	{
		uint8_t channel = WindowsMode(_shell->Values) == 1 ? 0 : 255;
		return wuxm::SolidColorBrush(wu::Color{ alpha, channel, channel, channel });
	}

	wuxm::Brush Media::_Cover() const
	{
		if (!_image)
			return _Ink(24);

		wuxm::ImageBrush brush;
		brush.ImageSource(_image);
		brush.Stretch(wuxm::Stretch::UniformToFill);
		return brush;
	}

	wuxc::Button Media::_Button(const wchar_t* glyph, const wchar_t* name, double size, int kind)
	{
		wuxc::FontIcon icon;
		icon.FontFamily(wuxm::FontFamily(L"Segoe Fluent Icons, Segoe MDL2 Assets"));
		icon.Glyph(glyph);
		icon.FontSize(size);
		icon.Foreground(_Ink(255));

		wuxc::Button button;
		button.Width(size * 2.2);
		button.Height(size * 2.2);
		button.Padding({});
		button.BorderThickness({});
		button.CornerRadius(wux::CornerRadiusHelper::FromUniformRadius(4));
		button.IsTabStop(false);
		button.Content(icon);
		auto resources = button.Resources();
		resources.Insert(winrt::box_value(L"ButtonBackground"), _Ink(0));
		resources.Insert(winrt::box_value(L"ButtonBackgroundPointerOver"), _Ink(28));
		resources.Insert(winrt::box_value(L"ButtonBackgroundPressed"), _Ink(16));
		button.Background(_Ink(0));
		wux::Automation::AutomationProperties::SetName(button, name);
		button.Click(Guard([this, kind](auto&&, auto&&) { _Command(kind); }));
		return button;
	}

	void Media::_Command(int kind)
	{
		if (!_session)
			return;
		if (kind == 0)
			_session.TrySkipPreviousAsync();
		else if (kind == 1)
			_session.TryTogglePlayPauseAsync();
		else
			_session.TrySkipNextAsync();
	}

	void Media::Attach(const wuxc::Grid& root, const wux::FrameworkElement& frame, const wux::FrameworkElement& strip, const wux::FrameworkElement& tray)
	{
		std::erase_if(_faces, [](const Face& face) { return !face.Root.get(); });
		for (auto& face : _faces)
			if (face.Root.get() == root)
			{
				face.Strip = winrt::make_weak(strip);
				face.Tray = winrt::make_weak(tray);
				return;
			}

		Face face;
		face.Root = winrt::make_weak(root);
		face.Strip = winrt::make_weak(strip);
		face.Tray = winrt::make_weak(tray);

		face.Body = wuxc::Grid();
		face.Body.Name(L"StyleMedia");
		face.Body.Height(40);
		face.Body.Padding({ 4, 0, 4, 0 });
		face.Body.ColumnSpacing(8);
		face.Body.CornerRadius(wux::CornerRadiusHelper::FromUniformRadius(4));
		face.Body.VerticalAlignment(wux::VerticalAlignment::Center);
		face.Body.HorizontalAlignment(wux::HorizontalAlignment::Left);
		face.Body.Visibility(wux::Visibility::Collapsed);
		face.Body.Background(_Ink(0));
		wuxc::Grid::SetColumnSpan(face.Body, 16);
		wuxc::Grid::SetRowSpan(face.Body, 16);
		wuxc::Canvas::SetZIndex(face.Body, 50);
		wux::Automation::AutomationProperties::SetName(face.Body, L"Now playing");

		for (int index = 0; index < 3; index++)
		{
			wuxc::ColumnDefinition column;
			column.Width(index == 1 ? wux::GridLengthHelper::FromValueAndType(1, wux::GridUnitType::Star) : wux::GridLengthHelper::Auto());
			face.Body.ColumnDefinitions().Append(column);
		}

		face.Art = wuxc::Border();
		face.Art.Width(32);
		face.Art.Height(32);
		face.Art.CornerRadius(wux::CornerRadiusHelper::FromUniformRadius(4));
		face.Body.Children().Append(face.Art);

		face.Text = wuxc::StackPanel();
		face.Text.VerticalAlignment(wux::VerticalAlignment::Center);
		face.Title = wuxc::TextBlock();
		face.Artist = wuxc::TextBlock();
		for (auto block : { face.Title, face.Artist })
		{
			block.FontFamily(TextFont());
			block.TextTrimming(wux::TextTrimming::CharacterEllipsis);
			block.TextWrapping(wux::TextWrapping::NoWrap);
			face.Text.Children().Append(block);
		}
		face.Title.FontSize(12);
		face.Title.FontWeight({ 600 });
		face.Artist.FontSize(11);
		wuxc::Grid::SetColumn(face.Text, 1);
		face.Body.Children().Append(face.Text);

		face.Buttons = wuxc::StackPanel();
		face.Buttons.Orientation(wuxc::Orientation::Horizontal);
		face.Buttons.VerticalAlignment(wux::VerticalAlignment::Center);
		wuxc::Grid::SetColumn(face.Buttons, 2);
		face.Body.Children().Append(face.Buttons);

		face.Body.PointerEntered(Guard([this](const wf::IInspectable& sender, auto&&) { sender.as<wuxc::Grid>().Background(_Ink(20)); }));
		face.Body.PointerExited(Guard([this](const wf::IInspectable& sender, auto&&) { sender.as<wuxc::Grid>().Background(_Ink(0)); }));
		face.Body.Tapped(Guard([this](const wf::IInspectable& sender, const wux::Input::TappedRoutedEventArgs& event)
		{
			for (auto node = event.OriginalSource().try_as<wux::DependencyObject>(); node; node = wuxm::VisualTreeHelper::GetParent(node))
				if (node.try_as<wuxc::Button>())
					return;
			event.Handled(true);
			_Open(sender.as<wux::FrameworkElement>());
		}));

		root.Children().Append(face.Body);
		_faces.push_back(face);
		Apply();
	}

	void Media::Apply()
	{
		bool isActive = _shell->Values.Enabled && _shell->Values.MediaWidget;
		if (isActive && !_is_started)
		{
			_is_started = true;
			_Start();
		}
		if (!isActive && _flyout)
			_flyout.Hide();
		_Show();
	}

	winrt::fire_and_forget Media::_Start()
	{
		try
		{
			_manager = co_await wmc::GlobalSystemMediaTransportControlsSessionManager::RequestAsync();
			_manager.CurrentSessionChanged([window = _window](auto&&, auto&&) { PostMessageW(window, WM_APP + 5, 0, 0); });
			PostMessageW(_window, WM_APP + 5, 0, 0);
		}
		catch (...)
		{
			_is_started = false;
			Log(L"media unavailable " + std::to_wstring(winrt::to_hresult()));
		}
	}

	void Media::Refresh()
	{
		if (!_manager)
			return;

		auto session = _manager.GetCurrentSession();
		if (session != _session)
		{
			_properties_changed.revoke();
			_playback_changed.revoke();
			_session = session;
			if (_session)
			{
				_properties_changed = _session.MediaPropertiesChanged(winrt::auto_revoke, [window = _window](auto&&, auto&&) { PostMessageW(window, WM_APP + 5, 0, 0); });
				_playback_changed = _session.PlaybackInfoChanged(winrt::auto_revoke, [window = _window](auto&&, auto&&) { PostMessageW(window, WM_APP + 5, 0, 0); });
			}
		}

		if (!_session)
		{
			_title.clear();
			_artist.clear();
			_image = nullptr;
			if (_flyout)
				_flyout.Hide();
			return _Show();
		}

		auto playback = _session.GetPlaybackInfo();
		_is_playing = playback && playback.PlaybackStatus() == wmc::GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing;
		_Show();
		_Load();
	}

	winrt::fire_and_forget Media::_Load()
	{
		int version = ++_version;
		try
		{
			auto session = _session;
			auto properties = co_await session.TryGetMediaPropertiesAsync();
			if (version != _version || !properties)
				co_return;

			std::wstring title{ properties.Title() };
			std::wstring artist{ properties.Artist() };
			bool isNew = title != _title || artist != _artist || !_image;
			_title = title;
			_artist = artist;
			_Show();
			if (!isNew)
				co_return;

			auto thumbnail = properties.Thumbnail();
			if (!thumbnail)
			{
				_image = nullptr;
				_Show();
				co_return;
			}

			auto stream = co_await thumbnail.OpenReadAsync();
			if (version != _version)
				co_return;

			wuxm::Imaging::BitmapImage image;
			image.DecodePixelWidth(240);
			co_await image.SetSourceAsync(stream);
			if (version != _version)
				co_return;

			_image = image;
			_Show();
		}
		catch (...)
		{
			Log(L"media details unavailable " + std::to_wstring(winrt::to_hresult()));
		}
	}

	void Media::_Paint(Face& face)
	{
		const auto& values = _shell->Values;
		face.Art.Visibility(values.MediaArt ? wux::Visibility::Visible : wux::Visibility::Collapsed);
		face.Art.Background(_Cover());
		face.Title.Text(winrt::hstring(_title.empty() ? L"Unknown title" : _title));
		face.Title.Foreground(_Ink(255));
		face.Artist.Text(winrt::hstring(_artist));
		face.Artist.Foreground(_Ink(170));
		face.Artist.Visibility(_artist.empty() ? wux::Visibility::Collapsed : wux::Visibility::Visible);
		face.Buttons.Visibility(values.MediaButtons ? wux::Visibility::Visible : wux::Visibility::Collapsed);

		if (face.Buttons.Children().Size() == 0)
		{
			auto toggle = _Button(L"\uE768", L"Play or pause", 13, 1);
			face.Toggle = toggle.Content().as<wuxc::FontIcon>();
			face.Buttons.Children().Append(_Button(L"\uE892", L"Previous track", 13, 0));
			face.Buttons.Children().Append(toggle);
			face.Buttons.Children().Append(_Button(L"\uE893", L"Next track", 13, 2));
		}
		face.Toggle.Glyph(_is_playing ? L"\uE769" : L"\uE768");
		face.Toggle.Foreground(_Ink(255));
	}

	bool Media::IsShown() const
	{
		return _shell->Values.Enabled && _shell->Values.MediaWidget && _session && (_is_playing || !_shell->Values.MediaHidePaused);
	}

	std::wstring Media::Describe() const
	{
		std::wstring text = L"player " + std::to_wstring(int(bool(_session))) + L" playing " + std::to_wstring(int(_is_playing)) + L" faces " + std::to_wstring(_faces.size());
		for (const auto& face : _faces)
			text += L" [" + std::to_wstring(int(face.Body.Visibility() == wux::Visibility::Visible)) + L" x " + std::to_wstring(int(face.Body.Margin().Left)) + L" w " + std::to_wstring(int(face.Body.ActualWidth())) + L"]";
		return text;
	}

	void Media::_Show()
	{
		bool isActive = IsShown();
		for (auto& face : _faces)
		{
			if (isActive)
				_Paint(face);
			if (!isActive)
				face.Body.Visibility(wux::Visibility::Collapsed);
		}
		if (isActive)
			PostMessageW(_window, WM_APP + 6, 0, 0);

		if (!_flyout || !_flyout.IsOpen())
			return;

		_large_art.Background(_Cover());
		_large_title.Text(winrt::hstring(_title.empty() ? L"Unknown title" : _title));
		_large_artist.Text(winrt::hstring(_artist));
		_large_toggle.Glyph(_is_playing ? L"\uE769" : L"\uE768");
		Tick();
	}

	std::pair<double, double> Media::Place(const wux::FrameworkElement& strip, double first, double last, double clockLeft, double clockRight, double limit, const std::vector<std::pair<double, double>>& taken, double goal, double size, double nudge)
	{
		const auto& values = _shell->Values;
		for (auto& face : _faces)
		{
			auto root = face.Root.get();
			if (!root || face.Strip.get() != strip)
				continue;
			if (!IsShown() || limit <= 0 || goal == -1)
			{
				face.Body.Visibility(wux::Visibility::Collapsed);
				continue;
			}

			double low = values.TaskbarEdgeLeft + 8;
			for (int index = 0; index < wuxm::VisualTreeHelper::GetChildrenCount(strip); index++)
			{
				auto item = wuxm::VisualTreeHelper::GetChild(strip, index).try_as<wux::FrameworkElement>();
				if (!item || winrt::get_class_name(item) != L"Taskbar.AugmentedEntryPointButton" || item.ActualWidth() < 1 || item.ActualOffset().x < -1000)
					continue;
				double right = item.TransformToVisual(root).TransformPoint({ 0, 0 }).X + item.ActualWidth();
				if (right < first)
					low = std::max(low, right + 4);
			}

			double high = limit - 8;
			double blockLeft = clockLeft < 0 ? first : std::min(first, clockLeft);
			double blockRight = clockLeft < 0 ? last : std::max(last, clockRight);
			int place = values.MediaPlace == 0 && blockLeft - low < 120 ? 2 : values.MediaPlace;
			double from = place == 0 ? low : blockRight + 12;
			double to = place == 0 ? blockLeft - 12 : high;
			for (bool isMoved = true; isMoved;)
			{
				isMoved = false;
				for (const auto& [start, end] : taken)
				{
					if (place != 1 && start < from + 8 && end > from - 8 && end + 8 > from + .5)
					{
						from = end + 8;
						isMoved = true;
					}
					if (place == 1 && end > to - 8 && start < to && start - 8 < to - .5)
					{
						to = start - 8;
						isMoved = true;
					}
				}
			}
			for (const auto& [start, end] : taken)
			{
				if (place != 1 && start >= from)
					to = std::min(to, start - 8);
				if (place == 1 && end <= to)
					from = std::max(from, end + 8);
			}
			double width = std::min(double(values.MediaWidth), to - from);
			double left = place == 1 ? to - width : from;
			if (goal >= 0)
			{
				width = size;
				left = goal;
			}

			if (nudge < 0 && goal < 0 && place != 1)
				width += nudge;
			else
				left = std::max(0.0, left + nudge);
			if (width < 40)
			{
				face.Body.Visibility(wux::Visibility::Collapsed);
				continue;
			}

			face.Body.Visibility(wux::Visibility::Visible);
			bool hasText = width >= (values.MediaButtons ? 170 : 90);
			face.Text.Visibility(hasText ? wux::Visibility::Visible : wux::Visibility::Collapsed);
			if (std::abs(face.Body.Width() - width) > .5 || std::isnan(face.Body.Width()))
				face.Body.Width(width);
			if (std::abs(face.Body.Margin().Left - left) > .5)
			{
				face.Body.Margin({ left, 0, 0, 0 });
				face.Body.Background(_Ink(0));
			}
			return { left, width };
		}
		return { 0, 0 };
	}

	winrt::fire_and_forget Media::_Seek(int64_t position)
	{
		try
		{
			if (_session)
				co_await _session.TryChangePlaybackPositionAsync(position);
		}
		catch (...)
		{
		}
	}

	void Media::CommitSeek()
	{
		KillTimer(_window, 11);
		if (_pending >= 0)
			_Seek(std::exchange(_pending, -1));
	}

	void Media::Tick()
	{
		if (_pending >= 0)
			return;

		if (!_flyout || !_flyout.IsOpen() || !_session)
		{
			KillTimer(_window, 10);
			return;
		}

		auto timeline = _session.GetTimelineProperties();
		int64_t length = timeline ? timeline.EndTime().count() - timeline.StartTime().count() : 0;
		int64_t position = timeline ? timeline.Position().count() : 0;
		if (timeline && _is_playing && timeline.LastUpdatedTime().time_since_epoch().count() > 0)
			position += std::max<int64_t>(0, (winrt::clock::now() - timeline.LastUpdatedTime()).count());
		position = std::min(position, length);

		auto visibility = length > 0 ? wux::Visibility::Visible : wux::Visibility::Collapsed;
		_progress.Visibility(visibility);
		_elapsed.Visibility(visibility);
		_total.Visibility(visibility);
		if (length <= 0)
			return;

		_is_seeking = true;
		_progress.Maximum(double(length) / 1e7);
		_progress.Value(double(position) / 1e7);
		_is_seeking = false;
		_elapsed.Text(winrt::hstring(FormatTime(position)));
		_total.Text(winrt::hstring(FormatTime(length)));
	}

	void Media::_Open(const wux::FrameworkElement& target)
	{
		if (!_session)
			return;

		_large_art = wuxc::Border();
		_large_art.Width(104);
		_large_art.Height(104);
		_large_art.CornerRadius(wux::CornerRadiusHelper::FromUniformRadius(6));

		_large_title = wuxc::TextBlock();
		_large_title.FontSize(16);
		_large_title.FontWeight({ 600 });
		_large_title.MaxLines(2);
		_large_title.TextWrapping(wux::TextWrapping::Wrap);
		_large_title.Foreground(_Ink(255));
		_large_artist = wuxc::TextBlock();
		_large_artist.FontSize(13);
		_large_artist.Foreground(_Ink(170));
		_large_artist.Margin({ 0, 2, 0, 0 });

		wuxc::StackPanel text;
		text.Width(212);
		text.VerticalAlignment(wux::VerticalAlignment::Top);
		for (auto block : { _large_title, _large_artist })
		{
			block.FontFamily(TextFont());
			block.TextTrimming(wux::TextTrimming::CharacterEllipsis);
			text.Children().Append(block);
		}

		auto toggle = _Button(L"\uE768", L"Play or pause", 20, 1);
		_large_toggle = toggle.Content().as<wuxc::FontIcon>();
		wuxc::StackPanel buttons;
		buttons.Orientation(wuxc::Orientation::Horizontal);
		buttons.Spacing(8);
		buttons.Margin({ -10, 8, 0, 0 });
		buttons.Children().Append(_Button(L"\uE892", L"Previous track", 16, 0));
		buttons.Children().Append(toggle);
		buttons.Children().Append(_Button(L"\uE893", L"Next track", 16, 2));
		for (const auto& child : buttons.Children())
			child.as<wux::FrameworkElement>().VerticalAlignment(wux::VerticalAlignment::Center);
		text.Children().Append(buttons);

		wuxc::StackPanel top;
		top.Orientation(wuxc::Orientation::Horizontal);
		top.Spacing(16);
		top.Children().Append(_large_art);
		top.Children().Append(text);

		_progress = wuxc::Slider();
		_progress.StepFrequency(1);
		_progress.IsThumbToolTipEnabled(false);
		_progress.Margin({ 0, 12, 0, 0 });
		wux::Automation::AutomationProperties::SetName(_progress, L"Position in track");
		auto accent = AccentColor(_shell->Values);
		for (auto name : { L"SliderTrackValueFill", L"SliderTrackValueFillPointerOver", L"SliderTrackValueFillPressed", L"SliderThumbBackground", L"SliderThumbBackgroundPointerOver", L"SliderThumbBackgroundPressed" })
			_progress.Resources().Insert(winrt::box_value(name), wuxm::SolidColorBrush(accent));
		_progress.ValueChanged(Guard([this](auto&&, const wuxcp::RangeBaseValueChangedEventArgs& change)
		{
			if (_is_seeking)
				return;
			_pending = int64_t(change.NewValue() * 1e7);
			_elapsed.Text(winrt::hstring(FormatTime(_pending)));
			SetTimer(_window, 11, 180, nullptr);
		}));

		_elapsed = wuxc::TextBlock();
		_total = wuxc::TextBlock();
		_total.HorizontalAlignment(wux::HorizontalAlignment::Right);
		wuxc::Grid times;
		for (auto block : { _elapsed, _total })
		{
			block.FontFamily(TextFont());
			block.FontSize(11);
			block.Foreground(_Ink(170));
			times.Children().Append(block);
		}
		times.Margin({ 0, -6, 0, 0 });

		wuxc::StackPanel card;
		card.Padding({ 16, 16, 16, 14 });
		card.RequestedTheme(WindowsMode(_shell->Values) == 1 ? wux::ElementTheme::Light : wux::ElementTheme::Dark);
		card.Children().Append(top);
		card.Children().Append(_progress);
		card.Children().Append(times);

		wux::Style style{ winrt::xaml_typename<wuxc::FlyoutPresenter>() };
		auto set = [&](const wux::DependencyProperty& property, const wf::IInspectable& value) { style.Setters().Append(wux::Setter(property, value)); };
		set(wuxc::Control::BackgroundProperty(), wuxm::SolidColorBrush(ParseColor(_shell->Values.StartColor, 255)));
		set(wuxc::Control::BorderBrushProperty(), _shell->OutlineBrush());
		set(wuxc::Control::BorderThicknessProperty(), winrt::box_value(wux::ThicknessHelper::FromUniformLength(_shell->Values.OutlineMenus ? _shell->Values.OutlineSize : 0)));
		set(wuxc::Control::PaddingProperty(), winrt::box_value(wux::Thickness{}));
		set(wuxc::Control::CornerRadiusProperty(), winrt::box_value(wux::CornerRadiusHelper::FromUniformRadius(8)));
		set(wux::FrameworkElement::MaxWidthProperty(), winrt::box_value(420.0));

		_flyout = wuxc::Flyout();
		_flyout.FlyoutPresenterStyle(style);
		_flyout.ShouldConstrainToRootBounds(false);
		_flyout.Placement(wuxcp::FlyoutPlacementMode::Top);
		_flyout.Content(card);
		_flyout.Opened(Guard([this](auto&&, auto&&)
		{
			_Show();
			SetTimer(_window, 10, 1000, nullptr);
		}));
		_flyout.Closed(Guard([this](auto&&, auto&&) { KillTimer(_window, 10); }));
		_flyout.ShowAt(target);
	}
}
