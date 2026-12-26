#define INITGUID
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <exdisp.h>
#include <shlwapi.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <d2d1_1.h>
#include <d2d1_1helper.h>
#include <dcomp.h>
#include <dwrite.h>
#include <map>
#include <string>
#include <vector>
#include "../common/Settings.h"
#include "../common/Scene.h"
#include "Desktop.h"
#include "Groups.h"

namespace app
{
	static const GUID display_state{ 0x6fe69556, 0x704a, 0x47a0, { 0x8f, 0x24, 0xc2, 0x8d, 0x93, 0x6f, 0xda, 0x47 } };
	static const GUID top_browser{ 0x4C96BE40, 0x915C, 0x11CF, { 0x99, 0xD3, 0x00, 0xAA, 0x00, 0x4A, 0xE8, 0x37 } };

	template <typename T>
	static T* Load(const wchar_t* library, const char* name)
	{
		HMODULE module = LoadLibraryExW(library, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
		return module ? reinterpret_cast<T*>(reinterpret_cast<void*>(GetProcAddress(module, name))) : nullptr;
	}

	template <typename T>
	struct Com
	{
		T* Item = nullptr;
		Com() = default;
		Com(const Com& other) : Item(other.Item) { if (Item) Item->AddRef(); }
		Com(Com&& other) noexcept : Item(std::exchange(other.Item, nullptr)) {}
		Com& operator=(Com other) { std::swap(Item, other.Item); return *this; }
		~Com() { Reset(); }
		void Reset() { if (auto item = std::exchange(Item, nullptr)) item->Release(); }
		T** Put() { Reset(); return &Item; }
		void** Any() { return reinterpret_cast<void**>(Put()); }
		T* operator->() const { return Item; }
		explicit operator bool() const { return Item != nullptr; }
	};

	struct Sprite
	{
		std::wstring Key;
		std::wstring Name;
		PITEMID_CHILD Child = nullptr;
		int Group = -1;
		Com<ID2D1Bitmap1> Image;
		Com<IDWriteTextLayout> Label;
		POINT Placed{ LONG_MIN, LONG_MIN };
		POINT Real{};
		POINT Raw{};
		bool IsPinned = false;
		double X = 0;
		double Y = 0;
		double Z = 0;
		double Scale = 1;
		double Glow = 0;
		double FromX = 0;
		double FromY = 0;
		double FromScale = 1;
		double ToX = 0;
		double ToY = 0;
	};

	class Desktop
	{
	public:
		explicit Desktop(const std::wstring& folder) : _folder(folder) {}

		int Run(HANDLE owner);
		bool Restore();
		bool Open(Com<IFolderView2>& view)
		{
			if (!_Connect())
				return false;
			view = _items;
			return true;
		}

	private:
		enum class Phase { Real, Lift, Spin, Settle };

		bool _Find();
		bool _Connect();
		bool _Prepare();
		bool _Resize();
		void _LoadIcons();
		void _LoadImage(Sprite& sprite);
		void _SavePins();
		bool _SaveOriginal();
		bool _IsOutside() const;
		void _PlacePins();
		std::map<std::wstring, POINT> _ReadPlaces(const std::wstring& path) const;
		void _WritePlaces(const std::wstring& path, const std::map<std::wstring, POINT>& places, int flags) const;
		void _SetVeil(int alpha);
		void _Raise();
		void _Project();
		void _Solve();
		void _MoveReal();
		void _Begin(Phase phase);
		void _Step();
		void _Draw();
		void _DrawLegend();
		void _DrawBody(bool isFront);
		void _DrawSprite(const Sprite& sprite, double strength);
		bool _IsFront() const;
		bool _IsBusy() const;
		void _SetShield(bool isOn);
		bool _IsCovered() const;
		bool _Reread();
		int _FindSprite(POINT point) const;
		void _Anchor(int index, POINT point);
		void _Release();
		void _Interact();
		void _WriteState() const;
		ID2D1SolidColorBrush* _Ink(float red, float green, float blue, float alpha);
		static LRESULT CALLBACK _Procedure(HWND window, UINT message, WPARAM first, LPARAM second);
		static void CALLBACK _OnFront(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD);

		std::wstring _folder;
		Settings _values;
		HWND _window = nullptr;
		HWND _root = nullptr;
		HWND _view = nullptr;
		HWND _list = nullptr;
		Com<IFolderView2> _items;
		Com<IShellFolder> _shell;
		Com<ID3D11Device> _device;
		Com<IDXGISwapChain1> _chain;
		Com<IDCompositionDevice> _composer;
		Com<IDCompositionTarget> _target;
		Com<IDCompositionVisual> _visual;
		Com<ID2D1Factory1> _factory;
		Com<ID2D1DeviceContext> _paint;
		Com<ID2D1Bitmap1> _surface;
		Com<ID2D1SolidColorBrush> _brush;
		Com<IDWriteFactory> _writer;
		Com<IDWriteTextFormat> _format;
		std::vector<Sprite> _sprites;
		Sorter _sorter;
		std::map<int, Com<IDWriteTextLayout>> _legend;
		std::map<int, Com<ID2D1RadialGradientBrush>> _halos;
		std::map<std::wstring, POINT> _pins;
		RECT _area{};
		RECT _work{};
		Phase _phase = Phase::Real;
		double _dpi = 1;
		double _icon = 48;
		double _cell_x = 76;
		double _cell_y = 100;
		double _time = 0;
		double _elapsed = 0;
		double _center_x = 0;
		double _center_y = 0;
		double _radius = 300;
		double _strength = 0;
		LARGE_INTEGER _clock{};
		LARGE_INTEGER _pace{};
		POINT _pointer{};
		int _gather = 0;
		bool _is_veiled = false;
		bool _is_wide = false;
		bool _is_pressed = false;
		bool _is_held = false;
		bool _is_settle_wanted = false;
		bool _is_menu_wanted = false;
		bool _is_menu_shown = false;
		bool _is_anchored = false;
		bool _is_touched = false;
		int _hover = -1;
		int _interval = 1;
		int _local_frames = 0;
		int _known_count = 0;
		bool _is_click_wanted = false;
		int _dump = 0;
		double _flow = 1;
		ULONGLONG _calm_since = 0;
		ULONGLONG _menu_since = 0;
		ULONGLONG _foreign_since = 0;
		ULONGLONG _hidden_since = 0;
		ULONGLONG _start_since = 0;
		ULONGLONG _checked_at = 0;
		ULONGLONG _moved_at = 0;
		ULONGLONG _seen_at = 0;
		bool _is_covered = false;
		POINT _press{};
		bool _is_dark = false;
		static Desktop* _current;
	};

	Desktop* Desktop::_current = nullptr;

	static std::wstring ClassOf(HWND window)
	{
		wchar_t name[64]{};
		GetClassNameW(window, name, 64);
		return name;
	}

	static bool IsDesktopWindow(HWND window)
	{
		auto name = ClassOf(window);
		return name == L"Progman" || name == L"WorkerW";
	}

	static bool IsNavigating()
	{
		if ((GetAsyncKeyState(VK_MENU) | GetAsyncKeyState(VK_LWIN) | GetAsyncKeyState(VK_RWIN)) & 0x8000)
			return false;
		for (int key : { VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, VK_TAB, VK_F2, VK_RETURN, VK_DELETE, VK_HOME, VK_END, VK_SPACE })
			if (GetAsyncKeyState(key) & 0x8000)
				return true;
		for (int key = '0'; key <= 'Z'; key++)
			if ((key <= '9' || key >= 'A') && (GetAsyncKeyState(key) & 0x8000))
				return true;
		return false;
	}

	static bool IsStart(HWND window)
	{
		return ClassOf(window) == L"Windows.UI.Core.CoreWindow";
	}

	static bool IsMenuHost(HWND window)
	{
		RECT area{};
		return ClassOf(window).starts_with(L"XamlExplorerHostIslandWindow") && GetWindowRect(window, &area) && IsRectEmpty(&area);
	}

	static bool IsMenuOpen(HWND list)
	{
		struct State
		{
			DWORD Owner = 0;
			bool IsOpen = false;
		};

		State state;
		GetWindowThreadProcessId(list, &state.Owner);
		EnumWindows([](HWND window, LPARAM data) -> BOOL
		{
			auto& found = *reinterpret_cast<State*>(data);
			DWORD owner = 0;
			RECT area{};
			if (!IsWindowVisible(window) || !GetWindowRect(window, &area) || IsRectEmpty(&area))
				return TRUE;
			GetWindowThreadProcessId(window, &owner);
			if (owner != found.Owner)
				return TRUE;
			auto name = ClassOf(window);
			found.IsOpen = name == L"#32768" || name.find(L"PopupWindowSiteBridge") != std::wstring::npos;
			return !found.IsOpen;
		}, reinterpret_cast<LPARAM>(&state));
		return state.IsOpen;
	}

	static HWND FindView(HWND& root)
	{
		root = FindWindowW(L"Progman", nullptr);
		HWND view = root ? FindWindowExW(root, nullptr, L"SHELLDLL_DefView", nullptr) : nullptr;
		for (HWND worker = nullptr; !view && (worker = FindWindowExW(nullptr, worker, L"WorkerW", nullptr));)
			if ((view = FindWindowExW(worker, nullptr, L"SHELLDLL_DefView", nullptr)))
				root = worker;
		return view;
	}

	bool Desktop::_Find()
	{
		_view = FindView(_root);
		_list = _view ? FindWindowExW(_view, nullptr, L"SysListView32", nullptr) : nullptr;
		return _list && IsWindowVisible(_list);
	}

	bool Desktop::_Connect()
	{
		Com<IShellWindows> windows;
		if (FAILED(CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_ALL, IID_PPV_ARGS(windows.Put()))))
			return false;

		VARIANT place{};
		VARIANT empty{};
		place.vt = VT_I4;
		place.lVal = CSIDL_DESKTOP;
		long handle = 0;
		Com<IDispatch> dispatch;
		Com<IServiceProvider> provider;
		Com<IShellBrowser> browser;
		Com<IShellView> view;
		if (windows->FindWindowSW(&place, &empty, SWC_DESKTOP, &handle, SWFO_NEEDDISPATCH, dispatch.Put()) != S_OK || !dispatch)
			return false;
		if (FAILED(dispatch->QueryInterface(IID_PPV_ARGS(provider.Put()))) || FAILED(provider->QueryService(top_browser, IID_PPV_ARGS(browser.Put()))))
			return false;
		if (FAILED(browser->QueryActiveShellView(view.Put())) || FAILED(view->QueryInterface(IID_PPV_ARGS(_items.Put()))))
			return false;
		return SUCCEEDED(_items->GetFolder(IID_IShellFolder, _shell.Any()));
	}

