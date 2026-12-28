#include <windows.h>
#include <MinHook.h>
#include <iostream>
#include <stdexcept>
#include "small_stack.hpp"

bool arm_bootstrap_for_test();
LONG bootstrap_calls_for_test();

DWORD WINAPI small_stack_probe(void*) {
    for (unsigned i = 0; i < 1000; ++i) {
        if (!LoadLibraryA("kernel32.dll"))
            return 1;
    }
    SetLastError(0);
    const auto missing = LoadLibraryA("Engine.BuildInfo_Win32_retail_dll.dll");
    const auto err = GetLastError();
    return (!missing && err != 0) ? 0 : 2;
}

int main() {
    try {
        if (!arm_bootstrap_for_test())
            throw std::runtime_error("Bootstrap hook installation failed");
        if (bootstrap_calls_for_test() != 0)
            throw std::runtime_error("Premature bootstrap trigger");

        // Unrelated module loads must not trigger activation.
        const auto kernel = LoadLibraryA("kernel32.dll");
        if (!kernel || bootstrap_calls_for_test() != 0)
            throw std::runtime_error("Unrelated LoadLibraryA triggered bootstrap");

        // Missing Engine.BuildInfo DLL probe must fire once and preserve GetLastError().
        SetLastError(0);
        const auto missing_a = LoadLibraryA("Engine.BuildInfo_Win32_retail_dll.dll");
        const auto err_a = GetLastError();
        if (missing_a != nullptr || err_a == 0 || bootstrap_calls_for_test() != 1)
            throw std::runtime_error("LoadLibraryA BuildInfo probe failed");

        const auto missing_w = LoadLibraryW(L"C:\\BF3\\Engine.BuildInfo_Win32_Retail_dll.dll");
        if (missing_w != nullptr || bootstrap_calls_for_test() != 2)
            throw std::runtime_error("LoadLibraryW BuildInfo probe failed");

        // Early Data\cas.cat open fallback must also fire before returning handle.
        const auto handle = CreateFileW(L"nonexistent_dir\\Data\\cas.cat", GENERIC_READ,
                                        FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (handle != INVALID_HANDLE_VALUE || bootstrap_calls_for_test() != 3)
            throw std::runtime_error("CreateFileW Data\\cas.cat fallback failed");

        run_on_small_stack(small_stack_probe, nullptr);
        if (bootstrap_calls_for_test() != 4)
            throw std::runtime_error("64 KiB stack BuildInfo probe count mismatch");

        MH_Uninitialize();
        std::cout << "Deferred 1776553 bootstrap: LoadLibraryA/W, catalog fallback and 1001 calls "
                     "on a 64 KiB stack passed.\n";
        return 0;
    } catch (const std::exception& error) {
        MH_Uninitialize();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
