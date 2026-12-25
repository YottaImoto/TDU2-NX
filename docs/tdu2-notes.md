# TDU2-NX (Test Drive Unlimited 2 — Xbox 360 → Nintendo Switch)

Title ID: `49470804` · Media ID: `354638BE` · Base: `renut_ultimate_base` (`D:\CODE\renut_ultimate_base`, read-only)

## 1. Структура дампа `D:\CODE\TDU2-NX\49470804`

### GOD-пакет (`00007000\08E4294A5AE13A903BAF` + `.data\Data0000..Data0041`)
15 файлов, ~6.98 ГБ — **распакованы в `D:\CODE\TDU2-NX\tdu2-nx\app\assets\`** (`tools/extract_tdu2.py`, на `D:` свободно ~11.7 ГБ):
- `Default.xex` (794 624 B) — загрузчик без D3D/аудио, база `0x82000000`, размер `0x120000`, entry `0x82028c20`, XDK `2.0.11626.0`. Загружает `game:\TestDrive2_DLL.xex` (строка `0x82005D3C`).
- `TestDrive2_DLL.xex` (16 957 440 B) — основной движок (DLL XEX), база `0x88000000`, размер `0x1490000`, entry `0x885fa390`, XDK `2.0.11626.0`, **`D3D9LTCG 2.0.11626.0`**, `D3DX9`, `XGRAPHC`, `XAUDIO2`, `XAPOBA`, `XMP`, `XAUD`, `XHV2`, `XMCORE`, `XFFB`, `XNET`, `XONLINE`, `XPARTY`.
- `bigfile0.big` (60 МБ) + `.map` (`XMBF`), `bigfile1.big` (3.21 ГБ) + `.map`, `bigfile2.big` (3.56 ГБ) + `.map`. Архивы внутри сжаты.
- `Euro/Bnk/Video/{Bumper_EDEN_TDU,Bumper_ATARI,Teaser_TDU2}.mkv` (~108.5 МБ).
- `AvatarAssetPack`, `nxeart`.

### DLC Mandatory 04 (`00000002`, распакован в `D:\CODE\TDU2-NX\out\dlc_mandatory04`)
- `TestDrive2_DLL.xex` (17 252 352 B, v`0.0.1.0`, июнь 2012, XDK `2.0.11626.0`, `D3D9LTCG`, C1/C2 `16.0.11886.0` + `16.0.10224.0`).
- `TDU2DLC2v032.big` (822 КБ) + `.map`, `version4`.
- Подключение обновлённого `TestDrive2_DLL.xex` вынесено на отдельный этап.

### SHA-256
- `Default.xex`: `8DB9B1AEACC2F6ED64F3F320E7E626B05C8608B2976B97F71772A9FFFA312AB8`
- `TestDrive2_DLL.xex` (disc): `DF867B4056CD9C1E9DD8391D1F98F2B99426EEF65FE600226A504C4944342DD8`
- `TestDrive2_DLL.xex` (Mandatory 04): `09B02E2D138ED9126A014B336103F72A2C01C207B422CB65DB2C0E7B11CE4149`

## 2. Окружение и диагностическая сборка ПК

- **Windows host:** VS 2022 Community + LLVM clang 23.1.3 (`C:/PROGRA~1/LLVM/bin` в `tools/pc_env.bat`) + Python 3.14 (`tomllib`, `PIL`).
- **glslangValidator:** собран в `out/glslang/StandAlone/glslangValidator.exe` (`tools/build_glslang.bat`).
- **rexglue.exe:** собран из `tdu2-nx/sdk` → `sdk/out/win-amd64/rexglue.exe`.
- **Switch cross-build:** WSL `Ubuntu` + Docker `devkitpro/devkita64:latest`.
- **Упрощённая правка для WIN32 DLL:**
  - `app/src/tdu2_dll_checks_shim.cpp` — WIN32-только определения 12 `extern "C"` verify-символов (`g_rex_r1_checked`, `g_rex_flush_flow_checked`, `g_rex_ro_checked`, `g_rex_stack_fwd_checked`, `g_rex_call_fwd_checked`, `g_rex_indirect_census` и `Rex*Mismatch`), на которые ссылается PCH отдельной DLL `renut_TestDrive2_DLL.dll`.
  - `app/src/tdu2_nonrenut_stubs.cpp` — минимальные заглушки `display_sync`/`frame_stats`/`SmaaPerMode`/`MsaaPerMode` при `BANJO_RENUT_RENDERER=OFF`.
  - В `app/CMakeLists.txt` отключён `src/cpu/katamari_wmv_ffmpeg.cpp` (хардкод адресов WMV Katamari; TDU2 использует MKV), `RENUT_GAME_NAME` = `"Test Drive Unlimited 2"`, `REX_SWITCH_FALLBACK_EXE` = `"/switch/tdu2-nx/tdu2-nx.nro"`.
- **Быстрая итерация PC-билда:** `STREET12_MODULE_PASSES=0` перед `cmake --build app\out\pc` (на `tdu2_dll` выполняется только `store_cards` вместо ~20 мин всех проходов `post_codegen.py`). Для релизной/Switch-сборки переменную убирать.
- **Скрипт запуска:** `D:\CODE\TDU2-NX\run_pc.cmd` (`--banjo_renderer=emulated --gpu_plugin=xenos --gpu_backend=d3d12`).

## 3. Codegen и исправленные функции

- `app/renut_manifest.toml`: `default.xex` (`generated/`) + `[[modules]]` `game:\TestDrive2_DLL.xex` (`generated/tdu2_dll/`).
- `Default.xex`: **792 функции**, `REX_UNIMPLEMENTED = 0`, `built_ptr_scan = 0`. Добавлена `0x82022BFC` (хвост `memcpy`).
- `TestDrive2_DLL.xex`: **76 207 функций**, `REX_UNIMPLEMENTED = 0`, `REX_FATAL` веток = **0**, `Unresolved/ERROR` в `codegen.log` = **0**.
  - 2 исходных tail-call (`0x8852BB60`, `0x8824F0C0`), 4 общих early-return хвоста (`0x88320F68`, `0x885382B0`, `0x88716778`, `0x8884D134`), 24 адреса из `built_ptr_scan.py`.
  - 194 проверенных функции из таблиц `.rdata`/`.data` (включая 7 `blr`-заглушек, 5 `vcall`-thunk'ов, `0x88F12600`, `0x88F11B40`, `0x88F11DC8`).
  - **Внимание на следующую полную регенерацию:**
    - В `renut_recomp.132.cpp` вручную поправлены 2 `bdz`-перехода внутри `sub_88F11540` (`0x88F11570`, `0x88F1163C`). Перед следующей чистой регенерацией убрать диапазон `0x88F11570..0x88F1163C` из `tdu2_dll_config.toml`, чтобы `sub_88F11540` осталась единой switch-функцией.
    - Проверить 20 предупреждений `Unexpected float16_4 pack instruction` в `sub_887BC930` (`0x887BCA2C..0x887BD5B8`) при первом рендере 3D-геометрии.

## 4. Результат первого успешного запуска на ПК (`renut_007.log`, D3D12 Xenos)

Бинарники (`app\out\pc`): `renut.exe` (7.36 МБ), `renut_TestDrive2_DLL.dll` (101.57 МБ), `rexgpu-xenos.dll` (6.12 МБ), `rexruntime.dll` (13.86 МБ).

Тест #6 (`smoke_boot6`, 40 с, RTX 3070 Ti, D3D12 Xenos):
- **0 крашей, 0 `FATAL` ошибок**, процесс стабильно работал все 40 секунд.
- `Default.xex` успешно загрузил `testdrive2_dll.xex` и зарегистрировал функции.
- Поднялись GPU (`SetInterruptCallback(883AB498, 40199080)`), звук (`Realtek(R) Audio`, 2 ch, 48 кГц: **1877 фреймов с данными, 0 тишины**), **21 гостевой поток**.
- Файловый ввод-вывод: **204 open (0 failed)**, **999 reads = 51.1 МБ** из `bigfile*.big`.
- Создан кэш шейдеров/пайплайнов: `out/smoke_boot6/user/cache/shaders/shareable/49470804.xsh` (620 B) и `49470804.rtv.d3d12.xpso` (300 B).

## 5. Анализ `D3D9LTCG 2.0.11626.0`, репо-референса и шейдеров

- **Константа сборки D3D:** `0x000200002D6A4000` (`0x8813EF68`, `0x8902B710`).
- **Найдены ВСЕ 140 уникальных D3D-точек входа**, вызываемых из кода игры за пределами `0x88390000..0x883C5000` (`out/tdu2_d3d_entrypoints.txt`).
- **Подтверждённая раскладка `D3DDevice` (`2.0.11626.0` LTCG, совпадает с `S4ep1-nx`):**
  - `kDeviceAllocSize = 0x5F00` (`24320`, `sub_8838FC60`), выравнивание `0x80`.
  - Ring ptr / limit: `+0x30` / `+0x34`; `m_ReferenceCount`: `+0x3C`.
  - VS / PS float constants: `+0x780` / `+0x1780`.
  - Пакеты ниже `0x2AA8` без сдвига: `BlendFactor` `0x28E0..0x28EC`, `Stencil` `0x2901..0x2903`, `AlphaRef` `0x2904`, `DepthControl` `0x2934`, `ColorControl` `0x293C`, `ModeControl` `0x2948`, `HalfPixelOffset` `0x29C0`, `DepthBias` `0x2A54`, `FenceTag` `0x2A9C`, `GprAllocation` `0x2AA8`, `SwapFenceTag` `0x2AB0`, `SwapFlags` `0x2ABD`.
  - `CreationThreadId`: `10888`, `IsTitleProcess`: `10892` (`sub_883B18E8`).
  - Сдвиг **`+0xB8`** от Katamari (`2.0.5632`) в приватной части:
    - `kBlendState` `0x2EF8`, `kBlendFlags` `0x2EFC`, `kZEnable` `0x2F14`, `kStencilEnable` `0x2F18`.
    - `kDeviceDeclarationOffset` (own decl): `0x3050` (`12368`).
    - `kDeviceOffsetVertexDeclaration`: **`0x2ED8`** (`11992`, подтверждено по `sub_8839C538` `SetFVF`, `StateBlock_Apply` `sub_8839A5C8` и инлайн-записи `stw r10, 11992(r9)` в `renut_recomp.81.cpp`; **`0x3140` — это `m_FVF`!**).
    - `kDeviceOffsetIndexBuffer`: `0x3144` (`12612`).
    - `kDeviceOffsetRenderTargets`: `0x3148` (`12616`).
    - `kDeviceOffsetDepthStencil`: `0x3158` (`12632`).
    - `kDeviceOffsetStreamSources`: `0x315C` (`12636`).
    - `kDeviceOffsetStreamStrides`: `0x31A0` (`12704`).
    - `kDeviceOffsetTextures`: `0x31B0` (`12720`).
    - `kDeviceOffsetViewport`: `0x3218` (`12824`).
    - `kDeviceOffsetPixelShader`: `0x3244` (`12868`).
    - `kDeviceOffsetVertexShader`: `0x3248` (`12872`).
    - `kDeviceOffsetPredication`: `0x3254` (`12884`).
    - `kDeviceSnapshotSize`: **`0x3258`** (`12888`, `kLastChunkBytes = 24`).
  - Тилинг/хвост: `tileCount` `12924`, `tileRects` `12928`, `extents` `13356`/`13360`, `resolve/tilingFlags` `13364` (`0x3434`), `clearColor` `13376` (`0x3440`), `clearZ` `13392` (`0x3450`), `clearStencil` `13396` (`0x3454`).
  - `kDeviceOffsetVerticesRingEnd`: `0x3558` (`13656`, проверить по `BeginVertices` `sub_883A76E8`).
  - `kDeviceOffsetPresentFenceTag`: `0x3B30` (`15152`), `kDeviceOffsetSwapCount`: `0x4188` (`16776`).
  - `kDeviceOffsetBehaviorFlags`: **`0x5E88`** (`24200`, `sub_883903C0`).
  - Глобальные указатели устройства (`sub_883B1958`): `0x880006F0` (non-title), `0x880006F4` (title).
- **Таблицы состояний (`sub_883B1090` `InitializeApiState`, `out/tdu2_state_tables.txt`):**
  - Render states (101 запись, stride 12): **`0x8901E2F8`** (`[0..9]` = `RsNone` `0x88337C68`/`0x882B3738`, `[10..100]` = 91 реальный стейт).
  - Sampler states (20 записей, stride 12): **`0x8901E7B8`**.
- **Подтверждённая карта ключевых `D3D9LTCG`-функций:**
  - `0x883903C0`: `Direct3D_CreateDevice(r3=DeviceType, r4=BehaviorFlags, r5=pPP, r6=ppDev)`
  - `0x8838FC60`: device allocator (`0x5F00` B), `0x883B18E8`: header init, `0x883B1958`: device init, `0x883B1090`: `InitializeApiState`
  - `0x883934D8`: `CreateTexture` (52 B), `0x883947F0`: `CreateVertexBuffer` (32 B), `0x88394AD8`: `CreateIndexBuffer` (32 B)
  - `0x88394600`: `D3DResource_AddRef`, `0x88394678`: `D3DResource_Release`
  - `0x883938C8`: `SetTexture`, `0x883989B8`: `SetStreamSource`, `0x88398B60`: `SetIndices`
  - `0x88398C30`: `SetRenderTarget`, `0x88398F80`: `SetDepthStencilSurface`, **`0x88399258`: `SetSurfaces(dev, pSurfaces[DS,RT0..3], bUpdateTiling)`** (НЕ `SetViewport`!)
  - `0x883960E0` / `0x883988B0` / `0x88398790` / `0x88396254` (пишет `0x3218`): internal viewport helpers
  - `0x8839A490`: `CreateStateBlock`, `0x8839A1D0`: `StateBlock_Capture`, `0x8839A5C8`: `StateBlock_Apply`
  - `0x8839B768` / `0x8839B840`: `SetVSConstF` / `SetPSConstF`
  - `0x8839B958` / `0x8839B9B8` / `0x8839BA98` / `0x8839BAF0`: `SetVSConstI` / `SetPSConstI` / `SetVSConstB` / `SetPSConstB`
  - `0x8839BD90`: `CreatePixelShader(r3=pFunc)` (**единственный путь**, callers `882DE848`, `882DECA0`), `0x8839BEC8`: `SetPixelShader`
  - `0x8839C1F8`: `CreateVertexShader(r3=pFunc)` (**единственный путь**, callers `882DE800`, `882DED80`), `0x8839C330`: `SetVertexShader`
  - `0x8839C538`: **`D3DDevice_SetFVF`** (пишет `m_FVF=+0x3140`, заполняет `+0x3050` через `sub_8839AEF0` и ставит `VertexDeclaration=+0x2ED8`; оставлена без хука), `0x8839C710`: `CreateVertexDeclaration` (**единственный путь**)
  - `0x8839CB48`: `SetShaderGPRAllocation`
  - `0x883A4AB8`: `CreateQuery` (156 B)
  - `0x883A76E8`: `BeginVertices(r3=dev, r4=prim, r5=vtxCount, r6=stride)`
  - `0x883A8190`: `DrawVertices(r3=dev, r4=prim, r5=start, r6=count)`
  - `0x883A8580`: `DrawIndexedVertices(r3=dev, r4=prim, r5=baseVtx, r6=startIdx, r7=idxCount)`
  - `0x883AC948`: `Resolve(r3..r10, f1=ClearZ, sp+92=ClearStencil, sp+100=pParams)` (подтверждено по wrapper `0x882E1B28`)
  - `0x883AE250`: `Swap(r3=dev, r4=front, r5=params)`, `0x883AE8F8`: `Present(r3=dev)`
  - `0x883AEDF8`: `BeginTiling`, `0x883AF160`: `EndTiling`
  - `0x883B0D98`: `Clear`, `0x883B0E58`: `ClearF`
  - `0x883BD318`: `StateFlush`
- **Полезные находки из `Test-Drive-Unlimited-2-Recomp-main`:**
  - **Patch `0002`** (`texelToUV2DPointSnap` для костяной текстуры `4224x3` `32_32_32_32_FLOAT`, point-filter unnormalized `tfetch2D`) — применён в `app/thirdparty/reblue-XenosRecomp/XenosRecomp/{shader_common.h,shader_recompiler.cpp}` (ещё не пересобран).
  - **`readback_resolve = "full"`** нужен для фото/лицензий/аватаров (иначе чёрные JPEG).
  - **`gpu_allow_invalid_fetch_constants = true`**.
  - **0 `memexport` и 0 tessellation draw** за 47-минутную сессию; ожидаемый масштаб шейдеров ~1118 / ~1590 пайплайнов.
  - Из 39 pinned-функций репо-референса 38 уже в `tdu2_dll_config.toml` (не хватает только опциональной `0x884E86A0`).
- **Захват живых шейдеров (`app/src/tdu2_shader_probe.cpp`, `TDU2_SHADER_DUMP`):**
  - Тест `smoke_cap1` (60 с, `task-470`): успешно захвачены **13 валидных контейнеров** (`out/shader_captures/`, **4 VS** `102a1101`, **9 PS** `102a1100`, `index.tsv`), что на 100% подтверждает работу `sub_8839BD90` и `sub_8839C1F8`.
  - Архив `bigfile0.big` внутри сжат, поэтому захват в рантайме через хуки — основной рабочий путь.
- **Сквозная проверка пайплайна шейдеров Switch (с патчем `0002` `texelToUV2DPointSnap`):**
  - `XenosRecomp.exe` (`out/xenos_recomp/XenosRecomp/XenosRecomp.exe`, с DXC `dxcompiler.dll`/`.lib` в `thirdparty/dxc-bin/{bin,lib}/x64/`, в `.gitignore`) + `renut_hlsl.exe` собраны чисто (exit 0).
  - Прогон всех 13 захваченных шейдеров (`out/shader_test2/`): `XenosRecomp` → `renut_early_alpha.py` → `DXC SPIR-V` → `SPIRV-Cross GLSL 4.60` → `deko3d_glsl.py` → **`uam` DKSH**: **13/13 OK, 0 failed**.
  - `out/renut_shader_dump/` засеян этими 13 контейнерами для сборки `BANJO_RENUT_RENDERER=ON`.
- **Раскладка `XDK 2.0.11626.0` и мост из 260 `D3D9LTCG`-хуков (собрано чисто, `exit=0`):**
  - Обновлены `d3d.h`, `d3d_native.h`, `d3d_native_state.cpp` (`kRenderStateTable = 0x8901E2F8`, `kSamplerStateTable = 0x8901E7B8`, порядок `[getter, setter, default]` подтверждён), `draw.h`, `draw.cpp`, `queued.cpp` (`kDeltaReadChunks.count == 40`), `hooks/device.cpp` (`GuestGetCurrentThreadId` → `rex::runtime::ThreadState::GetThreadID()`), `hooks/draw.cpp`, `hooks/resource.cpp` (`GameXMemFree` → `sub_88F116E0` через мост), `hooks/state.cpp`, `gpu.cmake` (`recomp_dxil OFF` без `dxil.dll`).
  - `app/cmake/banjo_renut_gpu.cmake`: `KATAMARI_RENUT_HOOKS` по умолчанию `OFF` (защита `Default.xex`), фикс относительного `CMAKE_AR` для `ExternalProject` (`XenosRecomp`).
  - `out/dxc_wrap.cpp` → `dxc-bin/bin/x64/dxc.exe` (тонкая обёртка над `dxcompiler.dll` с `SPIR-V CodeGen` и `IDxcIncludeHandler`; все ~115 host-шейдеров скомпилированы в SPIR-V и DXIL).
  - `app/src/tdu2_renut_dxil_shim.cpp` — временный пустой DXIL-кэш для сборки на ПК без `dxil.dll`.
  - Мост между `renut.exe` (`banjo_renut_gpu`) и `renut_TestDrive2_DLL`: `app/src/tdu2_renut_bridge.{h,cpp}` + `app/src/tdu2_renut_hooks.cpp` (**260 хуков**: 38 core + 91×2 RS + 20×2 SS, включая LTCG-адаптеры `Direct3D_CreateDevice`, `CreateTexture`, `CreateVertexBuffer`, `Resolve`, `BeginTiling`, `EndTiling`).
  - Бинарники (`app/out/pc/`): `renut.exe` (**20.14 МБ**), `renut_TestDrive2_DLL.dll` (**89.36 МБ**).
  - Глобалы TDU2: `kFormatTable = 0x8813EEE8` (`sub_88391010`), `kHiZOwnerVa = 0x8906E564` (`sub_88393D60`), `kFullViewport = 0x8813EF88` (`sub_883AEDF8`), `kGameNoLargePagesVa = 0` (с null-проверкой).
- **Первый живой кадр на Renut Vulkan (`renut_014.log` → `renut_017.log`, RTX 3070 Ti):**
  - В `renut_010`–`renut_012` нашли и исправили 3 бага подряд:
    1. `kDeviceOffsetVertexDeclaration`: `0x3140` (`m_FVF`) → **`0x2ED8`** (`11992`) в `d3d.h`, снят ошибочный хук с `sub_8839C538` (`SetFVF`) в `tdu2_renut_hooks.cpp` → `no shader record: 2370 → 0`.
    2. `sub_88399258` оказался **`D3DDevice_SetSurfaces(dev, pSurfaces[DS,RT0..3], bUpdateTiling)`**, а не `SetViewport` (плюс `InitPP`: `enableAutoDS=0, disableAutoBB=1, disableAutoFB=1`). Заменён на `Tdu2_SetSurfaces` в `hooks/state.cpp` → `no targets: 2378 → 0`, пошли реальные отрисовки.
    3. В `EndTilingImpl` (`hooks/draw.cpp`) убран шов 32 px (`y=352..383`): на общем полноразмерном хост-таргете очистка тайла 0 (`flags |= 0x300`) стирала зону пересечения с тайлом 1 `(0,352)-(1280,720)` до его resolve, а `pResolveRects` игнорировался. Теперь `pResolveRects` учитывается, а очистка откладывается после resolve всех тайлов → **`black rows count: 0`**.
  - **Результат (`renut_014.log` / `renut_017.log`):**
    - **`2369–2370 draws` выполнено, `0` dropped, `0` предупреждений GPU/Renut**, `0` крашей/FATAL/AV.
    - `colour target 1280x720 (8_8_8_8)`, `depth target 1280x720 (D24FS8)`, `resolve destination 1280x720`, `296 game frames (29.56 fps)`, `render thread busy 0.50 ms`, `GPU 0.51 ms` (max `3.10 ms`).
    - Захваченный кадр `out/smoke_renut4/frame_01_0005s_fixed.png` (853 КБ, из `s4ep2_frame_capture=true`): **идеально чистый сплеш-экран TDU2** (TDU2, Dolby, Havok, Atari, Eden Games, Bandai Namco, юр. текст, спиннер загрузки, без единого артефакта или шва).
    - Звук: **1876 фреймов с данными / 1 тишины** за 10 с; IO: **204 open (0 failed), 999 reads = 51.1 МБ**; `[verify]`: `353 046` critsec + `883` `r1` — **0 расхождений**.

- **Выход из сплеш-экрана и видео-бампер Eden Games (`renut_023.log` → `renut_025.log`):**
  - В `renut_018`/`019` рендер вставал на ~14.5 с. Сэмплером (`sample_spin.py`) нашли точный 100%-CPU spinloop: **`NetDll_select_entry`** в `sdk/src/kernel/xam/xam_net.cpp`. На Windows Winsock `select()` с пустыми `fd_set` (`nfds=0, timeout=0`) мгновенно возвращает `SOCKET_ERROR` (`-1`, `WSAEINVAL`) без сна.
  - Попутно добавили 4 недостающих хука в мост (`tdu2_renut_bridge.h`, `hooks/{device,resource}.cpp`, `tdu2_renut_hooks.cpp`): `KickOff` (`sub_883AACE0`), `BlockOnFence` (`sub_883AB0C0`), `CreateSurface` (`sub_883935F8`), `GetSurfaceLevel` (`sub_883930E8`, `level=0`), плюс исправили `kDeviceOffsetInKickOff = 13408` (`0x3460`).
  - Исправили `NetDll_select_entry` в `sdk/src/kernel/xam/xam_net.cpp`: при всех пустых `fd_set` делаем `Sleep` (по таймауту, до 50 мс) и возвращаем `0`.
  - **Результат (`renut_023.log`):** игра пробила 15-секундный барьер и **автоматически захватила 25 новых шейдеров** (`app/out/pc/shader_capture/`, 9 VS + 16 PS; **всего 38** в `out/renut_shader_dump/`). Все 38 шейдеров чисто собрались в `shader_cache.cpp` (`XenosRecomp` с патчем `0002` + `renut_early_alpha.py` + `DXC SPIR-V`).
  - **Результат (`renut_025.log` + `out/smoke_renut6/frame_{20s,32s}.png`, 2560×1440):**
    - **`30 101 draws` за 10 с, `0` dropped, `0` недостающих шейдеров**, `30.00 fps`, `render thread 0.89 ms`, `GPU 2.11 ms`, звук **`1877/0`**, `0` крашей.
    - Вживую воспроизводится **`Bumper_EDEN_TDU.mkv` (H.264/FFmpeg)** — на `frame_20s.png` крупный план мотора, на `frame_32s.png` огненный логотип **Eden Games** с bloom и бликами, без единого артефакта!
    - Единственный warning: `Resolve through a view of format 06 of EDRAM last drawn as 1F` (разобраться позже при проверке 3D-сцены).
    - Заметка: `s4ep2_frame_capture` на 25 с упал с AV (`-1073741819`) на `resolve colour 89483268 (80x64 fmt 11) rect (0,0)-(-1,-1)` — для скриншотов на ПК безопаснее `PrintWindow`.

- **Живая 3D-сцена титульного экрана и фикс тайлового скретч-resolve (`renut_027.log` → `renut_033.log`):**
  - В `renut_027.log` (75 с, 38 шейдеров) игра дошла до рамки главного меню и захватила **283 новых шейдера** (`321` итого).
  - В `renut_028.log` (321 шейдер) заработал живой 3D-фон Ибицы (`1.66 млн draws/10s`, `30.00 fps`, `GPU 3.58 ms`), дозахвачено **37 шейдеров** (`358`).
  - В `renut_030.log` (358 шейдеров) дозахвачен **41 шейдер** (`399` итого — в `renut_031.log` вернулись металлические 5-спицевые диски Mercedes ML63 AMG, `NEW_SHADERS=0`, `DRAWS NOT DRAWN=0`).
  - **Баг и фикс горизонтального шва `y = 368.5` с вертикальными полосами (`CLAMP_TO_EDGE`):**
    - По `--banjo_renut_diag_draw_log_s=45` (`renut_032.log`) и сгенерированным HLSL (`ps_4b76c0beb83941e7.hlsl` — туман, `sZ = A5B34570` `1280×384`; `ps_fa6b7e362d3ade22.hlsl` — 1600+ 3D-мешей, `gTexSamplerShadowRealTime = A5B37CF0` `1280×384`) выяснилось, что оба шейдера читают экранные координаты `texelToUV2D(tex, iPos.xy)` при `g_PixelOrigin = (0,0)`.
    - В тайловом рендере TDU2 (2 тайла: `(0,0)-(1280,384)` и `(0,352)-(1280,720)`) оба `Resolve` (`pred=3` и `pred=C`) пишутся в `(0,0)` текстур `1280×384`. Без тайлового реплея тайл 1 перезаписывал тайл 0, а строки `y = 368..719` уходили в `CLAMP_TO_EDGE`.
    - **Фикс** (`app/src/renut_engine/gpu/render/{textures.h,textures.cpp,draw.cpp}`): добавлен `min_height` в `GetResolveTextureLocked` / `GetDepthResolveTextureLocked` → `ResolveTarget` → `Create` (дескриптор `slot->desc` остаётся гостевым `1280×384`). В `ResolveTargetsLockedImpl` при `g_tiles.size() > 1` скретч-назначения с `dw == surface->width && dh < surface->height` расширяются до полной высоты кадра (`1280×720`) и каждый тайл пишется в свой `dest_y = source_rect->y1` (`0` и `352`).
  - **Результат (`renut_033.log`, 399 шейдеров, `out/smoke_renut9/menu_{45s,60s,75s}.png`, 2560×1440):**
    - **Идеально чистая 3D-сцена титульного экрана** (Mercedes ML63 AMG, чёткие тени от деревьев и каменного столба, объёмный закатный туман, часовня на Ибице, солнце, облака, логотип TDU2, «НАЖМИТЕ КНОПКУ START») — без единого шва или полосы!
    - **`NEW_SHADERS = 0`, `DRAWS NOT DRAWN = 0`**, **`1.49 млн draws/10s`**, **`30.00 fps`**, `render thread 7.67–9.01 ms`, `GPU 5.35–5.73 ms`, `0` крашей.

- **Прорыв после титульного экрана: пролёт над Ибицей, вечеринка у бассейна, выбор персонажа и играбельная вилла (`renut_034.log` → `renut_037.log`):**
  - Через `--input_single_player=true --input_script=46:START@0.4,...` игра уверенно прошла титульный экран (`renut_034.log`: Средиземное море, бухта Ибицы, вечеринка у бассейна) и дозахватила **129 новых шейдеров** (итого **528**, все собрались чисто: `455` предицированных блоков, `64` PS с `discard`, `0` ошибок компиляции).
  - **Проверка патча `0002` (`texelToUV2DPointSnap`) на скининге персонажей (`renut_035.log`, `out/smoke_renut11/`):** **успешно с первого раза!** Все 10+ танцующих NPC на вечеринке у бассейна (руки, пальцы, лица, волосы, одежда, обувь, отражения в воде) отрисованы **идеально чисто** — без единой растянутой ленты (`shot_094s.png`, `shot_102s.png`).
  - `shot_110s.png`: экран **«ВЫБЕРИТЕ СВОЕГО ПЕРСОНАЖА (A)»**; `shot_120s.png`: **«В ГЛАВНОЙ РОЛИ User»**; `shot_140s.png`/`shot_150s.png`: **живой геймплей** («ГОВОРИТЕ С ТЭСС»).
  - `renut_036.log`–`renut_037.log` (`out/smoke_renut12/`–`13/`): подошли к Тэсс, прошёл диалог, кат-сцена показала дверь в гараж, получена цель **«ЗАЙДИТЕ В ГАРАЖ»** (`shot_158s.png`). Стабильные **30.00 fps**, **`1.5–2.0 млн draws/10s`**, `render thread ~8.8–10.2 ms`, `GPU ~7.3–7.9 ms`, XMA-кэш до `100%` hit, **`0` крашей**. Дозахвачено ещё **5 шейдеров** (итого **533** в `out/renut_shader_dump/`).

- **Полный аудит кода (2026-12-23) и сборка Switch `deko3d` NRO:**
  - Проверен весь diff против `renut_ultimate_base` (7 добавленных + 22 изменённых файла) со сверкой каждого оффсета `CDevice` по сгенерированному дизассемблеру `TestDrive2_DLL.xex`.
  - **Найдены и исправлены 12 багов оффсетов/констант:**
    1. `d3d_native_state.cpp:1473` (`UpdateTilePredicated`): `0x2F93` (в TDU2 это `kZFilter[1]`!) → **`0x304B`** (`12363`).
    2. `d3d_native_state.cpp:1646` (`SetDepthStencilSurface`): `0x336C` → **`0x3424`** (`13348`).
    3. `hooks/device.cpp:271,296,297` (`InitializeApiState`): `0x56F8` → **`d3d::kDeviceOffsetBehaviorFlags`** (`24200` / `0x5E88`).
    4. `hooks/device.cpp:278-291` (`InitializeApiState`): дефолтная vertex declaration и `m_FVF` перенесены с `0x2FB0..0x2FE0`/`0x3088` (затиравших `kHighPrecisionBlend`) на **`kDeviceOwnDeclarationBegin + ...`** (`0x3050`) и **`0x3140`**.
    5. `hooks/device.cpp:241` (`XenonGpuInitialize`): `0x2E28` → **`0x2EE0`** (`12000`, `sub_883BC6C0`).
    6. `hooks/device.cpp:350-353,:1229` (`InitializePresentationParameters` / `GetDisplayMode`): `0x540C..0x5418` → **`0x5500..0x550C`**, `mode[2]` refresh rate `0x5508` → **`0x550C`** (`21772`, `sub_883B1300`/`sub_883ADB28`).
    7. `hooks/device.cpp:411` (`InitializeTitleDevice`): `16688` → **`16928`** (`0x4220`, `sub_883B1850`).
    8. `hooks/device.cpp:165` (`kDeviceOffsetsMinusOne[2]`): `15152` (clobbered `PresentFenceTag`!) → **`15148`** (`0x3B2C`, `sub_883B1BC8`).
    9. `hooks/device.cpp:175` (`kDeviceOffsetTitleMinusOne`): `21912` (промах на 1688 B!) → **`23600`** (`0x5C30`, `sub_883B1958`).
    10. `hooks/device.cpp:1340-1345` (`StoreGamma`): `0x56E4`/`0x56E8` → **`0x5E6C`/`0x5E70`** (`24172`/`24176`, `sub_88399950`).
    11. `hooks/device.cpp:878-881` (`BeginCommandBuffer`): `0x3A38/2C/28` → **`0x3B24/18/14`** (`15140/15128/15124`).
    12. `hooks/draw.cpp:69` (`kFullViewport`): `0x8813EF88` (scissor `RECT`!) → **`0x8813EF70`** (`D3DVIEWPORT9`, `sub_883AEDF8`).
  - **Оптимизации и фиксы сборки Switch:**
    - `tdu2_renut_hooks.cpp`: один `atomic<uintptr_t>` load + `[[likely]]`, `KeepNV` и fallback вынесены в `noinline cold` (плюс заглушка `Tdu2ProbeShader` для `!_WIN32`).
    - `app/CMakeLists.txt`: `renut_register.cpp` (76 207 регистраций) на Switch собирается с `-O0` + `SKIP_PRECOMPILE_HEADERS ON` (сборка секунды вместо 30+ минут).
    - `render/draw.cpp`: `extern "C" unsigned char rex_card_groups[0x4000]` вынесен в глобальный scope (фикс линковки GCC 15 на Switch).
    - Проверен PC smoke-тест (`renut_038.log`): 0 ошибок/падений, `1024/1024` чистых `delta layout guard`, `5.53 ms` GPU.
  - **Шейдеры Switch (`deko3d`):** собраны все `533/533` игровых шейдера (`deko3d_glsl.bin` 898 КБ + `spirv_cache.zst` 720 КБ) и `58/58` хост-шейдеров (`*.deko3d.h`).
  - **Баг #13 + 13 новых горячих D3D9LTCG-хуков (итого 280) и дефолты Switch:**
    - `sub_88399950` (`SetGammaRamp`): LTCG выкинул `flags` (`r3=dev, r4=ramp`) — исправлено; подключены `SetPWLGamma` (`0x88399A38`), `CBlocker_Check` (`0x88390008`), `IsFencePending` (`0x883AB6F8`), `BlockUntilIdle` (`0x883AB590`), `SetVertexDeclaration` (`0x8839C590`, без хука на `SetFVF`), `SetViewport` (`0x883988B0`, `0x883960E0`), `SetScissorRect` (`0x88398790`), `SetPredication` (`0x883AEC88`), `EndVertices` (`0x883A7B80`), `DrawVerticesUP` (`0x883A7B90`), `LockResource` (`0x88393FF0`), `UnlockResource` (`0x88394328`).
    - Дефолты Switch (`katamari_switch_defaults.toml`, `katamari_switch.toml`, `renut_app.h`): `msaa_level = 1`, `720p`, `banjo_renut_smaa = false`, `frame_cap = "30"`, `banjo_xma_frame_cache = true`, `input_joycon_sideways = false`, `banjo_forwarder_program_id = "0100494708040000"`, конфиг `tdu2.toml`, официальная иконка `tools/switch/icon/tdu2_icon.jpg` (`256×256` из `nxeart`).
  - **Полный `post_codegen.py` на всех 246 файлах `app/generated/tdu2_dll/` и Switch `renut.nro`:**
    - В `tools/direct_calls.py`, `tools/leaf_dead_stores.py` и `tools/localize_native.py` добавлена поддержка адресов DLL-модулей `0x88..0x8F` (280/280 хуков сохранены).
    - Прогнан полный `post_codegen.py` (20 мин): `178 595` прямых вызовов, `62 557` NEON-свапов + `20 439` shuffle, `796` relaxed CAS, `13 391` снятых проверок `flush_mode_flow`, `37 651` локальных `r1`, `2 563` leaf-функций (`20 564` регистров в локалы), `23 581` float-load / `8 948` single-ops, `7 287` кросс-TU инлайнов (`4 112` leaf-функций), `1 197` NEON `vsel`, `1 828` dot-products, `178 863` стековых записей без store cards.
    - Проверка на ПК (`renut_040.log`): **0 расхождений** по всем `Rex*Mismatch`, `30.00 fps`, `render thread` снизился с `9.17 мс` до `6.92 мс`.
    - Собрана оптимизированная Switch **`app/out/switch/renut.nro`**: **`91 033 892 B` (`86.8 МБ`)** — сжалась на **7.0 МБ (-7.4%)** против базовой `93.8 МБ`, 0 ошибок GCC 15 ARM64.
  - **Фикс каскадного атласа теней (`gShadowTexSamplerPackedSlices`) и `CMakeLists.txt` для DLL:**
    - В `render/{textures.h,textures.cpp,draw.cpp}` добавлен GPU-алиас вертикального атласа `PackedResolveAtlasSource` / `CopyPackedResolveAtlas`: `A5B37DF0` (`768×3072` `32_FLOAT`) копирует грязные `768×768` слайсы из 4 каскадных resolve-таргетов (`ACD00F6C`, `ACDB65EC`, `ACDB675C`, `ACDB68CC`), восстанавливая тени на траве и прозрачных объектах.
    - В `app/CMakeLists.txt` цель `renut_TestDrive2_DLL` добавлена в `_banjo_opt_targets` (Switch LTO+PGO, с `-O0 -fno-lto` на `renut_register.cpp`), `_banjo_inline_options`, `BANJO_SWITCH_GAME_LINES` и PC `/DEBUG:FULL` (`renut_TestDrive2_DLL.pdb`, 109.5 МБ).

  - **Register-diet (`non_volatile_as_local` + `elide_lr_stores` + `non_argument_as_local`) + `hot_layout.py` + 543 шейдера (`renut_046.log`):**
    - Убран лишний диапазон `0x88F11570..0x88F1163C` из `app/tdu2_dll_config.toml` (`sub_88F11540` теперь компилируется чисто без ручных правок).
    - Проведён полный статический аудит всех 75 863 функций `TestDrive2_DLL.xex`:
      - `non_argument_audit.py`: **124 функции (0.16%)** в `non_argument_as_local_keep`; проверка `--with-option`: `64 555` функций на локальных регистрах, **0 `HANDOVER` / 0 `BAD`**.
      - `read_before_write.py`: выделены кросс-вызовные регистры Havok/Eden **`non_volatile_as_local_keep = ["v78-v93"]`** и ровно **51 реальный SEH-функлет / `setjmp`** (`share_registers = true`).
    - Из PDB-профиля (`renut_TestDrive2_DLL.pdb`, `perfil_pc.csv`, 6 866 сэмплов игры) составлен топ-300 горячих функций (топ-50 = **50.5%** всего CPU-времени игры) и записан в `app/config/hot_functions.txt`.
    - Прогнан полный `post_codegen.py` + `hot_layout.py` (**300/300** функций отмечены `[[gnu::hot]]` → `.text.hot` в ELF).
    - Проверка на ПК (`smoke_renut21`, `renut_046.log`, 543 шейдера): **0 расхождений** по `3 868 375` проверкам, **0 крашей**, **0 `[flash]`** на каскадном атласе теней (`copied 4 of 4 slices`), `render thread` упал до **`4.73–4.81 мс`**, игровой поток ~`3.3 мс`, визуально безупречно (титул, бассейн/NPC, вилла).
    - Собрана максимально оптимизированная Switch **`app/out/switch/renut.nro`**: **`84 284 235 B` (`80.38 МБ`)** — сжалась на **13.4 МБ (-14.3%)** относительно базовой `93.8 МБ`! Все **543/543** `deko3d` шейдера упакованы в `deko3d_glsl.bin` (`929 КБ`), официальная иконка `tdu2_icon.jpg` встроена, 0 ошибок GCC 15 ARM64.

    - **40-минутная живая игровая сессия (`renut_047.log`) + сборка на 799 шейдеров (`renut_048.log`):**
      - 40 мин 41 с реального геймплея (гараж, авто, дороги Ибицы, сохранение): **0 крашей, 0 ошибок, `96 854 770` самопроверок — 0 расхождений**, стабильные `30.00 fps`.
      - Дозахвачено **+256 новых шейдеров** → всего **799/799** (`303 VS + 496 PS`, `0 failed` на `uam`/`deko3d`, упакованы в `deko3d_glsl.bin` `1.35 МБ`).
      - Подтверждено на сохранении в живой езде (`smoke_minimap1`, `renut_048.log`, `shot_74s.png`): артефакт закрашивания миникарты (из-за отсутствовавшего в первом прогоне шейдера) полностью ушёл, миникарта при повороте на ~100° кристально чистая, `0` dropped draws, `0 [flash]`.
      - Итоговая Switch **`app/out/switch/renut.nro`**: **`85 095 243 B` (`81.15 МБ`)** (register-diet + полный `post_codegen.py` + `300/300` `.text.hot` + каскадные тени + `799` шейдеров `deko3d` + иконка `tdu2_icon.jpg`).

## 6. Следующие шаги

1. **Тест на реальном Nintendo Switch (Atmosphere + title takeover):** скопировать `app/out/switch/renut.nro` в `sdmc:/switch/tdu2-nx/tdu2-nx.nro`, а `app/assets/` в `sdmc:/switch/tdu2-nx/game_root/`; проверить FPS, графику, звук и снять профиль `switch_perf` + `BANJO_PGO=generate` в реальной езде по Ибице.
2. **Финальная релизная сборка Switch (максимум FPS):** собрать NRO с **`BANJO_PGO=use` + `BANJO_SWITCH_LTO=ON`** (цель `renut_TestDrive2_DLL` уже подключена в `app/CMakeLists.txt`), при необходимости локализовать топ горячих `sub_88xxxxxx` из консольного профиля через `tools/localize_native.py --gen app/generated/tdu2_dll`, дозахватить редкие шейдеры (Оаху/дождь/ночь) и откалибровать динамическое разрешение / 60 fps-профиль.
