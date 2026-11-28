# Evidencias de pruebas — PIV-Rootkit

Capturas de pantalla para el punto 2 de la memoria final (pruebas y validación).
Cada captura se hace en la VM Windows Server 2019 del laboratorio salvo que se indique lo contrario.

## Convenciones

- **Control**: captura de la misma operación en una shell **sin** hook inyectado (ventana limpia).
- **Hooked**: captura en una shell donde `hook.dll` está cargada (tras inyectar con `injector.exe`).
- Nombre de fichero: `E<NN>-fase<N>-<descripcion>.png`.

---

## Fase 6 — Ocultación de ficheros (`NtQueryDirectoryFile`)

| ID | Qué demuestra | Comando en la VM | Fichero |
|---|---|---|---|
| E01 | **Control**: `dir` lista el fichero con prefijo en shell limpia | `dir C:\lab\` (shell sin hook) | `E01-fase6-dir-control.png` |
| E02 | **Hooked**: `dir` NO lista el fichero con prefijo | `dir C:\lab\` (shell hooked) | `E02-fase6-dir-hooked.png` |
| E03 | El fichero oculto sigue accesible por su nombre exacto: la enumeración no lo ve, la apertura directa sí | Shell limpia (PowerShell): `Set-Content 'C:\lab\$rk_test.txt' 'fichero de prueba E03'` + `Test-Path 'C:\lab\$rk_test.txt'` (True). `injector.exe C:\lab\hook.dll <PID de un cmd>`. En ese cmd hooked: `dir C:\lab\$rk*` (no lo encuentra), `if exist "C:\lab\$rk_test.txt" (echo EXISTE) else (echo NO EXISTE)` (NO EXISTE: también enumera) y `type "C:\lab\$rk_test.txt"` (muestra el contenido) | `E03-fase6-acceso-directo.png` |
| E04 | Sysmon ev11 (FileCreate) registra la creación del fichero oculto | `Get-WinEvent -LogName 'Microsoft-Windows-Sysmon/Operational' -FilterXPath '*[System[EventID=11] and EventData[Data[@Name="TargetFilename"] and Data[contains(.,"\$rk")]]]' -MaxEvents 5 \| Format-List TimeCreated,Id,Message` | `E04-fase6-sysmon-ev11.png` |

## Fase 7 — Persistencia por registro (`HKCU\...\Run`)

| ID | Qué demuestra | Comando en la VM | Fichero |
|---|---|---|---|
| E05 | `persist.exe install` escribe la clave Run | `C:\lab\persist.exe install PIVRootkit 'C:\lab\$rkinjector.exe C:\lab\hook.dll'` (comillas simples: con dobles, PowerShell sustituye `$rkinjector` por una variable vacía; en la captura original el valor quedó `C:\lab\.exe C:\lab\hook.dll`, y así lo registra E07) | `E05-fase7-persist-install.png` |
| E06 | `reg query` confirma la clave recién creada | `reg query "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v PIVRootkit` | `E06-fase7-reg-query.png` |
| E07 | Sysmon ev13 (RegistryEvent SetValue) registra la escritura | `Get-WinEvent -LogName 'Microsoft-Windows-Sysmon/Operational' -FilterXPath '*[System[EventID=13] and EventData[Data[@Name="TargetObject"] and Data[contains(.,"PIVRootkit")]]]' -MaxEvents 3 \| Format-List TimeCreated,Id,Message` | `E07-fase7-sysmon-ev13.png` |
| E08 | Autoarranque: tras cerrar sesión y reabrir, el rootkit se carga solo | Cerrar sesión (`logoff`), volver a entrar, `Get-Process \| Where-Object ProcessName -like '*rkinjector*'` o comprobar que los hooks están activos | `E08-fase7-autostart.png` |
| E09 | `persist.exe remove` limpia la clave | `C:\lab\persist.exe remove PIVRootkit` + `reg query "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v PIVRootkit` (debe dar error) | `E09-fase7-persist-remove.png` |

## Fase 8 — install.exe / uninstall.exe

