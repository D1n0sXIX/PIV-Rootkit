#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>

static int enum_prefixed(void)
{
    int count = 0;
    wprintf(L"    CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS)\n");
    wprintf(L"      -> ntdll!NtQuerySystemInformation(SystemProcessInformation)\n\n");
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (pe.szExeFile[0] == L'$') {
                wprintf(L"    %-28ls  PID %lu\n", pe.szExeFile, pe.th32ProcessID);
                count++;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return count;
}

int wmain(int argc, WCHAR *argv[])
{
    const WCHAR *dllPath = (argc > 1) ? argv[1] : L"hook_old.dll";

    wprintf(L"==========================================================\n");
    wprintf(L"  Umbra - Demo de ocultacion de procesos\n");
    wprintf(L"==========================================================\n\n");

    wprintf(L"[1] ANTES del hook — enumeracion normal:\n");
    wprintf(L"  -------------------------------------------\n");
    int before = enum_prefixed();
    if (before == 0)
        wprintf(L"    (ninguno)\n");
    wprintf(L"  -------------------------------------------\n");
    wprintf(L"  Total: %d proceso(s) con prefijo\n\n", before);

    wprintf(L"[2] Cargando hook: LoadLibraryW(\"%ls\")\n", dllPath);
    wprintf(L"    -> DllMain instala inline hook en ntdll!NtQuerySystemInformation\n");
    HMODULE hDll = LoadLibraryW(dllPath);
    if (!hDll) {
        wprintf(L"    ERROR: LoadLibrary fallo (code %lu)\n", GetLastError());
        return 1;
    }
    wprintf(L"    Hook instalado OK.\n\n");

    wprintf(L"[3] DESPUES del hook — misma enumeracion, funcion hookeada:\n");
    wprintf(L"  -------------------------------------------\n");
    int after = enum_prefixed();
    if (after == 0)
        wprintf(L"    (ninguno)\n");
    wprintf(L"  -------------------------------------------\n");
    wprintf(L"  Total: %d proceso(s) con prefijo\n\n", after);

    wprintf(L"[>] Resultado: %d proceso(s) oculto(s).\n", before - after);
    wprintf(L"    El proceso sigue vivo (verificar con Get-Process desde otra ventana),\n");
    wprintf(L"    pero NtQuerySystemInformation ya no lo devuelve en este proceso.\n\n");

    FreeLibrary(hDll);
    return 0;
}
