#ifndef QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_DOCS_NAVIGATION_HISTORY_H_
#define QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_DOCS_NAVIGATION_HISTORY_H_

#include <QString>
#include <QVector>

// 文档阅读历史：只存目标路径与锚点，滚动位置由查看器按路径另存。
class DocsNavigationHistory {
public:
    struct Entry {
        QString path;
        QString anchor;
    };

    void Clear() {
        entries_.clear();
        index_ = -1;
    }

    // 连续相同的目标不重复入栈；新导航会截断前进分支。
    void Push(const QString& path, const QString& anchor) {
        if (index_ >= 0 && index_ < entries_.size()) {
            const Entry& current = entries_.at(index_);
            if (current.path == path && current.anchor == anchor) {
                return;
            }
        }
        while (entries_.size() > index_ + 1) {
            entries_.removeLast();
        }
        entries_.append(Entry{path, anchor});
        index_ = entries_.size() - 1;
    }

    bool CanGoBack() const { return index_ > 0; }
    bool CanGoForward() const { return index_ >= 0 && index_ + 1 < entries_.size(); }

    const Entry* GoBack() {
        if (!CanGoBack()) {
            return nullptr;
        }
        --index_;
        return &entries_.at(index_);
    }

    const Entry* GoForward() {
        if (!CanGoForward()) {
            return nullptr;
        }
        ++index_;
        return &entries_.at(index_);
    }

private:
    QVector<Entry> entries_;
    int index_ = -1;
};

#endif  // QWIDGET_NEW_UI_SRC_APP_WIDGETS_HELP_DOCS_NAVIGATION_HISTORY_H_
