// SPDX-License-Identifier: MIT
#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QPointer>
#include <QQuickItem>
#include <QSGGeometry>
#include <QVariantMap>
#include <QVector>

#include <vector>

class CavaSource;

// Draws the spectrum straight into the scene graph as one vertex-coloured
// triangle mesh (single draw call, no shaders to compile, no offscreen pass).
// Repaints only when the data actually changes, so silence costs nothing.
class SpectrumItem : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(CavaSource *source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(QVariantMap settings READ settings WRITE setSettings NOTIFY settingsChanged)

public:
    enum Style { Bars = 0, Blocks, Line, Filled };
    enum Align { Bottom = 0, Top, Center };
    enum HMode { Normal = 0, Reversed, BassCenter, BassEdges };
    enum ColorMode { Solid = 0, HGradient, VGradient, Rainbow, Intensity };

    explicit SpectrumItem(QQuickItem *parent = nullptr);

    CavaSource *source() const { return m_source; }
    void setSource(CavaSource *s);
    QVariantMap settings() const { return m_settingsMap; }
    void setSettings(const QVariantMap &m);

Q_SIGNALS:
    void sourceChanged();
    void settingsChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;
    void geometryChange(const QRectF &n, const QRectF &o) override;

private:
    struct RGBA {
        float r, g, b, a;
    };
    struct Params {
        int style = Bars, align = Bottom, hmode = Normal, colorMode = Rainbow;
        float spacing = 2, radius = 2, lineWidth = 2, blockHeight = 3, blockGap = 1;
        float heightScale = 1, minHeight = 0, fillOpacity = 0.35f, edgeFade = 0;
        bool peaks = false;
        float peakHeight = 2, peakFall = 0.6f, peakHold = 0.25f;
        bool smooth = true, useColor3 = true;
        float hueSpeed = 0, rbStart = 270, rbSpan = 360, rbSat = 0.7f, rbVal = 1;
        bool glow = false;
        float glowSize = 6, glowStrength = 0.6f;
        RGBA c1{0.49f, 0.23f, 0.93f, 1}, c2{0.93f, 0.28f, 0.6f, 1}, c3{0.02f, 0.71f, 0.83f, 1};
    };

    void onFrame();
    void rebuildDisplay(const QVector<float> &in);
    void build();
    void buildShapes();

    RGBA colorAt(float xn, float yn, float v) const;
    RGBA gradient(float t) const;
    float yNorm(float y) const;
    float levelY(float h, bool lower = false) const;

    void push(float x, float y, const RGBA &c);
    void pushGlow(float x, float y, const RGBA &c, float k);
    void glowRect(float x0, float y0, float x1, float y1, float r, float v);
    void quad(float x0, float y0, float x1, float y1, float v, float alphaMul = 1);
    void roundedRect(float x0, float y0, float x1, float y1, float r, float v);
    void polyline(const std::vector<QPointF> &pts, float width);
    void fillArea(const std::vector<QPointF> &top, const std::vector<QPointF> &bottom);

    QPointer<CavaSource> m_source;
    QVariantMap m_settingsMap;
    Params m_p;

    QVector<float> m_display, m_prev, m_peaks, m_holds;
    float m_hue = 0;
    QElapsedTimer m_clock;
    qint64 m_lastNs = 0;

    // Per-frame scratch (reused, no per-frame allocations once warm).
    float m_w = 0, m_h = 0, m_maxH = 0;
    bool m_glowPass = false;
    RGBA m_g1{}, m_g2{}, m_g3{};
    std::vector<QSGGeometry::ColoredPoint2D> m_verts;
    std::vector<QPointF> m_poly, m_curve, m_curve2;
};
