#pragma once
#include "Shell.h"
#include "../common/Scene.h"

namespace app
{
	class Panel
	{
	public:
		explicit Panel(Shell* shell);

		void Attach(const wux::FrameworkElement& power);
		bool IsAttached() const;
		void Sync();
		void Open();
		void Close(bool isAnimated);
		void Show(int page);

	private:
		void _Build(const wuxc::Grid& host);
		void _Place(const wux::FrameworkElement& power, const wuxc::Panel& strip);
		void _AttachUpdate(const wuxc::Panel& strip);
		void _Paint();
		void _Section(const wchar_t* title, bool isOpen = false);
		void _List(const wchar_t* label, const wchar_t* hint, const std::vector<std::wstring>& items, int selected, std::function<void(int)> action);
		void _Row(const std::wstring& label, const wux::FrameworkElement& control, bool isEnabled = true);
		void _Toggle(const wchar_t* label, int Settings::* member, bool isRefreshing = false, bool isEnabled = true);
		void _Slider(const wchar_t* label, int Settings::* member, int low, int high, int step, const wchar_t* unit, bool isEnabled = true);
		void _Choice(const wchar_t* label, int Settings::* member, const std::vector<std::pair<int, std::wstring>>& choices, bool isEnabled = true, bool isRefreshing = false);
		void _Text(const wchar_t* label, std::wstring Settings::* member, const std::vector<std::pair<std::wstring, std::wstring>>& choices);
		void _Color(const wchar_t* label, std::wstring Settings::* member, const std::vector<std::wstring>& swatches);
		void _Action(const wchar_t* label, const wchar_t* caption, std::function<void()> action);
		void _Preview();
		void _Gallery();
		void _Performance();
		void _Animate();
		void _Update(const std::function<void(Settings&)>& change);
		wuxm::SolidColorBrush _Ink(uint8_t alpha) const;

		Shell* _shell;
		int _page = 9;
		struct Card
		{
			int Style = 0;
			std::vector<wuxs::Rectangle> Dots;
			std::vector<wuxs::Rectangle> Tiles;
		};

		std::vector<Card> _cards;
		wux::DispatcherTimer _timer{ nullptr };
		int _block = 0;
		std::map<std::wstring, bool> _sections;
		bool _is_copied = false;
		bool _is_open = false;
		winrt::weak_ref<wuxc::Button> _entry;
		winrt::weak_ref<wuxc::Button> _update;
		wuxc::Grid _root{ nullptr };
		wuxc::StackPanel _rail{ nullptr };
		wuxc::StackPanel _body{ nullptr };
		wuxc::StackPanel _group{ nullptr };
		wuxc::ScrollViewer _scroll{ nullptr };
		wuxc::StackPanel _sample{ nullptr };
		wuxc::TextBlock _time{ nullptr };
		wuxc::TextBlock _date{ nullptr };
	};
}
