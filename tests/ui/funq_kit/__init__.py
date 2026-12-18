"""funq_kit：可复用的 funq 探针辅助包。

提供连接、控件树展开、等待/断言、滚动与下拉等通用操作，以及通用 launcher。
应用自己的页面导航、别名表和探针脚本留在应用仓库里。
"""

from .session import connect, flatten, wait_for, check  # noqa: F401
from .widgets import scroll_into_view, select_combo_row  # noqa: F401