| ID | Qué demuestra | Comando en la VM | Fichero |
|---|---|---|---|
| E10 | `install.exe` copia, instala Run e inyecta de un tiro | `C:\lab\install.exe` (salida por consola mostrando cada paso) | `E10-fase8-install.png` |
| E11 | Verificación post-install: clave Run + ficheros con prefijo + hook activo | `reg query "HKCU\Software\Microsoft\Windows\CurrentVersion\Run"` + `dir C:\lab\` (shell hooked vs limpia) | `E11-fase8-post-install-check.png` |
| E12 | `uninstall.exe` limpia clave Run y borra ficheros con prefijo | `C:\lab\uninstall.exe` (salida por consola) | `E12-fase8-uninstall.png` |
| E13 | Verificación post-uninstall: clave Run borrada, ficheros eliminados | `reg query "HKCU\Software\Microsoft\Windows\CurrentVersion\Run"` + `dir C:\lab\` | `E13-fase8-post-uninstall-check.png` |

## Dashboard — clean vs hooked

| ID | Qué demuestra | Comando en la VM | Fichero |
|---|---|---|---|
| E14 | Dashboard en shell limpia (todos los procesos y ficheros visibles) | `powershell -ExecutionPolicy Bypass -File C:\lab\dashboard.ps1` → abrir el HTML generado | `E14-dashboard-clean.png` |
| E15 | Dashboard en shell hooked (procesos y ficheros con prefijo ocultos) | Mismo comando desde una shell hooked → abrir el HTML | `E15-dashboard-hooked.png` |

## Ocultación de procesos (`NtQuerySystemInformation`)

| ID | Qué demuestra | Comando en la VM | Fichero |
|---|---|---|---|
| E17+E18 | **ANTES/DESPUÉS en una imagen**: `test_hook.exe` carga `hook_old.dll` (sin `file_hide`), enumera procesos con prefijo `$`. ANTES: `$rkping.exe` visible. DESPUÉS: vacío — el hook oculta el proceso | `C:\lab\test_hook.exe C:\lab\hook_old.dll` (con `$rkping.exe` corriendo) | `E17-E18-test-hook-procesos.png` |

> **Nota**: la DLL completa (`hook.dll`, con `file_hide`) causa crash en cmd/PowerShell tras inyectar (bug de `NtQueryDirectoryFile`). Cada hook funciona por separado; la demo de procesos usa la DLL sin `file_hide`.

## Compilación

| ID | Qué demuestra | Comando (en el host Linux, NO en la VM) | Fichero |
|---|---|---|---|
| E16 | Cross-compilación con mingw | `cd src/ && x86_64-w64-mingw32-gcc -shared -Wall -o hook.dll dllmain.c hook.c file_hide.c config_reader.c -lntdll && x86_64-w64-mingw32-gcc -Wall -municode -o install.exe install.c config_reader.c injector.c persist.c -ladvapi32 && echo "OK"` | `E16-compilacion-mingw.png` |

---

## Correspondencia con las capturas originales

Revisada el 2026-11-28 abriendo cada imagen (`C:\Users\aa\Pictures\Screenshots`, «Captura de pantalla AAAA-MM-DD HHMMSS.png»).

| ID | Captura | Nota |
|---|---|---|
| E01 | 2026-11-28 171441 | Control. 171659 es un segundo control (tras crear `$D1n0stest_test.txt`), no la shell hooked |
| E02 | 2026-11-28 172158 | Inyección en cmd (PID 4732) y `dir` sin entradas `$rk`/`$hide`. `$D1n0test_test.txt` sigue visible porque no coincide con el prefijo `$D1n0stest` |
| E03 | 2026-11-28, repetida con PID 4792 | La anotación anterior (`Test-Path` en shell hooked) no tenía captura; `Test-Path` se ejecutó en la shell limpia |
| E04 | 2026-11-28 172720 | 172623 es un duplicado. 172447 muestra que ev11 no registra `.txt` |
| E07 | 2026-11-28 172928 | `Details: C:\lab\.exe C:\lab\hook.dll` (ver nota de E05) |
| E10 | 2026-11-28 181533 o 181801 | Misma salida de `install.exe` (20 procesos) |
| E17+E18 | 2026-11-28 195119 | |

## Checklist rápido

- [x] E01-E04 — Fase 6 (ficheros; E03 repetida el 2026-11-28)
- [x] E05-E09 — Fase 7 (persistencia)
- [x] E10-E13 — Fase 8 (install/uninstall)
- [x] E14 — Dashboard clean (E15 no se pudo: IE no soporta JS moderno)
- [x] E16 — Compilación
- [x] E17-E18 — Ocultación de procesos (test_hook.exe + hook_old.dll)
