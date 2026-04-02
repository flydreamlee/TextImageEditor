# Qt5 C++ Text Image Editor

A polished Qt5 C++ image editor supporting multiple movable, resizable text items with rich editing features.

## Features

### Text Items
- **Multiple text items** on a shared canvas (QGraphicsScene)
- **Movable** — drag items freely around the canvas
- **Resizable** — drag any of the 4 corner handles to change the text box width
- **In-place text editing** — double-click any item to enter edit mode with a blinking cursor
- **Text cursor navigation** — Left/Right/Home/End keys, click to place cursor
- **Multi-line support** — text wraps automatically; press Enter for explicit line breaks

### Overflow Indication
- Text renders in **red** when the total text height overflows the bounding rectangle
- A small red `!` badge appears in the bottom-right corner of the overflowing item

### Sidebar Controls
| Control | Description |
|---------|-------------|
| **Text Width** (QLineEdit) | Enter a pixel value to set the text box width precisely |
| **Alignment** (3 buttons) | Left / Center / Right alignment, mutually exclusive |
| **Font Family** (QFontComboBox) | Pick any system font |
| **Font Size** (QSpinBox) | Point size 6–144 |

### Keyboard Shortcuts
| Key | Action |
|-----|--------|
| `Ctrl+T` | Add new text item |
| `Delete` | Remove selected item(s) |
| `Escape` | Exit text editing mode |
| `←/→` | Move cursor left/right |
| `Home/End` | Jump to start/end of text |
| `Enter` | Insert newline |
| `Backspace/Delete` | Remove characters |

---

## Project Structure

```
TextImageEditor/
├── main.cpp            # Entry point
├── mainwindow.h/.cpp   # Main window, toolbar, sidebar
├── editorscene.h/.cpp  # QGraphicsScene subclass — handles all mouse/key events,
│                       # drag-to-resize, and editing state machine
├── textitem.h/.cpp     # QGraphicsItem subclass — renders text with QTextLayout,
│                       # blinking cursor, overflow detection, resize handles
└── TextImageEditor.pro # qmake project file
```

---

## Build Instructions

### Requirements
- Qt 5.12+ (Qt 5.15 recommended)
- C++17 compiler (GCC, Clang, or MSVC)

### Build with qmake
```bash
cd TextImageEditor
qmake TextImageEditor.pro
make -j$(nproc)
./TextImageEditor
```

### Build with CMake (alternative)
```cmake
cmake_minimum_required(VERSION 3.14)
project(TextImageEditor)
set(CMAKE_CXX_STANDARD 17)
find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets)
set(CMAKE_AUTOMOC ON)
add_executable(TextImageEditor
    main.cpp mainwindow.cpp editorscene.cpp textitem.cpp)
target_link_libraries(TextImageEditor Qt5::Core Qt5::Gui Qt5::Widgets)
```

---

## Architecture Notes

### `TextItem` (QGraphicsItem)
- Uses `QTextLayout` for accurate multi-line text rendering with alignment and word-wrap
- `m_textWidth` is the user-controlled width; height auto-adjusts via `recalcHeight()`
- Overflow is detected by comparing the total line height from `QTextLayout` against `m_itemHeight`
- Cursor blink is driven by a `QTimer` (500 ms interval) owned by the item
- When editing, `ItemIsMovable` flag is disabled so drags place the cursor rather than move the item

### `EditorScene` (QGraphicsScene)
- Handles the full mouse event state machine:
  - **Press on handle** → start resize
  - **Move during resize** → update item width (and position for left-side handles)
  - **Double-click on item** → enter edit mode
  - **Press on empty space** → deselect + stop editing
- Emits `textItemSelected` / `textItemDeselected` to sync the sidebar

### `MainWindow`
- Dark sidebar (Catppuccin Mocha palette) docked to the right
- `m_updatingSidebar` guard prevents circular signal loops when syncing controls ↔ item
