# TODO

- [x] 接入第一个三方库（归档放 `3rdparty/`，在 `cmake/extract_dependencies.cmake` 登记）
- [x] 确认 `.clang-format` 风格
- [x] 补 README 的项目说明
- [x] funq在单元测试中使用的时候，界面上的点击反馈动画是跟不上界面操作的，你需要帮助我看看到底应该怎么样处理才能让视觉上看是一步操作之后，点击涟漪出现，结束后又进行下一个UI操作。
- [x] 我觉得点击涟漪应该是不依附于主窗口的独立无边框浮层窗口才行，但是它得随着宿主窗口显示隐藏。比如点击涟漪发生在主窗口弹出的对话框上的时候，它应该盖在对话框上，它应该是一个独立的窗口，拥有盖住模态对话框和非模态对话框的能力。你觉得呢？
- [x] SARibbon现在有很多补丁了，看看哪些补丁可以合并成一个，减少补丁的数量，可以按照功能分。同理，funq的补丁也是10多个了，也看看能否合并一些补丁呢？
- [x] `src\tour` 模块，写了这么多文件，有必要吗？有些.h/.cpp 就一个函数，也需要写单独的文件？比如`src\tour\tour_mask_geometry.h/.cpp`，他俩(.h和.cpp)，真的需要独立成文件吗？可以考虑和谁合并一下不？另外，我觉得`src\tour\tour_style.h/.cpp`也可以和`src\tour\tour_style.h/.cpp`合并到一起啊，你怎么看？过早的`SOLID`设计我觉得是不是就是过度设计了？
- [x] `ribbon_gallery` 接入日志：`Logger::InstallMessageHandler()`（`QApplication` 前）、`Logger::Init()`（配置就绪后）、退出 `Logger::Shutdown()` 与启动日志，和 `qsdk_gallery` 对齐
- [x] 去掉重复的 `theme_style::EnsureStyleResources()`：两个 `main.cpp` 在设置窗口图标前调用一次，`ThemeManager::Install()` 内部又调用一次；把窗口图标设置挪到 `ThemeManager::Install()` 之后，main 不再显式调用
- [x] 启动生命周期顺序目前靠 `main()` 局部声明顺序维持（`CursorThemeManager` 需在窗口之前声明、`Logger::Shutdown()` 在末尾手工调用），补注释固定顺序；改完跑 `build.bat x86 relwithdebinfo`、`x64 debug` 与完整单元测试/相关 funq 探针
- [x] 函数`TintedPixmap`是不是被复制了多份？是不是应该归到`src\theme`下的某个文件中去？除此之外:`TintedIcon`是不是也在干同样的事儿？，我把他们列出来：
  - `MakeChevronIcon`
  - `TintedPixmap`
  - `TintedIcon`
  - `TintedIconPixmap`
  但是肯定不止这些，你需要找出所有的在干这个事的函数，然后统一处理。
- [x] 整个项目，我觉得最体现设计思维的其实是基于MD3的颜色处理的主题和样式表的token，我希望你梳理整个仓库，落一篇文章到:`D:\Notes\My_All\Qt`中。不能引用这个仓库，文章中可以带截图和完整的代码示例，要说清楚整个设计的演变过程(可以从git提交中砍出来)，总之一句话就是，我希望我下次看到你落的这篇文章，我能够完整的知道怎么样设计主题系统，怎么样利用MD3设计来做换肤以及整个应用的外观一致性。
