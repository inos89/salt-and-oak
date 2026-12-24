# FPS на Unreal Engine 5 (MVP-каркас)

Проект: `FPS_Unreal/FPSGame.uproject` — C++ шутер от первого лица: игрок, оружие с автострельбой и перезарядкой, враги-волны, HUD (прицел/HP/патроны/волна).

## ⚠️ Что проверено на этой машине (2026-12-23)

| Проверка | Результат |
|---|---|
| Unreal Engine | **Установлен UE 5.9.0** в нестандартном месте: `C:\Users\inos8\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe` (процесс редактора запущен). Проект переключён на `EngineAssociation: 5.9`. |
| Сборка C++ (`Build.bat FPSGame Win64 Development`) | **Failed**: `Platform Win64 is not a valid platform... SDK validation failed: Sdk: not found. Required version 10.0.22621.0.` Visual Studio на машине нет (ни VS2022, ни VS2026, ни Build Tools). Для UE 5.9 нужен VS2022 ≥17.14 или VS2026 + Windows SDK ≥10.0.22621 (рекоменд. 26100). |
| `google-genai` Python | Установлен (3.10.0), но без ключа: `No API key was provided`. |
| Генерация картинок через провайдер OpenCode `google/gemini-nano-banana-3` | Запрос дошёл до Google, ответ: **Free Tier limit: 0/day** — «превышена квота». |
| То же для `google/gemini-3.1-flash-lite-image` (Nano Banana 2 Lite, самая дешёвая) | Тот же лимит 0. |
| `opencode/muse-image-2.0` (дефолт) | `Invalid credential`. |
| Подписка Gemini (веб) | **Не даёт API-квоту.** Для картинок по API нужен ключ AI Studio + включённый billing у проекта ключа (для Nano Banana-моделей бесплатный лимит = 0). |

Итог: ИИ-картинки по API заработают после включения billing в AI Studio/Google Cloud (см. ниже). До этого в `AssetsGenerated/` лежат процедурные текстуры-заглушки (скрипт `Tools/gen_placeholder_textures.py`, уже сгенерированы).

## Как запустить (когда есть Unreal)

1. Unreal уже установлен: **UE 5.9.0**, `C:\Users\inos8\Epic Games\UE_5.9` — открывать проект им.
2. Открыть `FPSGame.uproject`.
3. Поставить **Visual Studio 2022 ≥17.14 / VS 2026** с workload «Desktop development with C++» + компонент Windows SDK 10.0.22621 или новее (для UE 5.9 сборка без этого падает на SDK validation, см. таблицу выше). Альтернатива без VS — Blueprint-вариант из шаблона движка `Templates\TP_FirstPersonBP` (см. «Следующие шаги»).
4. В редакторе: **Tools → Execute Python Script → `Content/Python/build_level.py`**. Скрипт создаст карту `/Game/Maps/TestLevel`: пол, стены, колонны, ящики-укрытия, `PlayerStart`, 5 точек `EnemySpawn` (TargetPoint с тегом `EnemySpawn`), свет. Если в World Settings не встал GameMode — вручную: World Settings → GameMode Override → `FPSGameMode`.
5. **Play**. Управление: WASD — движение, мышь — обзор, ЛКМ — огонь (удерживать), Shift — спринт, R — перезарядка, Space — прыжок. Смерть → перезапуск уровня. Волны: 5 врагов, дальше +2.

Управление сейчас на старых маппингах из `Config/DefaultInput.ini` (работает без ассетов). Enhanced Input в C++ подключён: создайте `IA_Move/IA_Look/IA_Jump/IA_Fire/IA_Sprint/IA_Reload` + `IMC_Default` в Blueprint-подклассе `FPSCharacter` — код подхватит их автоматически.

## Что внутри (C++)

- `Source/FPSGame/FPSCharacter` — первое лицо (камера на высоте головы), спавнит оружие, здоровье, спринт.
- `FPSWeapon` — хитскан-автомат: трейс от камеры, магазин 30 / запас 120, 600 выстр/мин, отдача, вспышка выстрела, перезарядка по R. Меши — пока куб+цилиндр из `/Engine/BasicShapes`.
- `FPSEnemy` — кубик-враг: идёт к игроку, бьёт в упор с кулдауном, умирает от урона.
- `FPSGameMode` — волны со всех `TargetPoint` карты (тег необязателен для MVP, берутся все точки).
- `FPSHUD` — canvas-HUD без виджетов: прицел, HP, патроны, волна/враги.

## Gemini: как включить генерацию картинок

