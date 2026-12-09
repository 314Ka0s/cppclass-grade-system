# Qt 图形界面（qt-gui）

本目录是学生成绩管理系统的 Qt6 图形界面版本，作为仓库根目录控制台工程的**并列子项目**存在，
不修改根目录已有的任何源码或构建文件。

- 服务层（`AuthService` / `DataStore` / `StudentService` / `AdminService` / `GradeService` /
  `TeacherService` / `TeacherCharts` / `BackupService`）直接复用 `../src` 的现有实现。
- 本目录只提供界面适配层：`MenuInterface`（UI 抽象）、`QtMenu`（QMainWindow 实现）、
  `RoleMenus`（三角色菜单流程）和 `qt_main.cpp`（程序入口）。
- 数据仍读写根目录的 `data/`。

## 构建

需要 Qt 6（Widgets）、CMake 3.16+ 和支持 C++17 的编译器。

```sh
cmake -S qt-gui -B build-qt -G Ninja -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/<toolchain>
cmake --build build-qt
```

Windows + MinGW 示例：

```powershell
cmake -S qt-gui -B build-qt -G Ninja `
  -DCMAKE_PREFIX_PATH=E:/Qt/6.12.1/mingw_64 `
  -DCMAKE_CXX_COMPILER=E:/Qt/Tools/mingw1510_64/bin/g++.exe
cmake --build build-qt
```

产物为 `build-qt/grade_gui.exe`。运行时会依次在当前目录、exe 目录和仓库根目录查找
`data/accounts.txt`。

## 默认账号

见根目录 `data/accounts.txt`（示例数据：`admin01` / `teacher01` / `student01`，密码 `123456`）。
