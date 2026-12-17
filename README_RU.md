# GreenTechUP

<div align="center">

**Нативная диагностика графики Windows и исследование рендерера GreenTech RolePlay**

[![CI](https://github.com/TechNoLimitDEV/GreenTechUP/actions/workflows/ci.yml/badge.svg)](https://github.com/TechNoLimitDEV/GreenTechUP/actions/workflows/ci.yml)
[![Latest Release](https://img.shields.io/github/v/release/TechNoLimitDEV/GreenTechUP?display_name=tag)](https://github.com/TechNoLimitDEV/GreenTechUP/releases)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11-0078D6?logo=windows)](https://www.microsoft.com/windows)
[![C++](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus)](https://isocpp.org/)

[English](./README.md) · **Русский** · [Архитектура](./docs/ARCHITECTURE.md) · [Совместимость](./docs/COMPATIBILITY.md) · [NVIDIA](./docs/NVIDIA.md) · [План разработки](./docs/ROADMAP.md) · [Инструкция лаунчера](./docs/LAUNCHER_RU.md) · [Инструкция](./docs/STARTUP_RU.md)

![Баннер GreenTechUP](./assets/greentechup-banner.svg)

</div>

---

## О проекте

GreenTechUP — диагностический инструмент и исследовательский проект для Windows, ориентированный на **GreenTech RolePlay (GTA: Criminal Russia / CRMP)**.

Сначала программа определяет точный EXE игры, разрядность процесса и загруженные графические модули. Это важно: ModernCore предназначен для старого рендерера GTA San Andreas на Direct3D 9 и переводит его на Direct3D 11.1. Универсальная обёртка DX11 → DX12 не является гарантированным ускорителем.

## Графический лаунчер (v0.4.0)

В проект добавлен самостоятельный графический лаунчер Windows x64 на WPF. Пользователь может выбрать или обнаружить процесс игры, проверить разрядность EXE и наличие графических компонентов, открыть инструкции и скачать оригинальный архив Universal MFG Unlocker 1.7.3 с проверкой SHA-256.

Установщик собирается GitHub Actions и публикуется в разделе [Releases](https://github.com/TechNoLimitDEV/GreenTechUP/releases) после создания тега версии. В релиз входят установочный EXE, portable ZIP и SHA256SUMS.txt. Для обычной работы командная строка не нужна.

Загрузчик MFG не устанавливает DLL в каталог мультиплеерного клиента, не переименовывает proxy DLL и не изменяет файлы игры. Совместимость GreenTech / CRMP должна быть проверена на конкретном EXE и согласована с правилами сервера.

## Версия 0.4.0 — реальные эксперименты с графическими API

**Новые графические компоненты**

- Встроенная в WPF лаборатория WebGPU на Microsoft Edge WebView2. Она запрашивает реальный WebGPU adapter/device, компилирует WGSL-шейдер, отправляет команды рендеринга и постоянно рисует тестовую поверхность на GPU.
- Нативная проверка D3D9On12. Она загружает системную `d3d9.dll` Windows, вызывает `Direct3DCreate9On12`, создаёт отдельное скрытое D3D9-устройство, получает интерфейс `IDirect3DDevice9On12`, извлекает исходный `ID3D12Device`, рисует тестовый треугольник и пытается получить `ID3D12Resource` из back buffer.
- В лаунчер добавлены кнопки открытия WebGPU Lab и запуска проверки D3D9On12.
- Сохранены диагностика процессов и окон, проверка D3D11On12 и необязательная диагностика CUDA.

**Важные ограничения**

- WebGPU Lab — отдельная тестовая поверхность внутри GreenTechUP. Она не рисует сцену GreenTech, не получает swap chain игры и не заменяет игровой рендерер.
- D3D9On12 probe создаёт собственное тестовое устройство. Он не перенаправляет графику запущенного процесса GreenTech, не внедряется в игру и не устанавливает proxy DLL.
- DLSS Super Resolution, DLSS Frame Generation, Streamline и NVIDIA Reflex **не интегрированы в рендерер GreenTech** в v0.4.0. Для этого по-прежнему необходимы корректные depth, motion vectors, frame constants и ресурсы самого движка.
- Совместимость с GreenTech и прирост FPS не заявляются до проверки точной работающей версии клиента и его графического конвейера.

Цель v0.4.0 — обеспечить реальное выполнение графических API в настольном приложении, сохранив интеграцию с игрой как отдельный, проверяемый и безопасный этап.

## Версия 0.3.0

**Диагностическая сборка**

- Поиск окон и чтение информации о процессе.
- Определение x86/x64 и загруженных модулей D3D9/D3D11/D3D12, DXGI, CUDA, Streamline и DLSS.
- Необязательный временный профиль приоритета ABOVE_NORMAL с восстановлением.
- Необязательная проверка совместимости CUDA с тестовой D3D11-текстурой.
- Отдельная проверка возможностей D3D11On12.
- Инструкции на русском и английском по запуску и измерению FPS.

**Эта версия пока не внедряется в GreenTech, не подменяет его рендерер и не обещает прирост FPS.** Она собирает сведения, необходимые для разработки совместимого графического модуля.

## Техническое направление

### Подмена рендерера

GreenTech — пользовательский CRMP-клиент. Выбирать графический мост нужно после проверки работающего EXE:

- Если используется исходный D3D9 / RenderWare, исследуем нативный мост D3D9 → D3D11.
- Если клиент уже использует D3D11, сначала профилируем устройство и swap chain.
- Если используется D3D12, рассматриваем Streamline только при наличии корректных depth, motion vectors, frame constants и UI-ресурсов.

[ModernCore](https://github.com/xKumorio/ModernCore) служит техническим ориентиром по D3D9 → D3D11.1 для GTA:SA 1.0 US / SA-MP. В документации проекта сторонние клиенты отмечены как непроверенные, поэтому совместимость с GreenTech нельзя считать гарантированной.

### CUDA

Необязательная диагностика проверяет, может ли CUDA зарегистрировать и отобразить тестовую D3D11-текстуру на NVIDIA GPU. Это проверка совместимости, а не готовая интеграция в игру. CUDA имеет смысл использовать только для конкретных вычислений, если измерения подтверждают выигрыш.

### DLSS / MFG

DLSS Frame Generation требует интеграции в рендерер и корректных данных каждого кадра. Лаунчер скачивает оригинальный архив MFG Unlocker из релиза автора и проверяет SHA-256. Компонент не включён в дистрибутив GreenTechUP и не загружается в игру автоматически. Его документация требует уже существующей интеграции Streamline DLSS FG и предупреждает о несовместимости с играми, использующими античит.

Подробности: [Интеграция NVIDIA](./docs/NVIDIA.md).

## Сборка

Требования:
- Windows 10/11
- Visual Studio 2022 с компонентом «Разработка классических приложений на C++»
- Windows SDK
- CMake 3.25+
- .NET 10 SDK (для сборки WPF-лаунчера)

    cmake -S . -B build -A x64
    cmake --build build --config Release

EXE появится в build/bin/Release/GreenTechUP-Diagnostics.exe.

### Необязательная сборка CUDA

Установите совместимый NVIDIA CUDA Toolkit:

    cmake -S . -B build-cuda -A x64 -DGREENTECHUP_ENABLE_CUDA=ON
    cmake --build build-cuda --config Release

## Быстрый запуск

1. Запустите GreenTech через [официальный лаунчер](https://greentech-rp.com/).
2. Найдите окно и PID:

       GreenTechUP-Diagnostics.exe --list-windows

3. Проверьте процесс:

       GreenTechUP-Diagnostics.exe --inspect-pid 1234

4. При необходимости проверьте временный профиль планировщика CPU:

       GreenTechUP-Diagnostics.exe --boost-pid 1234

После нажатия Enter исходный приоритет процесса восстанавливается. Гарантированного прироста FPS эта настройка не обещает.

Полная инструкция: [на русском](./docs/STARTUP_RU.md) или [на английском](./docs/STARTUP_EN.md).

## Безопасность и совместимость

- Нет скрытого внедрения и обхода античита.
- Нет автоматической замены DLL игры.
- Текущая диагностическая версия не изменяет игровые файлы.
- Не устанавливайте сторонние proxy-DLL и MFG Unlocker в мультиплеерный клиент без прямого разрешения администрации GreenTech.
- Прирост FPS не заявляется без повторяемых измерений.

## Релизы

Сборки будут публиковаться в разделе [GitHub Releases](https://github.com/TechNoLimitDEV/GreenTechUP). Автоматические сборки доступны в [GitHub Actions](https://github.com/TechNoLimitDEV/GreenTechUP/actions).

## Лицензии и сторонние проекты

Для GreenTechUP пока не выбрана общая лицензия. ModernCore распространяется по CC BY-NC-SA 4.0; на данном этапе он используется только как технический ориентир, исходный код не копируется. Подробности: [лицензирование](./docs/LICENSING.md) и [сторонние уведомления](./THIRD_PARTY_NOTICES.md).

## Отказ от ответственности

GreenTechUP — независимый проект сообщества. Он не связан с администрацией GreenTech RolePlay, Microsoft, NVIDIA или автором ModernCore. Производительность зависит от версии клиента, CPU/GPU, драйвера, сцены и нагрузки сервера.
