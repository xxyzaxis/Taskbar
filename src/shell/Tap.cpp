#include "Shell.h"
#include <atomic>
#include <psapi.h>

using namespace app;

namespace
{
	std::atomic<bool> is_started = false;
	thread_local bool is_advising = false;
	decltype(&RegOpenKeyExW) open_key = nullptr;
	decltype(&RegQueryValueExW) query_value = nullptr;

	LSTATUS WINAPI OpenKey(HKEY root, LPCWSTR path, DWORD options, REGSAM access, PHKEY key)
	{
		LSTATUS status = open_key(root, path, options, access, key);
		if (status == ERROR_SUCCESS || !is_advising || root != HKEY_LOCAL_MACHINE || !path || !wcsstr(path, L"XAML\\Debug"))
			return status;

		return open_key(HKEY_LOCAL_MACHINE, L"Software\\Microsoft", options, access, key);
	}

	LSTATUS WINAPI QueryValue(HKEY key, LPCWSTR name, LPDWORD reserved, LPDWORD type, LPBYTE data, LPDWORD size)
	{
		if (!is_advising || !name || _wcsicmp(name, L"DisableCompositionDiag") != 0)
			return query_value(key, name, reserved, type, data, size);

		if (type)
			*type = REG_DWORD;
		if (data && size && *size >= sizeof(DWORD))
			*reinterpret_cast<DWORD*>(data) = 1;
		if (size)
			*size = sizeof(DWORD);
		return ERROR_SUCCESS;
	}

	std::atomic<bool> is_native_motion = true;
	decltype(&SystemParametersInfoW) read_parameter = nullptr;

	BOOL WINAPI ReadParameter(UINT action, UINT number, void* data, UINT flags)
	{
		BOOL isRead = read_parameter(action, number, data, flags);
		if (isRead && action == SPI_GETCLIENTAREAANIMATION && data && !is_native_motion)
			*static_cast<BOOL*>(data) = FALSE;
		return isRead;
	}

	bool SwapImport(HMODULE module, const char* name, void* replacement, void** original, const wchar_t* library = L"advapi32.dll")
	{
		auto base = reinterpret_cast<BYTE*>(module);
		auto headers = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);

		auto patch = [&](IMAGE_THUNK_DATA* names, IMAGE_THUNK_DATA* slots)
		{
			for (; names->u1.AddressOfData; names++, slots++)
			{
				if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal))
					continue;

