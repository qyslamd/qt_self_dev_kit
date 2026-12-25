"""样式表外观探针：左侧分类列表与右侧堆叠页切换、各分类展示页内容与交互。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402

CATEGORIES = [
    "树控件", "表格", "列表", "按钮", "勾选", "输入", "容器",
    "文本", "菜单与栏", "进度与滑块", "滚动条", "选项卡", "窗口",
]
PAGE_ALIASES = [
    "tree_style_page", "table_style_page", "list_style_page", "button_style_page",
    "check_style_page", "input_style_page", "container_style_page", "label_style_page",
    "menu_style_page", "progress_style_page", "scrollbar_style_page", "tab_style_page",
    "widget_style_page",
]


def walk(items):
    for item in items:
        yield item
        for child in walk(item.items):
            yield child


client = funq_common.connect()
funq_common.ensure_page(client, "样式表外观")
time.sleep(0.6)

page = client.widget(alias="stylesheet_page", wait_active=False)
check(page.properties().get("objectName") == "stylesheet-page", "样式表外观页没有打开")

nav_panel = client.widget(alias="stylesheet_nav_panel", wait_active=False)
check(int(nav_panel.properties().get("width", 0)) > 0, "左侧分类面板尺寸异常")
nav_list = client.widget(alias="stylesheet_nav_list", wait_active=False)
nav_texts = [item.value for item in nav_list.model().items().items]
check(nav_texts == CATEGORIES, "左侧分类列表内容不对: %r" % nav_texts)

stack = client.widget(alias="stylesheet_stack", wait_active=False)
check(int(stack.properties().get("count", 0)) == len(CATEGORIES),
      "右侧堆叠页数量不对: %r" % stack.properties().get("count"))
check(int(stack.properties().get("currentIndex", -1)) == 0, "右侧初始页不是树控件")


def select_category(title, index):
    item = next(item for item in nav_list.model().items().items if item.value == title)
    nav_list.click_item(item)
    check(wait_for(lambda: int(stack.properties().get("currentIndex", -1)) == index, timeout=3.0),
          "点击左侧「%s」后右侧没有切换: %r" % (title, stack.properties().get("currentIndex")))
    style_page = client.widget(alias=PAGE_ALIASES[index], wait_active=False)
    check(wait_for(lambda: bool(style_page.properties().get("visible")), timeout=3.0),
          "%s 页没有显示" % title)
    time.sleep(0.15)
    return style_page


# --- 1. 树控件页：QTreeWidget 与 QTreeView 的层级数据、斑马纹与勾选态 ----------
tree_widget = client.widget(alias="stylesheet_tree_widget", wait_active=False)
check(bool(tree_widget.properties().get("alternatingRowColors")), "QTreeWidget 未启用斑马纹")
check(int(tree_widget.properties().get("columnCount", 0)) == 2, "QTreeWidget 列数不是 2")
check(int(tree_widget.properties().get("topLevelItemCount", 0)) == 3,
      "QTreeWidget 顶层节点数量不对: %r" % tree_widget.properties().get("topLevelItemCount"))
widget_items = list(walk(tree_widget.model().items().items))
widget_values = [item.value for item in widget_items]
for text in ("界面控件", "按钮", "输入框", "树控件", "数据展示", "表格", "反馈提示", "Toast", "Banner"):
    check(text in widget_values, "QTreeWidget 缺少节点: %s" % text)
checked = next(item for item in widget_items if item.value == "树控件")
check(checked.check_state == "checked" and checked.is_checked, "QTreeWidget 勾选态不对: %r" % checked.check_state)
tree_widget.click_item(next(item for item in widget_items if item.value == "输入框"))
time.sleep(0.3)
check(bool(tree_widget.properties().get("visible")), "点击 QTreeWidget 节点后控件不可见")

tree_view = client.widget(alias="stylesheet_tree_view", wait_active=False)
check(bool(tree_view.properties().get("alternatingRowColors")), "QTreeView 未启用斑马纹")
check(int(tree_view.properties().get("minimumHeight", 0)) >= 300, "QTreeView 高度过小")
check(int(tree_view.properties().get("selectionMode", 0)) == 1, "QTreeView 选中模式不是单选")
view_items = list(walk(tree_view.model().items().items))
view_values = [item.value for item in view_items]
for text in ("界面控件", "按钮", "树控件", "QTreeWidget / QTreeView", "数据展示", "反馈提示", "状态横幅"):
    check(text in view_values, "QTreeView 缺少节点: %s" % text)
view_checked = next(item for item in view_items if item.value == "界面控件")
check(view_checked.check_state == "checked" and view_checked.is_checked,
      "QTreeView 勾选态不对: %r" % view_checked.check_state)
tree_view.click_item(next(item for item in view_items if item.value == "按钮"))
time.sleep(0.3)
check(bool(tree_view.properties().get("visible")), "点击 QTreeView 节点后控件不可见")
print("树控件页正常")

# --- 2. 表格页：QTableWidget 与 QTableView 的单元格内容与交互 ------------------
select_category("表格", 1)
table_widget = client.widget(alias="stylesheet_table_widget", wait_active=False)
check(bool(table_widget.properties().get("alternatingRowColors")), "QTableWidget 未启用斑马纹")
widget_cells = table_widget.model().items().items
check(len(widget_cells) == 20, "QTableWidget 单元格数量不对: %d" % len(widget_cells))
widget_pairs = {(item.row, item.column): item.value for item in widget_cells}
check(widget_pairs.get((0, 0)) == "Md3Button" and widget_pairs.get((0, 3)) == "圆角按钮",
      "QTableWidget 首行内容不对: %r" % widget_pairs.get((0, 0)))
check(widget_pairs.get((4, 0)) == "QTableWidget" and widget_pairs.get((4, 3)) == "表格控件",
      "QTableWidget 末行内容不对: %r" % widget_pairs.get((4, 0)))
table_widget.click_item(next(item for item in widget_cells if item.row == 4 and item.column == 0))
time.sleep(0.3)
check(bool(table_widget.properties().get("visible")), "点击 QTableWidget 单元格后控件不可见")

table_view = client.widget(alias="stylesheet_table_view", wait_active=False)
check(bool(table_view.properties().get("alternatingRowColors")), "QTableView 未启用斑马纹")
view_cells = table_view.model().items().items
check(len(view_cells) == 15, "QTableView 单元格数量不对: %d" % len(view_cells))
view_pairs = {(item.row, item.column): item.value for item in view_cells}
check(view_pairs.get((0, 0)) == "QTreeWidget" and view_pairs.get((0, 2)) == "层级列表",
      "QTableView 首行内容不对: %r" % view_pairs.get((0, 0)))
check(view_pairs.get((4, 0)) == "QStandardItemModel" and view_pairs.get((4, 2)) == "标准项模型",
      "QTableView 末行内容不对: %r" % view_pairs.get((4, 0)))
table_view.click_item(next(item for item in view_cells if item.row == 3 and item.column == 0))
time.sleep(0.3)
check(bool(table_view.properties().get("visible")), "点击 QTableView 单元格后控件不可见")
print("表格页正常")

# --- 3. 列表页：QListView / QListWidget --------------------------------------
select_category("列表", 2)
list_view = client.widget(alias="stylesheet_list_view", wait_active=False)
check(bool(list_view.properties().get("alternatingRowColors")), "QListView 未启用斑马纹")
list_view_items = list(list_view.model().items().items)
check(len(list_view_items) == 6, "QListView 条目数量不对: %d" % len(list_view_items))
check("样式表外观" in [item.value for item in list_view_items], "QListView 缺少条目")
list_widget = client.widget(alias="stylesheet_list_widget", wait_active=False)
check(bool(list_widget.properties().get("alternatingRowColors")), "QListWidget 未启用斑马纹")
list_widget_items = list(list_widget.model().items().items)
check(len(list_widget_items) == 6, "QListWidget 条目数量不对: %d" % len(list_widget_items))
check(int(list_widget.properties().get("currentRow", -1)) == 2,
      "QListWidget 当前行不对: %r" % list_widget.properties().get("currentRow"))
print("列表页正常")

# --- 4. 按钮页：QPushButton / QToolButton / QDialogButtonBox ------------------
select_category("按钮", 3)
push_button = client.widget(alias="stylesheet_push_button", wait_active=False)
check(push_button.properties().get("text") == "主按钮", "QPushButton 文案不对")
tool_button = client.widget(alias="stylesheet_tool_button", wait_active=False)
check(tool_button.properties().get("text") == "工具按钮", "QToolButton 文案不对")
tool_button_checked = client.widget(alias="stylesheet_tool_button_checked", wait_active=False)
check(bool(tool_button_checked.properties().get("checked")), "QToolButton 选中态不对: %r" %
      tool_button_checked.properties().get("checked"))
print("按钮页正常")

# --- 5. 勾选页：QCheckBox / QRadioButton 状态 --------------------------------
select_category("勾选", 4)
check_box = client.widget(alias="stylesheet_check_box", wait_active=False)
check(not bool(check_box.properties().get("checked")), "QCheckBox 默认不应选中")
check_box_checked = client.widget(alias="stylesheet_check_box_checked", wait_active=False)
check(bool(check_box_checked.properties().get("checked")), "QCheckBox 已选中态不对")
check_box_partial = client.widget(alias="stylesheet_check_box_partial", wait_active=False)
check(bool(check_box_partial.properties().get("tristate")), "QCheckBox 半选未开启三态")
radio_first = client.widget(alias="stylesheet_radio_button_first", wait_active=False)
check(bool(radio_first.properties().get("checked")), "QRadioButton 默认选中项不对")
print("勾选页正常")

# --- 6. 输入页：QLineEdit / QComboBox / 微调框 / 多行文本 ----------------------
select_category("输入", 5)
line_edit = client.widget(alias="stylesheet_line_edit", wait_active=False)
check(line_edit.properties().get("placeholderText") == "请输入内容", "QLineEdit 占位文案不对")
cell_edit = client.widget(alias="stylesheet_line_edit_cell", wait_active=False)
check(cell_edit.properties().get("text") == "单元格编辑器", "QLineEdit cellEditor 文本不对")
combo = client.widget(alias="stylesheet_combo_box_selected", wait_active=False)
check(int(combo.properties().get("count", 0)) == 3, "QComboBox 选项数不对")
check(int(combo.properties().get("currentIndex", -1)) == 1, "QComboBox 当前选项不对")
spin = client.widget(alias="stylesheet_spin_box", wait_active=False)
check(int(spin.properties().get("value", -1)) == 42, "QSpinBox 初值不对")
text_edit = client.widget(alias="stylesheet_text_edit", wait_active=False)
check("QTextEdit" in (text_edit.properties().get("plainText") or ""), "QTextEdit 文本不对")
print("输入页正常")

# --- 7. 容器页：滚动区 / 分割器 / homeCard / BannerBar ------------------------
select_category("容器", 6)
scroll_area = client.widget(alias="stylesheet_scroll_area", wait_active=False)
check(bool(scroll_area.properties().get("widgetResizable")), "QScrollArea 未启用自适应")
home_card = client.widget(alias="stylesheet_home_card", wait_active=False)
check(bool(home_card.properties().get("visible")), "homeCard 信息卡片不可见")
splitter = client.widget(alias="stylesheet_splitter", wait_active=False)
check(bool(splitter.properties().get("visible")), "QSplitter 不可见")
banner_text = client.widget(alias="stylesheet_banner_info_text", wait_active=False)
check("信息横幅" in (banner_text.properties().get("text") or ""), "BannerBar 文案不对")
print("容器页正常")

# --- 8. 文本页：QLabel 基础态与动态角色 ---------------------------------------
select_category("文本", 7)
label_default = client.widget(alias="stylesheet_label_default", wait_active=False)
check("默认文本" in (label_default.properties().get("text") or ""), "QLabel 默认文本不对")
label_error = client.widget(alias="stylesheet_label_error", wait_active=False)
check("错误提示" in (label_error.properties().get("text") or ""), "QLabel 错误角色文本不对")
label_failed = client.widget(alias="stylesheet_label_check_failed", wait_active=False)
check("失败" in (label_failed.properties().get("text") or ""), "QLabel 自检失败文本不对")
print("文本页正常")

# --- 9. 菜单与栏：QMenuBar / QToolBar / QStatusBar ---------------------------
select_category("菜单与栏", 8)
menu_bar = client.widget(alias="stylesheet_menu_bar", wait_active=False)
check(bool(menu_bar.properties().get("visible")), "QMenuBar 不可见")
menu_popup = client.widget(alias="stylesheet_menu_popup_button", wait_active=False)
check(menu_popup.properties().get("text") == "弹出 QMenu 预览", "弹出菜单按钮文案不对")
tool_bar = client.widget(alias="stylesheet_tool_bar", wait_active=False)
check(bool(tool_bar.properties().get("visible")), "QToolBar 不可见")
status_bar = client.widget(alias="stylesheet_status_bar", wait_active=False)
check(bool(status_bar.properties().get("visible")), "QStatusBar 不可见")
print("菜单与栏页正常")

# --- 10. 进度与滑块：QProgressBar / QSlider ----------------------------------
select_category("进度与滑块", 9)
progress_bar = client.widget(alias="stylesheet_progress_bar", wait_active=False)
check(int(progress_bar.properties().get("value", -1)) == 35, "QProgressBar 初值不对")
progress_disabled = client.widget(alias="stylesheet_progress_bar_disabled", wait_active=False)
check(not bool(progress_disabled.properties().get("enabled")), "QProgressBar 禁用态不对")
slider_h = client.widget(alias="stylesheet_slider_horizontal", wait_active=False)
check(int(slider_h.properties().get("value", -1)) == 35, "水平 QSlider 初值不对")
slider_v = client.widget(alias="stylesheet_slider_vertical", wait_active=False)
check(int(slider_v.properties().get("value", -1)) == 60, "垂直 QSlider 初值不对")
print("进度与滑块页正常")

# --- 11. 滚动条页：QScrollBar 垂直与水平 --------------------------------------
select_category("滚动条", 10)
scrollbar_v = client.widget(alias="stylesheet_scrollbar_vertical", wait_active=False)
check(int(scrollbar_v.properties().get("value", -1)) == 35, "垂直 QScrollBar 初值不对")
scrollbar_h = client.widget(alias="stylesheet_scrollbar_horizontal", wait_active=False)
check(int(scrollbar_h.properties().get("value", -1)) == 55, "水平 QScrollBar 初值不对")
print("滚动条页正常")

# --- 12. 选项卡页：QTabWidget / QTabBar --------------------------------------
select_category("选项卡", 11)
tab_widget = client.widget(alias="stylesheet_tab_widget", wait_active=False)
check(int(tab_widget.properties().get("count", 0)) == 3, "QTabWidget 页签数不对")
check(int(tab_widget.properties().get("currentIndex", -1)) == 0, "QTabWidget 初始页签不对")
tab_widget.set_property("currentIndex", 2)
check(wait_for(lambda: int(tab_widget.properties().get("currentIndex", -1)) == 2, timeout=3.0),
      "QTabWidget 切换页签失败")
print("选项卡页正常")

# --- 13. 窗口页：QGraphicsView / QStackedWidget / QMainWindow::separator ------
select_category("窗口", 12)
stacked = client.widget(alias="stylesheet_stacked_widget", wait_active=False)
check(int(stacked.properties().get("count", 0)) == 2, "QStackedWidget 页数不对")
check(int(stacked.properties().get("currentIndex", -1)) == 0, "QStackedWidget 初始页不对")
stacked.set_property("currentIndex", 1)
check(wait_for(lambda: int(stacked.properties().get("currentIndex", -1)) == 1, timeout=3.0),
      "QStackedWidget 切换失败")
graphics_view = client.widget(alias="stylesheet_graphics_view", wait_active=False)
check(bool(graphics_view.properties().get("visible")), "QGraphicsView 不可见")
print("窗口页正常")

# --- 14. 点回树控件项，确认左右联动可反复切换 --------------------------------
select_category("树控件", 0)
print("分类列表切换正常")

print("STYLESHEET OK")
