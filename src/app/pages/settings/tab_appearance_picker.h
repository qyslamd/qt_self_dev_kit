#ifndef QWIDGET_NEW_UI_PAGES_SETTINGS_TAB_APPEARANCE_PICKER_H_
#define QWIDGET_NEW_UI_PAGES_SETTINGS_TAB_APPEARANCE_PICKER_H_

#include <QGroupBox>
#include <QString>
#include <QStringList>
#include <QVector>

class QAbstractButton;

// 标签外观选择：QGroupBox 标题 + 横向排列的预览卡片。
// 每张卡片用 QPainter 调真实 TabAppearance 画一组示例标签，选中卡片描强调色边；
// 对外暴露 currentIndex / count / currentText 属性，方便设置页与 funq 使用。
class TabAppearancePicker : public QGroupBox {
    Q_OBJECT
    Q_PROPERTY(int currentIndex READ CurrentIndex WRITE SetCurrentIndex NOTIFY CurrentIndexChanged)
    Q_PROPERTY(int count READ Count)
    Q_PROPERTY(QString currentText READ CurrentText)
public:
    explicit TabAppearancePicker(QWidget* parent = nullptr);

    int CurrentIndex() const { return current_index_; }
    void SetCurrentIndex(int index);
    int Count() const { return buttons_.size(); }
    QString CurrentText() const;
    QString SettingAt(int index) const;
    int IndexOfSetting(const QString& setting) const;

signals:
    void CurrentIndexChanged(int index);

private:
    QVector<QAbstractButton*> buttons_;
    QStringList names_;
    QStringList settings_;
    int current_index_ = -1;
};

#endif  // QWIDGET_NEW_UI_PAGES_SETTINGS_TAB_APPEARANCE_PICKER_H_
