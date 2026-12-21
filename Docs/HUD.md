# HUD MINUS 37

В игровом режиме нижний левый угол показывает состояние персонажа, правый — боезапас. Центр свободен для прицела и временных подсказок. Панели карманов видны по Tab. F8 переключает FPS.

## Как читать индикаторы

- Крест и длина линии показывают оставшееся здоровье. При ранении линия становится ярче, толще и краснее. Красная виньетка постепенно нарастает ниже 45 HP.
- Снежинка появляется при охлаждении или обморожении. Чем сильнее холод, тем больше ярких штрихов. Ниже 35 единиц тепла или выше 30 единиц обморожения к краям подступает иней.
- Справа каждый силуэт соответствует одному месту в патроннике или магазине. Для двустволки сохранена сторона каждого ствола. Число за разделителем — запас патронов, для пистолета — число запасных магазинов.
- Активный холод меняет интенсивность за цикл в 8 секунд, ранение — в 5 секунд. Нагревание и лечение плавно убирают эффекты. Маски не смещают мир и прицел.

Пороги управляют только графикой. Порядок расходования патронов, урон и скорость охлаждения определяются в [WeaponState.h](../UE59/Source/Minus37/Public/Combat/WeaponState.h) и [Rules.h](../UE59/Source/Minus37/Public/Survival/Rules.h).

## Карта кода

| Файл | Назначение |
|---|---|
| [HudState.h](../UE59/Source/Minus37/Public/UI/HudState.h) | Расчёт интенсивности, фаз и состояния боезапаса без зависимостей от UE |
| [FrostHUD.cpp](../UE59/Source/Minus37/Private/UI/FrostHUD.cpp) | Порядок отрисовки, виджеты и подсказки |
| [HudEffects.cpp](../UE59/Source/Minus37/Private/UI/HudEffects.cpp) | Генерация двух масок при старте, отрисовка, пар и VHS |
| [HudPanels.cpp](../UE59/Source/Minus37/Private/UI/HudPanels.cpp) | Карманы, пауза, экран смерти и FPS |
| [HudCapture.cpp](../UE59/Source/Minus37/Private/Developer/HudCapture.cpp) | Режим визуальной проверки для разработки |

## Воспроизведение

Соберите Minus37Editor, затем из корня репозитория в PowerShell с заданным UE59_ROOT выполните команду

~~~powershell
& "$env:UE59_ROOT\Engine\Binaries\Win64\UnrealEditor.exe" (Resolve-Path .\UE59\Minus37.uproject).Path -game -M37HudShots -RenderOffScreen -NoSound -unattended -ResX=1920 -ResY=1080 -UseFixedTimeStep -FPS=20
~~~

Режим снимает 560 PNG с шагом HUD 1/20 секунды и завершает свой процесс. В UE59/Saved/Screenshots/WindowsEditor появятся M37HUD_0000.png … M37HUD_0559.png. Имена фиксированы, перед повтором сохраните нужные кадры. Первый кадр снят без интерфейса. Для сравнения подходят 0016, 0172, 0310 и 0436. Обе маски отдельно записываются в UE59/Saved. Предусмотрите несколько гигабайт свободного места.

В этом режиме используются тестовые показания и один ракурс. Всплывающие подсказки и FPS скрыты. Это проверка изображения, поведение оружия и характеристик отдельно проверяют [тесты C++](../UE59/Tests/rules.cpp).

## Визуальные источники

Положение по углам и зимняя палитра взяты из концептов [прототипа](../Reference/ai_concept_prototype.png) и [VHS](../Reference/ai_concept_vhs.png). Форма боеприпасов и снежинки — из предоставленного HUD_Assets.zip. Узор инея генерируется кодом. Цифры Minus37 Gauge нарисованы для проекта вручную на сетке 14 × 24. [Генератор](../UE59/Tools/build_hud_font.py) требует fontTools 4.x только при изменении шрифта. Готовый Gauge.ttf входит в репозиторий.

Технические ориентиры — [Canvas в UE](https://dev.epicgames.com/documentation/unreal-engine/user-interfaces-and-huds-in-unreal-engine) и [FCanvasTextItem](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/FCanvasTextItem/__ctor). Изучались [Rajdhani](https://github.com/google/fonts/blob/main/ofl/rajdhani/METADATA.pb) и [Barlow Condensed](https://github.com/google/fonts/blob/main/ofl/barlowcondensed/METADATA.pb). Ни один внешний шрифт из этих двух семейств в игру не добавлен.
