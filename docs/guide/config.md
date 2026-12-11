# 配置与设置页

## 结论

配置框架移植自 eph205 的 `src/core/config`：`QSettings(INI)` 后端 + 注册默认值 +
命令行一次性覆盖 + 变更信号。设置页把常用的几项做成了 UI，写入同一份配置。

验证过的内容：

- `--set appearance/theme=dark --set appearance/accent=#B91C1C` 启动后
  主题变深、强调色变红，设置页「配置来源」能看到这两条覆盖
- 设置页改动会写盘并提示「已保存（重启后生效）」

## 配置项

定义在 `src/core/config/config_defs.h`：

| 键 | 默认值 | 说明 |
| --- | --- | --- |
| `appearance/theme` | `light` | `light` / `dark`，重启生效 |
| `appearance/accent` | `#0F766E` | 强调色 hex，设置页只能选内置预设 |
| `appearance/tab_position` | `top` | `top`（顶部 Chrome 风格）/ `left`（左侧竖排），重启生效 |
| `dev/funq_enabled` | `false` | 内嵌 funq 测试服务端开关，重启生效 |
| `dev/funq_port` | `9001` | funq 端口，只监听 127.0.0.1 |

配置文件默认在
`%LOCALAPPDATA%/<组织名>/<应用名>/config/<应用名>.ini`，设置页「配置来源」里会
显示实际路径。

## 命令行覆盖

```bat
run_app.bat --set appearance/theme=dark
run_app.bat --set=appearance/accent=#B91C1C
run_app.bat --config D:\tmp\my.ini
```

- `--set key=value` / `--set=key=value`：只影响本次进程，不写配置文件
- `--config <file>`：整份配置改用指定 INI
- 覆盖值在设置页「配置来源」里逐条列出

环境变量也保留，优先级高于配置：`QWIDGET_THEME`、`QWIDGET_ACCENT`、
`QWIDGET_FUNQ`、`QWIDGET_FUNQ_PORT`。测试脚本用环境变量，不改用户配置。

## 设置页

- 外观：主题（浅色/深色）、强调色（内置预设，带色块）、标签位置（顶部/左侧）
- 调试服务：启用内嵌 funq、端口
- 配置来源：INI 路径、当前命令行覆盖、`--set` 用法提示

主题、强调色、标签位置、funq 开关与端口都是重启后生效——样式与标签布局在
启动时一次性决定，服务端也只在启动阶段拉起。设置页改动后立即 `sync()` 写盘。
