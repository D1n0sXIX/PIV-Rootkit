#include <windows.h>
#include <stdio.h>

static int enum_prefixed(const WCHAR *dir)
{
    int count = 0;
    WCHAR pattern[MAX_PATH];
    wsprintfW(pattern, L"%ls\\*", dir);

    wprintf(L"    FindFirstFileW(\"%ls\")\n", pattern);
    wprintf(L"      -> ntdll!NtQueryDirectoryFile(FileInformationClass)\n\n");

    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileW(pattern, &fd);
    if (hFind == INVALID_HANDLE_VALUE) {
        wprintf(L"    (error al enumerar: %lu)\n", GetLastError());
        return 0;
    }
    do {
        if (fd.cFileName[0] == L'$') {
            const WCHAR *type = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                                ? L"<DIR>" : L"     ";
            wprintf(L"    %ls  %ls\n", type, fd.cFileName);
            count++;
        }
    } while (FindNextFileW(hFind, &fd));
    FindClose(hFind);
    return count;
}

int wmain(int argc, WCHAR *argv[])
{
    const WCHAR *dllPath = (argc > 1) ? argv[1] : L"hook_files.dll";
    const WCHAR *dir     = (argc > 2) ? argv[2] : L"C:\\lab";

    wprintf(L"==========================================================\n");
    wprintf(L"  Umbra - Demo de ocultacion de ficheros\n");
    wprintf(L"==========================================================\n\n");

    wprintf(L"[1] ANTES del hook — enumeracion normal de %ls:\n", dir);
    wprintf(L"  -------------------------------------------\n");
    int before = enum_prefixed(dir);
    if (before == 0)
        wprintf(L"    (ninguno)\n");
    wprintf(L"  -------------------------------------------\n");
    wprintf(L"  Total: %d fichero(s) con prefijo\n\n", before);

    wprintf(L"[2] Cargando hook: LoadLibraryW(\"%ls\")\n", dllPath);
    wprintf(L"    -> DllMain instala inline hook en ntdll!NtQueryDirectoryFile\n");
    HMODULE hDll = LoadLibraryW(dllPath);
    if (!hDll) {
        wprintf(L"    ERROR: LoadLibrary fallo (code %lu)\n", GetLastError());
        return 1;
    }
    wprintf(L"    Hook instalado OK.\n\n");

    wprintf(L"[3] DESPUES del hook — misma enumeracion, funcion hookeada:\n");
    wprintf(L"  -------------------------------------------\n");
    int after = enum_prefixed(dir);
    if (after == 0)
        wprintf(L"    (ninguno)\n");
    wprintf(L"  -------------------------------------------\n");
    wprintf(L"  Total: %d fichero(s) con prefijo\n\n", after);

    wprintf(L"[>] Resultado: %d fichero(s) oculto(s).\n", before - after);
    wprintf(L"    Los ficheros siguen en disco (verificar con Get-ChildItem desde otra ventana),\n");
    wprintf(L"    pero NtQueryDirectoryFile ya no los devuelve en este proceso.\n\n");

    FreeLibrary(hDll);
    return 0;
}
