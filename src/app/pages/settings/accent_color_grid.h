#ifndef QWIDGET_NEW_UI_PAGES_SETTINGS_ACCENT_COLOR_GRID_H_
#define QWIDGET_NEW_UI_PAGES_SETTINGS_ACCENT_COLOR_GRID_H_

#include <QGroupBox>
#include <QString>
#include <QStringList>
#include <QVector>

class QAbstractButton;

// 主题色色块网格：QGroupBox 标题 + 9 列 QGridLayout 色块 + 自定义颜色入口。
// 色块是自绘的 QAbstractButton，选中态画外圈和对比色勾选标记；
// 对外暴露 currentIndex / currentHex / count / currentText 属性，方便设置页与 funq 使用。
// currentIndex 为 -1 表示当前是自定义颜色，不会计入 count。
class AccentColorGrid : public QGroupBox {
    Q_OBJECT
    Q_PROPERTY(int currentIndex READ CurrentIndex WRITE SetCurrentIndex NOTIFY CurrentIndexChanged)
    Q_PROPERTY(QString currentHex READ CurrentHex WRITE SetCurrentHex NOTIFY CurrentHexChanged)
    Q_PROPERTY(int count READ Count)
    Q_PROPERTY(QString currentText READ CurrentText)
public:
    explicit AccentColorGrid(QWidget* parent = nullptr);

    int CurrentIndex() const { return current_index_; }
    void SetCurrentIndex(int index);
    void SetCurrentHex(const QString& hex);
    int Count() const { return buttons_.size(); }
    QString CurrentText() const;
    QString CurrentHex() const { return current_hex_; }
    QString HexAt(int index) const;
    int IndexOfHex(const QString& hex) const;

signals:
    void CurrentIndexChanged(int index);
    void CurrentHexChanged(const QString& hex);
    // 用户点击"自定义颜色..."，由设置页弹出颜色选择对话框
    void CustomColorRequested();

private:
    void UpdateCustomButton();

    QVector<QAbstractButton*> buttons_;
    QAbstractButton* custom_button_ = nullptr;
    QStringList names_;
    QStringList hexes_;
    int current_index_ = -1;
    QString current_hex_;
};

#endif  // QWIDGET_NEW_UI_PAGES_SETTINGS_ACCENT_COLOR_GRID_H_
