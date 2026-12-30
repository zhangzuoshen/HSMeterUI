#pragma once

#include "InstrumentModel.h"
#include <QQuickItem>
#include <QSGGeometry>
#include <QSGNode>
#include <QtQml/qqml.h>

class LaneLineItem : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit LaneLineItem(QQuickItem *parent = nullptr);

    Q_PROPERTY(InstrumentModel *model READ model WRITE setModel NOTIFY modelChanged)
    InstrumentModel *model() const { return m_model; }
    void setModel(InstrumentModel *model);

signals:
    void modelChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *data) override;

private:
    struct Vertex { float x, y, t, dash, edge, halfW; };
    static const QSGGeometry::AttributeSet &attributeSet();
    void fillVertices(QSGGeometry *geometry, const hs::LaneFrame &frame);

    static constexpr int MaxLines = hs::kMaxLaneLines;
    static constexpr int MaxPoints = hs::kMaxLanePoints;
    InstrumentModel *m_model = nullptr;
};
