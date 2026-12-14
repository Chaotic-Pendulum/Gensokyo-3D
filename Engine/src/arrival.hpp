#pragma once
#include <windows.h>
#include <filesystem>
#include <string>

namespace arrival {
std::filesystem::path content_root();
// 1 means ready, 0 means cancelled and -1 means validation failed.
int prepare(HINSTANCE instance, bool localOnly, const std::wstring& source, bool verifyOnly, bool repair);
}
