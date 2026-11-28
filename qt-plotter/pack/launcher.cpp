// Peluncur 1 file: mengekstrak paket aplikasi (zip tertanam) sekali ke %LOCALAPPDATA%, lalu menjalankan QtPlotter.exe.
#include <windows.h>
#include <string>

static void fail(const wchar_t* msg) {
    MessageBoxW(nullptr, msg, L"Plotter", MB_ICONERROR | MB_OK);
    ExitProcess(1);
}

static bool fileExists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int) {
    HRSRC r = FindResourceW(hi, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10) /* RT_RCDATA */);
    if (!r) fail(L"Paket tidak ditemukan di dalam exe.");
    HGLOBAL g = LoadResource(hi, r);
    DWORD size = SizeofResource(hi, r);
    const void* data = LockResource(g);
    if (!data || !size) fail(L"Paket rusak.");

    wchar_t base[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH);
    if (!n || n >= MAX_PATH) fail(L"LOCALAPPDATA tidak ditemukan.");
    // nama folder memuat ukuran paket: versi baru otomatis diekstrak ke folder baru
    std::wstring root = std::wstring(base) + L"\\EmbeddedPlotter";
    std::wstring dir = root + L"\\QtPlotter_" + std::to_wstring(size);
    std::wstring marker = dir + L"\\.ok";
    std::wstring exe = dir + L"\\QtPlotter.exe";

    if (!fileExists(marker)) {
        CreateDirectoryW(root.c_str(), nullptr);
        CreateDirectoryW(dir.c_str(), nullptr);
        std::wstring zip = dir + L"\\paket.zip";
        HANDLE f = CreateFileW(zip.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f == INVALID_HANDLE_VALUE) fail(L"Tidak bisa menulis ke folder data pengguna.");
        DWORD w = 0;
        bool ok = WriteFile(f, data, size, &w, nullptr) && w == size;
        CloseHandle(f);
        if (!ok) fail(L"Gagal menulis paket (disk penuh?).");

        wchar_t sys[MAX_PATH];
        GetSystemDirectoryW(sys, MAX_PATH);
        std::wstring cmd = L"\"" + std::wstring(sys) + L"\\tar.exe\" -xf \"" + zip + L"\" -C \"" + dir + L"\"";
        STARTUPINFOW si = {sizeof(si)};
        PROCESS_INFORMATION pi = {};
        if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
            fail(L"tar.exe tidak ditemukan (butuh Windows 10 atau lebih baru).");
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD code = 1;
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        DeleteFileW(zip.c_str());
        if (code != 0 || !fileExists(exe)) fail(L"Gagal mengekstrak aplikasi.");
        HANDLE m = CreateFileW(marker.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (m != INVALID_HANDLE_VALUE) CloseHandle(m);
    }

    STARTUPINFOW si = {sizeof(si)};
    PROCESS_INFORMATION pi = {};
    std::wstring cmd = L"\"" + exe + L"\"";
    if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, dir.c_str(), &si, &pi)) fail(L"Gagal menjalankan aplikasi.");
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return 0;
}
