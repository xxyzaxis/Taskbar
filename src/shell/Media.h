#pragma once
#include "Shell.h"
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.UI.Xaml.Media.Imaging.h>

namespace app
{
	namespace wmc = winrt::Windows::Media::Control;

	class Media
	{
	public:
		Media(Shell* shell, HWND window);

		void Attach(const wuxc::Grid& root, const wux::FrameworkElement& frame, const wux::FrameworkElement& strip, const wux::FrameworkElement& tray);
		void Apply();
		void Refresh();
		bool IsShown() const;
		std::pair<double, double> Place(const wux::FrameworkElement& strip, double first, double last, double clockLeft, double clockRight, double limit, const std::vector<std::pair<double, double>>& taken, double goal, double width, double nudge);
		void Tick();
		void CommitSeek();
		std::wstring Describe() const;

	private:
		struct Face
		{
			winrt::weak_ref<wuxc::Grid> Root;
			winrt::weak_ref<wux::FrameworkElement> Strip;
			winrt::weak_ref<wux::FrameworkElement> Tray;
			wuxc::Grid Body{ nullptr };
			wuxc::Border Art{ nullptr };
			wuxc::StackPanel Text{ nullptr };
			wuxc::TextBlock Title{ nullptr };
			wuxc::TextBlock Artist{ nullptr };
			wuxc::StackPanel Buttons{ nullptr };
			wuxc::FontIcon Toggle{ nullptr };
		};

		winrt::fire_and_forget _Start();
		winrt::fire_and_forget _Load();
		winrt::fire_and_forget _Seek(int64_t position);
		void _Command(int kind);
		void _Show();
		void _Open(const wux::FrameworkElement& target);
		void _Paint(Face& face);
		wuxc::Button _Button(const wchar_t* glyph, const wchar_t* name, double size, int kind);
		wuxm::SolidColorBrush _Ink(uint8_t alpha) const;
		wuxm::Brush _Cover() const;

		Shell* _shell;
		HWND _window;
		bool _is_started = false;
		bool _is_playing = false;
		bool _is_seeking = false;
		int _version = 0;
		int64_t _pending = -1;
		std::vector<Face> _faces;
		std::wstring _title;
		std::wstring _artist;
		std::wstring _source;
		wmc::GlobalSystemMediaTransportControlsSessionManager _manager{ nullptr };
		wmc::GlobalSystemMediaTransportControlsSession _session{ nullptr };
		wmc::GlobalSystemMediaTransportControlsSession::MediaPropertiesChanged_revoker _properties_changed;
		wmc::GlobalSystemMediaTransportControlsSession::PlaybackInfoChanged_revoker _playback_changed;
		wuxm::Imaging::BitmapImage _image{ nullptr };
		wuxc::Flyout _flyout{ nullptr };
		wuxc::Border _large_art{ nullptr };
		wuxc::TextBlock _large_title{ nullptr };
		wuxc::TextBlock _large_artist{ nullptr };
		wuxc::TextBlock _elapsed{ nullptr };
		wuxc::TextBlock _total{ nullptr };
		wuxc::Slider _progress{ nullptr };
		wuxc::FontIcon _large_toggle{ nullptr };
	};
}
