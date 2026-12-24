# Handoff — 24.12.2026 (канон: `D:\gamm`)

## АКТУАЛЬНО (24.12.2026, вечер) — читать первым

Подробности — в блоке «АКТУАЛЬНОЕ СОСТОЯНИЕ НА 24.12.2026 (вечер)» в `START_NEW_SESSION.md`.

- **GitHub:** публичный репозиторий https://github.com/inos89/salt-and-oak (ветка `main`, аккаунт `inos89`). **Git Bash установлен:** полный Git for Windows (PortableGit 2.56.1) в `C:\Users\inos8\AppData\Local\Programs\Git` (`bin\bash.exe`, `git-bash.exe`), `Git\cmd` и `Git\bin` добавлены в пользовательский PATH. Дополнительно: `D:\Tools\MinGit\cmd\git.exe`, `D:\Tools\gh_2.108.0\bin\gh.exe` (если `gh` не в PATH — `$env:PATH = "D:\Tools\gh_2.108.0\bin;" + $env:PATH`). Обновление: `git add -A`, `git commit -m "..."`, `git push`.
- **C++ собран чисто** (`FPSGameEditor Win64 Development`, `BUILD_EXIT=0`, 29 actions) — в сборке `UGalleonMotionComponent`, `AShipRoot`, `ASwimZone`, `AFPSCharacter`.
- **Плавание проверено:** `-game -windowed -ResX=960 -ResY=540 -SwimTest -log` → `AUTOSWIMTEST SUMMARY t=15.0 inWater=1 mode=4 swimming=1 waterFrames=996 swimFrames=996 rel=[-141..111] avgRel=-15 immersion=[0.00..1.00] air=95`; весь прогон `mode=4`, один вход в воду, без ошибок. Выход из воды ещё не проверялся.
- **GLB v2 run3** переимпортирован + complex-as-simple (`imported_object_paths=1182`, `meshes to fix: 1182`); probe после run3 ещё не перепрогонялся.
- **CC0-ассеты:** скачаны 6 наборов 2K PBR-текстур (`AssetsGenerated/Ship/Textures/T_CC0_*_{BC,N,ORM}.png`) и 15 из 16 prop-GLB (`AssetsGenerated/Props/*.glb`; не хватает `rock_face_01` — повторить `python Tools/fetch_cc0_assets.py --only props`), манифест `AssetsGenerated/cc0_manifest.json`.
- **Импорт CC0 в UE написан, но не запускался:** `Content/Python/import_cc0_assets.py` (текстуры → `/Game/Ship/Textures`, GLB → `/Game/Ship/Props`, complex-as-simple, сводка `%TEMP%\opencode\cc0_import_summary.json`).
- **Следующие шаги:** докачать `rock_face_01` → запустить `import_cc0_assets.py` offscreen → подключить CC0-материалы и пропы в `Content/Python/build_deck_test_scene.py` → пересобрать сцену offscreen → прогнать `probe_routes2.py` → визуальная проверка в `-game` → обновить доки и запушить.
- Кириллицу в доки писать только UTF-8 (edit/write tool или UTF-8 файл-скрипт + `python -X utf8`); PowerShell here-string в `python -` портит её в `?`.

## Статус 24.12 (вечер) — ИСТОРИЯ (до сборки; см. «АКТУАЛЬНО» выше)
- `KitchenPrepComponent`: `SlipThresholdDeg=1.5f`, `SlipAccelPerDeg=28.f`, `BraceDamping=0.85f`.
- `GalleyPrepTable`: без собственного `UKitchenPrepComponent` — состояние живёт на `AFPSCharacter`.
- `AFPSCharacter::TestKitchenPrep()` (Exec): 3 сценария, в лог пишется `KITCHEN_TEST_SCENARIO_1/2/3: PASS/FAIL`.
- `build_deck_test_scene.py`: `GalleyPrepTable_Test` в (1660, 330, 250).
- Не сделано (нет bash): сборка, пересборка сцены (если класса ещё нет в бинаре), прогон `-game` и `TestKitchenPrep`. GLB/реимпорт не требуются.

## Главное
- **Проект теперь `D:\gamm`** (`D:\gamm\FPSGame.uproject`). Старый `C:\Dev\FPS_Unreal` — архив, команды под него больше не актуальны.
- В `D:\gamm` перенесена мини-игра камбуза (`UKitchenPrepComponent`): её не было в этой копии.
- **Ничего не собрано и не проверено:** в среде нет Git Bash, команды не запускаются.

## Новые правки в коде (D:\gamm)
- `Source/FPSGame/KitchenPrepComponent.h/.cpp` — компонент резки на доске.
- `Source/FPSGame/FPSCharacter.h/.cpp`:
  - `KitchenPrep` (CreateDefaultSubobject), `CachedShipRoot`, `BraceAction`, `CutStrokeImpulse`.
  - `StartBracePrep()`, `StopBracePrep()`, `TriggerCutStroke()`.
  - В `Tick` (после `UpdateWaterState`): пока мини-игра активна, крен берётся из `AShipRoot` и идёт в `SetShipTiltDeg(heels, longitudinal)`.
    У `AShipRoot` оси инвертированы относительно имён: rotator Pitch = боковая качка (heel), rotator Roll = продольная (см. `ShipRoot.h`). Учтено в коде.
  - При активной мини-игре ЛКМ (`Fire`) вызывает `ApplyCutStroke`, а не выстрел.
- `Config/DefaultInput.ini` — действие `Brace` = правая кнопка мыши.
- Из старой копии НЕ перенесено: `SwimTest` в `D:\gamm` по-прежнему кидает в (0, 1500). В `D:\gamm` уже есть свой авто-тест плавания (`-SwimTest`, лог `AUTOSWIMTEST`), его не трогал.

## Ограничения и риски
- **Снос при обычной качке не сработает.** `AShipRoot` даёт до ~6° (при `StormIntensity=2`), а `SlipThresholdDeg=10`. Для проверки сноса и удержания левой рукой: поднять `StormIntensity` выше ~2.5 или временно занизить порог.
- `StartPrep()` пока никто не вызывает — нужна привязка к столу камбуза (`IInteractable`/`UInteractionComponent`) или ручной вызов из консоли/Blueprint.
- В `D:\gamm\Saved\Logs\FPSGame.log` нет данных о новой сборке; после сборки проверить, что `KitchenPrepComponent` вошёл в билд.

## Команды (PowerShell, из `D:\gamm`)
1. Закрыть `UnrealEditor.exe` процессов FPSGame.
2. Сборка:
   `& "C:\Users\inos8\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" FPSGameEditor Win64 Development -Project="D:\gamm\FPSGame.uproject" -WaitMutex -NoHotReload`
3. Сцена (если нужна пересборка):
   `& "C:\Users\inos8\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" D:\gamm\FPSGame.uproject -ExecutePythonScript=D:/gamm/Content/Python/build_deck_test_scene.py -RenderOffScreen -unattended -nosplash -nopause`
4. Тест `-game` на `DeckTestLevel`: проверить камбуз (снос при поднятом шторме, ПКМ гасит снос, ЛКМ режет).

## Дальше
- Проверить сборку и поведение мини-игры.
- Привязать `StartPrep` к столу камбуза.
- Обновить `D:\gamm\START_NEW_SESSION.md` после прогонов.
