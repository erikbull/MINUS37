# Реестр ресурсов UE59

[ASSETS.csv](ASSETS.csv) получен через Asset Registry в редакторе 5.9 и обход Content/Runtime. Снимок до уборки промежуточных карт. 160 StaticMesh, у 44 включён Nanite. Для каждой статической сетки записаны размеры, смещение центра ограничивающего объёма от pivot, число слотов материала, LOD, простые формы коллизии и флаг Nanite. Это метаданные. Визуальная приёмка, производительность, пригодность коллизий и условия лицензирования каждой позиции по отдельности не проверены.

|Категория|Источник или статус|
|---|---|
|Buildings|Modular_Rural_Cabin/Meshes/Modular, Runtime/abandoned.m37|
|Industrial|`Warehouse_Building` из Vault `Warehous2fc606d53413V1` и `Scene_Warehouse` из `Warehous7e371bf75594V1`. На карте используются поддоны и металлические бочки Megascans.|
|Vegetation|Foliage/SM_Pine_Tree_01, HISM. Исходная высота 13,03 м, экземпляры 15–26,5 м|
|Landscape|Oregon/Timber, Runtime/Powers.r16, Winter/Mountain|
|Roads|Runtime/Road.png, процедурные полосы|
|Bridges|Техническая геометрия из Valley.cpp|
|Water|Полосы русла и кромок льда|
|Snow|Winter/ValleySnow, Runtime/Snowpack.png|
|Props|Fence_Old_1_2m, Road_Sign, Metal_Barrel|
|Vehicles|Caravan и имеющаяся игровая модель автомобиля|
|Lighting|Компоненты солнца, неба, объёмных облаков и ламп|
|Weather|ValleyWeather, экспоненциальный туман|
|Characters|Runtime, People.cpp|
|Weapons|Runtime/Romero*, Equipment.cpp|
|UI|Runtime/HUD и Minus37/UI/Frostline|
|Audio|Синтез в Frost.cpp|

Новые покупки не совершались. Набор Rural Cabin и оружие уже предоставлены владельцем. Новый внешний источник — DEM USGS, ссылка в WORLD_DESIGN. Из него создан Landscape, снег перенесён из имеющейся текстуры. В поставке движка обнаружены PCG, PythonScriptPlugin, Water и Niagara. Наличие плагина не означает использование эффекта.

Исходные карты Poly Haven Snow 03 4K лежат в `UE59/Art/PolyHaven/snow_03`. Игровой материал для них ещё не собран.

SKC Shop Free Factory Hall Sampler (MILL FLOOR) импортирован из предоставленной папки Fab. В `/Game/FactoryHallSampler` находятся варианты Clean и Derelict. Каждый содержит пять модулей, разбитых на 14 сеток, пять материалов и 15 текстур. На Timber стены, плиты и электрощиты главного цеха использованы в `FactoryHall.cpp`. Центр здания в метрах (910, −1190), размеры 120×65 м. Коллизии игрока заданы через Blocks. Для проверки сквозного прохода запустить с `-M37HUD -M37Hall`.
