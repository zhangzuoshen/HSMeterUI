#include "LaneLineItem.h"

#include <QByteArray>
#include <QColor>
#include <QMatrix4x4>
#include <QSGGeometryNode>
#include <QSGMaterial>
#include <QSGMaterialShader>
#include <QSGRendererInterface>
#include <cstring>

// std140 layout shared with shaders/lane.vert & lane.frag
struct UniformBlock {
    float matrix[16];  // 0..63 (mat4, column-major)
    float opacity;     // 64
    float pad[3];      // 68..79
    float color[4];    // 80..95
    float params[4];   // 96..111: dashOn, dashPeriod, fadeStart, confidence
};
static_assert(sizeof(UniformBlock) == 112, "std140 UBO layout mismatch");

class LaneMaterial;

class LaneShader : public QSGMaterialShader
{
public:
    LaneShader();
    bool updateUniformData(RenderState &state, QSGMaterial *newMaterial,
                           QSGMaterial *oldMaterial) override;
};

class LaneMaterial : public QSGMaterial
{
public:
    LaneMaterial() { setFlag(QSGMaterial::Blending); }
    QSGMaterialType *type() const override { static QSGMaterialType t; return &t; }
    QSGMaterialShader *createShader(QSGRendererInterface::RenderMode) const override
    {
        return new LaneShader;
    }
    QColor color() const { return m_color; }
    void setColor(const QColor &c) { m_color = c; }
    float confidence() const { return m_confidence; }
    void setConfidence(float c) { m_confidence = c; }

private:
    QColor m_color;
    float m_confidence = 1.0f;
};

LaneShader::LaneShader()
{
    setShaderFileName(VertexStage, QStringLiteral(":/shaders/lane.vert.qsb"));
    setShaderFileName(FragmentStage, QStringLiteral(":/shaders/lane.frag.qsb"));
}

bool LaneShader::updateUniformData(RenderState &state, QSGMaterial *newMaterial,
                                   QSGMaterial *oldMaterial)
{
    Q_UNUSED(oldMaterial);
    QByteArray *buf = state.uniformData();
    if (!buf || buf->size() < int(sizeof(UniformBlock))) return false;

    auto *mat = static_cast<LaneMaterial *>(newMaterial);
    const QColor c = mat->color();
    UniformBlock ub;
    std::memcpy(ub.matrix, state.combinedMatrix().constData(), sizeof(ub.matrix));
    ub.opacity = state.opacity();
    ub.pad[0] = ub.pad[1] = ub.pad[2] = 0.0f;
    ub.color[0] = float(c.redF());
    ub.color[1] = float(c.greenF());
    ub.color[2] = float(c.blueF());
    ub.color[3] = float(c.alphaF());
    ub.params[0] = 0.45f;             // dash duty cycle
    ub.params[1] = 6.0f;              // dash period [m]
    ub.params[2] = 0.55f;             // far-end fade start [0..1]
    ub.params[3] = mat->confidence(); // detection confidence
    std::memcpy(buf->data(), &ub, sizeof(ub));
    return true;
}

LaneLineItem::LaneLineItem(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(QQuickItem::ItemHasContents, true);
}

void LaneLineItem::setModel(InstrumentModel *model)
{
    if (m_model == model) return;
    if (m_model) disconnect(m_model, nullptr, this, nullptr);
    m_model = model;
    if (m_model) {
        connect(m_model, &InstrumentModel::laneFrameChanged, this, [this] { update(); });
    }
    emit modelChanged();
    update();
}

const QSGGeometry::AttributeSet &LaneLineItem::attributeSet()
{
    static const QSGGeometry::Attribute attrs[] = {
        QSGGeometry::Attribute::create(0, 2, QSGGeometry::FloatType, true),  // position
        QSGGeometry::Attribute::create(1, 2, QSGGeometry::FloatType, false), // (t, signed dash distance)
        QSGGeometry::Attribute::create(2, 2, QSGGeometry::FloatType, false)  // (edge ±1, true half width px)
    };
    static const QSGGeometry::AttributeSet set = { 3, sizeof(Vertex), attrs };
    return set;
}

