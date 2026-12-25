#pragma once
#include <windows.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <string>
#include "../common/Settings.h"
#include "Version.h"

namespace app
{
	struct Manifest
	{
		std::string Version;
		std::string Hash;
		std::wstring Path;
		size_t Size = 0;
	};

	inline int CompareVersions(const std::string& first, const std::string& second)
	{
		const char* left = first.c_str();
		const char* right = second.c_str();
		for (int part = 0; part < 3; part++)
		{
			char* next = nullptr;
			unsigned long a = strtoul(left, &next, 10);
			left = *next == '.' ? next + 1 : next;
			unsigned long b = strtoul(right, &next, 10);
			right = *next == '.' ? next + 1 : next;
			if (a != b)
				return a < b ? -1 : 1;
		}
		return 0;
	}

	inline std::string Hash(const std::string& data)
	{
		HMODULE library = LoadLibraryExW(L"bcrypt.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
		auto open = library ? reinterpret_cast<decltype(&BCryptOpenAlgorithmProvider)>(GetProcAddress(library, "BCryptOpenAlgorithmProvider")) : nullptr;
		auto digest = library ? reinterpret_cast<decltype(&BCryptHash)>(GetProcAddress(library, "BCryptHash")) : nullptr;
		auto close = library ? reinterpret_cast<decltype(&BCryptCloseAlgorithmProvider)>(GetProcAddress(library, "BCryptCloseAlgorithmProvider")) : nullptr;
		BCRYPT_ALG_HANDLE provider = nullptr;
		BYTE bytes[32]{};
		if (!open || !digest || !close || open(&provider, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
			return {};

		bool isDone = digest(provider, nullptr, 0, reinterpret_cast<BYTE*>(const_cast<char*>(data.data())), ULONG(data.size()), bytes, sizeof(bytes)) == 0;
		close(provider, 0);
		if (!isDone)
			return {};

		std::string text;
		for (BYTE value : bytes)
		{
			char pair[3];
			snprintf(pair, 3, "%02x", value);
			text += pair;
		}
		return text;
	}

	inline bool Fetch(const std::wstring& path, std::string& data, size_t limit)
	{
		HMODULE library = LoadLibraryExW(L"winhttp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
		if (!library)
			return false;

		auto open = reinterpret_cast<decltype(&WinHttpOpen)>(GetProcAddress(library, "WinHttpOpen"));
		auto timeouts = reinterpret_cast<decltype(&WinHttpSetTimeouts)>(GetProcAddress(library, "WinHttpSetTimeouts"));
		auto connect = reinterpret_cast<decltype(&WinHttpConnect)>(GetProcAddress(library, "WinHttpConnect"));
		auto request = reinterpret_cast<decltype(&WinHttpOpenRequest)>(GetProcAddress(library, "WinHttpOpenRequest"));
		auto send = reinterpret_cast<decltype(&WinHttpSendRequest)>(GetProcAddress(library, "WinHttpSendRequest"));
		auto receive = reinterpret_cast<decltype(&WinHttpReceiveResponse)>(GetProcAddress(library, "WinHttpReceiveResponse"));
		auto query = reinterpret_cast<decltype(&WinHttpQueryHeaders)>(GetProcAddress(library, "WinHttpQueryHeaders"));
		auto read = reinterpret_cast<decltype(&WinHttpReadData)>(GetProcAddress(library, "WinHttpReadData"));
		auto close = reinterpret_cast<decltype(&WinHttpCloseHandle)>(GetProcAddress(library, "WinHttpCloseHandle"));
		if (!open || !timeouts || !connect || !request || !send || !receive || !query || !read || !close)
			return false;

		HINTERNET session = open(L"TaskbarStart", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
		HINTERNET server = nullptr;
		HINTERNET item = nullptr;
		bool isDone = false;
		if (session)
		{
			timeouts(session, 4000, 4000, 8000, 15000);
			server = connect(session, UPDATE_HOST, UPDATE_PORT, 0);
		}
		if (server)
			item = request(server, L"GET", (std::wstring(UPDATE_PATH) + path).c_str(), nullptr, nullptr, nullptr, (UPDATE_SECURE ? WINHTTP_FLAG_SECURE : 0) | WINHTTP_FLAG_REFRESH);

		DWORD status = 0;
		DWORD size = sizeof(status);
		if (item && send(item, nullptr, 0, nullptr, 0, 0, 0) && receive(item, nullptr) && query(item, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &size, nullptr) && status == 200)
		{
			char buffer[16384];
			DWORD count = 0;
			data.clear();
			while ((isDone = read(item, buffer, sizeof(buffer), &count)) && count)
			{
				data.append(buffer, count);
				if (data.size() > limit)
				{
					isDone = false;
					break;
				}
			}
		}

		for (HINTERNET handle : { item, server, session })
			if (handle)
				close(handle);
		return isDone;
	}

	inline bool ParseManifest(const std::string& text, Manifest& manifest)
	{
#ifdef _M_ARM64
		std::string arch = "arm64";
#elif defined(__aarch64__)
		std::string arch = "arm64";
#else
		std::string arch = "x64";
#endif
		manifest.Version = FindValue(text, "version");
		manifest.Hash = FindValue(text, arch + ".sha256");
		manifest.Size = strtoul(FindValue(text, arch + ".size").c_str(), nullptr, 10);
		if (manifest.Version.empty() || manifest.Version.size() > 32 || manifest.Version.find_first_not_of("0123456789.") != std::string::npos || manifest.Hash.size() != 64 || !manifest.Size)
			return false;

		manifest.Path = Widen(manifest.Version + "/Setup-" + arch + ".exe");
		return true;
	}

	inline bool FetchManifest(std::string& text, Manifest& manifest)
	{
		return Fetch(L"manifest.ini", text, 4096) && ParseManifest(text, manifest);
	}
}
