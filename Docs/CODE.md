# Где менять MINUS37

Откройте `MINUS37.code-workspace` в корне. В VS Code нажмите **Ctrl + P** и введите имя файла из таблицы.

Игра использует один модуль [Minus37](../UE59/Source/Minus37). В [Public](../UE59/Source/Minus37/Public) находятся правила и состояние на C++ без зависимостей от движка. В [Private](../UE59/Source/Minus37/Private) находятся классы Unreal и отрисовка. Такое разделение соответствует [структуре модулей Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-modules).

| Задача | С чего начать |
|---|---|
| Запуск и порядок обновления кадра | [FrostMode.cpp](../UE59/Source/Minus37/Private/Core/FrostMode.cpp), [FrostPawn.cpp](../UE59/Source/Minus37/Private/Player/FrostPawn.cpp) |
| Клавиши и движение | [Input.cpp](../UE59/Source/Minus37/Private/Player/Input.cpp), [Movement.cpp](../UE59/Source/Minus37/Private/Player/Movement.cpp) |
| Холод, заражение, еда и крафт | [Rules.h](../UE59/Source/Minus37/Public/Survival/Rules.h) |
| Патронники, магазины и попадания | [WeaponState.h](../UE59/Source/Minus37/Public/Combat/WeaponState.h), [Shooting.cpp](../UE59/Source/Minus37/Private/Combat/Shooting.cpp) |
| Реакция заражённых и атаки | [FrostEnemy.cpp](../UE59/Source/Minus37/Private/AI/FrostEnemy.cpp), [Encounters.cpp](../UE59/Source/Minus37/Private/AI/Encounters.cpp) |
| Двери, подбор и огонь | [Interaction](../UE59/Source/Minus37/Private/Interaction), [ItemKind.h](../UE59/Source/Minus37/Public/Interaction/ItemKind.h) |
| Город, интерьер, снег и препятствия | [World](../UE59/Source/Minus37/Private/World), [WorldGeometry.cpp](../UE59/Source/Minus37/Private/World/WorldGeometry.cpp) |
| Персонажи, меши и материалы | [Rendering](../UE59/Source/Minus37/Private/Rendering), [Hands.cpp](../UE59/Source/Minus37/Private/Player/Hands.cpp) |
| Свет, постобработка и звук | [Environment.cpp](../UE59/Source/Minus37/Private/Lighting/Environment.cpp), [Sound.cpp](../UE59/Source/Minus37/Private/Audio/Sound.cpp) |
| Стартовое меню и OST | [Управление и структура меню](START_MENU.md) |
| HUD, пауза и карманы | [FrostHUD.cpp](../UE59/Source/Minus37/Private/UI/FrostHUD.cpp), [HudPanels.cpp](../UE59/Source/Minus37/Private/UI/HudPanels.cpp), [описание эффектов](HUD.md) |
| Проверка игры и съёмка HUD | [WorldCheck.cpp](../UE59/Source/Minus37/Private/Developer/WorldCheck.cpp), [HudCapture.cpp](../UE59/Source/Minus37/Private/Developer/HudCapture.cpp) |

## Как связаны системы

`AFrostPawn::Tick` обрабатывает ввод, обновляет окружение, применяет правила выживания, обновляет противников и затем камеру. Меню и смерть останавливают симуляцию после обработки ввода. Проверки движения, видимости, выстрелов и тепла используют одну геометрию мира.

Пример с подбором патронов. `InputStep` передаёт нажатие E в `Interact`. Если у двери нет приоритета, `PickUp` вызывает `FWinterRules::Collect`. Новый запас хранится в `Game.Weapons`. HUD читает его через `GetGame()` и формирует `Winter::HudState`. Пороговые значения эффектов не влияют на урон.

## Как проверить изменения

Из папки `UE59` в Developer PowerShell для Visual Studio запустите

~~~powershell
cl.exe /nologo /std:c++20 /utf-8 /EHsc /W4 /WX Tests/rules.cpp "/Fo:$env:TEMP\minus37-rules.obj" "/Fe:$env:TEMP\minus37-rules.exe"
if ($LASTEXITCODE -eq 0) { & "$env:TEMP\minus37-rules.exe" }
python Tests/assets.py
~~~

**Ctrl + Shift + B** собирает модуль. Для проверки игрового ввода, дверей, оружия и контакта с мутантом используйте [сценарий -M37Check](LOCAL_UE.md). Для проверки виньеток есть отдельный [сценарий -M37HudShots](HUD.md).
