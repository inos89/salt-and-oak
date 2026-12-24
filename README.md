# Соль и Дуб (Salt & Oak)

First-person survival game на Unreal Engine 5.9 (C++, модуль `FPSGame`). Действие происходит на трёхдечном галеоне «Святой Мартин»: тактильные diegetic-системы в духе KCD — без HUD-метрик, через руки, предметы и окружение.

## Что уже есть в проекте

- **Галеон v2** (`AssetsGenerated/Ship/Baku_v2/galleon_v2.glb`, ~1180 мешей): 3 палубы (weather `Z=0`, gun `-265`, hold `-535`), квартердек/бак `+250`, ют `+495`; длина 58 м, ширина 14.6 м. Сгенерирован процедурно (`Tools/baku_galleon_v2.js`, Baku/Blender), импортирован в `/Game/Ship/BakuMeshes/galleon_v2/StaticMeshes` с complex-as-simple коллизией.
- **Уровень `/Game/Maps/DeckTestLevel`** собирается скриптом `Content/Python/build_deck_test_scene.py`: корабль под `ShipRoot_Test`, палубы, ступени, двери, краны, люки, трюмный трюм-прототип затопления (`HoldFloodSystem`, `BreachRepairPoint`, `HandPump`), штормовой финал (`StormDirector`, `ShipBracePoint`), лазарет с Генриком (`NavigatorHenrik`, `LazaretDoor`), интерактивная пушка (`CannonActor`), спасательные станции (`WaterBarrel`, `BedRoll`), верёвочный трап (`BoardingLadder`), океан Water-плагина (`WaterZone` + `WaterBodyOcean` на `Z=-570`), реальный Landscape-шельф с островом впереди по курсу.
- **Физика и вода:** `ASwimZone` + `AFPSCharacter` (hysteresis входа/выхода из воды, поплавок/иммерсия, подводный пост-процесс, авто-тест `-SwimTest` с `AUTOSWIMTEST SUMMARY` в логе), substepping в `Config/DefaultEngine.ini`, `Move->bImpartBaseVelocityZ/AngularVelocity = false` (игрока не подбрасывает на качке).
- **Качка корабля:** `UGalleonMotionComponent` (TG_PrePhysics, две гармоники крена/тангажа + heave, масштаб от `StormIntensity`), `AShipRoot` делегирует всё движение компоненту.
- **Кухня/камбуз:** `UKitchenPrepComponent`, `AGalleyPrepTable` (резка на качающейся палубе, `TestKitchenPrep`).
- **CC0-ассеты:** 6 наборов 2K PBR-текстур (Poly Haven + AmbientCG: дуб-палуба, тёмное дерево, ржавое железо, парусина, песок, камень) и 15 prop-моделей Poly Haven в `.glb` (бочки, ящики, фонари, камни, кухонная утварь, сундук). Загрузчик — `Tools/fetch_cc0_assets.py`, импорт — `Content/Python/import_cc0_assets.py`, манифест — `AssetsGenerated/cc0_manifest.json`.

## Структура репозитория

| Путь | Назначение |
|------|------------|
| `Source/FPSGame/` | C++ исходники модуля `FPSGame` |
| `Config/` | `DefaultEngine.ini`, `DefaultInput.ini`, `DefaultGame.ini` |
| `Content/` | UE-ассеты: карты, материалы, меши, текстуры, `Content/Python/` скрипты сборки/импорта |
| `AssetsGenerated/` | Исходные ассеты: GLB/BLEND/FBX корабля, 2K-текстуры, prop-GLB, манифесты |
| `Tools/` | Генераторы (Baku/Blender, heightmap, PBR, загрузчик CC0), утилиты |
| `Docs/` | GDD и дизайн-документы (RU): шторм, медицина, крафт, парусное дело, остров и т.д. |
| `START_NEW_SESSION.md`, `HANDOFF.md`, `TASK_AI_GALLEY.txt` | Рабочие handoff-заметки для продолжения сессии |
| `README_RU.md` | Ранний README MVP (частично устарел) |

`Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `__pycache__/` в репозиторий не входят (см. `.gitignore`).

## Сборка и запуск (Windows, UE 5.9)

Требуется установленный Unreal Engine 5.9 с поддержкой C++ (Visual Studio 2022 Build Tools, Windows SDK) и включёнными плагинами Water/Enhanced Input (уже в `FPSGame.uproject`).

```powershell
# 1. Сборка редакторного модуля
& "C:\Users\inos8\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" FPSGameEditor Win64 Development -Project="D:\gamm\FPSGame.uproject" -WaitMutex

# 2. Пересборка уровня DeckTestLevel (offscreen-редактор, скрипт сам завершает редактор)
& "C:\Users\inos8\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" D:\gamm\FPSGame.uproject -ExecutePythonScript=D:/gamm/Content/Python/build_deck_test_scene.py -RenderOffScreen -unattended -nosplash -nopause

# 3. Запуск игры
& "C:\Users\inos8\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" D:\gamm\FPSGame.uproject -game -windowed -ResX=1600 -ResY=900

# 4. Авто-тест воды и плавания (результаты в Saved/Logs/FPSGame.log: SWIMZONE, Swim state:, AUTOSWIMTEST SUMMARY)
& "C:\Users\inos8\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" D:\gamm\FPSGame.uproject -game -SwimTest
```

Скрипты содержат абсолютные пути `D:/gamm` и путь к UE 5.9 данного ПК — на другой машине их нужно поправить.

### Импорт CC0-ассетов (если нужно пересобрать с нуля)

```powershell
python Tools/fetch_cc0_assets.py                 # скачать 2K-текстуры и prop-GLB (нужны Pillow, numpy)
& "...\UnrealEditor.exe" D:\gamm\FPSGame.uproject -ExecutePythonScript=D:/gamm/Content/Python/import_cc0_assets.py -RenderOffScreen -unattended -nosplash -nopause
```

## Управление

WASD — движение, мышь — обзор, Space — прыжок/всплытие, Shift — бег, E — взаимодействие, R — перезарядка, ЛКМ — огонь/удар, Brace — упор при качке (см. `Config/DefaultInput.ini`).

## Документация

- `START_NEW_SESSION.md` — подробный лог последних изменений, координаты, известные проблемы и следующие шаги.
- `HANDOFF.md` — краткий handoff по последней сессии.
- `Docs/SaltAndOak_GDD_RU.md`, `Docs/Pitch_RU.md`, `Docs/Balance_VerticalSlice_RU.md` и др. — дизайн игры.
- `Docs/GeminiTasks/` — задания на ревью/доработку для Gemini.

## Сторонние ассеты

Модели и текстуры Poly Haven и AmbientCG распространяются по **CC0 1.0 Universal**; ссылки на конкретные ассеты и карты — в `AssetsGenerated/cc0_manifest.json`, `AssetsGenerated/Ship/Textures/README_CC0.md` и `AssetsGenerated/Props/README_CC0.md`.
