#pragma once
#include "Shell.h"

namespace app
{
	struct Spot
	{
		int Kind = 0;
		double Left = 0;
		double Width = 0;
	};

	class Arrange
	{
	public:
		Arrange(Shell* shell, HWND window);

		bool IsEditing() const;
		void Toggle();
		void Stop();
		void Tick();
		void Measure();
		void Apply();
		void Wake();
		void CheckIdle();
		double PlaceMonitor(const wux::FrameworkElement& strip, const wuxc::Grid& root, double limit, double last, double goal);
		void Update(const wux::FrameworkElement& strip, const wuxc::Grid& root, const wux::FrameworkElement& tray, const std::vector<Spot>& spots, double space);
		void Hide(const wux::FrameworkElement& strip);
		std::wstring Describe() const;

	private:
		struct Board
		{
			winrt::weak_ref<wux::FrameworkElement> Strip;
			winrt::weak_ref<wux::FrameworkElement> Tray;
			winrt::weak_ref<wuxc::Grid> Root;
			std::vector<wuxc::Border> Islands;
			std::vector<wuxc::Border> Handles;
			std::vector<Spot> Spots;
			std::vector<Spot> Rest;
			wuxc::Canvas Cover{ nullptr };
			wuxs::Rectangle Guide{ nullptr };
			wuxc::StackPanel Monitor{ nullptr };
			double Space = 0;
			std::vector<double> Shape;
			ULONGLONG Quiet = 0;
		};

		Board& _Board(const wux::FrameworkElement& strip, const wuxc::Grid& root);
		void _Clear(Board& board);
		void _BuildCover(Board& board);
		void _PlaceIslands(Board& board);
		void _PlaceHandles(Board& board);
		void _Drag(void* key, int kind, double middle);
		void _OpenBar();
		void _Describe(int kind);
		void _SetIdle(bool isIdle);
		wuxc::Button _Button(const wchar_t* text, std::function<void()> action);

		Shell* _shell;
		HWND _window;
		std::vector<Board> _boards;
		std::vector<Settings> _history;
		wuxc::Flyout _bar{ nullptr };
		wuxc::TextBlock _note{ nullptr };
		ULONGLONG _since = 0;
		ULONGLONG _left_at = 0;
		ULONGLONG _idle_time = 0;
		ULONGLONG _total_time = 0;
		int _cpu = 0;
		int _memory = 0;
		HWND _front = nullptr;
		int _held = -1;
		double _grip = 0;
		bool _is_moved = false;
		bool _is_editing = false;
		bool _is_idle = false;
	};
}