1. Войти в https://aistudio.google.com/apikey (вкладка AI Studio уже открыта в браузере OpenCode — войдите сами, пароль в чат не писать).
2. Создать API-ключ. Для Nano Banana нужен **billing**: в Google Cloud Console привязать карту к проекту ключа (это платно по факту генераций, цены — на странице моделей AI Studio; подписка Gemini Advanced это не заменяет).
3. В PowerShell:
   ```powershell
   $env:GEMINI_API_KEY = "<ключ>"        # только эта сессия
   # или навсегда для пользователя:  setx GEMINI_API_KEY "<ключ>"
   cd FPS_Unreal
   python Tools\gemini_assets.py         # концепт + текстуры -> AssetsGenerated\
   python Tools\gemini_assets.py texture_concrete
   ```
   Модели в скрипте: `gemini-nano-banana-3` (основная), `--model gemini-3.1-flash-lite-image` (самая дешёвая), `gemini-3-pro-image` (качество).
4. Импорт в Unreal: перетащить PNG в Content Browser → создать материал (Base Color = текстура) с UV-скейлом под объект.

Альтернатива без billing — генерировать картинки прямо в веб-интерфейсе AI Studio (чат после входа) и сохранять вручную; скрипт тогда не нужен.

## Корабль (галеон) и материалы

В `AssetsGenerated/Ship/` лежат галеон v2 (FBX/GLB/blend + превью), модуль пушки
`Modules/SM_Cannon_18pdr.*` и PBR-набор из трим-листа (`Textures/`, см. `Textures/README_PBR.md`).

После успешной сборки C++ и первого открытия проекта в редакторе:
**Tools → Execute Python Script → `Content/Python/import_ship_assets.py`** — импортирует
текстуры (BC=sRGB, N/ORM/H=linear), FBX галеона и пушки в `/Game/Ship/...`, собирает
`M_Ship_Master` (трим-атлас + ORM + влага по VertexColor.R) и инстансы `MI_Ship_*`.
Дальше — перетащить меши в `TestLevel` и навесить инстансы.

**Статус (23.12.2026):** проект перенесён в `C:\Dev\FPS_Unreal` (ASCII-путь — кириллица в пути ломает сборку PCH), Editor-таргет собирается успешно. Импорт корабля/Gemini-текстур выполнен (`SHIP_IMPORT_OK`, 408 ассетов в `/Game/Ship`). Реализован каркас взаимодействия от первого лица: `IInteractable` + `UInteractionComponent` (трейс от камеры, холд-прогресс, скорость от `SkillLevel`), прототип нагрузки — `ADeckHatch` (люк открывается/закрывается удержанием **E**), `AShipDeckModule` (модуль палубы 20×12 м). Тестовая сцена `/Game/Maps/DeckTestLevel` собрана скриптом `build_deck_test_scene.py` (360 актёров: галеон целиком, модуль палубы с `T_Ship_DeckPlanks_Gemini_*`, люк с решёткой, пушка `SM_Cannon_18pdr`, ящики, свет) и проверена в GUI-редакторе. Следующие узлы (по проекту): `ACannonActor` со стейт-машиной заряжания и откатом, качка корабля, Smart Objects для NPC.

**Baku-галеон v1 (23.12.2026, замена v2/v3):** старый корпус отклонён, новый корабль собран в Baku 0.7.5 (`ba`, сессия `galleon`, daemon-режим: `bpy.ops` + `bulk.mesh_upload`, скрипт `Tools/baku_galleon.js`) по референс-гайду: длина 40 м, ширина 10.5 м, палубы с шагом 2.55 м (под бимсами ~2.2 м), коридоры ≥1.5 м. Внутри: каюта капитана с дверью на петлях (порог 10 см, штурвалка/стол/койка/сундук, остекление транца), камбуз (кирпичный очаг на железе, котёл на журавле, дымоход), офицерские каюты, гамаки, трюм (рёбра набора, бочки на лагах, ящики, балласт) и отсек рабов за переборкой из брусьев с решётчатой дверью на засове, нарами и кольцами; снаружи: шлюпка на кильблоках, решётки люков, шпиль, кнехты, 18 пушек с талями и крышками портов, обломанные мачты с щепками и рваными парусами, слой повреждений `Damage_*` отдельным префиксом имён. Экспорт: `AssetsGenerated/Ship/Baku/Galleon_Baku.blend`, `galleon_baku.glb` (930 объектов), `preview_sheet.png`. В UE импортирован в `/Game/Ship/BakuMeshes/galleon_baku/StaticMeshes`, сцена `DeckTestLevel` пересобрана (975 актёров) и проверена в GUI. Концепт-листы через десктопный Gemini не сгенерированы — квота Gemini на сегодня исчерпана, промпты готовы в `phase_batch_concepts.py` (Temp), добор референсов — следующим днём.

## Следующие шаги (по порядку)

1. Поставить UE + VS2022, собрать, запустить `build_level.py`, проверить Play.
2. Включить billing Gemini (или нагенерировать концепты в вебе AI Studio) → заменить текстуры/меши.
3. Нормальная модель винтовки и рук (FBX/скачанный ассет), анимации, звуки выстрела.
4. Враги: модель, анимация бега/атаки, стрельба вместо мили; NavMesh вместо прямого `AddMovementInput`.
5. Меню, экран смерти/победы, сохранения рекорда волны.
