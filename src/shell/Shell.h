#pragma once
#include "Pch.h"

namespace app
{
	enum class Host { Explorer, Start, Search, Other };

	struct Override
	{
		winrt::weak_ref<wux::DependencyObject> Target;
		wux::DependencyProperty Property{ nullptr };
		wf::IInspectable Original;
		wf::IInspectable Value;
		int64_t Token = 0;
	};

	enum class Role
	{
		None,
		TaskbarFill,
		TaskbarStroke,
		TaskbarSearch,
		TaskbarField,
		FieldText,
		FieldInput,
		TaskbarIndicator,
		TaskbarItem,
		TaskbarStrip,
		TaskbarTray,
		TaskbarIcon,
		TrayChevron,
		SearchBody,
		StartBody,
		StartPlace,
		ClockDate,
		ClockTime,
		Surface,
		Card,
		Shadow,
		Outline,
		Divider,
		FieldBorder,
		Menu,
		Dropdown,
		Tile,
		Section,
		PowerButton,
	};

	struct Tracked
	{
		void* Key = nullptr;
		Role Kind = Role::None;
		winrt::weak_ref<wux::FrameworkElement> Element;
	};

	void SetNativeMotion(bool isNative);
	std::wstring RootFolder();
	std::wstring SettingsPath();
	Host CurrentHost();
	void Log(const std::wstring& text);
	wu::Color ParseColor(const std::wstring& text, uint8_t alpha);
	wu::Color AccentColor(const Settings& settings);

	template <typename T>
	auto Guard(T action)
	{
		return [action = std::move(action)](auto&&... arguments)
		{
			try
			{
				action(arguments...);
			}
			catch (...)
			{
				static int count = 0;
				if (count++ < 5)
					Log(L"handler failed " + std::to_wstring(winrt::to_hresult()));
			}
		};
	}

	class Panel;
	class Media;
	class Arrange;

	class Shell
	{
	public:
		static Shell* Current();
		static Shell* Ensure();
		static void Broadcast();

		Settings Values;
		UpdateState Update;
		int OpenDelay = 0;

		void OnAdded(const wux::FrameworkElement& element, std::wstring_view type, std::wstring_view name);
		void Track(const wux::FrameworkElement& element, Role role);
		void Reload();
		void Commit(const Settings& settings);
		void Refresh();
		void Apply(Tracked& item);
		void Set(const wux::DependencyObject& target, const wux::DependencyProperty& property, const wf::IInspectable& value);
		void Unset(const wux::DependencyObject& target, const wux::DependencyProperty& property);
		void Dump(const wux::DependencyObject& root, const std::wstring& label);
		void PlayOpen();
		bool IsTracked(Role role) const;
		bool IsArranged() const;
		void Rearrange();
		void Defer(std::function<void()> action);
		void Forget(IUnknown* registry, InstanceHandle handle);
		wux::UIElement FindIcon(const wux::FrameworkElement& element, Role role) const;
		bool IsMotion(int Settings::* toggle) const;
		wuxm::Brush StartBrush() const;
		wuxm::Brush OutlineBrush() const;
		std::wstring FormatDate() const;

	private:
		Shell();
		static LRESULT CALLBACK _Procedure(HWND window, UINT message, WPARAM first, LPARAM second);
		void _Prepare(Tracked& item, const wux::FrameworkElement& element);
		void _CenterClocks();
		void _Listen(const wux::FrameworkElement& strip);
		void _Magnify(const wux::FrameworkElement& strip, double x);
		void _Recheck();
		void _Verify();
		void _Settle();
		void _Still(const std::vector<wux::FrameworkElement>& parts, bool isStill);
		std::vector<std::pair<winrt::weak_ref<wux::FrameworkElement>, winrt::Windows::UI::Composition::ImplicitAnimationCollection>> _slides;
		void _FitPlate(const wux::FrameworkElement& button, double left, double width, bool isFitted);
		struct Doubt
		{
			double Left = 0;
			double Before = 0;
			double After = 0;
			uint64_t Time = 0;
		};
		std::map<std::pair<void*, int>, double> _nudges;
		std::map<std::pair<void*, int>, Doubt> _doubts;
		int _corrections = 0;
		void _WriteReport();
		std::wstring _report;
#ifdef TEST_TRAY_INSIDE
		void _MoveTrayInside();
#endif
		void _AttachMedia();
		wuxc::Grid _FindRoot(const wux::FrameworkElement& strip) const;
		void _Shift(const wux::FrameworkElement& element, double x);
		void _CenterClock(const wux::FrameworkElement& strip, const wux::FrameworkElement& tray, const wux::FrameworkElement& time);
		void _PlaceClock(const wux::FrameworkElement& time);
		void _PlaceSearchIcon(const wux::FrameworkElement& label);
		void _PlaceStart(const wux::FrameworkElement& element);
		void _WatchWindow();
		void _Prune();
		void _DumpAll();
		void _Save();

		HWND _window = nullptr;
		std::vector<std::function<void()>> _deferred;
		std::wstring _arrangement;
		std::vector<winrt::weak_ref<wux::UIElement>> _listening;
		int _wheel = 0;
		bool _is_magnified = false;
		bool _is_applying = false;
		bool _is_save_pending = false;
		bool _is_window_watched = false;
		int _last_dump = 0;
		int _attach_attempts = 0;
		size_t _prune_mark = 256;
		Settings _baseline;
		IUnknown* _registry = nullptr;
		std::vector<InstanceHandle> _releases;
		std::set<void*> _scaled;
		std::set<void*> _sections;
		std::map<std::pair<void*, void*>, Override> _overrides;
		std::vector<Tracked> _tracked;
		Panel* _panel = nullptr;
		Media* _media = nullptr;
		Arrange* _arrange = nullptr;
		int _last_edit = 0;
	};

	namespace motion
	{
		struct Curve
		{
			wfn::float2 First;
			wfn::float2 Second;
		};

		void MagnifyTo(const wux::UIElement& element, float scale, int milliseconds);
		void ScaleTo(const wux::UIElement& element, float scale, int milliseconds, float speed);
		void Enter(const wux::UIElement& element, wfn::float3 offset, float scale, int milliseconds, float faded, float speed, int easing = 0);
		void Rest(const wux::UIElement& element);
		void AttachImplicit(const wux::UIElement& element, int milliseconds, float speed);
		void DetachImplicit(const wux::UIElement& element);
	}
}
