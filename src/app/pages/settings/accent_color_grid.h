#ifndef QWIDGET_NEW_UI_PAGES_SETTINGS_ACCENT_COLOR_GRID_H_
#define QWIDGET_NEW_UI_PAGES_SETTINGS_ACCENT_COLOR_GRID_H_

#include <QGroupBox>
#include <QString>
#include <QStringList>
#include <QVector>

class QAbstractButton;

// 强调色色块网格：QGroupBox 标题 + 9 列 QGridLayout 色块。
// 色块是自绘的 QAbstractButton，选中态画外圈和对比色勾选标记；
// 对外暴露 currentIndex / count / currentText 属性，方便设置页与 funq 使用。
class AccentColorGrid : public QGroupBox {
    Q_OBJECT
    Q_PROPERTY(int currentIndex READ CurrentIndex WRITE SetCurrentIndex NOTIFY CurrentIndexChanged)
    Q_PROPERTY(int count READ Count)
    Q_PROPERTY(QString currentText READ CurrentText)
public:
    explicit AccentColorGrid(QWidget* parent = nullptr);

    int CurrentIndex() const { return current_index_; }
    void SetCurrentIndex(int index);
    int Count() const { return buttons_.size(); }
    QString CurrentText() const;
    QString CurrentHex() const;
    QString HexAt(int index) const;
    int IndexOfHex(const QString& hex) const;

signals:
    void CurrentIndexChanged(int index);

private:
    QVector<QAbstractButton*> buttons_;
    QStringList names_;
    QStringList hexes_;
    int current_index_ = -1;
};

#endif  // QWIDGET_NEW_UI_PAGES_SETTINGS_ACCENT_COLOR_GRID_H_
