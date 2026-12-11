# qwidget_new_ui

最小可 configure 的 Qt 5 项目骨架（Windows + MSVC2019 + Ninja）。

## 构建

```bat
build.bat                :: x64 debug
build.bat x64 release
build.bat x86 debug -j 4
build.bat -h
```

产物在 `build/msvc2019-ninja-<arch>-<type>/`，可执行文件 `bin/`，静态库 `lib/`。

## 依赖

- Visual Studio 2019（C++ 桌面开发）
- Qt 5.15.2（msvc2019 x64 / x86）
- CMake >= 3.21
- Ninja（PATH 中；没有时脚本会退到 VS 自带的那份）

Qt 安装路径写在 `local.cmake`（不入库，按机器各写各的）。文件缺失时首次
configure 会按 `cmake/template/local.cmake.in` 生成一份并停下，确认路径后重跑。
`.vscode/settings.json` 里的 `qtcmake.qtDir*` 与之保持一致。

无边框主窗口由随仓库提供的 QWindowKit 1.5.0 实现（静态库，依赖 qmsetup；
归档在 `3rdparty/`，configure 时自动解压并打补丁）。接入方式与踩坑见
`docs/guide/qwindowkit.md`。

## 测试

```bat
:: 单元测试（gtest + 冒烟）
ctest --test-dir build/msvc2019-ninja-x64-debug --output-on-failure

:: UI 测试：funq 服务端内嵌在程序里，QTest 模拟点击，不抢真实鼠标
python scripts/funq/funq_app.py --probe scripts/funq/probe_smoke.py
```

funq 的接入与踩坑见 `docs/guide/funq-embedded.md`。

## 目录

| 路径 | 用途 |
| --- | --- |
| `3rdparty/` | 三方库归档、补丁；解压产物不入库 |
| `cmake/` | CMake 模块与模板 |
| `src/` | 源码（common / app / tests） |
| `docs/` | 文档：guide / lesson / plan / spec |
| `temp/` | 临时文件，不入库 |
| `dist/` | 打包产物，不入库 |
