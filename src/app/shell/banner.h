#ifndef QWIDGET_NEW_UI_SHELL_BANNER_H_
#define QWIDGET_NEW_UI_SHELL_BANNER_H_

#include <QFrame>
#include <QHash>
#include <QList>
#include <QString>
#include <QVector>
#include <QWidget>
#include <functional>

class QLabel;
class QVBoxLayout;

enum class BannerKind {
    kInfo,     // 普通状态
    kWarning,  // 需要留意的状态（比如正在被外部控制）
    kAction,   // 需要用户动手（比如重启提示）
};

// 新横幅加在组内的哪一端：与锚点无关，只管先后
enum class BannerGrowth {
    kDown,  // 新的排在下面
    kUp,    // 新的排在上面
};

// 锚点决定横幅组贴在内容列顶部还是底部
enum class BannerAnchor {
    kTop,
    kBottom,
};

struct BannerAction {
    QString text;
    // 按钮的 objectName；留空时用「横幅 id-action-序号」
    QString object_name;
    std::function<void()> on_clicked;
};

struct BannerSpec {
    QString id;  // upsert 键，同时作为横幅的 objectName
    QString text;
    BannerKind kind = BannerKind::kInfo;
    QList<BannerAction> actions;
};

QString BannerKindName(BannerKind kind);

// 一条横幅：一行文字 + 可选按钮，配色由 objectName 与 bannerKind 属性决定
class BannerBar : public QFrame {
    Q_OBJECT
public:
    explicit BannerBar(const BannerSpec& spec, QWidget* parent = nullptr);
    // 更新文字、种类与 objectName；动作按钮在创建时固定
    void Apply(const BannerSpec& spec);
    QString Id() const { return spec_.id; }

private:
    BannerSpec spec_;
    QLabel* text_ = nullptr;
};

// 横幅容器：负责增删、排序、空时隐藏；本身不关心放在内容列哪一头
class BannerHost : public QWidget {
    Q_OBJECT
public:
    explicit BannerHost(QWidget* parent = nullptr);

    // 同 id 再调就是更新，位置不变
    void AddOrUpdate(const BannerSpec& spec);
    void Remove(const QString& id);
    void SetGrowth(BannerGrowth growth);
    // 横幅内容自身的边距：和页面卡片的左右留白对齐
    void SetContentMargins(const QMargins& margins);
    bool HasBanners() const { return !specs_.isEmpty(); }

signals:
    // 增删或清空后发出：外层据此重算页面栈的留白
    void changed();

private:
    void RebuildOrder();

    QVBoxLayout* layout_ = nullptr;
    QVector<BannerSpec> specs_;
    QHash<QString, BannerBar*> bars_;
    BannerGrowth growth_ = BannerGrowth::kDown;
};

#endif  // QWIDGET_NEW_UI_SHELL_BANNER_H_
