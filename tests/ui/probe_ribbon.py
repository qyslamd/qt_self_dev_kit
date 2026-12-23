"""ribbon_gallery 探针：用 funq 驱动 SARibbon 窗口壳的示例页、横幅、Toast 与设置页。

全程走 funq 的 QTest 模拟，不动真实鼠标/前台窗口；改动过的主题、主题色、
横幅位置/增长在结束时还原。
"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from funq_kit.session import check, connect, flatten, wait_for  # noqa: E402

client = connect(port_env="QSDK_FUNQ_PORT", pace=False)


def all_paths():
    return flatten(client.widgets_list())


def find_suffix(suffix):
    return next((p for p in all_paths() if p.endswith(suffix)), None)


def suffix_widget(suffix, wait_active=False):
    path = find_suffix(suffix)
    check(path is not None, "找不到控件: %s" % suffix)
    return client.widget(path=path, wait_active=wait_active)


def find_window_path():
    for path in all_paths():
        if "::" in path and path.count("::") > 0:
            # 顶层窗口路径没有父级分隔符，但允许类名/objectName 两种情况；用属性识别
            pass
        try:
            props = client.widget(path=path, wait_active=False, timeout=0.5).properties()
        except Exception:  # noqa: BLE001 - 不是窗口节点时跳过
            continue
        if "ribbonStyle" in props:
            return path
    return None


# --- 1. 窗口与功能区 -------------------------------------------------------
window_path = wait_for(find_window_path, timeout=8.0)
check(window_path is not None, "找不到 Ribbon 主窗口（缺少 ribbonStyle 属性）")
window = client.widget(path=window_path, wait_active=False)
check(window.properties().get("ribbonStyle") in ("loose-three-row", "compact-three-row"),
      "功能区样式不对: %r" % window.properties().get("ribbonStyle"))
cat_count = int(window.properties().get("categoryCount") or 0)
check(cat_count >= 4, "功能区分类数不足: %d" % cat_count)
check(window.properties().get("currentPage") == "demo", "默认应停在示例页")
print("Ribbon 窗口与功能区正常：style=%s categories=%d" % (window.properties().get("ribbonStyle"), cat_count))

# --- 2. BannerHost + Toast -------------------------------------------------
banner_path = find_suffix("ribbon-demo-banner")
check(banner_path is not None, "缺少 ribbon-demo-banner 横幅")
banner = client.widget(path=banner_path, wait_active=False)
check(wait_for(lambda: bool(banner.properties().get("visible"))), "示例横幅不可见")
toast_button_path = find_suffix("ribbon-banner-toast")
check(toast_button_path is not None, "缺少横幅里的 Toast 按钮")
client.widget(path=toast_button_path).click()
time.sleep(0.4)
toast = suffix_widget("toast-overlay")
check(toast.properties().get("visible"), "横幅按钮点击后 Toast 没有出现")
check("Toast" in str(toast.properties().get("text") or ""), "Toast 文案不对: %s" % toast.properties().get("text"))
time.sleep(2.6)
print("BannerHost 与 Toast 正常")

# --- 3. 切到设置页 ---------------------------------------------------------
window.call_slot("ShowPage", "settings")
check(wait_for(lambda: window.properties().get("currentPage") == "settings"), "ShowPage(settings) 没有切页")
time.sleep(0.4)
stack = suffix_widget("settings-stack")
check(int(stack.properties().get("currentIndex")) == 0, "设置页默认应停在外观分类")

nav_config = suffix_widget("settings-nav-config")
nav_config.click()
check(wait_for(lambda: int(stack.properties().get("currentIndex")) == 1), "点击配置分类没有切页")
time.sleep(0.25)
path_label = suffix_widget("config-path-label").properties().get("text", "")
check("配置文件：" in path_label and path_label.endswith("ribbon_gallery.ini"),
      "配置路径标签不对: %s" % path_label)
config_path = path_label.split("：", 1)[1].strip()
check(os.path.isfile(config_path), "配置文件不存在: %s" % config_path)
suffix_widget("settings-nav-appearance").click()
check(wait_for(lambda: int(stack.properties().get("currentIndex")) == 0), "点击外观分类没有切回")
time.sleep(0.25)
print("设置页分类与配置来源正常")

# --- 4. 主题与主题色 -------------------------------------------------------
theme = suffix_widget("settings-theme")
accent = suffix_widget("settings-accent")
theme_orig = int(theme.properties().get("currentIndex"))
accent_orig = int(accent.properties().get("currentIndex"))
accent_hex_orig = str(accent.properties().get("currentHex") or "")
accent_count = int(accent.properties().get("count") or 0)
check(accent_count >= 48, "主题色选项不足: %d" % accent_count)

try:
    theme.set_property("currentIndex", 2)  # 暗色
    check(wait_for(lambda: bool(window.properties().get("darkTheme")), timeout=4.0),
          "切到暗色后 darkTheme 仍为 false")
    check(wait_for(lambda: bool(accent.properties().get("enabled"))), "手动主题下主题色应可用")

    target_accent = (accent_orig + 1) % accent_count
    accent.set_property("currentIndex", target_accent)
    check(wait_for(lambda: int(accent.properties().get("currentIndex")) == target_accent),
          "主题色没有切到第 %d 项" % target_accent)

    theme.set_property("currentIndex", 1)  # 亮色
    check(wait_for(lambda: window.properties().get("darkTheme") is False, timeout=4.0),
          "切到亮色后 darkTheme 仍为 true")
finally:
    if accent_hex_orig:
        accent.set_property("currentHex", accent_hex_orig)
    else:
        accent.set_property("currentIndex", accent_orig)
    theme.set_property("currentIndex", theme_orig)
    time.sleep(0.4)
print("主题与主题色联动正常")

# --- 4b. 窗口材质（关闭 / 云母 / 亚克力） ---------------------------------------
material = suffix_widget("settings-window-material")
material_orig = int(material.properties().get("currentIndex"))
material_count = int(material.properties().get("count") or 0)
check(material_count >= 3, "窗口材质分段选项不足: %r" % material_count)
material_values = {0: "off", 1: "mica", 2: "acrylic"}
try:
    for index in (1, 2, 0):
        material.set_property("currentIndex", index)
        check(wait_for(lambda: int(material.properties().get("currentIndex")) == index, timeout=3.0),
              "窗口材质分段没有切到第 %d 项" % index)
        check(wait_for(lambda: window.properties().get("windowMaterial") == material_values[index], timeout=3.0),
              "窗口材质配置没有跟随: %r != %r"
              % (window.properties().get("windowMaterial"), material_values[index]))
        if os.name == "nt":
            should_be_active = index != 0
            check(wait_for(lambda: bool(window.properties().get("backdropActive")) == should_be_active, timeout=5.0),
                  "切换窗口材质到 %s 后原生材质状态不对: active=%r effect=%r"
                  % (material_values[index], window.properties().get("backdropActive"),
                     window.properties().get("backdropEffect")))
            if index == 1:
                check(window.properties().get("backdropEffect") in ("mica", "dwm-blur"),
                      "云母模式实际材质不对: %r" % window.properties().get("backdropEffect"))
            elif index == 2:
                check(window.properties().get("backdropEffect") in ("acrylic-material", "dwm-blur"),
                      "亚克力模式实际材质不对: %r" % window.properties().get("backdropEffect"))
finally:
    material.set_property("currentIndex", material_orig)
    check(wait_for(lambda: window.properties().get("windowMaterial") == material_values.get(material_orig, "off"),
                   timeout=4.0), "恢复窗口材质失败")
    time.sleep(0.3)
print("窗口材质切换正常")

# --- 5. 横幅位置与增长方向 -------------------------------------------------
host = suffix_widget("banner-host")
content_stack = suffix_widget("ribbon-content-stack")
anchor = suffix_widget("settings-banner-anchor")
growth = suffix_widget("settings-banner-growth")
anchor_orig = int(anchor.properties().get("currentIndex"))
growth_orig = int(growth.properties().get("currentIndex"))


def anchor_matches(index):
    host_props = host.properties()
    stack_props = content_stack.properties()
    if index == 0:
        return host_props.get("y") < stack_props.get("y")
    return host_props.get("y") > stack_props.get("y")


try:
    check(anchor_matches(anchor_orig), "初始横幅锚点和位置不一致")
    anchor.set_property("currentIndex", 1 - anchor_orig)
    check(wait_for(lambda: anchor_matches(1 - anchor_orig), timeout=3.0), "切换横幅位置后布局没有变化")
    anchor.set_property("currentIndex", anchor_orig)
    check(wait_for(lambda: anchor_matches(anchor_orig), timeout=3.0), "恢复横幅位置失败")

    growth.set_property("currentIndex", 1 - growth_orig)
    check(wait_for(lambda: int(growth.properties().get("currentIndex")) == 1 - growth_orig), "横幅增长方向没有切换")
finally:
    anchor.set_property("currentIndex", anchor_orig)
    growth.set_property("currentIndex", growth_orig)
    time.sleep(0.3)
print("横幅位置与增长方向正常")

# --- 6. 其它外观控件存在性 -------------------------------------------------
for suffix in ("settings-custom-tooltip", "settings-cursor-enabled", "settings-cursor-size", "settings-window-size"):
    suffix_widget(suffix)
print("RIBBON GALLERY OK")
