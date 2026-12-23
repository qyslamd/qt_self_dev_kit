#ifndef QWIDGET_NEW_UI_NO_SHADOW_QCOMBOBOX_H_
#define QWIDGET_NEW_UI_NO_SHADOW_QCOMBOBOX_H_

#include "qt_self_dev_kit_export.h"

#include <QComboBox>

// 去掉下拉弹窗的系统阴影与窗框：不然 QSS 给弹窗画的圆角外面会有一圈
// 方形灰边，圆角看着是"缺一块"
class QT_SELF_DEV_KIT_API NoShadowQComboBox : public QComboBox {
    Q_OBJECT
public:
    explicit NoShadowQComboBox(QWidget* parent = nullptr);

    void showPopup() override;

private:
    void ApplyPopupStyle();
};

#endif  // QWIDGET_NEW_UI_NO_SHADOW_QCOMBOBOX_H_