QSGNode *LaneLineItem::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *)
{
    auto *node = static_cast<QSGGeometryNode *>(oldNode);
    if (!node) {
        node = new QSGGeometryNode;
        auto *geo = new QSGGeometry(attributeSet(), MaxLines * MaxPoints * 2,
                                    MaxLines * (MaxPoints - 1) * 6);
        geo->setDrawingMode(QSGGeometry::DrawTriangles);
        geo->setVertexDataPattern(QSGGeometry::StreamPattern);
        geo->setIndexDataPattern(QSGGeometry::StreamPattern);
        node->setGeometry(geo);
        node->setMaterial(new LaneMaterial);
        node->setFlag(QSGNode::OwnsGeometry, true);
        node->setFlag(QSGNode::OwnsMaterial, true);
    }

    hs::LaneFrame frame;
    if (m_model) {
        m_model->copyLaneFrame(&frame);
    } else {
        frame.color = QColor(110, 165, 210, 140);
    }

    auto *mat = static_cast<LaneMaterial *>(node->material());
    mat->setColor(frame.color);
    mat->setConfidence(frame.status == hs::LaneStatus::Lost ? 0.0f
                                                            : qMax(0.25f, frame.confidence));
    fillVertices(node->geometry(), frame);
    node->markDirty(QSGNode::DirtyGeometry | QSGNode::DirtyMaterial);
    return node;
}

void LaneLineItem::fillVertices(QSGGeometry *geo, const hs::LaneFrame &frame)
{
    auto *verts = static_cast<Vertex *>(geo->vertexData());
    auto *idx = geo->indexDataAsUShort();
    const float w = float(width()), h = float(height());

    if (w < 2.0f || h < 2.0f || frame.status == hs::LaneStatus::Lost
        || frame.status == hs::LaneStatus::Fault) {
        geo->setVertexCount(0);
        geo->setIndexCount(0);
        return;
    }

    // Perspective projection: near z=2 maps to ~0.78h, far z=82 to ~0.12h
    const float focal = w * 0.62f;
    const float cx = w * 0.5f;
    const float horizon = h * 0.08f;
    const float kY = h * 3.3f;
    constexpr float zOffset = 2.7f;

    int vc = 0, ic = 0;
    for (int li = 0; li < frame.lines.size() && li < MaxLines; ++li) {
        const hs::LaneLine &line = frame.lines[li];
        const int n = qMin<int>(line.points.size(), MaxPoints);
        if (n < 2) continue;
        const int base = vc;
        for (int i = 0; i < n; ++i) {
            const float x = line.points[i].x;
            const float z = line.points[i].z;
            const float denom = z + zOffset;
            const float sx = cx + x * focal / denom;
            const float sy = horizon + kY / denom;
            const float halfW = qBound(1.0f, 0.085f * focal / denom, 6.0f);
            const float outerHalf = halfW + 1.5f; // 1.5 px padding for shader edge AA
            const float t = qBound(0.0f, (z - 2.0f) / 81.0f, 1.0f);
            const float dash = line.dashed ? -z : z; // negative means dashed (abs = z in meters)
            verts[vc++] = { sx - outerHalf, sy, t, dash, -1.0f, halfW };
            verts[vc++] = { sx + outerHalf, sy, t, dash, +1.0f, halfW };
        }
        for (int i = 0; i < n - 1; ++i) {
            const quint16 a = quint16(base + i * 2);
            const quint16 b = quint16(a + 1);
            const quint16 c = quint16(a + 2);
            const quint16 d = quint16(a + 3);
            idx[ic++] = a; idx[ic++] = b; idx[ic++] = c;
            idx[ic++] = b; idx[ic++] = d; idx[ic++] = c;
        }
    }

    geo->setVertexCount(vc);
    geo->setIndexCount(ic);
    geo->markVertexDataDirty();
    geo->markIndexDataDirty();
}