				auto entry = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData);
				if (strcmp(reinterpret_cast<const char*>(entry->Name), name) != 0)
					continue;

				DWORD protection = 0;
				if (!VirtualProtect(&slots->u1.Function, sizeof(void*), PAGE_READWRITE, &protection))
					return false;

				InterlockedExchangePointer(reinterpret_cast<void**>(&slots->u1.Function), replacement);
				VirtualProtect(&slots->u1.Function, sizeof(void*), protection, &protection);
				return true;
			}
			return false;
		};

		*original = reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(library), name));
		if (!*original)
			return false;

		auto& imports = headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
		for (auto entry = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + imports.VirtualAddress); imports.Size && entry->Name; entry++)
			if (patch(reinterpret_cast<IMAGE_THUNK_DATA*>(base + entry->OriginalFirstThunk), reinterpret_cast<IMAGE_THUNK_DATA*>(base + entry->FirstThunk)))
				return true;

		auto& delayed = headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT];
		for (auto entry = reinterpret_cast<IMAGE_DELAYLOAD_DESCRIPTOR*>(base + delayed.VirtualAddress); delayed.Size && entry->DllNameRVA; entry++)
			if (patch(reinterpret_cast<IMAGE_THUNK_DATA*>(base + entry->ImportNameTableRVA), reinterpret_cast<IMAGE_THUNK_DATA*>(base + entry->ImportAddressTableRVA)))
				return true;

		return false;
	}

	struct Watcher : winrt::implements<Watcher, IVisualTreeServiceCallback2, winrt::non_agile>
	{
		winrt::com_ptr<IXamlDiagnostics> Diagnostics;
		winrt::com_ptr<IDiagnosticsRegistry> Registry;

		HRESULT STDMETHODCALLTYPE OnVisualTreeChange(ParentChildRelation relation, VisualElement element, VisualMutationType mutation) override try
		{
			if (Registry)
				if (auto shell = Shell::Ensure())
				{
					shell->Forget(Registry.get(), element.Handle);
					if (mutation == Add)
						shell->Forget(Registry.get(), relation.Parent);
				}

			if (mutation != Add || !element.Type)
				return S_OK;

			std::wstring_view type = element.Type;
			std::wstring_view name = element.Name ? std::wstring_view(element.Name, SysStringLen(element.Name)) : std::wstring_view{};

			bool is_plain = type.starts_with(L"Windows.UI.Xaml.") && name.empty();
			if (is_plain && !type.ends_with(L"FlyoutPresenter") && !type.ends_with(L".GridViewItem") && !type.ends_with(L".Rectangle") && !type.ends_with(L".Border"))
				return S_OK;

			wf::IInspectable object;
			if (FAILED(Diagnostics->GetIInspectableFromHandle(element.Handle, reinterpret_cast<::IInspectable**>(winrt::put_abi(object)))))
				return S_OK;

			if (auto item = object.try_as<wux::FrameworkElement>())
				if (auto shell = Shell::Ensure())
					shell->OnAdded(item, type, name);

			return S_OK;
		}
		catch (...)
		{
			return S_OK;
		}

		HRESULT STDMETHODCALLTYPE OnElementStateChanged(InstanceHandle, VisualElementState, LPCWSTR) override
		{
			return S_OK;
		}
	};

	DWORD WINAPI Advise(void* argument)
	{
		winrt::com_ptr<Watcher> watcher;
		watcher.attach(static_cast<Watcher*>(argument));

		HMODULE xaml = GetModuleHandleW(L"Windows.UI.Xaml.dll");
		void* ignored = nullptr;
		bool is_open_swapped = xaml && SwapImport(xaml, "RegOpenKeyExW", reinterpret_cast<void*>(&OpenKey), reinterpret_cast<void**>(&open_key));
		bool is_query_swapped = xaml && SwapImport(xaml, "RegQueryValueExW", reinterpret_cast<void*>(&QueryValue), reinterpret_cast<void**>(&query_value));

		is_advising = true;
		HRESULT status = watcher->Diagnostics.as<IVisualTreeService3>()->AdviseVisualTreeChange(watcher.get());
		is_advising = false;

		if (is_open_swapped)
			SwapImport(xaml, "RegOpenKeyExW", reinterpret_cast<void*>(open_key), &ignored);
		if (is_query_swapped)
			SwapImport(xaml, "RegQueryValueExW", reinterpret_cast<void*>(query_value), &ignored);

		Log(L"advise " + std::to_wstring(status) + L" composition guard " + std::to_wstring(is_open_swapped && is_query_swapped));
		if (SUCCEEDED(status))
			watcher.detach();
		return 0;
	}

	void HookMotion()
	{
		read_parameter = reinterpret_cast<decltype(read_parameter)>(GetProcAddress(GetModuleHandleW(L"user32.dll"), "SystemParametersInfoW"));
		if (!read_parameter)
			return;

		HMODULE own = nullptr;
		GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&is_started), &own);

		int count = 0;
		void* ignored = nullptr;
		for (auto name : { L"Windows.UI.Xaml.dll", L"Windows.UI.dll", L"StartMenu.dll", L"StartDocked.dll", L"StartMenuExperienceHost.exe", L"twinapi.appcore.dll", L"uxtheme.dll" })
			if (HMODULE module = GetModuleHandleW(name); module && module != own && SwapImport(module, "SystemParametersInfoW", reinterpret_cast<void*>(&ReadParameter), &ignored, L"user32.dll"))
			{
				count++;
				Log(std::wstring(L"motion hook ") + name);
			}
		Log(L"motion hooks " + std::to_wstring(count));
	}

	DWORD WINAPI WatchSettings(void*)
	{
		HANDLE change = FindFirstChangeNotificationW((RootFolder() + L"\\data").c_str(), FALSE, FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_LAST_WRITE);
		if (change == INVALID_HANDLE_VALUE)
		{
			Log(L"watch failed " + std::to_wstring(GetLastError()));
			return 1;
		}

		FILETIME previous{};
		FILETIME announced{};
		while (WaitForSingleObject(change, INFINITE) == WAIT_OBJECT_0)
		{
			Sleep(15);
			FindNextChangeNotification(change);

			WIN32_FILE_ATTRIBUTE_DATA update{};
			if (CurrentHost() == Host::Start && GetFileAttributesExW((RootFolder() + L"\\data\\update.ini").c_str(), GetFileExInfoStandard, &update) && CompareFileTime(&update.ftLastWriteTime, &announced) != 0)
			{
				announced = update.ftLastWriteTime;
				Shell::Broadcast();
			}

			WIN32_FILE_ATTRIBUTE_DATA data{};
			if (!GetFileAttributesExW(SettingsPath().c_str(), GetFileExInfoStandard, &data) || CompareFileTime(&data.ftLastWriteTime, &previous) == 0)
				continue;

			previous = data.ftLastWriteTime;
			Shell::Broadcast();
		}
		return 0;
	}

	struct Site : winrt::implements<Site, IObjectWithSite, winrt::non_agile>
	{
		winrt::com_ptr<IUnknown> Value;

		HRESULT STDMETHODCALLTYPE SetSite(IUnknown* site) override try
		{
			Value.copy_from(site);
			if (!site || is_started.exchange(true))
				return S_OK;

			HMODULE pinned = nullptr;
			GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&is_started), &pinned);

			if (CurrentHost() == Host::Start)
				HookMotion();

			auto watcher = winrt::make_self<Watcher>();
			watcher->Diagnostics = Value.as<IXamlDiagnostics>();
			watcher->Registry = Value.try_as<IDiagnosticsRegistry>();

			CloseHandle(CreateThread(nullptr, 0, WatchSettings, nullptr, 0, nullptr));
			CloseHandle(CreateThread(nullptr, 0, Advise, watcher.detach(), 0, nullptr));
			return S_OK;
		}
		catch (...)
		{
			return winrt::to_hresult();
		}

		HRESULT STDMETHODCALLTYPE GetSite(REFIID id, void** result) noexcept override
		{
			return Value ? Value->QueryInterface(id, result) : E_FAIL;
		}
	};

	struct Factory : winrt::implements<Factory, IClassFactory, winrt::non_agile>
	{
		HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer, REFIID id, void** result) override
		{
			*result = nullptr;
			return outer ? CLASS_E_NOAGGREGATION : winrt::make<Site>()->QueryInterface(id, result);
		}

		HRESULT STDMETHODCALLTYPE LockServer(BOOL) override
		{
			return S_OK;
		}
	};
}

namespace app
{
	void SetNativeMotion(bool isNative)
	{
		if (is_native_motion.exchange(isNative) == isNative)
			return;

		EnumThreadWindows(GetCurrentThreadId(), [](HWND window, LPARAM) -> BOOL
		{
			PostMessageW(window, WM_SETTINGCHANGE, SPI_SETCLIENTAREAANIMATION, 0);
			return TRUE;
		}, 0);
	}
}

extern "C" __declspec(dllexport) HRESULT STDAPICALLTYPE DllGetClassObject(REFCLSID, REFIID id, void** result)
{
	*result = nullptr;
	return winrt::make<Factory>()->QueryInterface(id, result);
}

extern "C" __declspec(dllexport) HRESULT STDAPICALLTYPE DllCanUnloadNow()
{
	return S_FALSE;
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, void*)
{
	if (reason == DLL_PROCESS_ATTACH)
		DisableThreadLibraryCalls(module);
	return TRUE;
}
