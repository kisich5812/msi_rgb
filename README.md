# msi-rgb

Lightweight C CLI utility for controlling the RGB keyboard backlight on MSI laptops under Linux.

*[Читать на русском](#русский)*

## Compatibility

Designed for laptops equipped with the MSI Mystic Light USB HID controller:

```text
ID 1462:1563 Micro Star International MysticLight MS-1563 v0001
```

You can verify your device ID using `lsusb` (look for `1462:1563`).

## Requirements

* GCC (or any C11 compiler)
* `libhidapi`:
  * **Ubuntu / Debian:** `sudo apt install libhidapi-dev`
  * **Arch Linux:** `sudo pacman -S hidapi`
  * **Fedora:** `sudo dnf install hidapi-devel`

## Build & Install

```bash
make
sudo make install
```

`sudo make install` copies the binary to `/usr/local/bin/msi-rgb` and installs the udev rule (`/etc/udev/rules.d/99-msi-mystic.rules`) for non-root access.

## Usage

```bash
msi-rgb off                              # Turn backlight off
msi-rgb steady ff0000                    # Solid color (RRGGBB)
msi-rgb pulse 0000ff slow                # Breathing effect (slow | med | medium | fast | 0..2)
msi-rgb shift fast                       # Color shift (rainbow)
msi-rgb -b 5 steady ffffff               # Set brightness (0..10, default: 10)
msi-rgb -v steady 00ff00                 # Print 64-byte packet hex dump
```

## How It Works

The keyboard lighting is controlled over a dedicated USB HID interface via a single 64-byte Feature Report containing the mode, speed, brightness, color count, and a palette of up to 7 RGB colors. The protocol was reverse-engineered by capturing USB traffic between MSI Mystic Light and the controller on Windows using Wireshark (USBPcap).

---

<a id="русский"></a>
## Русский

Лёгкая консольная утилита на C для управления RGB-подсветкой клавиатуры ноутбуков MSI под Linux.

### Совместимость

Предназначена для ноутбуков с контроллером подсветки MSI Mystic Light:

```text
ID 1462:1563 Micro Star International MysticLight MS-1563 v0001
```

Проверить наличие этого контроллера можно командой `lsusb` (ищите ID `1462:1563`).

### Зависимости

* GCC (или другой компилятор с поддержкой C11)
* `libhidapi`:
  * **Ubuntu / Debian:** `sudo apt install libhidapi-dev`
  * **Arch Linux:** `sudo pacman -S hidapi`
  * **Fedora:** `sudo dnf install hidapi-devel`

### Сборка и установка

```bash
make
sudo make install
```

Команда `sudo make install` установит бинарник в `/usr/local/bin/msi-rgb` и добавит правило udev (`/etc/udev/rules.d/99-msi-mystic.rules`) для запуска без `sudo`.

### Примеры использования

```bash
msi-rgb off                              # Выключить подсветку
msi-rgb steady ff0000                    # Постоянное свечение (RRGGBB)
msi-rgb pulse 0000ff slow                # Пульсация (slow | med | medium | fast | 0..2)
msi-rgb shift fast                       # Плавный сдвиг цветов (радуга)
msi-rgb -b 5 steady ffffff               # Задать яркость (0..10, по умолчанию 10)
msi-rgb -v steady 00ff00                 # Вывести отправляемый 64-байтный пакет
```

### Как это сделано

Подсветка управляется через отдельный USB HID-интерфейс отправкой одного 64-байтного Feature Report, в котором передаются режим, скорость, яркость, количество цветов и палитра до 7 RGB-цветов. Структура команд была восстановлена из дампа USB-трафика между штатным MSI Mystic Light и контроллером под Windows полученного с помощью Wireshark (USBPcap).
