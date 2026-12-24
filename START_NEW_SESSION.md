# START NEW SESSION — «Соль и Дуб» (Salt & Oak)

## GitHub (24.12.2026)

- Публичный репозиторий: https://github.com/inos89/salt-and-oak (ветка `main`), аккаунт `inos89`.
- Залито 24.12.2026: ~3000 файлов, ~638 МБ (`Source`, `Config`, `Content`, `AssetsGenerated`, `Tools`, `Docs`, `README.md`, handoff-доки). `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `__pycache__/` исключены через `.gitignore`; секретов/ключей в репозитории нет.
- На этой машине установлены: **полный Git for Windows с Git Bash** (PortableGit 2.56.1) в `C:\Users\inos8\AppData\Local\Programs\Git` — `bin\bash.exe`, `git-bash.exe`, `cmd\git.exe`; папки `Git\cmd` и `Git\bin` добавлены в пользовательский PATH (новые терминалы видят `bash`, `git`, `git-bash`; проверено `bash -lc 'git --version'`). Дополнительно есть `D:\Tools\MinGit` (2.56.1, без bash) и GitHub CLI `D:\Tools\gh_2.108.0\bin\gh.exe` (2.108.0); выполнен `gh auth login` под `inos89`; credential helper прописан в `~/.gitconfig` (`gh auth git-credential`).
- Обновление репозитория: `$env:PATH = "D:\Tools\gh_2.108.0\bin;D:\Tools\MinGit\cmd;" + $env:PATH`, затем `git add -A`, `git commit -m "..."`, `git push`.
- Как Gemini работать с игрой: дать ссылку на публичный репозиторий (чтение) или подключить GitHub-репозиторий в Gemini (Apps/Extensions → GitHub) / добавить collaborator или fine-grained PAT для записи. Файлы для постановки задач: `Docs/GeminiTasks/` (`README.md`, `TASK_01_water_swim_review.md`).
- Коммиты: `b5a75b5` initial commit, `d04af8c` docs (GitHub section).

## АКТУАЛЬНОЕ СОСТОЯНИЕ НА 24.12.2026 (вечер) — читай первым

**Кратко:** C++ собран чисто, плавание проверено в `-game` (`-SwimTest`), GLB v2 переимпортирован (run3, 1182 меша) с фиксом коллизий. CC0-ассеты (6 наборов 2K-текстур + 15 из 16 prop-GLB) скачаны и лежат в `AssetsGenerated/`. Скрипт импорта `Content/Python/import_cc0_assets.py` написан, но **ещё не запускался**; `build_deck_test_scene.py` под CC0-материалы/пропы **ещё не правился**; сцена после run3 **не пересобиралась**; probe после run3 **не перепрогонялся**. Всё, что ниже этого блока (записи 23.12–24.12) — история; актуальны только те пункты, что не противоречат этому блоку.

### Сделано и проверено
1. **C++ редактор собран чисто:** `BUILD_EXIT=0`, 29 actions, только старое предупреждение плагина Fab. В сборку вошли правки `UGalleonMotionComponent`, `AShipRoot`, `ASwimZone`, `AFPSCharacter` (вода/плавание, `-SwimTest`).
   Команда: `& 'C:\Users\inos8\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat' FPSGameEditor Win64 Development "-Project=D:\gamm\FPSGame.uproject" -WaitMutex`
2. **Swim-тест пройден** (`UnrealEditor.exe D:\gamm\FPSGame.uproject -game -windowed -ResX=960 -ResY=540 -SwimTest -log`, ~38 с):
   - `SWIMZONE: water body already has waves 508 cm max`; `SWIMZONE SwimZone_0: gameplay column 400000x400000 cm, depth 4000, water body=WaterBodyOcean_0, volume=ok`; `Player water zones discovered: 1`;
   - `SwimTest: dropped above open water SwimZone_0 at (0, 1500), surface Z=-582`; один `Player entered water zone SwimZone_0`;
   - `AUTOSWIMTEST SUMMARY t=15.0 inWater=1 mode=4 swimming=1 waterFrames=996 swimFrames=996 rel=[-141..111] avgRel=-15 immersion=[0.00..1.00] air=95`;
   - весь 15-секундный прогон `Swim state: mode=4` (MOVE_Swimming), без `Water volume was lost` и фатальных ошибок.
   - **Не проверено:** выход из воды (на берег/трап) в этом прогоне.
3. **GLB v2 (run3) переимпортирован + фикс коллизий:** offscreen-редактор вышел с кодом 0; в `D:\gamm\Saved\Logs\FPSGame.log` — `imported_object_paths=1182`, `meshes to fix: 1182` (лог обрезан до финальной строки `collision fix done` — при сомнениях перепроверить лог). В run3 вошли фиксы маршрутов из генератора (фок-ванты/парус, полоса камбуза, двери); **probe после run3 ещё не перепрогонялся**.
4. **CC0-ассеты скачаны** (`Tools/fetch_cc0_assets.py`, `FETCH_EXIT=0`, манифест `AssetsGenerated/cc0_manifest.json`):
   - 6 наборов 2K PBR-текстур (18 PNG, 2048×2048 RGB, проверено) в `AssetsGenerated/Ship/Textures/T_CC0_*_{BC,N,ORM}.png` + `README_CC0.md`; контакт-лист `C:\Users\inos8\AppData\Local\Temp\opencode\cc0_bc_sheet.png`;
     - `T_CC0_DeckPlanks` — Poly Haven `weathered_brown_planks`
     - `T_CC0_DarkWood` — Poly Haven `medieval_wood`
     - `T_CC0_IronRust` — AmbientCG `Metal064`
     - `T_CC0_Canvas` — AmbientCG `Fabric030`
     - `T_CC0_Sand` — AmbientCG `Ground054`
     - `T_CC0_Stone` — AmbientCG `Rock058`
     - Каналы: `_BC` sRGB; `_N` DirectX normal (flip_green=False); `_ORM` = R AO, G Roughness, B Metal. Лицензия всех — CC0 1.0 Universal.
   - 15 из 16 prop-GLB в `AssetsGenerated/Props/` (2–13 МБ; `wooden_barrels_01.glb` 22 МБ — мульти-материал/мульти-меш; `treasure_chest` 5 мешей; `wooden_bucket_01` 2 меша; `wine_barrel_01` 4 меша) + `README_CC0.md`. **Не скачан:** `rock_face_01` (сетевой сбой DNS/10054 при `rock_face_01_arm_2k.jpg`) → повторить `python Tools/fetch_cc0_assets.py --only props` (кэш в `%TEMP%\opencode\cc0_cache`), сверить `props=16` в манифесте.
   - Полный список пропов (16): `wooden_barrels_01`, `wine_barrel_01`, `wooden_crate_01`, `wooden_crate_02`, `CheeseBox_01`, `wooden_lantern_01`, `brass_diya_lantern`, `rock_07`, `rock_09`, `rock_face_01`, `brass_pan_01`, `brass_pot_01`, `wooden_spoon`, `wooden_bucket_01`, `ceramic_pot`, `treasure_chest`.
   - Poly Haven отдаёт glTF+внешние файлы (не .glb) — `pack_gltf_to_glb` в `Tools/fetch_cc0_assets.py` упаковывает .bin/текстуры в самодостаточный `.glb`.
5. **Написан импорт CC0 в UE (ещё не запускался):** `Content/Python/import_cc0_assets.py`
   - текстуры `T_CC0_*.png` → `/Game/Ship/Textures` (BC sRGB Default, N `TC_NORMALMAP` flip_green=False, ORM `TC_MASKS`);
   - все `AssetsGenerated/Props/*.glb` → `/Game/Ship/Props` через `AssetImportTask`/Interchange (ассеты лягут в подпапки от имени сцены GLB: `/Game/Ship/Props/<id>/StaticMeshes`, `/Materials`, `/Textures` — проверить по summary);
   - всем StaticMesh под `/Game/Ship/Props` ставит complex-as-simple и убирает hull-коллизии;
   - пишет сводку `%TEMP%\opencode\cc0_import_summary.json` (пути мешей, bounds, слоты материалов, списки ассетов по типам).
   - Запуск: `UnrealEditor.exe D:\gamm\FPSGame.uproject -ExecutePythonScript=D:/gamm/Content/Python/import_cc0_assets.py -RenderOffScreen -unattended -nosplash -nopause` (скрипт сам вызывает `quit_editor`); в логе искать `[CC0Import]`.
   - Статус на момент записи: в `Content/Ship/Textures` CC0-текстур ещё нет, папки `Content/Ship/Props` ещё нет, `cc0_import_summary.json` ещё нет.

### В работе / следующие шаги (CC0)
1. Докачать `rock_face_01` (`python Tools/fetch_cc0_assets.py --only props`), проверить `props=16` в манифесте.
2. Запустить `import_cc0_assets.py` offscreen, разобрать `Saved/Logs/FPSGame.log` (`[CC0Import]`) и `%TEMP%\opencode\cc0_import_summary.json` (имена мешей, bounds, слоты; понять, сделал ли Interchange текстурированные материалы или их надо переопределять CC0-материалами в сцене).
3. Поправить `Content/Python/build_deck_test_scene.py`:
   - CC0-материалы через `make_textured_material` (L23–76): `M_DeckPlanksCC0` (`T_CC0_DeckPlanks`), `M_DarkWoodCC0` (`T_CC0_DarkWood` — корпус/тёмное дерево, `wood_dark`/WoodDark), `M_IronRustCC0` (`T_CC0_IronRust` — `IronDark`), `M_CanvasCC0` (`T_CC0_Canvas` → `baku_mats["canvas"]`/SailCanvas), `M_StoneCC0` (`T_CC0_Stone` → BallastStone/Brick fallback); `M_Seabed` (L133–176) пересобрать как смесь `T_CC0_Sand` + `T_CC0_Stone` по noise (fallback — старая процедурная схема);
   - заспавнить CC0-пропы (цеплять к `ship_root`), места вне полос probe: бочки/ящики в закутке лазарета `(25,390)` / погодная палуба порт-корма около `(-800,480)`; CC0-бочки на баке в твиндеке правого борта ~`(2350,-150,0)`/`(2600,-200,0)`; фонари в лазарете/у стола; утварь камбуза на разделочном столе `(1660,-330, z≈90)` и у очага `(1850,-30)`, но не на полосе y=+131 (x 1560..2150); камни острова — центр `(36000,0)`, радиус 11000, Z из `Content/Python/Data/seabed_heightmap.f64` (1009×1009, квад 400 см, row-major `Y*Res+X`);
   - сохранить прежние решения: структура `slot_mat_map`/`baku_mats` (L277–290, L549–564), 15 дефолтных материалов Interchange, `GlassWarm`/`LanternGlow` по умолчанию, `ImpartBase` только X/Y, substepping в `DefaultEngine.ini`, `UGalleonMotionComponent`.
4. Пересобрать сцену offscreen (`build_deck_test_scene.py`, ждать `[DeckTest] Baku ship meshes spawned: ...` и `DECK_TEST_OK actors=...`), проверить отсутствие предупреждений сборки материалов и число проп-актёров.
5. Прогнать `C:\Users\inos8\AppData\Local\Temp\opencode\probe_routes2.py` offscreen (результат писать в temp-файл) — подтвердить фиксы run3 (фок-ванты/парус, полоса камбуза, двери) и что новые пропы не блокируют полосы; при необходимости подвинуть пропы/полосы.
6. Обновить `START_NEW_SESSION.md` + `HANDOFF.md`, закоммитить и запушить в GitHub (`git add -A`, `git commit`, `git push`).
7. Визуальная проверка в `-game`: палубы с CC0-текстурами, пропы, вода/остров, нырок/выход из воды, трап, шторм-финал (Founder ~40 с).

### Незакрытые посторонние запросы (уточнить у пользователя)
- `npm install -g freebuff` и «Add the OpenRouter API …» (OpenRouter docs, `OPENROUTER_API_KEY`, `@openrouter/sdk`) — к этому C++/UE-проекту не относятся, не сделаны; похоже на случайно вставленный текст. Спросить, нужно ли.

### Грабли записи доков
- `START_NEW_SESSION.md`/`HANDOFF.md` — только UTF-8. Не вставлять кириллицу в Python через PowerShell here-string (`@'...'@ | python -`): консольная кодировка портит её в `?` (так был испорчен первый вариант GitHub-секции). Писать через edit/write tool или запускать UTF-8 файл-скрипт с `python -X utf8`.

Дата состояния: 24.12.2026. **Прочитай этот файл первым.** Сводка и команды — в `HANDOFF.md`.

**Статус 24.12 (вечер, НЕ СОБРАНО/НЕ ЗАПУЩЕНО — в среде нет bash):**
- `KitchenPrepComponent.h`: дефолты `SlipThresholdDeg=1.5f`, `SlipAccelPerDeg=28.f`, `BraceDamping=0.85f` (EditAnywhere, с комментариями).
- `GalleyPrepTable`: убран дублирующий `UKitchenPrepComponent` (единственное состояние — `KitchenPrep` на `AFPSCharacter`); таблица ищет компонент у себя, затем у Interactor.
- `AFPSCharacter::TestKitchenPrep()` (UFUNCTION(Exec)): гоняет transient `UKitchenPrepComponent` на 120 Гц по 3 сценариям и пишет в лог `KITCHEN_TEST_SCENARIO_1/2/3: PASS/FAIL` (штиль 6 с с резкой; шторм 4° без ПКМ 9 с, резка 1 с → срыв и штраф; шторм 4° с ПКМ 6 с → Done, смещение < 12 см).
- `build_deck_test_scene.py`: спавн `GalleyPrepTable_Test` в (1660, 330, 250) с `required_cut_work=10`; лишних проходов по 1182 мешам нет.
- Сделано ранее в `D:\gamm`: крен из `AShipRoot` (Pitch→бок, Roll→прод), `CachedShipRoot` с `ShipSearchCooldown=1с`, тик KitchenPrep только в активном состоянии, ЛКМ→резка/глушение огня при Cutting/Slipping, `Brace`=ПКМ, лог `Swim state:` → Verbose.
- **НЕ СДЕЛАНО (нужен терминал/Git Bash):** закрыть UnrealEditor → `Build.bat FPSGameEditor Win64 Development -Project="D:\gamm\FPSGame.uproject" -WaitMutex -NoHotReload` (ожидать Succeeded); если класс GalleyPrepTable не найден — пересобрать сцену offscreen (`build_deck_test_scene.py`, ждать `DECK_TEST_OK`); `-game DeckTestLevel`: `TestKitchenPrep` в консоли, проверить E у стола, отсутствие `underwater post process material not found` и спама `Swim state:`. GLB/реимпорт не нужны (генератор не менялся).

**Новое (24.12, не собрано):** в `D:\gamm` перенесена из старой копии мини-игра камбуза: `Source/FPSGame/KitchenPrepComponent.h/.cpp`, привязка в `FPSCharacter.h/.cpp` (`KitchenPrep`, `CachedShipRoot`, `StartBracePrep/StopBracePrep/TriggerCutStroke`, синхронизация крена из `AShipRoot` с учётом инверсии Pitch/Roll, ЛКМ при активной мини-игре → резка), `Brace` = ПКМ в `Config/DefaultInput.ini`. Порог сноса `SlipThresholdDeg=10` выше обычной качки (до ~6°) — для теста поднять `StormIntensity` или занизить порог. `StartPrep` пока не вызывается.

## ПЕРЕНОС В D:\gamm + ПРАВКИ ПОД ПРЕПЯТСТВИЯ (23.12 ~23:00, В РАБОТЕ)

- **Канонический проект теперь `D:\gamm`** (`D:\gamm\FPSGame.uproject`): полная копия из `C:\Dev\FPS_Unreal` (Content, Binaries, AssetsGenerated, Source, Tools, Config, Docs, concept, START_NEW_SESSION.md); `Intermediate`, `Saved`, `DerivedDataCache` не копировались. `C:\Dev\FPS_Unreal` оставлен как есть.
- **Правки генератора `Tools/baku_galleon_v2.js` (GLB перегенерирован):**
  1) дверь камбуза `Bulkhead_ForecastleFront` + `doorSet(..., yC = -1.15)`: проём Blender y −1.70..−0.60 (мир +60..+170), створка 74° уходит в камбуз (x 14.6..15.51, Blender y −0.63..−0.92 = мир +63..+92); свободный центр прохода ≈ мир y +131 (окно центра 126..136 см);
  2) `SlavePen`: створка `[px+0.62, 0.56, HOLD_Z+0.98]` 82°, болт `[px+0.45, 0.56, HOLD_Z+1.1]` 82°; рейки разрезаны на `SlavePen_RailTop/Mid/Bot` (+Y) и `_B` (−Y) с разрывом |y|<0.70 (3 новых меша, всего 1182); кольца `SlavePen_Ring_0..3` → x −13.8+i*1.1, y ±3.05, z HOLD_Z+0.04, R=0.12 r=0.025;
  3) ванты фок-мачты: `shroudOffsets` для Fore `[2.2, 0.3]` (пятки x=18.2 и 16.3), main без изменений `[1.9, −1.9]`;
  4) фонари: Cabin/PoopCabin z+1.98 (цил. 0.24, cap +0.17, цепь +0.30 дл. 0.16), FoCastle z+1.98 (cap +2.15, цепь +2.28 дл. 0.14), GunDeck z+1.95 (cap +2.12, цепь +2.25 дл. 0.14), Hold z+1.95 (cap +2.12, цепь +2.25 дл. 0.14) — низ всех фонарей ≥ пол+1.83.
- **`Content/Python/build_deck_test_scene.py`:** `baku_mats` расширен (`wood_dark` M_WoodTarredGemini, `wood_light` M_WoodWeatheredGemini, `iron_rusty` M_IronRustyGemini, `canvas` M_CanvasGemini); спавн `ShipBaku_*` маппит каждый слот по имени материала слота (`HullTarredOak→hull, DeckOak→deckplanar, WoodDark→wood_dark, WoodLight→wood_light, IronDark→iron_rusty, BronzeBarrel→iron, SailCanvas→canvas, Rope→M_RopeHemp, Brick→burnt, BallastStone→M_Seabed, Straw→wood_light, DamageBlack→burnt, PortLidRed→burnt`; GlassWarm/LanternGlow остаются дефолтными); именной оверрайд — только если слот не сопоставлен. `CannonActor_Test` перенесён `(-1000,480,0)` → `(-1500,-520,0)`.
- **Реимпорт (22:32, ещё в C:):** `imported_object_paths=1182`, `collision fix done: ok=1182 bad=0`; затем всё синхронизировано в `D:\gamm`. В `D:\gamm` сцена пересобирается (`D:/gamm/Content/Python/build_deck_test_scene.py`), затем повторный реимпорт GLB с поднятым `HangingLantern_Hold` (скрипт `reimport_fix_v2.py`, SRC уже `D:/gamm/...`) и probe.
- **Probe:** `C:\Users\inos8\AppData\Local\Temp\opencode\probe_routes2.py` обновлён (аудит слотов, полосы |y|=190, двери, камбуз: полосы `door FoCastle y=131/128/134`, `galley lane port` 1560→2150 на y=131, обход мачты ±110, SlavePen gap y=0 и y=15).

## ТЕКУЩАЯ ЗАДАЧА: корабль v2 — больше и с проходами по палубам (23.12 ~21:57, В РАБОТЕ)

**Статус на 21:57 (кратко):** корабль v2 сгенерирован, импортирован (1179 мешей), коллизии починены (complex-as-simple), сцена пересобрана — в `-game` персонаж стоит на палубе. Идёт разбор маршрутов: найдены реальные препятствия (список ниже) — их чинить в генераторе/сцене; плюс не собраны правки C++ по воде/волнам и не пересобран текстовый маппинг материалов v2.

Запрос: «переделай корабль, этот слишком маленький и нет проходов по палубам». Старый Baku-корабль (40 м) оставлен в `/Game/Ship/BakuMeshes/galleon_baku` (не трогать), v1-скрипт `Tools/baku_galleon.js` тоже.

- **Генератор v2:** `Tools/baku_galleon_v2.js` (Blender/Baku, сессия `galleon`; запуск из `C:\Dev\FPS_Unreal`: `& "$env:LOCALAPPDATA\baku\bin\ba.cmd" --session galleon script Tools/baku_galleon_v2.js --root AssetsGenerated/Ship/Baku_v2`, ~3 мин; `ba.cmd` из PATH сам не находится, полный путь; сессия стартует по требованию). Выход: `AssetsGenerated/Ship/Baku_v2/Galleon_V2.blend`, `galleon_v2.glb`, `preview_sheet.png`/`preview_sheet2.png`.
- **v2 размеры:** L=58 м (HALF=29), BEAM=14.6 м. Blender: X stern(−)→bow(+), Y port(−)→starboard(+), Z up; Z=0 — ватерлиния. **UE мир = (x·100, −y·100, z·100 − 570)**; верх погодной палубы = Z 0 (как у старого модуля, якоря Z=0 для верхней палубы живы).
- **Палубы (Z в UE):** `Deck_Hold` −535 (x ±2860), `Deck_Gun` −265 (трап-проём x 125..370, y ±99), `Deck_Weather` 0 (проём x 485..730, y ±99), `Deck_Quarter` +250 (x −2860..−1330), `Deck_Poop` +495 (x −2860..−2200), `Deck_Forecastle` +250 (x 1460..2860, дымоход x 1815..1885 y −65..5). `Deck_Weather` тянется на всю длину (под верхними палубами).
- **Трапы (ступени ≤30 см, проступи 30 см, ширина 1.5–2.0 м):** главный `Stair_Upper` погодная x730 → орудийная x490 (ширина 1.98, y ±99, обшит `ShaftWall_Upper_*`/`Coaming_Main_*`/`Rail_Main_*`, вход с носа x>742); `Stair_Lower` орудийная x370 → трюм x130 (`ShaftWall_Lower_*` с парапетом 1.02 над орудийной, `Guard_Lower_*`). Боковые: `Stair_Quarter_P/S` x −1090(погодная)→−1330(квартердек), y ±300, ш 1.6; `Stair_Fore_P/S` x 1220→1460, y ±300, ш 1.6; `Stair_Poop_P/S` x −1960→−2200, y ±295, ш 1.5.
- **Переборки:** `Bulkhead_QuarterFront` x=−1330, `Bulkhead_PoopFront` x=−2200, `Bulkhead_ForecastleFront` x=1460; дверь 1.10×1.92 по центру (y ±55), створки `Door_GreatCabin_Leaf`/`Door_PoopCabin_Leaf`/`Door_FoCastle_Leaf`.
- **ИСПРАВЛЕНО в генераторе 21:32** (перегенерирован GLB 6 039 040 Б): 1) в переборках не было проёмов под боковые трапы (трапы упирались в стену) — добавлены `stairSlots()` (y ±[2.2..3.8] квартердек/бак; ±[2.2..3.7] ют; z от верх−0.62 до верх−0.14); 2) створки были приоткрыты на 32° (проход ~57 см < капсулы 70 см) — теперь `swingDeg = 74` (~1.03 м чисто).
- **Импорт в UE:** `/Game/Ship/BakuMeshes/galleon_v2/StaticMeshes` (1179 мешей) + `/Materials` (15). Скрипт реимпорта `C:\Users\inos8\AppData\Local\Temp\opencode\import_baku_v2.py` (Interchange, `destination_path=/Game/Ship/BakuMeshes`, `replace_existing`) — **после правки генератора GLB нужно импортировать заново** (меши в сцене ссылаются на те же пути, пересборка сцены не обязательна, если имена не менялись).
- **КОЛЛИЗИИ v2 ПОЧИНЕНЫ (21:35):** Interchange дал крупным мешам (`Deck_*`, `Hull`) коллизию = нет, а `Bulkhead_*`/балки — выпуклые оболочки (переборки наглухо перекрывают дверные проёмы). Скрипт `C:\Users\inos8\AppData\Local\Temp\opencode\reimport_fix_v2.py` прошёл все 1179 мешей: `load_asset` → `StaticMeshEditorSubsystem.set_collision_complexity(mesh, unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)` → `save_asset` (лог `[BakuV2Fix] collision fix done: ok=1179 bad=0`). `remove_collisions` ничего не удалил (`had_hulls=0` — `get_simple_collision_count()` возвращает 0, хотя `AggGeom.ConvexElems` непустой; под complex-as-simple эти оболочки игнорируются). Свойства `BodySetup` через `get_body_setup()`/`use_complex_as_simple_collision` не читаются — только через subsystem.
- **КВИРК ДВИЖКА (важно для probe-скриптов):** при старте offscreen-редактора complex-as-simple коллизия «спит» (трассы `NO HIT`), пока к мешу не прикоснёшься через subsystem: `unreal.StaticMeshEditorSubsystem.get_convex_collision_count(mesh)` (или `set_collision_complexity(mesh, flag)`) будит коллизию сразу; `load_asset`/`get_bounds`/`get_editor_property("body_setup")` — НЕ будят. В `probe_routes2.py` в начале цикл «пробуждения» всех 1179 мешей (`woke 1179 meshes`), затем трассы работают. В `-game` рантайме коллизия работает БЕЗ прогрева (проверено 21:53: персонаж стоит на погодной палубе).
- **Сцена:** `build_deck_test_scene.py` обновлён (21:27): `ShipDeckModule_Test` убран (пол — сама палуба v2), `baku_paths` → `/Game/Ship/BakuMeshes/galleon_v2/StaticMeshes`, все 1179 мешей повешены на `ShipRoot_Test` (0,0,−570) KEEP_WORLD + MOVABLE. Пересобрано: `DECK_TEST_OK actors=1214` (21:27). Сцена ссылается на те же пути мешей, поэтому после фикса коллизий (21:35) пересборка не требовалась; ближайшая пересборка нужна после переноса `CannonActor_Test` и/или правок генератора.
- **Материалы v2 в сцене:** меши рендерятся дефолтными однотонными материалами Interchange из `/Game/Ship/BakuMeshes/galleon_v2/Materials` (15 шт.: `HullTarredOak, DeckOak, WoodDark, WoodLight, IronDark, BronzeBarrel, SailCanvas, Rope, Brick, BallastStone, Straw, GlassWarm, DamageBlack, LanternGlow, PortLidRed`) для всех слотов, кроме именного маппинга `baku_mats` (`Hull`, `Deck_Hold*`, `Deck_*`, `Damage_*`, `*Sail*`, `*Cannon*Barrel*`, `Hold*/SlavePen*/Lager*/*Crate*/*Bale*/*Ballast*`). На скрине 21:53 кабестан, балки, часть мебели выглядят плоско/бежево — надо либо сгенерировать текстурированные материалы по именам слотов, либо маппить слоты по имени материала меша на `M_*Gemini`/`MI_Ship_*`.
- **Якоря геймплея в новой сцене (переставлены под v2, Z=0 — погодная палуба; Y мир = −Y Blender):** `PlayerStart_Deck` (−1010,−200,110) yaw 15 (смотрит в нос +X); `DeckHatch_Test` (−640,−435,0); `HoldFloodSystem_Test` (440,−410,0) — корыто 8×3.6 м x 40..840 y −590..−230 (правый борт), `BreachRepair_Test` (440,−230,0), `HandPump_Test` (290,−340,0), `StormBreach_OldSeam` (690,−234,0); Lazaret-закуток перенесён на +3.6 м в нос: стены x −262..+95, y 80..430 (WallBack (−260,255), WallNorth (−85,430), FrontW (−197,80) x −262..−132, FrontE (18,80) x −47..+83), `Lazaret_Bunk` (−215,190), `Lazaret_Chart` (−70,280), `Lazaret_ToolCrate` (−210,388), `Lazaret_Bucket` (65,170), `LazaretDoor_Test` (−45,80,0) (проём x −132..−47), `Henrik_Test` (−205,325), `BedRoll_Test` (−30,155); `WaterBarrel_Test` (−640,−40); `CannonActor_Test` (−1000,480,0) yaw 0 (пушка в +Y, правый борт/корма); `BoardingLadder_Starboard` (950,−694,225) len 1000, board_offset (0,140,−113) (трап с правого борта y≈−694, рейл +225 над палубой; борт на x=950 y≈−694..−700); `ShipBrace_Rigging` (−45,−120), `ShipBrace_Lazaret` (30,100); `Crate_0/1/2` (25,390,45),(25,390,135),(−105,395,45); `StormDirector_Test` (0,0,0) 20/45/75/45. `Sun` pitch −50 yaw 30, `SkyLight`, `SkyAtmosphere` — как раньше.
- **Геометрия v2 для справок (м, Blender):** грот-мачта (−1.2, 0, r 0.36, от трюма), фок-мачта (+16.0), бизань (−17.0), бушприт; кабестан (−3.8, 0) с вымбовками r≈1.15; шлюпка на блоках x −9.0..−3.4, y −5.5..−3.7 (Blender −Y = правый борт = мир +Y); битенги (−9.3, ±0.85); штурвал (−11.6, 0, колесо r 0.62 на z+1.50); бухты тросов (0.6,3.3), (−0.8,3.9), (8.6,−2.8); 16 пушек `Cannon_{Port|Starboard}{1..8}_*` на орудийной x [−17.0,−12.49,−7.97,−3.46,1.06,5.57,10.09,14.6]. Салон (под квартердеком): пол z=5.70 (мир Z 0), x −28.6..−13.3, 5 кормовых окон x≈−29.42; ют-каюта пол 8.20 (мир +250); шкафт/камбуз x 14.6..28.6 пол 8.20 (мир +250): очаг (18.5,0.3), стол (16.6,3.3), сундуки (17.8,−3.3),(19.6,−3.05),(21.0,−2.35), бочки (22.3,1.85),(20.8,2.3), гамаки (23.2, ±0.75) — Blender Y. Трюм: `SlavePen_*` перегородка x=−8.8 (Blender X) с проходом |y|<0.70, `HoldRib_*`, `Lager_*`, бочки/ящики/тюки, `MastStep_*`. Орудийная: `GunCabin_*` корма, гамаки нос. Повреждения: `Damage_HullHole`, `Damage_Splinter_0..5`, `Damage_Scorch1/2`, `Damage_BrokenRailPlank`, `Damage_CrackedPortLid`. «Свет» (`LanternLight_*`) — узлы света Blender, в UE не лампы.
- **Пробник маршрутов:** `C:\Users\inos8\AppData\Local\Temp\opencode\probe_routes2.py` (текущий, 21:47; см. блок «Probe маршрутов v2 — результаты» ниже). `probe_routes.py` — старая версия. Запуск как one-off `-ExecutePythonScript=...`, ~40 с. Нужно переписать точки маршрутов с учётом реалистичных стартов (см. список препятствий).
- **Probe маршрутов v2 — `C:\Users\inos8\AppData\Local\Temp\opencode\probe_routes2.py`** (21:47, грузит сцену без `load_map`, в начале греет все меши `woke 1179 meshes`; капсула свипа r=34/полувысота 86, центр на палуба+87; `line_trace_single`/`capsule_trace_single`, `HitResult.to_tuple()`: `[0]` blocking, `[4]` location, `[9]` actor, `[10]` component). **Результаты 21:47:**
  - Полы (лучи вниз): weather — все z=0.0; gun — все −265; hold — все −535 (мебель: `HoldCrate_Pen1` −437.5 @(−2000,−150), `SlavePen_Ring_3` −516.1 @(−700,−150), `HoldBarrel_7_Body` −421 @(1200,−150), `HoldBale_1` −475 @(1800,−150), `HoldBarrel_6_Body` −421 @(1200,150)); hold (2400,±150) NO HIT (обвод сужается); quarter +250 (`PoopCabin_Chart` 337 @(−2500,−200)); poop +495; forecastle +250 @1500/1800/2200 ±200 ((2700,±200) NO HIT — обвод). Ступени: `Stair_Upper_Step4` −117.8 @(610,0), `Stair_Lower` (250,0) NO HIT (между ступенями), `Stair_Quarter_P/S_Step4` +138.9, `Fore_P/S_Step4` +138.9, `Poop_Step4` +386.1. Потолок (лучи вверх): всё NO HIT кроме hold centre/aft → `Deck_Gun` −279 (клиренс 256 см) и quarter centre → `Stay_Main_Mizzen` 894.2 (норм).
  - Свипы `CLEAR`: `quarter deck top ±1`, `poop stair up`, `poop deck top ±1`, `fore stair up ±1`, `door GreatCabin y=15`, `door GreatCabin y=−10`, `door PoopCabin y=15/−10`, `door FoCastle y=15/−10` (кроме препятствий ниже), `hold centre aft` и т.п.
  - **Артефакты probe (НЕ баги):** плоский свип на палуба+87 упирается в первый подъём 25–30 см: низ трапов `_Step8` (`to quarter stair` на (−1057,±300,87), `to poop stair`, `to fore stair`), пороги `Door_PoopCabin_Threshold` (−2166,y,337) и `Door_FoCastle_Threshold` (1426,y,87) — 5 см (перешагиваются), край `Deck_Weather` у проёма x=730 при старте x=760 (`weather fwd hatch`, `stair upper down`); борта `Bulkhead_*`/`Door_*_Jamb*` при старте y=30 (проём ±55, капсула ±34 → центр |y|≤21); `ShaftWall_Upper_P` и `ShaftCap_Lower_S` на полосах |y|=100 (реальная полоса орудийной |y|≥150–170, обходить шахту y±105 с парапетом 1.02); старт поверх `Wheel_PedestalCap` (x −1190..−1130), `Cabin_Table` (−1860,0); `Deck_Gun` на диагонали из `(385,0,−178)` вниз (начинать с верхней ступени / вести по waypoint).
  - **НАСТОЯЩИЕ ПРЕПЯТСТВИЯ (чинить):**
    1. `CannonActor_Test` (−1000,480,0) yaw 0 — дуло в +Y, блокирует подход к квартердек-трапу с порта: `(-950,300,87)→(-1070,300,87)` BLOCKED at (−982,300) by `CannonActor_Test`. Перенести актёра в `build_deck_test_scene.py` (корма/наружу, вне полосы трапа).
    2. `Shroud_Fore_S_1` / `Shroud_Fore_P_1` (ванты фок-мачты) приземляются в (1470, ±300) ровно на выходе с трапа на бак: `fore deck top -1 (1470,-300,337)→(2700,...)` BLOCKED at (1470,−300) by `Shroud_Fore_S_1`, зеркально `+1` → `Shroud_Fore_P_1`. Развести ванты наружу (|y|≥~420) или сдвинуть по x в генераторе (`Shroud_Fore_*`, строки ~788–860 `baku_galleon_v2.js`).
    3. `SlavePen_Door` перекрывает проход в переборке `SlavePen` (x=−8.8 Blender / мир −880, щель |y|<0.70): `hold through slave pen gap (-500,0,-448)→(-1300,0,-448)` BLOCKED at (−800,0,−448) by `ShipBaku_SlavePen_Door` (капсуле надо |центр y|≤36). Плюс `SlavePen_Ring_3` (−700,−150,−516) торчит ~19 см над полом трюма. Открыть/убрать створку из проёма, кольцо поднять/убрать.
    4. `Mast_Fore_Broken` (мир +1600,0, r 0.36 у основания) в 1.4 м за дверью камбуза (x=1460, проём |y|≤21): `door FoCastle inside (1600,15,87)→(1750,15,87)` BLOCKED at (1600,15) by `Mast_Fore_Broken` (стартовая точка у мачты). Проверить обход сбоку (нужно |y| ≥ ~70+) или сдвинуть мачту/дверь в генераторе.
    5. `HangingLantern_PoopCabin` (−2506,15,337) на высоте капсулы в ют-каюте: `door PoopCabin inside (-2300,15,337)→(-2600,15,337)` BLOCKED at (−2506,15) by lantern. Поднять фонарь (низ ≥ ~423 мир = +173 над полом 250) или сдвинуть; проверить и остальные `HangingLantern_*` (FoCastle, GunDeck, Hold — стоят на z+1.75..1.80 в генераторе).
    6. Проверить реальные полосы орудийной |y|≈180–220 (между шахтой `ShaftWall_Upper` y±105 / парапетом `ShaftCap_Lower_S` до y≈−123 и станками пушек `Cannon_{Port|Starboard}{1..8}_*`), проходы салона вокруг `Cabin_Table` (−1860,0) и шкафа `Cabin_Sideboard` (−1372,−230), ют-каюты (`PoopCabin_Chest` (−2330,−230), стол (−2500,190), койка (−2670,−200), `PoopCabin_Chart`), камбуза (очаг 1850,30; стол 1660,330; сундуки; бочки; гамаки 2320,±75), трюма (переборка `SlavePen` x=−880, |y|<70; `HoldBarrel_7` (1200,−150), `HoldBale_1` (1800,−150), `HoldCrate_Pen1` (−2000,−150) — мешают лучам, но не обязательно полосе).
- **Вода/шторм (ПРАВКИ В КОДЕ СДЕЛАНЫ, НЕ СОБРАНЫ):** в `SwimZone.cpp`: `GetSurfaceZAt` переведён на `BodyComp->TryQueryWaterInfoClosestToWorldLocation(WorldLocation, ComputeLocation|ComputeNormal|ComputeVelocity|ComputeDepth|IncludeWaves)` → читает `GetWaterSurfaceLocation().Z`, `GetWaterSurfaceNormal()`, `GetVelocity()`, `GetWaterSurfaceDepth()` (+ `#include "WaterBodyTypes.h"`); путь пост-процесса исправлен на `/Water/Materials/PostProcessing/MI_UnderWater_PostProcess_Volume_Custom.MI_UnderWater_PostProcess_Volume_Custom` (ассета без `_Custom` в 5.9 нет); в `build_deck_test_scene.py` `underwater_mat` тоже обновлён. **Нужно пересобрать C++** (см. команду ниже) и перепроверить в `-game`: `slope`/`surface` должны меняться (волны), предупреждение `underwater post process material not found` исчезнуть. `Swim state:` лог каждые 0.5 с — приглушить после проверки. `SwimTest` кидает в (0,1500) — у борта v2 (полуширина ~730 см, бак на +X), лучше (0, 2500).

## Проект и окружение

- **Игра:** «Соль и Дуб» — хардкорный иммерсивный симулятор выживания от первого лица (KCD-стиль): тактильность, diegetic-интерфейс (никаких цифр HUD и QTE-кружков). Полный дизайн — в `Docs/` (см. ниже).
- **Проект:** `C:\Dev\FPS_Unreal` (ASCII-путь **обязателен**: кириллица в пути ломает сборку PCH, ошибка C1083).
- **Движок:** UE 5.9.0 — `C:\Users\inos8\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe`.
- **Компилятор:** VS2022 BuildTools 17.14 (MSVC 14.44) + Windows SDK 10.0.26100 + NetFxSDK 4.8.
- **Сборка проверена:** `FPSGameEditor Win64 Development` — **Succeeded** (включая плагин Water, плавание и новую физику воды: пружина, волны, течение).
- **Blender:** `D:\Tools\Blender\blender-5.3.1-windows-x64\blender.exe`; **Baku** `ba` 0.7.5 (сессия `galleon`, скилл `baku`, скрипт корабля `Tools/baku_galleon.js`).
- **Gemini desktop:** `C:\Users\inos8\AppData\Local\Google\Gemini\Gemini.exe` — только через скриншоты/клики (`Tools/desktop_ctl.py`, `Tools/phase_batch_concepts.py`). Квота на 23.12 исчерпана; **не трогать личные окна пользователя** (браузер и т.п.). Пользователь может сам играть в запущенном окне игры — не спамить клавишами движения без нужды.

## Документация в `Docs/` (канон)

- `SaltAndOak_GDD_RU.md` — GDD «Груз для мертвецов», 3 палубы как биомы.
- `Pitch_RU.md`, `Crafting_RU.md` (ремонт пробоины, инструменты, навык 1–10), `Medicine_RU.md` (без HP: кровь/инфекция/лихорадка/перевязка), `UI_Audio_RU.md` (diegetic UI, журнал/карта, звук), `Sailing_RU.md`, `Navigator_Henrik_RU.md`, `Intro_LazaretScene_RU.md`, `StormFinale_RU.md`, `StormEndings_RU.md`, `Balance_VerticalSlice_RU.md` (матрица баланса), `ArtDirection_RU.md`, `Assets_VerticalSlice_RU.md`, `IslandLanding_RU.md`, `AnchorageYard_RU.md`, `ArchipelagoApproach_RU.md`.

## Код проекта (`Source/FPSGame/`)

- `FPSCharacter` — персонаж от первого лица: камера в голове, спринт/прыжок, взаимодействие, **плавание** (см. ниже), `SwimTest` (консольная команда для теста), `UpdateWaterState`, компонент состояния (жажда/сытость/энергия/тепло).
- `CharacterStateComponent` — потребности без цифр на экране: обезвоживание/голод/усталость/холод → обесцвечивание/виньетка, тремор камеры, замедление взаимодействий.
- `SwimZone.h/.cpp` — `ASwimZone`: игровая колонка воды. Поверхность/нормаль/скорость воды/глубину берёт у **встроенного Water-плагина** (`GetWaterSampleAt` → `UWaterBodyComponent::GetWaterSurfaceInfoAtLocation(..., bIncludeDepth=true)`), спавнит `APhysicsVolume` (`bWaterVolume=true`) для `MOVE_Swimming`. Имя класса изначально было `AWaterZone` → конфликт с плагином Water (`WATER_API`), переименовано в `ASwimZone`. В `BeginPlay`: назначает океану волны `GerstnerWaves_Ocean` (ассет `UWaterWavesAsset` оборачивается в `UWaterWavesAssetReference`, `NewObject` с outer = body, затем `AWaterBody::SetWaterWaves`), и если у тела нет `UnderwaterPostProcessMaterial` — ставит `/Water/Materials/PostProcessing/MI_UnderWater_PostProcess_Volume` через `SetUnderwaterPostProcessMaterial`.
- `BoardingLadder.h/.cpp` — штормтрап `ABoardingLadder`: 24 перекладины (только `ECC_Visibility`, без физического коллайдера), интерактивен только когда игрок в воде (`IsInWater()`), промпт «Подняться по штормтрапу на палубу», холд 1.3 с → телепорт на `BoardOffset` (250, 488, 112) и `MOVE_Walking`.
- `StormDirector`, `ShipBracePoint`, `BreachRepairPoint`, `CannonActor`, `NavigatorHenrik`, `FPSHUD` — штормовой финал (фазы, баннеры, концовки Founder/…), точки крепления, пробоина, пушка, Генрих.
- `HoldFloodSystem`, `HandPump`, `DeckHatch`, `ShipDeckModule`, `ShipRoot`, `LazaretDoor`, `SurvivalStations`, `WaterBarrel`, `BedRoll` — прототипы палубы/затопления/выживания.
- `InteractionComponent` — трейс из центра экрана (`ECC_Visibility`, 350 см), холд-прогресс, `SkillLevel`.
- `FPSWeapon`, `FPSEnemy` — наследие старого FPS-каркаса (не канон, оставлено как база).
- `FPSGameMode` — `bEnableEnemyWaves=false` (сюжетный режим без волн врагов), `OnEnemyDestroyed` — `UFUNCTION()` (фикс падения при биндинге делегата).

## Вода и плавание (23.12.2026, в работе — основное)

- В `FPSGame.uproject` включён плагин **Water** (`"Name": "Water", "Enabled": true`), в `FPSGame.Build.cs` добавлен модуль `"Water"`.
- **Мир заполнен водой:** в сцене родные актёры плагина: **`AWaterZone`** (`WaterZone_Sea`, `zone_extent` 400000×400000 см = 4×4 км, `render_target_resolution` 1024², Z=−570) и **`AWaterBodyOcean`** (`WaterBodyOcean_Sea`, `ocean_extents` 400000×400000, `collision_extents` 400000×400000×1000, материал `/Water/Materials/WaterSurface/Water_Material_Ocean`, `underwater_post_process_material` = `MI_UnderWater_PostProcess_Volume`). `ASwimZone` (`SwimZone_Sea`, half_extent 200000, depth 4000, `water_body_actor = ocean`) — только гейм-плейная колонка, своей плоскости не рисует.
- **Террейн под водой:** настоящий `ALandscape` (`Landscape_Seabed`) 4.03×4.03 км, 16 компонентов × 63 квада × 400 см = 1009×1009 вершин, Z scale 10, центр Z=−1000 (диапазон −3560…+1560 см). Рельеф: шельф ~12 м у корабля, впадина до ~34 м, дюны/гряды, две отмели-рифа (~1 м под поверхностью) и скалистый остров в ~360 м по носу (+X) с вершиной +706 см (~12.8 м над водой). Материал `M_Seabed` (noise-смесь мокрого песка и тёмного камня, roughness 0.86). Высоты считает `Tools/gen_seabed_heightmap.py` (системный Python + numpy) → `Content/Python/Data/seabed_heightmap.f64` (raw little-endian float64, row-major, cm, 8.1 МБ); `build_deck_test_scene.py` читает файл через stdlib `array` и вызывает `LandscapeEditorSubsystem.create_landscape` + `set_heightmap_data(land, "Layer", ...)`. **Встроенный Python редактора без numpy.**
- **ВАЖНО (сборка сцены):**
  - сборка с `-nullrhi` НЕ строит water-info меши океана (`FApp::CanEverRender()` false → `UpdateWaterBodyRenderData()` пропускается) → в `-game` вода невидима;
  - `UnrealEditor-Cmd ... -run=PythonScript ... -AllowCommandletRendering` после появления ландшафта **падает** при следующем `SpawnActorFromClass`: WaterEditor спавнит `WaterBrushManager`, а Slate в командлете нет → `Assertion failed: CurrentBaseApplication.IsValid()`;
  - **рабочая команда:** полный редактор без окна — `UnrealEditor.exe <uproject> -ExecutePythonScript=C:/Dev/FPS_Unreal/Content/Python/build_deck_test_scene.py -RenderOffScreen -unattended -nosplash -nopause` (в конце скрипт сам вызывает `unreal.SystemLibrary.quit_editor()`). Проверено: редактор стартует ~30 с, скрипт выполняется в фоне ~5–10 мин, окно не показывается. В логе ждать `seabed landscape built`, `terrain placed: Landscape_...`, `DECK_TEST_OK`, `quit_editor requested`.
  - PowerShell `& UnrealEditor.exe ...` для GUI-exe возвращает управление сразу (процесс продолжает работать фоном) — не считать сборку завершённой по возврату команды, следить за `Saved/Logs/FPSGame.log` маркером `DECK_TEST_OK`.
- **Плавание (починено):**
  - В `AFPSCharacter::BeginPlay` — `Capsule->SetShouldUpdatePhysicsVolume(false)`: иначе авто-обновление томов сбрасывало наш водяной `APhysicsVolume` и персонаж выпадал в `MOVE_Falling` и тонул до «дна». Том капсулы ведёт `UpdateWaterState` (переустанавливает и включает `MOVE_Swimming`).
  - `Move->Buoyancy = 0`; высоту ведёт собственная **затухающая пружина** (2-й порядок): `Accel = clamp(Err*BuoyancyStiffness − Vz*BuoyancyDamping, ±MaxBuoyancyAccel)`, `Err = (SurfaceZ − HalfHeight*FloatHeightFactor) − Z`, скорость `TargetVZ = clamp(Vz + Accel*dt, ±MaxFloatVerticalSpeed)`; шаг гравитации `PhysSwimming` компенсируется (`GravityStep = GetGravityZ()*dt`, `TrueVz = Velocity.Z − GravityStep`, обратно `Velocity.Z = TargetVZ − GravityStep`). Пловец покачивается на волнах с запаздыванием. Тюнинг в `FPSCharacter.h` (категория `FPS|Water|Physics`): `FloatHeightFactor=0.55`, `BuoyancyStiffness=9`, `BuoyancyDamping=4.2`, `MaxBuoyancyAccel=1600`, `MaxFloatVerticalSpeed=420`, `WaveDriftAccel=16000`, `CurrentCoupling=1.2`.
  - Физика волн на поверхности: наклон волны (`SurfaceNormal.XY`) сносит пловца с гребня (`Velocity.XY += −slope * WaveDriftAccel * dt`), орбитальная скорость воды/течение подтягивает горизонтальную скорость (`Velocity.XY += (SurfaceVelocity.XY − Velocity.XY) * CurrentCoupling * dt`). Оба эффекта действуют только когда не в нырке.
  - Взгляд вниз + вперёд (`GetCurrentAcceleration().Z < −120`, не Space) — нырок (Z отдаётся нативному `PhysSwimming`, `bDivingNow=true`), **Space** — всплытие (доп. `AddMovementInput(Up)` и `TargetVZ ≥ 0.55*MaxSwimSpeed`), под водой тратится воздух (`AirDrainRate=9/с`, `AirRefillRate=28/с`), при 0 — урон утоплением (`DrownDamage=8`) каждые 0.75 с → `RestartLevel` при Health ≤ 0.
  - Отладочный лог `Swim state:` раз в 0.5 с: `mode, swimming, z, surface, rel, vz, immersion, air, headUnder, slope=(nx,ny), flow=(vx,vy), depth` (после проверки — приглушить/убрать). Маркеры: `SWIMZONE ... gameplay column`, `SWIMZONE: assigned ocean waves ...`, `SWIMZONE: underwater post process set to ...`, `Player entered water zone`, `Player left water`, `Water safety net` при подъёме со дна, `Water volume was lost while swimming (restore #N)`.
  - **Проверено в игре 23.12 ~20:37 (прогон `sea4`, сцена с ландшафтом, `actors=966`):** пружина и цикл воздуха работают — нырок: `z=-666 rel=-96 vz=172 immersion=1.00 air=36 headUnder=1`; Space: `air 47 → 75 → 89`, выход на поверхность `z=-519..-527 rel=43..51 vz≈0..-1`, `mode=4 swimming=1`, `depth=630`, `flow=(-128, …)`. **Но:** в логе `SWIMZONE: underwater post process material not found` (путь `MI_UnderWater_PostProcess_Volume` не подхватился — искать фактический путь ассета или ставить до сохранения сцены) и `surface=-570`, `slope=(0.00,0.00)` при `water body already has waves 508 cm max` — волны в `GetWaterSampleAt` пока не сказываются (проверить флаги `EWaterBodyQueryFlags::IncludeWaves`/`ComputeVelocity`+`IncludeWaves` и затухание волн). Скриншот `sea4_swim.png` показывает вплотную обшивку борта/трап с подсказкой «Подняться по штормтрапу на палубу» — точка сброса `SwimTest` (0,1500) оказалась у корпуса/внутри обшивки; видимость океана/террейна визуально ещё не подтверждена.
- **Геометрия теста:** `PlayerStart_Deck` (−650, −380, 110); палуба X ±1000, Y ±600, пол Z=0; море Z=−570; `SwimTest` телепортит в (0, +1500) над водой (дно там ≈ −1200); `BoardingLadder_Starboard` в (250, 628, 0); остров — в районе (36000, 0).
- **Шторм-финал в тесте:** `StormDirector_Test`: StartDelay=20, Onset=45, Peak=75, Exit=45; без ремонта пробоин трюм переполняется к ~40 с → `STORM ENDING: Founder`.
- **Освещение сцены:** `Sun` (DirectionalLight, pitch −50, yaw 30), `SkyAtmosphere`, `SkyLight` (без real-time capture — при необходимости включить `real_time_capture`/интенсивность). В прошлом тесте на 20-й секунде ещё висело «Preparing Shaders (1)», сцена была тёмной — проверять после прогрева шейдеров.

## Ассеты

- **Корабль Baku (текущий):** `Tools/baku_galleon.js` → `AssetsGenerated/Ship/Baku/Galleon_Baku.blend`, `galleon_baku.glb` (930 объектов, 53k трисов), `preview_sheet.png`. Старые `galleon_v2/v3` (Blender Python) отклонены — история.
- **PBR-текстуры:** `AssetsGenerated/Ship/Textures/` — трим-лист `T_Galleon_Trim_*`, свотчи, Gemini-текстуры `T_Ship_*_Gemini_*` (BC/H/N/ORM), оригиналы в `Textures/Source/`.
- **Пушка:** `AssetsGenerated/Ship/Modules/SM_Cannon_18pdr.{fbx,glb,blend}`.
- **Импорт:** `Content/Python/import_ship_assets.py` → `/Game/Ship/...`, мастер `M_Ship_Master`, инстансы `MI_Ship_*`; маркер `SHIP_IMPORT_OK`.
- **Сцена:** `Content/Python/build_deck_test_scene.py` → `/Game/Maps/DeckTestLevel` (Baku-корабль под полом модуля со сдвигом Z −570, шторм-акторы, вода 4×4 км, ландшафт дна с островом, трап). Рельеф дна генерируется `Tools/gen_seabed_heightmap.py` → `Content/Python/Data/seabed_heightmap.f64` (перегенерировать при правке рельефа: `python Tools/gen_seabed_heightmap.py`). Маркер `DECK_TEST_OK` — последняя сборка 23.12 20:36: `DECK_TEST_OK actors=966` (`DeckTestLevel.umap` ~5.1 МБ; было 964 без суши).

## Команды запуска (PowerShell)

```powershell
# 1) Сборка редактора (закрыть запущенную игру/редактор этого проекта!)
& "C:\Users\inos8\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" FPSGameEditor Win64 Development -Project="C:\Dev\FPS_Unreal\FPSGame.uproject" -WaitMutex -NoHotReload

# 2) Пересборка сцены (полный редактор без окна; ~5–10 мин; команда возвращается сразу — ждать
#    в Saved/Logs/FPSGame.log маркеры seabed landscape built / terrain placed / DECK_TEST_OK / quit_editor requested)
& "C:\Users\inos8\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "C:\Dev\FPS_Unreal\FPSGame.uproject" "-ExecutePythonScript=C:/Dev/FPS_Unreal/Content/Python/build_deck_test_scene.py" -RenderOffScreen -unattended -nosplash -nopause
#    (старый способ UnrealEditor-Cmd -run=PythonScript -AllowCommandletRendering теперь ПАДАЕТ на ландшафте + WaterBrushManager)

# 2b) Перегенерация рельефа дна (системный Python с numpy) -> Content/Python/Data/seabed_heightmap.f64
python "C:\Dev\FPS_Unreal\Tools\gen_seabed_heightmap.py"

# 3) Запуск игры окном для теста
Start-Process 'C:\Users\inos8\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe' -ArgumentList @('C:\Dev\FPS_Unreal\FPSGame.uproject','/Game/Maps/DeckTestLevel','-game','-windowed','-ResX=1600','-ResY=900')

# 4) Консоль в игре (desktop_ctl): activate FPSGame → click центр окна → key grave → paste <файл> → key enter
#    файл C:\Users\inos8\AppData\Local\Temp\opencode\swimtest.txt содержит "SwimTest"
#    Готовый сценарий прогона: C:\Users\inos8\AppData\Local\Temp\opencode\water_test.ps1 [-Tag sea3] [-NoDive]
```

Остановить игру перед сборкой:
`Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe'" | Where-Object { $_.CommandLine -like '*FPSGame*' } | ForEach-Object { taskkill /PID $_.ProcessId /T /F }`

## Десктопный контур (Gemini и скриншоты)

- `Tools/desktop_ctl.py`: `windows <substr>`, `activate <title>`, `shot <path.png>` (PIL ImageGrab всего экрана), `shotwin <substr> <path.png>` (снимает ТОЛЬКО окно и только если оно на переднем плане, иначе `NOT_FOREGROUND` — безопасно для чужих окон), `click x y`, `rclick x y`, `key <combo>` (enter/esc/tab/space/backspace/grave/up/down/left/right, ctrl+v и т.п.), `hold <key> <ms>` (удержание клавиши, напр. `hold w 3500`, `hold space 2500`), `moverel <dx> <dy>` (относительное движение мыши — обзор/наклон камеры), `paste <file>` (Unicode-буфер напрямую).
- Внимание: пользователь может переключиться на браузер во время теста — `shot` снимет весь экран (был случай); использовать `shotwin` и проверять, что окно игры на переднем плане.
- Заголовок окна игры содержит `FPSGame` (в консоли PowerShell кириллица заголовка выглядит кракозябрами — это только вывод консоли).
- **Не трогать** личные окна пользователя; не двигать окна руками параллельно с автоматикой.
- Пакет концептов на 6 картинок: `Tools/phase_batch_concepts.py` — запускать, когда обновится квота Gemini.

## Известные ограничения / грабли

- `AWaterZone` — имя занято классом плагина Water; наш класс называется `ASwimZone` (`SwimZone.h/.cpp`).
- UHT/Python: у bool-свойств в Python пропадает префикс `b` (`bStartsSealed` → `starts_sealed`).
- Python не может назначать class-typed свойства (`water_waves`) — волны назначаются в C++: `UWaterWavesAsset` + обёртка `UWaterWavesAssetReference`, `Body->SetWaterWaves(WavesRef)`. (`LoadObject<UWaterWavesBase>` на ассет `/Water/Waves/GerstnerWaves_Ocean` возвращает nullptr — это `UWaterWavesAsset`.)
- `generate_collisions` у `WaterBodyOceanComponent` в Python не существует (свойство `bGenerateCollisions` помечено deprecated) — не задавать; `underwater_post_process_material`, `collision_extents`, `ocean_extents`, `water_material` задаются.
- `UWaterBodyComponent::CreateOrUpdateUnderwaterPostProcessMID()` — protected; `SetUnderwaterPostProcessMaterial()` сам вызывает `UpdateMaterialInstances()`.
- `UCharacterMovementComponent::Acceleration` protected — только `GetCurrentAcceleration()`.
- Сцену с водой и ландшафтом собирать только полным редактором (`-ExecutePythonScript ... -RenderOffScreen`); `-nullrhi`/`-AllowCommandletRendering` не годятся (см. выше).
- Во встроенном Python редактора нет numpy — тяжёлые вычисления рельефа только во внешнем файле (`gen_seabed_heightmap.py`).
- Игрок стоит на палубе настоящего корабля v2 (`Deck_Weather` и др.), который качается вместе с `ShipRoot` (`AShipRoot`); старый статичный `ShipDeckModule_Test` из сцены убран.
- `UnrealEditor.exe` — GUI-процесс: из PowerShell `&`/`Start-Process` возвращаются сразу; сборка `Build.bat` требует закрытых UnrealEditor-процессов проекта.

## Ближайшие шаги (приоритет)

**Актуальный список — в блоке «АКТУАЛЬНОЕ СОСТОЯНИЕ НА 24.12.2026 (вечер)» в начале файла** (CC0: докачать `rock_face_01` → импорт `import_cc0_assets.py` → правка `build_deck_test_scene.py` → пересборка сцены → probe → визуальная проверка в `-game` → коммит/пуш).

Исторические шаги 23.12 (корабль v2, препятствия маршрутов, сборка C++, вода) — выполнены: C++ собран, swim-тест пройден, GLB run3 переимпортирован, фиксы маршрутов в генераторе внесены; осталось перепрогнать probe.

### Старые заметки по воде (из прошлой сессии, актуальность сохраняется)
1. Если вода всё ещё не видна: `#if WITH_EDITOR` fallback в `ASwimZone::BeginPlay` — вызвать `UWaterBodyComponent::UpdateWaterBodyRenderData()` (public WATER_API под `#if WITH_EDITOR`, доступно в editor-бинарнике `-game`), / проверить наличие `WaterInfoMesh_N` и уровень воды в сцене.