	bool Desktop::_Prepare()
	{
		auto make_device = Load<decltype(D3D11CreateDevice)>(L"d3d11.dll", "D3D11CreateDevice");
		auto make_factory = Load<HRESULT WINAPI(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**)>(L"d2d1.dll", "D2D1CreateFactory");
		auto make_writer = Load<decltype(DWriteCreateFactory)>(L"dwrite.dll", "DWriteCreateFactory");
		auto make_composer = Load<decltype(DCompositionCreateDevice)>(L"dcomp.dll", "DCompositionCreateDevice");
		if (!make_device || !make_factory || !make_writer || !make_composer)
			return false;

		UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
		if (FAILED(make_device(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, nullptr, 0, D3D11_SDK_VERSION, _device.Put(), nullptr, nullptr)) &&
			FAILED(make_device(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, nullptr, 0, D3D11_SDK_VERSION, _device.Put(), nullptr, nullptr)))
			return false;

		Com<IDXGIDevice> bridge;
		Com<ID2D1Device> painter;
		if (FAILED(_device->QueryInterface(IID_PPV_ARGS(bridge.Put()))))
			return false;
		bridge->SetGPUThreadPriority(-7);
		if (FAILED(make_factory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), nullptr, _factory.Any())))
			return false;
		if (FAILED(_factory->CreateDevice(bridge.Item, painter.Put())) || FAILED(painter->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, _paint.Put())))
			return false;
		if (FAILED(_paint->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 1), _brush.Put())))
			return false;
		_paint->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);

		if (FAILED(make_writer(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(_writer.Put()))))
			return false;
		if (FAILED(make_composer(bridge.Item, __uuidof(IDCompositionDevice), _composer.Any())))
			return false;
		if (FAILED(_composer->CreateTargetForHwnd(_window, TRUE, _target.Put())) || FAILED(_composer->CreateVisual(_visual.Put())))
			return false;
		_target->SetRoot(_visual.Item);
		return _Resize();
	}

	bool Desktop::_Resize()
	{
		MONITORINFO monitor{ sizeof(monitor) };
		GetMonitorInfoW(MonitorFromPoint({ 0, 0 }, MONITOR_DEFAULTTOPRIMARY), &monitor);
		_area = monitor.rcMonitor;
		if (_is_wide)
		{
			_area.left = GetSystemMetrics(SM_XVIRTUALSCREEN);
			_area.top = GetSystemMetrics(SM_YVIRTUALSCREEN);
			_area.right = _area.left + GetSystemMetrics(SM_CXVIRTUALSCREEN);
			_area.bottom = _area.top + GetSystemMetrics(SM_CYVIRTUALSCREEN);
		}
		_work = monitor.rcWork;
		_dpi = GetDpiForWindow(_list) / 96.0;
		DEVMODEW mode{};
		mode.dmSize = sizeof(mode);
		if (EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &mode) && mode.dmDisplayFrequency > 1)
			_interval = std::max(1, int(std::lround(mode.dmDisplayFrequency / 60.0)));
		UINT width = UINT(_area.right - _area.left);
		UINT height = UINT(_area.bottom - _area.top);
		SetWindowPos(_window, nullptr, _area.left, _area.top, int(width), int(height), SWP_NOACTIVATE | SWP_NOZORDER);

		_paint->SetTarget(nullptr);
		_surface.Reset();
		_chain.Reset();
		Com<IDXGIDevice> bridge;
		Com<IDXGIAdapter> adapter;
		Com<IDXGIFactory2> maker;
		if (FAILED(_device->QueryInterface(IID_PPV_ARGS(bridge.Put()))) || FAILED(bridge->GetAdapter(adapter.Put())) || FAILED(adapter->GetParent(IID_PPV_ARGS(maker.Put()))))
			return false;

		DXGI_SWAP_CHAIN_DESC1 plan{};
		plan.Width = width;
		plan.Height = height;
		plan.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
		plan.SampleDesc.Count = 1;
		plan.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		plan.BufferCount = 2;
		plan.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
		plan.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
		if (FAILED(maker->CreateSwapChainForComposition(_device.Item, &plan, nullptr, _chain.Put())))
			return false;

		Com<IDXGISurface> buffer;
		auto options = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
		if (FAILED(_chain->GetBuffer(0, IID_PPV_ARGS(buffer.Put()))) || FAILED(_paint->CreateBitmapFromDxgiSurface(buffer.Item, &options, _surface.Put())))
			return false;
		_paint->SetTarget(_surface.Item);
		_visual->SetContent(_chain.Item);
		_composer->Commit();

		_format.Reset();
		_writer->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, float(12 * _dpi), L"en-us", _format.Put());
		if (_format)
			_format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
		for (auto& sprite : _sprites)
			sprite.Label.Reset();
		_legend.clear();
		return true;
	}

	std::map<std::wstring, POINT> Desktop::_ReadPlaces(const std::wstring& path) const
	{
		std::map<std::wstring, POINT> places;
		std::string text;
		if (!ReadAll(path, text, 4 << 20))
			return places;

		std::wstring wide = Widen(text);
		for (size_t start = 0; start < wide.size();)
		{
			size_t end = std::min(wide.find(L'\n', start), wide.size());
			std::wstring line = wide.substr(start, end - start);
			start = end + 1;
			POINT place{};
			int skip = 0;
			if (swscanf(line.c_str(), L"%ld %ld %n", &place.x, &place.y, &skip) == 2 && skip > 0 && size_t(skip) < line.size())
				places[line.substr(skip)] = place;
		}
		return places;
	}

	void Desktop::_WritePlaces(const std::wstring& path, const std::map<std::wstring, POINT>& places, int flags) const
	{
		std::wstring text = L"flags " + std::to_wstring(flags) + L"\n";
		for (const auto& [key, place] : places)
			text += std::to_wstring(place.x) + L" " + std::to_wstring(place.y) + L" " + key + L"\n";
		WriteAll(path, Narrow(text));
	}

	void Desktop::_SavePins()
	{
		_WritePlaces(_folder + L"\\desktop-pins.txt", _pins, 0);
	}

	void Desktop::_LoadIcons()
	{
		FOLDERVIEWMODE mode{};
		int size = 48;
		_items->GetViewModeAndIconSize(&mode, &size);
		POINT spacing{ 76, 100 };
		_items->GetSpacing(&spacing);
		_icon = size;
		_cell_x = std::max<double>(spacing.x, size + 8);
		_cell_y = std::max<double>(spacing.y, size + 30 * _dpi);

		POINT origin{ _area.left, _area.top };
		ScreenToClient(_list, &origin);
		int count = 0;
		_items->ItemCount(SVGIO_ALLVIEW, &count);
		std::vector<Sprite> next;
		for (int index = 0; index < count && index < 401; index++)
		{
			PITEMID_CHILD child = nullptr;
			if (FAILED(_items->Item(index, &child)) || !child)
				continue;

			Sprite sprite;
			STRRET text{};
			wchar_t* name = nullptr;
			if (SUCCEEDED(_shell->GetDisplayNameOf(child, SHGDN_FORPARSING, &text)) && SUCCEEDED(StrRetToStrW(&text, child, &name)))
			{
				sprite.Key = name;
				CoTaskMemFree(name);
			}
			name = nullptr;
			if (SUCCEEDED(_shell->GetDisplayNameOf(child, SHGDN_NORMAL, &text)) && SUCCEEDED(StrRetToStrW(&text, child, &name)))
			{
				sprite.Name = name;
				CoTaskMemFree(name);
			}
			if (sprite.Key.empty())
			{
				CoTaskMemFree(child);
				continue;
			}

			for (auto& old : _sprites)
				if (old.Key == sprite.Key)
				{
					sprite.Placed = old.Placed;
					sprite.Image = old.Image;
					sprite.Group = old.Name == sprite.Name ? old.Group : -1;
					if (old.Name == sprite.Name)
						sprite.Label = old.Label;
				}
			sprite.Child = child;
			_items->GetItemPosition(child, &sprite.Raw);
			sprite.Real = { sprite.Raw.x - origin.x, sprite.Raw.y - origin.y };
			sprite.IsPinned = _pins.contains(sprite.Key);
			next.push_back(std::move(sprite));
		}

		for (auto& old : _sprites)
			CoTaskMemFree(old.Child);
		_sprites = std::move(next);
		if (std::any_of(_sprites.begin(), _sprites.end(), [](const Sprite& sprite) { return sprite.Group < 0; }))
			_sorter.Refresh();
		for (auto& sprite : _sprites)
			if (sprite.Group < 0)
				sprite.Group = _sorter.Sort(sprite.Key, sprite.Name);
		std::stable_sort(_sprites.begin(), _sprites.end(), [this](const Sprite& a, const Sprite& b)
		{
			if (_values.DesktopGroup && a.Group != b.Group)
				return a.Group < b.Group;
			return StrCmpLogicalW(a.Name.c_str(), b.Name.c_str()) < 0;
		});
		for (auto& sprite : _sprites)
			if (!sprite.Image)
				_LoadImage(sprite);
		_known_count = count;
		_local_frames = 0;
	}

	void Desktop::_LoadImage(Sprite& sprite)
	{
		Com<IShellItemImageFactory> maker;
		HBITMAP bitmap = nullptr;
		int size = _icon * 1.6 > 96 ? 256 : 96;
		if ((FAILED(SHCreateItemFromParsingName(sprite.Key.c_str(), nullptr, IID_IShellItemImageFactory, maker.Any())) && FAILED(SHCreateItemWithParent(nullptr, _shell.Item, sprite.Child, IID_IShellItemImageFactory, maker.Any()))) ||
			FAILED(maker->GetImage({ size, size }, SIIGBF_BIGGERSIZEOK, &bitmap)) || !bitmap)
			return;

		BITMAP shape{};
		GetObjectW(bitmap, sizeof(shape), &shape);
		BITMAPINFO info{};
		info.bmiHeader.biSize = sizeof(info.bmiHeader);
		info.bmiHeader.biWidth = shape.bmWidth;
		info.bmiHeader.biHeight = -std::abs(shape.bmHeight);
		info.bmiHeader.biPlanes = 1;
		info.bmiHeader.biBitCount = 32;
		std::vector<uint32_t> pixels(size_t(shape.bmWidth) * std::abs(shape.bmHeight));
		HDC screen = GetDC(nullptr);
		GetDIBits(screen, bitmap, 0, UINT(std::abs(shape.bmHeight)), pixels.data(), &info, DIB_RGB_COLORS);
		ReleaseDC(nullptr, screen);
		DeleteObject(bitmap);

		bool hasAlpha = false;
		bool isStraight = false;
		for (auto pixel : pixels)
		{
			uint32_t alpha = pixel >> 24;
			hasAlpha = hasAlpha || alpha;
			isStraight = isStraight || (pixel & 255) > alpha || ((pixel >> 8) & 255) > alpha || ((pixel >> 16) & 255) > alpha;
		}
		for (auto& pixel : pixels)
		{
			if (!hasAlpha)
				pixel |= 0xFF000000;
			else if (isStraight)
			{
				uint32_t alpha = pixel >> 24;
				pixel = (alpha << 24) | ((((pixel >> 16) & 255) * alpha / 255) << 16) | ((((pixel >> 8) & 255) * alpha / 255) << 8) | ((pixel & 255) * alpha / 255);
			}
		}

		auto options = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
		_paint->CreateBitmap(D2D1::SizeU(UINT(shape.bmWidth), UINT(std::abs(shape.bmHeight))), pixels.data(), UINT(shape.bmWidth * 4), &options, sprite.Image.Put());
	}

	bool Desktop::_IsOutside() const
	{
		for (const auto& sprite : _sprites)
			if (sprite.Real.x + _icon / 2 < 0 || sprite.Real.y + _icon / 2 < 0 || sprite.Real.x > _area.right - _area.left || sprite.Real.y > _area.bottom - _area.top)
				return true;
		return false;
	}

	bool Desktop::_SaveOriginal()
	{
		std::wstring path = _folder + L"\\desktop-original.txt";
		std::string text;
		bool isKept = GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
		if (isKept && (!ReadAll(path, text, 4 << 20) || text.rfind("flags ", 0) != 0))
			return false;

		auto saved = _ReadPlaces(path);
		if (isKept && saved.empty())
			return false;
		DWORD flags = 0;
		if (FAILED(_items->GetCurrentFolderFlags(&flags)))
			return false;
		int kept = isKept ? atoi(text.c_str() + 6) : int(flags & (FWF_AUTOARRANGE | FWF_SNAPTOGRID));
		std::vector<std::wstring> fresh;
		auto gone = saved;
		for (const auto& sprite : _sprites)
		{
			gone.erase(sprite.Key);
			if (!saved.contains(sprite.Key))
				fresh.push_back(sprite.Key);
		}
		std::erase_if(gone, [&](const auto& item)
		{
			return item.first.starts_with(L"::") || GetFileAttributesW(item.first.c_str()) != INVALID_FILE_ATTRIBUTES || fresh.empty() || StrCmpIW(PathFindExtensionW(item.first.c_str()), PathFindExtensionW(fresh[0].c_str())) != 0;
		});
		if (fresh.size() == 1 && gone.size() == 1)
		{
			saved[fresh[0]] = gone.begin()->second;
			saved.erase(gone.begin()->first);
			if (auto pin = _pins.find(gone.begin()->first); pin != _pins.end())
			{
				_pins[fresh[0]] = pin->second;
				_pins.erase(gone.begin()->first);
				_SavePins();
				for (auto& sprite : _sprites)
					sprite.IsPinned = _pins.contains(sprite.Key);
			}
		}
		for (const auto& sprite : _sprites)
			if (!saved.contains(sprite.Key))
				saved[sprite.Key] = { sprite.Real.x + _area.left, sprite.Real.y + _area.top };
		_WritePlaces(path, saved, kept);
		if (_ReadPlaces(path).size() < saved.size())
			return false;
		return SUCCEEDED(_items->SetCurrentFolderFlags(FWF_AUTOARRANGE | FWF_SNAPTOGRID, 0));
	}

	bool Desktop::Restore()
	{
		std::wstring path = _folder + L"\\desktop-original.txt";
		std::string text;
		_Find();
		if (!_list)
			return false;
		_SetVeil(-1);
		if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
			return true;
		if (!ReadAll(path, text, 4 << 20) || (!_items && !_Connect()))
			return false;

		auto saved = _ReadPlaces(path);
		int flags = text.rfind("flags ", 0) == 0 ? atoi(text.c_str() + 6) : 0;
		POINT origin{};
		ScreenToClient(_list, &origin);
		_items->SetCurrentFolderFlags(FWF_AUTOARRANGE | FWF_SNAPTOGRID, 0);
		for (int attempt = 0; attempt < 12; attempt++)
		{
			if (attempt)
				Sleep(300);
			int count = 0;
			if (FAILED(_items->ItemCount(SVGIO_ALLVIEW, &count)) || count <= 0)
				continue;

			auto missing = saved;
			std::vector<PITEMID_CHILD> children;
			std::vector<POINT> places;
			for (int index = 0; index < count; index++)
			{
				PITEMID_CHILD child = nullptr;
				STRRET name{};
				wchar_t* key = nullptr;
				if (FAILED(_items->Item(index, &child)) || !child)
					continue;
				if (SUCCEEDED(_shell->GetDisplayNameOf(child, SHGDN_FORPARSING, &name)) && SUCCEEDED(StrRetToStrW(&name, child, &key)))
				{
					if (auto found = saved.find(key); found != saved.end())
					{
						children.push_back(child);
						places.push_back({ found->second.x + origin.x, found->second.y + origin.y });
						missing.erase(key);
						child = nullptr;
					}
					CoTaskMemFree(key);
				}
				CoTaskMemFree(child);
			}
			HRESULT result = children.empty() ? E_FAIL : _items->SelectAndPositionItems(UINT(children.size()), const_cast<PCUITEMID_CHILD*>(children.data()), places.data(), SVSI_POSITIONITEM);
			for (auto child : children)
				CoTaskMemFree(child);
			std::erase_if(missing, [](const auto& item) { return item.first.starts_with(L"::") || GetFileAttributesW(item.first.c_str()) == INVALID_FILE_ATTRIBUTES; });
			if (FAILED(result) || !missing.empty())
				continue;

			_items->SetCurrentFolderFlags(FWF_AUTOARRANGE | FWF_SNAPTOGRID, DWORD(flags));
			DeleteFileW(path.c_str());
			return true;
		}
		return false;
	}

	void Desktop::_SetVeil(int alpha)
	{
		LONG_PTR style = GetWindowLongPtrW(_list, GWL_EXSTYLE);
		if (alpha < 0)
		{
			if (style & WS_EX_LAYERED)
			{
				SetLayeredWindowAttributes(_list, 0, 255, LWA_ALPHA);
				SetWindowLongPtrW(_list, GWL_EXSTYLE, style & ~LONG_PTR(WS_EX_LAYERED));
				RedrawWindow(_list, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
			}
			_is_veiled = false;
			return;
		}
		if (!(style & WS_EX_LAYERED))
			SetWindowLongPtrW(_list, GWL_EXSTYLE, style | WS_EX_LAYERED);
		SetLayeredWindowAttributes(_list, 0, BYTE(alpha), LWA_ALPHA);
		_is_veiled = alpha < 255;
	}

	void Desktop::_Raise()
	{
		HWND above = GetWindow(_root, GW_HWNDPREV);
		if (above == _window)
			return;
		SetWindowPos(_window, above ? above : HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
	}

	bool Desktop::_IsFront() const
	{
		HWND front = GetForegroundWindow();
		return IsDesktopWindow(front) || IsMenuHost(front);
	}

	bool Desktop::_IsCovered() const
	{
		struct State
		{
			RECT Work{};
			bool IsCovered = false;
		};

		State state{ _work };
		if (_is_wide)
			EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR monitor, HDC, LPRECT, LPARAM data) -> BOOL
			{
				MONITORINFO info{ sizeof(info) };
				GetMonitorInfoW(monitor, &info);
				auto& work = reinterpret_cast<State*>(data)->Work;
				UnionRect(&work, &work, &info.rcWork);
				return TRUE;
			}, reinterpret_cast<LPARAM>(&state));
		EnumWindows([](HWND window, LPARAM data) -> BOOL
		{
			static auto read = Load<HRESULT WINAPI(HWND, DWORD, void*, DWORD)>(L"dwmapi.dll", "DwmGetWindowAttribute");
			auto& found = *reinterpret_cast<State*>(data);
			RECT area{};
			if (!IsWindowVisible(window) || IsIconic(window) || !GetWindowRect(window, &area))
				return TRUE;
			if (area.left > found.Work.left || area.top > found.Work.top || area.right < found.Work.right || area.bottom < found.Work.bottom)
				return TRUE;
			LONG_PTR style = GetWindowLongPtrW(window, GWL_EXSTYLE);
			DWORD cloaked = 0;
			if ((style & (WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) || IsDesktopWindow(window) || IsStart(window) || ClassOf(window).starts_with(L"XamlExplorerHostIslandWindow"))
				return TRUE;
			if (read && SUCCEEDED(read(window, 14, &cloaked, sizeof(cloaked))) && cloaked)
				return TRUE;
			found.IsCovered = true;
			return FALSE;
		}, reinterpret_cast<LPARAM>(&state));
		return state.IsCovered;
	}

	bool Desktop::_IsBusy() const
	{
		GUITHREADINFO state{ sizeof(state) };
		DWORD thread = GetWindowThreadProcessId(_list, nullptr);
		if (GetGUIThreadInfo(thread, &state) && ((state.flags & (GUI_INMENUMODE | GUI_POPUPMENUMODE | GUI_INMOVESIZE)) || (state.hwndFocus && ClassOf(state.hwndFocus) == L"Edit") || state.hwndCapture))
			return true;
		if (IsMenuOpen(_list))
			return true;
		return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) || (GetAsyncKeyState(VK_RBUTTON) & 0x8000);
	}

	void Desktop::_SetShield(bool isOn)
	{
		LONG_PTR style = GetWindowLongPtrW(_window, GWL_EXSTYLE);
		LONG_PTR next = isOn ? style & ~LONG_PTR(WS_EX_TRANSPARENT) : style | WS_EX_TRANSPARENT;
		if (next != style)
			SetWindowLongPtrW(_window, GWL_EXSTYLE, next);
		_is_pressed = false;
		_is_settle_wanted = false;
	}

	int Desktop::_FindSprite(POINT point) const
	{
		double x = point.x - _area.left;
		double y = point.y - _area.top;
		int found = -1;
		for (size_t index = 0; index < _sprites.size(); index++)
		{
			const auto& sprite = _sprites[index];
			double half = std::max(_icon * sprite.Scale, _icon * .7) / 2 + 5 * _dpi;
			if (std::abs(sprite.X - x) <= half && y >= sprite.Y - half && y <= sprite.Y + half + 14 * _dpi && (found < 0 || sprite.Z > _sprites[found].Z))
				found = int(index);
		}
		return found;
	}

	void Desktop::_Anchor(int index, POINT point)
	{
		bool isPinned = index >= 0 && _sprites[index].IsPinned;
		if (index >= 0)
			_sprites[index].IsPinned = true;
		else
		{
			Sprite block;
			block.IsPinned = true;
			block.X = point.x - _area.left;
			block.Y = point.y - _area.top;
			_sprites.push_back(block);
		}
		_Solve();
		if (index >= 0)
			_sprites[index].IsPinned = isPinned;
		else
			_sprites.pop_back();
		_MoveReal();
		_is_anchored = true;
		_is_touched = false;
		_SetShield(false);
	}

	void Desktop::_Release()
	{
		_hover = -1;
		_is_menu_shown = false;
		Com<IShellView> view;
		if (_is_touched && _items && SUCCEEDED(_items->QueryInterface(IID_PPV_ARGS(view.Put()))))
			view->SelectItem(nullptr, SVSI_DESELECTOTHERS);
		if (_is_touched && !_Reread())
			_is_settle_wanted = true;
		bool isWanted = _is_settle_wanted;
		_is_touched = false;
		_is_anchored = false;
		_SetShield(true);
		_is_settle_wanted = isWanted;
	}

	void Desktop::_Interact()
	{
		POINT point{};
		GetCursorPos(&point);
		HWND under = WindowFromPoint(point);
		bool isOver = under == _window || IsDesktopWindow(GetAncestor(under, GA_ROOT));
		bool isDown = (GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON)) & 0x8000;
		ULONGLONG now = GetTickCount64();
		if (std::abs(point.x - _pointer.x) + std::abs(point.y - _pointer.y) > 2)
		{
			_pointer = point;
			_moved_at = now;
		}

		GUITHREADINFO state{ sizeof(state) };
		if ((GetGUIThreadInfo(GetWindowThreadProcessId(_list, nullptr), &state) && state.hwndFocus && ClassOf(state.hwndFocus) == L"Edit") || (IsDesktopWindow(GetForegroundWindow()) && IsNavigating()))
		{
			_is_settle_wanted = true;
			return;
		}

		if (_is_menu_shown)
		{
			if (now - _menu_since > 1500 && !_IsBusy())
			{
				_is_touched = true;
				_Release();
			}
			return;
		}

		if (_hover >= 0)
		{
			const auto& sprite = _sprites[_hover];
			if (isDown)
			{
				if (!_is_held)
					_press = point;
				_is_held = true;
				_is_touched = true;
				if (std::abs(point.x - _press.x) + std::abs(point.y - _press.y) > 10)
				{
					_SetVeil(255);
					_is_settle_wanted = true;
				}
				return;
			}
			_is_held = false;
			double x = std::abs(point.x - _area.left - sprite.X);
			double y = point.y - _area.top - sprite.Y;
			double half = std::max(_icon * sprite.Scale, _icon * .7) / 2 + 9 * _dpi;
			bool isInside = isOver && x < std::max(_cell_x / 2, half) && y > -std::max(_icon * .8, half) && y < std::max(_cell_y - _icon / 2, half + 14 * _dpi);
			if ((!isInside || now - _moved_at > 30000) && now - _checked_at > 90)
			{
				_checked_at = now;
				if (!_IsBusy())
					_Release();
			}
			return;
		}

		if (_is_menu_wanted || _is_click_wanted)
		{
			bool isMenu = std::exchange(_is_menu_wanted, false);
			_is_click_wanted = false;
			auto isAway = [&] { return std::abs(point.x - _press.x) + std::abs(point.y - _press.y) > 24; };
			int found = _FindSprite(_press);
			if (under != _window || isAway() || (!isMenu && found < 0))
				return;

			_Anchor(found, _press);
			_hover = found;
			_moved_at = now;
			_is_menu_shown = found < 0;
			_menu_since = now;
			GetCursorPos(&point);
			if (isAway())
				return _Release();

			INPUT clicks[2]{};
			for (auto& click : clicks)
				click.type = INPUT_MOUSE;
			bool isRight = isMenu != bool(GetSystemMetrics(SM_SWAPBUTTON));
			clicks[0].mi.dwFlags = isRight ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_LEFTDOWN;
			clicks[1].mi.dwFlags = isRight ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_LEFTUP;
			SendInput(2, clicks, sizeof(INPUT));
			_is_touched = true;
			return;
		}

		if (isDown && !_is_pressed && under == _window)
		{
			if (!_foreign_since)
				_foreign_since = now;
			if (now - _foreign_since > 150)
				_is_settle_wanted = true;
			return;
		}
		_foreign_since = 0;
		if (isDown || under != _window)
			return;

		int found = now - _moved_at < 200 ? _FindSprite(point) : -1;
		if (found < 0)
			return;
		_hover = found;
		_is_held = false;
		_Anchor(found, point);
	}

	void Desktop::_WriteState() const
	{
		std::wstring text = L"phase " + std::to_wstring(int(_phase)) + L" hover " + (_hover < 0 ? std::wstring(L"-") : _sprites[_hover].Name) + L" covered " + std::to_wstring(int(_is_covered)) + L"\n";
		for (const auto& sprite : _sprites)
			text += L"#" + std::wstring(Sorter::Name(sprite.Group)) + L"|" + sprite.Name + L"\n" + std::to_wstring(int(sprite.X) + _area.left) + L" " + std::to_wstring(int(sprite.Y) + _area.top) + L" " + std::to_wstring(int(sprite.Z * 100)) + L" " + sprite.Name + L"\n";
		WriteAll(_folder + L"\\desktop-state.txt", Narrow(text));
	}

	void Desktop::_Project()
	{
		double width = _work.right - _work.left;
		double height = _work.bottom - _work.top;
		double wide = SceneReach(_values.DesktopStyle);
		_radius = std::min(width * .47 / wide, height * .4) * _values.DesktopSize / 100;
		double reach = std::min(_radius * wide + _icon, width / 2);
		_center_x = _work.left - _area.left + (_values.DesktopSide == 1 ? reach : _values.DesktopSide == 2 ? width - reach : width / 2);
		_center_y = _work.top - _area.top + height / 2;

		int count = 0;
		for (const auto& sprite : _sprites)
			count += !sprite.IsPinned;
		auto points = ScenePlace(_values.DesktopStyle, count, _time, _values.DesktopTilt);
		if (_values.DesktopStyle == SceneGalaxy && _values.DesktopGroup)
		{
			std::vector<ScenePoint> arms;
			for (int arm = 0; arm < 2; arm++)
				for (size_t item = arm; item < points.size(); item += 2)
					arms.push_back(points[item]);
			points = arms;
		}
		int index = 0;
		double size = _icon * _values.DesktopIcon / 100;
		for (auto& sprite : _sprites)
		{
			if (sprite.IsPinned)
			{
				sprite.X = sprite.ToX = sprite.Real.x + _icon / 2;
				sprite.Y = sprite.ToY = sprite.Real.y + _icon / 2;
				sprite.Z = 2;
				sprite.Scale = 1;
				continue;
			}
			const auto& point = points[index++];
			double scale = SceneScale(point.Z);
			sprite.X = _center_x + point.X * _radius * (.86 + .14 * scale);
			sprite.Y = _center_y + point.Y * _radius * (.86 + .14 * scale);
			sprite.Z = point.Z;
			sprite.Scale = scale * size / _icon;
		}
	}

	void Desktop::_Solve()
	{
		double left = _work.left - _area.left + _cell_x / 2;
		double right = _work.right - _area.left - _cell_x / 2;
		double top = _work.top - _area.top + _icon / 2 + 6 * _dpi;
		double bottom = _work.bottom - _area.top - _cell_y + _icon / 2;
		for (auto& sprite : _sprites)
		{
			sprite.ToX = sprite.X;
			sprite.ToY = sprite.Y;
		}
		for (int round = 0; round < 400; round++)
		{
			bool isClear = true;
			for (size_t a = 0; a < _sprites.size(); a++)
				for (size_t b = a + 1; b < _sprites.size(); b++)
				{
					auto& first = _sprites[a];
					auto& second = _sprites[b];
					double x = second.ToX - first.ToX;
					double y = second.ToY - first.ToY;
					double over_x = _cell_x - std::abs(x);
					double over_y = _cell_y - std::abs(y);
					if (over_x <= .5 || over_y <= .5 || (first.IsPinned && second.IsPinned))
						continue;

					isClear = false;
					double share_a = first.IsPinned ? 0 : second.IsPinned ? 1 : .5;
					double share_b = 1 - share_a;
					if (over_x / _cell_x < over_y / _cell_y)
					{
						double push = (x < 0 ? -1 : 1) * (over_x + 1);
						first.ToX -= push * share_a;
						second.ToX += push * share_b;
					}
					else
					{
						double push = (y < 0 ? -1 : 1) * (over_y + 1);
						first.ToY -= push * share_a;
						second.ToY += push * share_b;
					}
				}
			for (auto& sprite : _sprites)
				if (!sprite.IsPinned)
				{
					sprite.ToX = std::max(left, std::min(right, sprite.ToX));
					sprite.ToY = std::max(top, std::min(bottom, sprite.ToY));
				}
			if (isClear)
				return;
		}

		std::vector<std::pair<double, double>> taken;
		for (auto& sprite : _sprites)
			if (sprite.IsPinned)
				taken.push_back({ sprite.ToX, sprite.ToY });
		for (auto& sprite : _sprites)
		{
			if (sprite.IsPinned)
				continue;
			double best = 1e18;
			double best_x = sprite.ToX;
			double best_y = sprite.ToY;
			for (double x = left; x <= right; x += _cell_x)
				for (double y = top; y <= bottom; y += _cell_y)
				{
					bool isFree = std::none_of(taken.begin(), taken.end(), [&](const auto& item) { return std::abs(item.first - x) < _cell_x - 1 && std::abs(item.second - y) < _cell_y - 1; });
					double distance = std::hypot(x - sprite.X, y - sprite.Y);
					if (isFree && distance < best)
					{
						best = distance;
						best_x = x;
						best_y = y;
					}
				}
			sprite.ToX = best_x;
			sprite.ToY = best_y;
			taken.push_back({ best_x, best_y });
		}
	}

	void Desktop::_PlacePins()
	{
		POINT origin{ _area.left, _area.top };
		ScreenToClient(_list, &origin);
		std::vector<PCUITEMID_CHILD> children;
		std::vector<POINT> places;
		for (auto& sprite : _sprites)
			if (sprite.IsPinned)
			{
				auto place = _pins[sprite.Key];
				sprite.Real = { place.x - _area.left, place.y - _area.top };
				sprite.Raw = { sprite.Real.x + origin.x, sprite.Real.y + origin.y };
				sprite.Placed = sprite.Real;
				children.push_back(sprite.Child);
				places.push_back(sprite.Raw);
			}
		if (!children.empty())
			_items->SelectAndPositionItems(UINT(children.size()), children.data(), places.data(), SVSI_POSITIONITEM);
	}

	void Desktop::_MoveReal()
	{
		std::vector<PCUITEMID_CHILD> children;
		std::vector<POINT> places;
		POINT origin{ _area.left, _area.top };
		ScreenToClient(_list, &origin);
		for (auto& sprite : _sprites)
		{
			if (sprite.IsPinned)
				continue;
			sprite.Raw = { LONG(std::lround(sprite.ToX - _icon / 2)) + origin.x, LONG(std::lround(sprite.ToY - _icon / 2)) + origin.y };
			children.push_back(sprite.Child);
			places.push_back(sprite.Raw);
		}
		if (!children.empty())
			_items->SelectAndPositionItems(UINT(children.size()), children.data(), places.data(), SVSI_POSITIONITEM);
		for (auto& sprite : _sprites)
			if (!sprite.IsPinned)
			{
				_items->GetItemPosition(sprite.Child, &sprite.Raw);
				sprite.Real = sprite.Placed = { sprite.Raw.x - origin.x, sprite.Raw.y - origin.y };
			}
	}

	bool Desktop::_Reread()
	{
		std::map<std::wstring, POINT> known;
		for (const auto& sprite : _sprites)
			known[sprite.Key] = sprite.Placed;
		double size = _icon;
		_LoadIcons();
		if (_sprites.empty() || _sprites.size() > 400)
			return false;

		std::wstring path = _folder + L"\\desktop-original.txt";
		bool isNew = false;
		auto gone = known;
		for (const auto& sprite : _sprites)
			gone.erase(sprite.Key);
		for (auto& sprite : _sprites)
		{
			if (known.contains(sprite.Key))
				continue;
			isNew = true;
			for (const auto& [key, place] : gone)
			{
				if (std::abs(place.x - sprite.Real.x) > 2 || std::abs(place.y - sprite.Real.y) > 2)
					continue;
				std::string text;
				auto saved = _ReadPlaces(path);
				if (saved.contains(key) && ReadAll(path, text, 4 << 20))
				{
					saved[sprite.Key] = saved[key];
					saved.erase(key);
					_WritePlaces(path, saved, atoi(text.c_str() + 6));
				}
				if (_pins.contains(key))
				{
					_pins[sprite.Key] = _pins[key];
					_pins.erase(key);
					sprite.IsPinned = true;
				}
				sprite.Placed = place;
				gone.erase(key);
				break;
			}
		}
		if ((isNew || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) && !_SaveOriginal())
			return false;

		auto isShifted = [&](const Sprite& sprite) { return sprite.Placed.x != LONG_MIN && std::hypot(sprite.Real.x - sprite.Placed.x, sprite.Real.y - sprite.Placed.y) > 24 * _dpi; };
		int loose = 0;
		int shifted = 0;
		for (const auto& sprite : _sprites)
			if (!sprite.IsPinned)
			{
				loose++;
				shifted += isShifted(sprite);
			}
		DWORD flags = 0;
		_items->GetCurrentFolderFlags(&flags);
		bool isSorted = (shifted > 3 && shifted * 2 > loose) || (flags & FWF_AUTOARRANGE) || size != _icon;
		if (flags & (FWF_AUTOARRANGE | FWF_SNAPTOGRID))
			_items->SetCurrentFolderFlags(FWF_AUTOARRANGE | FWF_SNAPTOGRID, 0);

		bool isChanged = false;
		for (auto& sprite : _sprites)
		{
			if (sprite.IsPinned || (!isSorted && isShifted(sprite)))
			{
				POINT place{ sprite.Real.x + _area.left, sprite.Real.y + _area.top };
				auto& pin = _pins[sprite.Key];
				isChanged = isChanged || !sprite.IsPinned || pin.x != place.x || pin.y != place.y;
				pin = place;
				sprite.IsPinned = true;
			}
			sprite.Placed = sprite.Real;
			sprite.FromX = sprite.Real.x + _icon / 2;
			sprite.FromY = sprite.Real.y + _icon / 2;
			sprite.FromScale = 1;
		}
		if (isChanged)
			_SavePins();
		if (_IsOutside())
			return PostQuitMessage(3), false;
		return true;
	}

	void Desktop::_Begin(Phase phase)
	{
		_elapsed = 0;
		if (phase == Phase::Lift)
		{
			if (!_Reread())
				return;
			for (auto& sprite : _sprites)
			{
				sprite.X = sprite.FromX;
				sprite.Y = sprite.FromY;
				sprite.Scale = 1;
			}
			_Raise();
			ShowWindow(_window, SW_SHOWNOACTIVATE);
			_is_menu_wanted = _is_click_wanted = _is_menu_shown = _is_anchored = _is_touched = false;
			_hover = -1;
			_flow = 1;
			_SetShield(true);
		}
		else if (phase == Phase::Settle)
		{
			for (auto& sprite : _sprites)
			{
				sprite.FromX = sprite.X;
				sprite.FromY = sprite.Y;
				sprite.FromScale = sprite.Scale;
			}
			if (!_is_anchored)
			{
				_Solve();
				_MoveReal();
			}
			_is_anchored = _is_menu_shown = false;
			_hover = -1;
			_SetShield(false);
		}
		else if (phase == Phase::Real)
		{
			_SetVeil(255);
		}
		_phase = phase;
		QueryPerformanceCounter(&_clock);
	}

	void Desktop::_Step()
	{
		LARGE_INTEGER now{};
		QueryPerformanceCounter(&now);
		double passed = std::min(.1, double(now.QuadPart - _clock.QuadPart) / _pace.QuadPart);
		_clock = now;
		_elapsed += passed;
		double pace = .34 * _values.DesktopSpeed / 100 * (_values.DesktopReverse ? -1 : 1);

		if (_phase == Phase::Lift)
		{
			double part = std::min(1.0, _elapsed / .75);
			double ease = part * part * (3 - 2 * part);
			_time += passed * pace * ease;
			_Project();
			for (auto& sprite : _sprites)
			{
				sprite.X = sprite.FromX + (sprite.X - sprite.FromX) * ease;
				sprite.Y = sprite.FromY + (sprite.Y - sprite.FromY) * ease;
				sprite.Scale = sprite.FromScale + (sprite.Scale - sprite.FromScale) * ease;
			}
			_strength = std::min(1.0, _elapsed / .1);
			_SetVeil(_elapsed < .05 ? 255 : 1);
			if (part >= 1)
				_phase = Phase::Spin;
		}
		else if (_phase == Phase::Spin)
		{
			_flow = _hover >= 0 || _is_menu_shown ? 0 : std::min(1.0, _flow + passed * 2.2);
			_time += passed * pace * _flow;
			_Project();
		}
		else if (_phase == Phase::Settle)
		{
			double part = std::min(1.0, _elapsed / .2);
			double ease = 1 - std::pow(1 - part, 3);
			for (auto& sprite : _sprites)
			{
				sprite.X = sprite.FromX + (sprite.ToX - sprite.FromX) * ease;
				sprite.Y = sprite.FromY + (sprite.ToY - sprite.FromY) * ease;
				sprite.Scale = sprite.FromScale + (1 - sprite.FromScale) * ease;
			}
			if (part >= 1)
			{
				_SetVeil(255);
				_strength = std::max(0.0, 1 - (_elapsed - .2) / .08);
				if (_strength <= 0)
					_Begin(Phase::Real);
			}
		}
		for (size_t index = 0; index < _sprites.size(); index++)
		{
			auto& sprite = _sprites[index];
			double goal = _phase == Phase::Spin && int(index) == _hover;
			sprite.Glow += (goal - sprite.Glow) * std::min(1.0, passed * 14);
			if (_phase == Phase::Spin)
				sprite.Scale += (std::max(sprite.Scale * 1.15, 1.2) - sprite.Scale) * sprite.Glow;
		}
		_Draw();
	}

	ID2D1SolidColorBrush* Desktop::_Ink(float red, float green, float blue, float alpha)
	{
		_brush->SetColor(D2D1::ColorF(red, green, blue, alpha));
		return _brush.Item;
	}

	void Desktop::_DrawSprite(const Sprite& sprite, double strength)
	{
		if (strength <= 0)
			return;

		double size = _icon * sprite.Scale;
		double depth = sprite.Z > 1 ? 1 : .55 + .45 * (sprite.Z + 1) / 2;
		if (_phase != Phase::Spin)
			depth = 1;
		depth += (1 - depth) * sprite.Glow;
		float x = float(sprite.X);
		float y = float(sprite.Y);
		if (_values.DesktopGroup && !sprite.IsPinned && _phase != Phase::Real)
		{
			unsigned code = Sorter::Color(sprite.Group);
			float red = float((code >> 16) & 255) / 255;
			float green = float((code >> 8) & 255) / 255;
			float blue = float(code & 255) / 255;
			float reach = float(size * .82);
			D2D1_GRADIENT_STOP stops[]{ { 0, D2D1::ColorF(red, green, blue, .55f) }, { .55f, D2D1::ColorF(red, green, blue, .26f) }, { 1, D2D1::ColorF(red, green, blue, 0) } };
			auto& brush = _halos[sprite.Group];
			if (!brush)
			{
				Com<ID2D1GradientStopCollection> colors;
				_paint->CreateGradientStopCollection(stops, 3, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, colors.Put());
				if (colors)
					_paint->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, 0), 1, 1), colors.Item, brush.Put());
			}
			if (brush)
			{
				brush->SetOpacity(float(strength * depth));
				_paint->SetTransform(D2D1::Matrix3x2F(reach, 0, 0, reach, x, y));
				_paint->FillEllipse(D2D1::Ellipse(D2D1::Point2F(0, 0), 1, 1), brush.Item);
				_paint->SetTransform(D2D1::Matrix3x2F::Identity());
			}
		}
		if (sprite.Glow > .02)
		{
			float wide = float(std::max(_cell_x, size + 20 * _dpi) / 2);
			auto plate = D2D1::RoundedRect(D2D1::RectF(x - wide, y - float(size / 2 + 8 * _dpi), x + wide, y + float(size / 2 + 40 * _dpi)), float(8 * _dpi), float(8 * _dpi));
			_paint->FillRoundedRectangle(plate, _Ink(0, 0, 0, float(.34 * sprite.Glow * strength)));
			_paint->DrawRoundedRectangle(plate, _Ink(1, 1, 1, float(.3 * sprite.Glow * strength)), float(_dpi));
		}
		if (sprite.Image)
			_paint->DrawBitmap(sprite.Image.Item, D2D1::RectF(x - float(size / 2), y - float(size / 2), x + float(size / 2), y + float(size / 2)), float(strength * depth), D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC);
		if (!sprite.Label || (!_values.DesktopNames && !sprite.IsPinned && sprite.Glow < .02))
			return;

		double text = strength * (sprite.Z > 1 ? 1 : std::max(0.0, std::min(1.0, .35 + sprite.Z)));
		text += (strength - text) * sprite.Glow;
		if (text <= .02)
			return;
		float left = x - float(_cell_x / 2);
		float top = y + float(size / 2) + float(4 * _dpi);
		float line = float(_dpi);
		for (auto [shift_x, shift_y] : { std::pair{ line, line }, { -line, line }, { 0.f, 2 * line }, { 0.f, 0.f } })
			_paint->DrawTextLayout(D2D1::Point2F(left + shift_x, top + shift_y), sprite.Label.Item, _Ink(0, 0, 0, float(text * .38)), D2D1_DRAW_TEXT_OPTIONS_NONE);
		_paint->DrawTextLayout(D2D1::Point2F(left, top), sprite.Label.Item, _Ink(1, 1, 1, float(text)), D2D1_DRAW_TEXT_OPTIONS_NONE);
	}

	void Desktop::_DrawBody(bool isFront)
	{
		if (!_values.DesktopBody)
			return;

		float presence = float(_phase == Phase::Real ? .14 : _phase == Phase::Lift ? .14 + .86 * std::min(1.0, _elapsed / .75) : _phase == Phase::Settle ? 1 - .86 * std::min(1.0, _elapsed / .2) : 1);
		unsigned code = _values.DesktopColor.size() == 7 ? wcstoul(_values.DesktopColor.c_str() + 1, nullptr, 16) : 0x4C8DFF;
		float red = float((code >> 16) & 255) / 255;
		float green = float((code >> 8) & 255) / 255;
		float blue = float(code & 255) / 255;
		int style = _values.DesktopStyle;
		int count = 0;
		for (const auto& sprite : _sprites)
			count += !sprite.IsPinned;

		auto center = D2D1::Point2F(float(_center_x), float(_center_y));
		auto arc = [&](const SceneOrbit& orbit, float width, float alpha)
		{
			Com<ID2D1PathGeometry> path;
			Com<ID2D1GeometrySink> sink;
			if (FAILED(_factory->CreatePathGeometry(path.Put())) || FAILED(path->Open(sink.Put())))
				return;
			for (int step = 0; step <= 48; step++)
			{
				double angle = 3.14159265 * step / 48 + (isFront ? 0 : 3.14159265);
				auto point = SceneTurn(orbit.Radius, angle, orbit.Lean, orbit.Roll);
				double scale = .86 + .14 * SceneScale(point.Z);
				auto place = D2D1::Point2F(float(_center_x + point.X * _radius * scale), float(_center_y + point.Y * _radius * scale));
				if (step == 0)
					sink->BeginFigure(place, D2D1_FIGURE_BEGIN_HOLLOW);
				else
					sink->AddLine(place);
			}
			sink->EndFigure(D2D1_FIGURE_END_OPEN);
			sink->Close();
			_paint->DrawGeometry(path.Item, _Ink(red * .55f + .45f, green * .55f + .45f, blue * .55f + .45f, alpha * presence), width);
		};

		auto orbits = SceneOrbits(style, count, _values.DesktopTilt);
		if (style == SceneSaturn && !orbits.empty())
		{
			double lean = orbits.front().Lean;
			double low = .5;
			double high = orbits.back().Radius + .08;
			std::vector<ID2D1Bitmap1*> images;
			for (const auto& sprite : _sprites)
				if (sprite.Image)
					images.push_back(sprite.Image.Item);
			double roll = orbits.front().Roll;
			double step = (high - low) / 6;
			for (int band = 0; band <= 6 && !images.empty(); band++)
			{
				double radius = low + step * band;
				double half = step * _radius * .3;
				int slots = std::max(8, int(6.2831853 * radius * _radius / (half * 2.9)));
				double pace = std::pow(.8 / radius, .7);
				for (int item = 0; item < slots; item++)
				{
					double angle = 6.2831853 * item / slots + band * .9 + _time * pace;
					auto point = SceneTurn(radius, angle, lean, roll);
					if ((point.Z >= 0) != isFront)
						continue;
					double scale = SceneScale(point.Z);
					double reach = _radius * (.86 + .14 * scale);
					auto along = SceneTurn(half * scale, angle + 1.5707963, lean, roll);
					auto outward = SceneTurn(half * scale, angle + 3.14159265, lean, roll);
					_paint->SetTransform(D2D1::Matrix3x2F(-float(along.X), -float(along.Y), -float(outward.X), -float(outward.Y), float(_center_x + point.X * reach), float(_center_y + point.Y * reach)));
					_paint->DrawBitmap(images[size_t(item * 5 + band * 3) % images.size()], D2D1::RectF(-1, -1, 1, 1), presence * float(.34 + .22 * (point.Z + 1) / 2), D2D1_INTERPOLATION_MODE_LINEAR);
				}
			}
			_paint->SetTransform(D2D1::Matrix3x2F::Identity());
		}
		else if (style != SceneCarousel)
			for (const auto& orbit : orbits)
				arc(orbit, float(1.3 * _dpi), isFront ? .3f : .16f);

		if (isFront)
			return;

		if (style == SceneHelix)
		{
			const Sprite* other = nullptr;
			for (const auto& sprite : _sprites)
			{
				if (sprite.IsPinned)
					continue;
				if (other)
					_paint->DrawLine(D2D1::Point2F(float(other->X), float(other->Y)), D2D1::Point2F(float(sprite.X), float(sprite.Y)), _Ink(red * .55f + .45f, green * .55f + .45f, blue * .55f + .45f, .3f * presence), float(1.5 * _dpi));
				other = other ? nullptr : &sprite;
			}
			return;
		}

		float size = float(SceneBody(style) * _radius);
		if (size < 1)
			return;

		auto fill = [&](float radius, D2D1_POINT_2F focus, std::initializer_list<D2D1_GRADIENT_STOP> list, float reach)
		{
			std::vector<D2D1_GRADIENT_STOP> stops(list);
			for (auto& stop : stops)
				stop.color.a *= presence;
			Com<ID2D1GradientStopCollection> colors;
			Com<ID2D1RadialGradientBrush> brush;
			_paint->CreateGradientStopCollection(stops.data(), UINT32(stops.size()), D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, colors.Put());
			if (colors && SUCCEEDED(_paint->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(focus, D2D1::Point2F(0, 0), reach, reach), colors.Item, brush.Put())))
				_paint->FillEllipse(D2D1::Ellipse(center, radius, radius), brush.Item);
		};
		auto tone = [&](float level, float alpha) { return D2D1::ColorF(std::min(1.f, red * level), std::min(1.f, green * level), std::min(1.f, blue * level), alpha); };

		if (style == SceneGlobe)
		{
			fill(size * 1.25f, center, { { 0, tone(.5f, .34f) }, { .78f, tone(.8f, .2f) }, { .8f, tone(1.2f, .3f) }, { 1, tone(1, 0) } }, size * 1.25f);
			for (int line = -2; line <= 2; line++)
			{
				double height = line / 3.0;
				double lean = SceneLean(count, _values.DesktopTilt);
				float wide = float(size * std::sqrt(1 - height * height));
				_paint->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(center.x, center.y - float(size * height * std::cos(lean))), wide, float(wide * std::sin(lean))), _Ink(red, green, blue, .3f * presence), float(_dpi));
			}
			for (int line = 0; line < 4; line++)
			{
				float wide = float(size * std::abs(std::cos(_time + line * .7853982)));
				_paint->DrawEllipse(D2D1::Ellipse(center, wide, size), _Ink(red, green, blue, .2f * presence), float(_dpi));
			}
			return;
		}

		bool isLight = style == SceneSolar || style == SceneAtom || style == SceneGalaxy;
		fill(size * (isLight ? 2.6f : 1.35f), center, { { 0, tone(1.1f, .55f) }, { isLight ? .38f : .74f, tone(1, .34f) }, { 1, tone(1, 0) } }, size * (isLight ? 2.6f : 1.35f));
		if (isLight)
			return fill(size, center, { { 0, D2D1::ColorF(1, 1, 1, 1) }, { .55f, D2D1::ColorF(red * .4f + .6f, green * .4f + .6f, blue * .4f + .6f, 1) }, { 1, tone(1.1f, .9f) } }, size);

		std::vector<ID2D1Bitmap1*> images;
		for (const auto& sprite : _sprites)
			if (sprite.Image)
				images.push_back(sprite.Image.Item);
		auto sun = D2D1::Point2F(center.x - size * .42f, center.y - size * .45f);
		fill(size, sun, { { 0, tone(.5f, 1) }, { .6f, tone(.24f, 1) }, { 1, tone(.08f, 1) } }, size * 1.65f);
		if (images.empty())
			return;

		int rows = 11;
		double lean = .32;
		double roll = -.2;
		double height = 3.14159265 / rows;
		float tile = float(height * .47);
		auto turn = [&](double x, double y, double z)
		{
			double tall = y * std::cos(lean) + z * std::sin(lean);
			double depth = z * std::cos(lean) - y * std::sin(lean);
			return ScenePoint{ x * std::cos(roll) - tall * std::sin(roll), x * std::sin(roll) + tall * std::cos(roll), depth };
		};
		int number = 0;
		for (int row = 0; row < rows; row++)
		{
			double down = height * (row + .5);
			int slots = std::max(3, int(std::lround(2 * rows * std::sin(down))));
			for (int item = 0; item < slots; item++)
			{
				auto* image = images[size_t(number++ * 7 + row * 3) % images.size()];
				double angle = 6.2831853 * (item + (row % 2) * .5) / slots - _time * 1.1;
				auto place = turn(std::sin(down) * std::cos(angle), -std::cos(down), std::sin(down) * std::sin(angle));
				if (place.Z < .04)
					continue;
				auto along = turn(std::sin(angle), 0, -std::cos(angle));
				auto below = turn(std::cos(down) * std::cos(angle), std::sin(down), std::cos(down) * std::sin(angle));
				_paint->SetTransform(D2D1::Matrix3x2F(float(along.X) * size, float(along.Y) * size, float(below.X) * size, float(below.Y) * size, center.x + float(place.X) * size, center.y + float(place.Y) * size));
				_paint->DrawBitmap(image, D2D1::RectF(-tile, -tile, tile, tile), presence * float(std::min(1.0, .35 + place.Z * 1.6)), D2D1_INTERPOLATION_MODE_LINEAR);
			}
		}
		_paint->SetTransform(D2D1::Matrix3x2F::Identity());
		fill(size, sun, { { 0, D2D1::ColorF(1, 1, 1, .16f) }, { .35f, D2D1::ColorF(0, 0, 0, 0) }, { .72f, D2D1::ColorF(0, 0, 0, .34f) }, { 1, D2D1::ColorF(0, 0, 0, .8f) } }, size * 1.65f);
	}

	void Desktop::_DrawLegend()
	{
		int counts[GroupCount]{};
		for (const auto& sprite : _sprites)
			if (!sprite.IsPinned && sprite.Group >= 0)
				counts[sprite.Group]++;

		float total = 0;
		std::vector<std::pair<int, float>> items;
		for (int group = 0; group < GroupCount; group++)
		{
			if (!counts[group])
				continue;
			auto& label = _legend[group];
			std::wstring name = Sorter::Name(group);
			if (!label && _format)
				_writer->CreateTextLayout(name.c_str(), UINT32(name.size()), _format.Item, 400, 40, label.Put());
			if (!label)
				continue;
			label->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
			DWRITE_TEXT_METRICS size{};
			label->GetMetrics(&size);
			items.push_back({ group, size.width + float(32 * _dpi) });
			total += items.back().second;
		}
		if (items.size() < 2)
			return;

		float show = float(_phase == Phase::Lift ? std::min(1.0, _elapsed / .75) : _phase == Phase::Settle ? 1 - std::min(1.0, _elapsed / .2) : 1);
		float x = float((_work.left + _work.right) / 2 - _area.left) - total / 2;
		float y = float(_work.bottom - _area.top - 34 * _dpi);
		float line = float(_dpi);
		_paint->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x - 6 * line, y - 7 * line, x + total - 4 * line, y + 23 * line), 15 * line, 15 * line), _Ink(0, 0, 0, .42f * show));
		for (const auto& [group, width] : items)
		{
			unsigned code = Sorter::Color(group);
			_paint->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x + 9 * line, y + 8 * line), 4 * line, 4 * line), _Ink(float((code >> 16) & 255) / 255, float((code >> 8) & 255) / 255, float(code & 255) / 255, show));
			_paint->DrawTextLayout(D2D1::Point2F(x + 19 * line, y), _legend[group].Item, _Ink(1, 1, 1, .92f * show), D2D1_DRAW_TEXT_OPTIONS_NONE);
			x += width;
		}
	}

	void Desktop::_Draw()
	{
		if (!_surface)
			return;

		for (auto& sprite : _sprites)
			if (!sprite.Label && _format)
			{
				_writer->CreateTextLayout(sprite.Name.c_str(), UINT32(sprite.Name.size()), _format.Item, float(_cell_x), float(34 * _dpi), sprite.Label.Put());
				if (!sprite.Label)
					continue;
				Com<IDWriteInlineObject> dots;
				_writer->CreateEllipsisTrimmingSign(_format.Item, dots.Put());
				DWRITE_TRIMMING trim{ DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
				sprite.Label->SetTrimming(&trim, dots.Item);
			}

		std::vector<const Sprite*> order;
		for (const auto& sprite : _sprites)
			order.push_back(&sprite);
		std::sort(order.begin(), order.end(), [](const Sprite* a, const Sprite* b) { return a->Z + (a->Glow > .3 ? 9 : 0) < b->Z + (b->Glow > .3 ? 9 : 0); });

		bool isLocal = _phase == Phase::Spin;
		for (const auto& sprite : _sprites)
			isLocal = isLocal && !(sprite.IsPinned && sprite.Glow > .001);
		_local_frames = isLocal ? _local_frames + 1 : 0;
		isLocal = _local_frames > 4;
		double wide = _radius * SceneReach(_values.DesktopStyle) * 1.08 + _icon * 2.4;
		double tall = _radius * 1.12 + _icon * 2.4 + 44 * _dpi;
		RECT dirty{ LONG(_center_x - wide), LONG(_center_y - tall), LONG(_center_x + wide), LONG(_center_y + tall) };
		RECT full{ 0, 0, _area.right - _area.left, _area.bottom - _area.top };
		IntersectRect(&dirty, &dirty, &full);

		_paint->BeginDraw();
		_paint->SetTransform(D2D1::Matrix3x2F::Identity());
		if (isLocal)
			_paint->PushAxisAlignedClip(D2D1::RectF(float(dirty.left), float(dirty.top), float(dirty.right), float(dirty.bottom)), D2D1_ANTIALIAS_MODE_ALIASED);
		_paint->Clear(D2D1::ColorF(0, 0, 0, 0));
		_DrawBody(false);
		bool isPassed = false;
		for (const auto* sprite : order)
		{
			if (!isPassed && (sprite->Z >= 0 || sprite->Glow > .3))
			{
				_DrawBody(true);
				isPassed = true;
			}
			_DrawSprite(*sprite, _phase == Phase::Real ? 0 : _strength);
		}
		if (!isPassed)
			_DrawBody(true);
		if (_values.DesktopGroup && _values.DesktopLegend && _phase != Phase::Real)
			_DrawLegend();
		if (isLocal)
			_paint->PopAxisAlignedClip();
		HRESULT result = _paint->EndDraw();
		DXGI_PRESENT_PARAMETERS plan{};
		plan.DirtyRectsCount = isLocal ? 1 : 0;
		plan.pDirtyRects = isLocal ? &dirty : nullptr;
		if (FAILED(result) || FAILED(_chain->Present1(UINT(_phase == Phase::Spin ? std::min(4, _interval * (_values.DesktopRate <= 30 || IsStart(GetForegroundWindow()) ? 2 : 1)) : 1), 0, &plan)))
			PostQuitMessage(4);
	}

	void CALLBACK Desktop::_OnFront(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD)
	{
		if (_current)
			PostMessageW(_current->_window, WM_APP + 1, 0, 0);
	}

	LRESULT CALLBACK Desktop::_Procedure(HWND window, UINT message, WPARAM first, LPARAM second)
	{
		if (message == WM_NCHITTEST)
			return HTCLIENT;
		if (message == WM_MOUSEACTIVATE)
			return MA_NOACTIVATE;
		if (_current && (message == WM_LBUTTONDOWN || message == WM_RBUTTONDOWN || message == WM_RBUTTONUP || message == WM_MBUTTONDOWN || message == WM_MOUSEWHEEL))
		{
			GetCursorPos(&_current->_press);
			_current->_is_pressed = message == WM_LBUTTONDOWN || message == WM_RBUTTONDOWN;
			if (message != WM_MOUSEWHEEL && !_current->_IsFront())
				SetForegroundWindow(_current->_root);
			if (message == WM_RBUTTONUP)
				_current->_is_menu_wanted = true;
			return 0;
		}
		if (_current && message == WM_LBUTTONUP)
		{
			_current->_is_click_wanted = _current->_is_pressed;
			_current->_is_pressed = false;
			return 0;
		}
		if (_current && message == WM_MOUSEMOVE && _current->_is_pressed && (first & MK_LBUTTON))
		{
			POINT point{};
			GetCursorPos(&point);
			if (std::abs(point.x - _current->_press.x) + std::abs(point.y - _current->_press.y) > 8)
				_current->_is_settle_wanted = true;
			return 0;
		}
		if (message == WM_DISPLAYCHANGE || (message == WM_SETTINGCHANGE && first == SPI_SETWORKAREA))
		{
			PostQuitMessage(3);
			return 0;
		}
		if (message == WM_QUERYENDSESSION)
		{
			return TRUE;
		}
		if (message == WM_ENDSESSION && first)
		{
			if (_current)
				_current->_SetVeil(-1);
			PostQuitMessage(5);
			return 0;
		}
		if (message == WM_POWERBROADCAST && first == PBT_POWERSETTINGCHANGE && second && _current)
		{
			auto change = reinterpret_cast<POWERBROADCAST_SETTING*>(second);
			if (change->PowerSetting == display_state)
				_current->_is_dark = change->Data[0] == 0;
			return TRUE;
		}
		return DefWindowProcW(window, message, first, second);
	}

	int Desktop::Run(HANDLE owner)
	{
		_current = this;
		QueryPerformanceFrequency(&_pace);
		_values = LoadSettings(_folder + L"\\settings.ini");
		_gather = _values.DesktopGather;
		_dump = _values.Dump;
		SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
		if (!_values.Enabled || !_values.DesktopStyle)
		{
			return Restore() ? 0 : 2;
		}

		for (int attempt = 0; attempt < 20 && (!_Find() || !_Connect()); attempt++)
		{
			if (!owner)
				Sleep(500);
			else if (WaitForSingleObject(owner, 500) == WAIT_OBJECT_0)
				return 0;
		}
		if (!_list || !_items)
			return 2;
		if (GetWindowLongPtrW(_list, GWL_EXSTYLE) & WS_EX_LAYERED)
			_SetVeil(-1);

		WNDCLASSW definition{};
		definition.lpfnWndProc = _Procedure;
		definition.hInstance = GetModuleHandleW(nullptr);
		definition.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		definition.lpszClassName = L"TaskbarStart.Desktop";
		RegisterClassW(&definition);
		_window = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, definition.lpszClassName, L"Desktop icons", WS_POPUP, 0, 0, 100, 100, nullptr, nullptr, definition.hInstance, nullptr);
		SetLayeredWindowAttributes(_window, 0, 255, LWA_ALPHA);
		if (!_window || !_Prepare())
			return 2;

		_pins = _ReadPlaces(_folder + L"\\desktop-pins.txt");
		_LoadIcons();
		if (_sprites.empty() || _sprites.size() > 400 || !_SaveOriginal())
			return 2;
		_PlacePins();
		if (_IsOutside())
		{
			_is_wide = true;
			if (!_Resize())
				return 2;
			_LoadIcons();
			_PlacePins();
		}
		HPOWERNOTIFY notice = RegisterPowerSettingNotification(_window, &display_state, DEVICE_NOTIFY_WINDOW_HANDLE);

		HWINEVENTHOOK hook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, _OnFront, 0, 0, WINEVENT_OUTOFCONTEXT);
		HANDLE change = FindFirstChangeNotificationW(_folder.c_str(), FALSE, FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_FILE_NAME);
		_Project();
		_Solve();
		_MoveReal();
		_Raise();
		ShowWindow(_window, SW_SHOWNOACTIVATE);
		_Draw();

		int code = -1;
		while (code < 0)
		{
			bool isMoving = _phase != Phase::Real;
			bool isFront = _IsFront();
			ULONGLONG tick = GetTickCount64();
			if (tick - _seen_at > 240)
			{
				_seen_at = tick;
				_is_covered = _IsCovered();
				int count = 0;
				if (!IsWindow(_list) || !IsWindowVisible(_list))
				{
					code = 3;
					break;
				}
				if (_phase == Phase::Spin && _hover < 0 && !_is_menu_shown && !_is_covered && SUCCEEDED(_items->ItemCount(SVGIO_ALLVIEW, &count)) && count != _known_count && !_Reread())
					_is_settle_wanted = true;
			}
			bool isHidden = _is_dark || _is_covered || (_values.DesktopRun && !isFront && !IsStart(GetForegroundWindow()));
			if (!isHidden)
				_hidden_since = 0;
			else if (!_hidden_since)
				_hidden_since = tick;
			bool isPaused = isHidden && (_is_dark || tick - _hidden_since > 2000);
			HANDLE handles[2]{ change, owner };
			DWORD count = owner ? 2 : 1;
			DWORD wait = _is_dark ? INFINITE : isPaused ? 500 : isMoving ? 0 : 200;
			DWORD signal = MsgWaitForMultipleObjectsEx(count, handles, wait, QS_ALLINPUT, MWMO_INPUTAVAILABLE);

			MSG message{};
			while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
			{
				if (message.message == WM_QUIT)
					code = int(message.wParam);
				else if (message.message == WM_APP + 1)
				{
					if (!IsWindow(_list))
						code = 3;
					else
						_Raise();
					_seen_at = 0;
					_start_since = IsStart(GetForegroundWindow()) ? GetTickCount64() : 0;
				}
				DispatchMessageW(&message);
			}
			if (code >= 0)
				break;
			if (count == 2 && signal == WAIT_OBJECT_0 + 1)
			{
				code = 0;
				break;
			}
			if (signal == WAIT_OBJECT_0)
			{
				Sleep(15);
				FindNextChangeNotification(change);
				Settings next;
				if (TryLoadSettings(_folder + L"\\settings.ini", next) && next != _values)
				{
					bool isChanged = next.DesktopStyle != _values.DesktopStyle || next.DesktopSize != _values.DesktopSize || next.DesktopSide != _values.DesktopSide || next.DesktopTilt != _values.DesktopTilt || next.DesktopIcon != _values.DesktopIcon || next.DesktopGather != _gather;
					bool isPainted = next.DesktopBody != _values.DesktopBody || next.DesktopColor != _values.DesktopColor;
					bool isSorting = next.DesktopGroup != _values.DesktopGroup;
					_values = next;
					if (isSorting && _phase == Phase::Spin)
						_Begin(Phase::Settle);
					_local_frames = 0;
					if (_dump != _values.Dump)
					{
						_dump = _values.Dump;
						_WriteState();
					}
					if (!_values.Enabled || !_values.DesktopStyle)
					{
						code = 0;
						break;
					}
					if (_gather != _values.DesktopGather)
					{
						_gather = _values.DesktopGather;
						_pins.clear();
						_SavePins();
						for (auto& sprite : _sprites)
							sprite.IsPinned = false;
					}
					if (_phase == Phase::Real && isChanged)
					{
						_Project();
						_Solve();
						_MoveReal();
					}
					if (_phase == Phase::Real && (isChanged || isPainted))
						_Draw();
				}
			}

			if (_phase == Phase::Real)
			{
				if (isHidden)
				{
					_calm_since = 0;
					continue;
				}
				if (!IsWindow(_list) || !IsWindowVisible(_list))
				{
					code = 3;
					break;
				}
				POINT point{};
				GetCursorPos(&point);
				bool isMoved = std::abs(point.x - _pointer.x) + std::abs(point.y - _pointer.y) > 2;
				_pointer = point;
				bool isNear = false;
				for (const auto& sprite : _sprites)
					isNear = isNear || std::hypot(sprite.Real.x + _icon / 2 - (point.x - _area.left), sprite.Real.y + _icon / 2 - (point.y - _area.top)) < 70 * _dpi + _icon / 2;
				ULONGLONG now = GetTickCount64();
				if (!_calm_since || (isFront && isMoved && isNear) || (isFront && IsNavigating()) || _IsBusy())
					_calm_since = now;
				if (_values.ReducedMotion)
					_calm_since = now;
				if (now - _calm_since >= ULONGLONG(_values.DesktopDelay * 1000))
				{
					_calm_since = 0;
					_Begin(Phase::Lift);
				}
				continue;
			}

			if (isPaused && _phase == Phase::Spin)
			{
				_is_menu_wanted = _is_click_wanted = false;
				if ((_hover >= 0 || _is_menu_shown) && !_IsBusy())
					_Release();
				QueryPerformanceCounter(&_clock);
				continue;
			}
			if ((GetAsyncKeyState(VK_LWIN) | GetAsyncKeyState(VK_RWIN)) & 0x8000)
				_start_since = GetTickCount64();
			if (_start_since && GetTickCount64() - _start_since < 450)
			{
				QueryPerformanceCounter(&_clock);
				Sleep(8);
				continue;
			}
			if (_phase == Phase::Spin)
			{
				_Interact();
				if (_is_settle_wanted || _values.ReducedMotion)
					_Begin(Phase::Settle);
			}
			_Step();
		}

		if (hook)
			UnhookWinEvent(hook);
		FindCloseChangeNotification(change);
		ShowWindow(_window, SW_HIDE);
		if (notice)
			UnregisterPowerSettingNotification(notice);
		if (IsWindow(_list))
		{
			_SetVeil(-1);
			if (code == 0 && !Restore())
				code = 2;
		}
		_current = nullptr;
		return code;
	}

	int RunDesktop(const std::wstring& folder, unsigned long owner)
	{
		HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\TaskbarStart.Desktop");
		if (!mutex || GetLastError() == ERROR_ALREADY_EXISTS)
			return 7;

		HANDLE process = owner ? OpenProcess(SYNCHRONIZE, FALSE, owner) : nullptr;
		if (owner && !process)
			return 0;
		int code = 0;
		{
			Desktop desktop(folder);
			code = desktop.Run(process);
		}
		if (process)
			CloseHandle(process);
		ReleaseMutex(mutex);
		CloseHandle(mutex);
		return code;
	}

	int RestoreDesktop(const std::wstring& folder)
	{
		HANDLE mutex = CreateMutexW(nullptr, FALSE, L"Local\\TaskbarStart.Desktop");
		DWORD state = mutex ? WaitForSingleObject(mutex, 10000) : WAIT_FAILED;
		bool isRestored = false;
		if (state == WAIT_OBJECT_0 || state == WAIT_ABANDONED)
		{
			isRestored = Desktop(folder).Restore();
			ReleaseMutex(mutex);
		}
		if (mutex)
			CloseHandle(mutex);
		return isRestored ? 0 : 2;
	}

	static bool FindFolder(Com<IFolderView2>& view)
	{
		Desktop desktop(L"");
		return desktop.Open(view);
	}

	bool ReadDesktopIcons(int& isShown)
	{
		Com<IFolderView2> view;
		DWORD flags = 0;
		if (!FindFolder(view) || FAILED(view->GetCurrentFolderFlags(&flags)))
			return false;
		isShown = !(flags & FWF_NOICONS);
		return true;
	}

	void ShowDesktopIcons(int isShown)
	{
		Com<IFolderView2> view;
		if (FindFolder(view))
			view->SetCurrentFolderFlags(FWF_NOICONS, isShown ? 0 : FWF_NOICONS);
	}
}
