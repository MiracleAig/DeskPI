#pragma once
#ifndef Q_MOC_RUN
#include <QQuickItem>
// Repeater delegates belong to the visual tree, not necessarily the QObject
// ownership subtree. Traverse childItems so tests inspect the actual live UI.
inline QQuickItem *quickChild(QQuickItem *root, const QString &name) {
    if (!root)
        return nullptr;
    if (root->objectName() == name)
        return root;
    for (auto *child : root->childItems())
        if (auto *found = quickChild(child, name))
            return found;
    return nullptr;
}

#endif
