# 内嵌 funq 的 UI 测试

## 结论

funq 的服务端直接编进 `qwidget_new_ui.exe`，测试通过 TCP 连上后用 QTest 模拟
点击/输入。整个过程不注入 DLL、不动真实鼠标和前台窗口，可以和人工操作同时进行。

验证过的内容：

- x64 Debug 编译通过；`ctest` 两条用例均通过（smoke_test、common_test）
- `python scripts/funq/funq_app.py --probe scripts/funq/probe_smoke.py`
  能列出全部控件、点击 `nav-pricing`、读到 `QStackedWidget.currentIndex`
  从 2 变到 4

## 依赖与接入

| 文件 | 用途 |
| --- | --- |
| `3rdparty/funq-master.tar.gz` | funq 源码（client 是纯 Python，server 是 C++） |
| `3rdparty/patches/funq/*.patch` | 9 个补丁：作为子工程构建、锁 Qt5、MSVC 告警、去 nose/QtQuick 等 |
| `3rdparty/googletest-1.17.0.tar.gz` | 单元测试库 |

接法：

1. `cmake/extract_dependencies.cmake` 登记两个归档；
   `cmake/patch_dependencies.cmake` 登记 `"funq=funq-master"`。
2. `src/funq_embed/CMakeLists.txt` 把 `server/libFunq` 的核心源码编成静态库
   `funq_embed`，链 Qt Core/Gui/Widgets/Network/Test。
3. 主程序链 `funq_embed`，`main.cpp` 在 `QApplication` 之后按环境变量启动：
   `QWIDGET_FUNQ=1`、`QWIDGET_FUNQ_PORT=<port>`，只监听 127.0.0.1，默认关闭。
4. `scripts/funq/funq_app.py` 负责拉起程序、等端口、跑探针；
   `funq_common.py` 负责把 funq 的 Python client 挂进 `sys.path` 并连接。

## 怎么用

```bat
:: 起程序并跑冒烟探针（不抢鼠标）
python scripts/funq/funq_app.py --probe scripts/funq/probe_smoke.py

:: 只起程序、确认端口通，程序留在后台
python scripts/funq/funq_app.py

:: 换端口 / 先杀掉旧实例
python scripts/funq/funq_app.py --port 9002 --kill
```

写自己的探针：

```python
import funq_common

client = funq_common.connect()
paths = funq_common.flatten(client.widgets_list())
# 标签条按 objectName 找（顶部/左侧位置不同，树里的路径也不同，用后缀匹配）
path = next(p for p in paths if p.endswith("main-tabs"))
tabs = client.widget(path=path)
tabs.set_current_tab("设置")          # 按文字切页
print(tabs.tab_texts())                # 所有标签文字
```

单元测试：

```bat
ctest --test-dir build/msvc2019-ninja-x64-debug --output-on-failure
```

## 坑与对策

1. **`widgets_list()` 会把隐藏页也列出来。** 判断"切页成功"不能看某个控件在不在
   树里，要读属性：`QStackedWidget.currentIndex`、按钮的 `checked` / `visible`。
2. **标签条按 objectName 定位，tab 按文字操作。** 只有一个 `QTabBar`（名字
   `main-tabs`），位置由配置 `appearance/tab_position` 决定（顶部 / 左侧），
   形状不同但对象名不变。用 funq 的 `TabBar` 模型：`tab_texts()` 列标签、
   `set_current_tab("设置")` 切页，再读页面栈的 `currentIndex` 断言。
3. **端口被占用时服务端起不来，但程序照常运行。** 先 `--kill` 或换端口；
   `funq_app.py` 会先检查端口再启动。
4. **funq 自带的拖拽模拟不会设置 `buttons()`。** `QTabBar` 的拖动重排靠
   `event->buttons()` 判断左键是否按住，默认永远不触发。本仓的
   `patches/funq/0010-drag-mouse-buttons.patch` 把按下/移动事件的 buttons
   补成 `LeftButton` 后，探针才能用 `drag_n_drop` 覆盖标签重排。改标签移动
   逻辑时记得连带跑这条用例（探针末尾会拖第一个标签到末位并检查页面跟随）。
4. **`funq_embed::Start()` 必须在 `QApplication` 构造之后、GUI 线程调用。**
   服务端自己要跑 Qt 事件循环和 QTest。
5. 内嵌模式不需要 Python 位数与被测程序一致——那是注入模式的要求；这里只是
   TCP + JSON。
