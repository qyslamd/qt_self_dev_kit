#ifndef QWIDGET_NEW_UI_UI_SIDEBAR_SIDEBAR_H_
#define QWIDGET_NEW_UI_UI_SIDEBAR_SIDEBAR_H_

#include <QFrame>

class QButtonGroup;
class QVBoxLayout;

// 左侧导航栏：品牌、导航项、底部升级卡。
// 导航项互斥选中，切换时发 NavigationChanged(index)。
class SideBar : public QFrame {
    Q_OBJECT
public:
    explicit SideBar(QWidget* parent = nullptr);

    // object_name 要唯一：funq 的控件路径按 objectName 定位
    void AddNavItem(const QString& icon_path, const QString& text, const QString& object_name);
    void SetCurrentIndex(int index);

Q_SIGNALS:
    void NavigationChanged(int index);

private:
    QWidget* CreatePromoCard();

    QVBoxLayout* nav_layout_ = nullptr;
    QButtonGroup* nav_group_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_UI_SIDEBAR_SIDEBAR_H_
