// SPDX-License-Identifier: MIT
#include "spectrumitem.h"
#include "cavasource.h"

#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
float num(const QVariantMap &m, const char *key, float def)
{
    bool ok = false;
    const float v = m.value(QLatin1String(key)).toFloat(&ok);
    return ok && std::isfinite(v) ? v : def;
}
int integer(const QVariantMap &m, const char *key, int def)
{
    bool ok = false;
    const int v = m.value(QLatin1String(key)).toInt(&ok);
    return ok ? v : def;
}
bool flag(const QVariantMap &m, const char *key, bool def)
{
    const auto it = m.constFind(QLatin1String(key));
    return it == m.cend() ? def : it->toBool();
}
QColor color(const QVariantMap &m, const char *key, const QColor &def)
{
    const QVariant v = m.value(QLatin1String(key));
    if (!v.isValid())
        return def;
    if (v.metaType() == QMetaType::fromType<QColor>())
        return v.value<QColor>();
    const QColor c = QColor::fromString(v.toString());
    return c.isValid() ? c : def;
}
uchar u8(float f)
{
    return uchar(std::clamp(f, 0.0f, 1.0f) * 255.0f + 0.5f);
}
void hsvToRgb(float h, float s, float v, float &r, float &g, float &b)
{
    h = std::fmod(h, 360.0f);
    if (h < 0)
        h += 360.0f;
    const float c = v * s;
    const float hp = h / 60.0f;
    const float x = c * (1.0f - std::fabs(std::fmod(hp, 2.0f) - 1.0f));
    float r1 = 0, g1 = 0, b1 = 0;
    if (hp < 1) { r1 = c; g1 = x; }
    else if (hp < 2) { r1 = x; g1 = c; }
    else if (hp < 3) { g1 = c; b1 = x; }
    else if (hp < 4) { g1 = x; b1 = c; }
    else if (hp < 5) { r1 = x; b1 = c; }
    else { r1 = c; b1 = x; }
    const float m = v - c;
    r = r1 + m;
    g = g1 + m;
    b = b1 + m;
}
}

SpectrumItem::SpectrumItem(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
    m_clock.start();
}

void SpectrumItem::setSource(CavaSource *s)
{
    if (m_source == s)
        return;
    if (m_source)
        disconnect(m_source, nullptr, this, nullptr);
    m_source = s;
    if (m_source)
        connect(m_source, &CavaSource::frame, this, &SpectrumItem::onFrame);
    Q_EMIT sourceChanged();
}

void SpectrumItem::setSettings(const QVariantMap &m)
{
    if (m_settingsMap == m)
        return;
    m_settingsMap = m;

    Params p;
    auto toRGBA = [](const QColor &c) {
        return RGBA{float(c.redF()), float(c.greenF()), float(c.blueF()), float(c.alphaF())};
    };
    p.style = std::clamp(integer(m, "style", p.style), 0, 3);
    p.align = std::clamp(integer(m, "alignment", p.align), 0, 2);
    p.hmode = std::clamp(integer(m, "horizontalMode", p.hmode), 0, 3);
    p.colorMode = std::clamp(integer(m, "colorMode", p.colorMode), 0, 4);
    p.spacing = std::max(0.0f, num(m, "spacing", p.spacing));
    p.radius = std::max(0.0f, num(m, "radius", p.radius));
    p.lineWidth = std::max(0.5f, num(m, "lineWidth", p.lineWidth));
    p.blockHeight = std::max(1.0f, num(m, "blockHeight", p.blockHeight));
    p.blockGap = std::max(0.0f, num(m, "blockGap", p.blockGap));
    p.heightScale = std::clamp(num(m, "heightScale", p.heightScale), 0.05f, 1.0f);
    p.minHeight = std::max(0.0f, num(m, "minHeight", p.minHeight));
    p.fillOpacity = std::clamp(num(m, "fillOpacity", p.fillOpacity), 0.0f, 1.0f);
    p.edgeFade = std::clamp(num(m, "edgeFade", p.edgeFade), 0.0f, 0.5f);
    p.peaks = flag(m, "peaks", p.peaks);
    p.peakHeight = std::max(1.0f, num(m, "peakHeight", p.peakHeight));
    p.peakFall = std::max(0.01f, num(m, "peakFall", p.peakFall));
    p.peakHold = std::max(0.0f, num(m, "peakHold", p.peakHold));
    p.smooth = flag(m, "smooth", p.smooth);
    p.useColor3 = flag(m, "useColor3", p.useColor3);
    p.hueSpeed = num(m, "hueSpeed", p.hueSpeed);
    p.rbStart = num(m, "rainbowStart", p.rbStart);
    p.rbSpan = num(m, "rainbowSpan", p.rbSpan);
    p.rbSat = std::clamp(num(m, "rainbowSaturation", p.rbSat), 0.0f, 1.0f);
    p.rbVal = std::clamp(num(m, "rainbowBrightness", p.rbVal), 0.0f, 1.0f);
    p.glow = flag(m, "glow", p.glow);
    p.glowSize = std::clamp(num(m, "glowSize", p.glowSize), 0.0f, 64.0f);
    p.glowStrength = std::clamp(num(m, "glowStrength", p.glowStrength), 0.0f, 2.0f);
    p.c1 = toRGBA(color(m, "color1", QColor::fromRgbF(p.c1.r, p.c1.g, p.c1.b)));
    p.c2 = toRGBA(color(m, "color2", QColor::fromRgbF(p.c2.r, p.c2.g, p.c2.b)));
    p.c3 = toRGBA(color(m, "color3", QColor::fromRgbF(p.c3.r, p.c3.g, p.c3.b)));
    m_p = p;

    if (m_source && !m_source->values().isEmpty())
        rebuildDisplay(m_source->values());
    Q_EMIT settingsChanged();
    update();
}

void SpectrumItem::geometryChange(const QRectF &n, const QRectF &o)
{
    QQuickItem::geometryChange(n, o);
    if (n.size() != o.size())
        update();
}

void SpectrumItem::rebuildDisplay(const QVector<float> &in)
{
    const qsizetype n = in.size();
    const bool mirrored = m_p.hmode == BassCenter || m_p.hmode == BassEdges;
    m_display.resize(mirrored ? n * 2 : n);
    float *d = m_display.data();
    switch (m_p.hmode) {
    case Reversed:
        std::reverse_copy(in.cbegin(), in.cend(), d);
        break;
    case BassCenter:
        std::reverse_copy(in.cbegin(), in.cend(), d);
        std::copy(in.cbegin(), in.cend(), d + n);
        break;
    case BassEdges:
        std::copy(in.cbegin(), in.cend(), d);
        std::reverse_copy(in.cbegin(), in.cend(), d + n);
        break;
    default:
        std::copy(in.cbegin(), in.cend(), d);
    }
}

void SpectrumItem::onFrame()
{
    if (!m_source)
        return;
    const qint64 now = m_clock.nsecsElapsed();
    const float dt = m_lastNs ? std::min((now - m_lastNs) / 1e9f, 0.1f) : 1.0f / 60.0f;
    m_lastNs = now;

    rebuildDisplay(m_source->values());
    bool changed = m_display != m_prev;

    bool peaksActive = false;
    if (m_p.peaks) {
        const qsizetype n = m_display.size();
        if (m_peaks.size() != n) {
            m_peaks.fill(0.0f, n);
            m_holds.fill(0.0f, n);
        }
        for (qsizetype i = 0; i < n; ++i) {
            const float v = m_display[i];
            float &pk = m_peaks[i];
            if (v >= pk) {
                pk = v;
                m_holds[i] = m_p.peakHold;
            } else if (m_holds[i] > 0) {
                m_holds[i] -= dt;
            } else {
                pk = std::max(v, pk - m_p.peakFall * dt);
            }
            peaksActive = peaksActive || pk > v + 0.001f;
        }
    }

    if (m_p.hueSpeed != 0.0f) {
        const bool visible = m_p.minHeight > 0
            || std::any_of(m_display.cbegin(), m_display.cend(), [](float v) { return v > 0; });
        if (visible) {
            m_hue = std::fmod(m_hue + m_p.hueSpeed * dt, 360.0f);
            changed = true;
        }
    }

    if (!changed && !peaksActive)
        return; // nothing new on screen: skip the repaint entirely
    m_prev = m_display;
    update();
}

// ---- colour ---------------------------------------------------------------

SpectrumItem::RGBA SpectrumItem::gradient(float t) const
{
    t = std::clamp(t, 0.0f, 1.0f);
    auto lerp = [](const RGBA &a, const RGBA &b, float u) {
        return RGBA{a.r + (b.r - a.r) * u, a.g + (b.g - a.g) * u, a.b + (b.b - a.b) * u, a.a + (b.a - a.a) * u};
    };
    if (!m_p.useColor3)
        return lerp(m_g1, m_g2, t);
    return t < 0.5f ? lerp(m_g1, m_g2, t * 2.0f) : lerp(m_g2, m_g3, (t - 0.5f) * 2.0f);
}

SpectrumItem::RGBA SpectrumItem::colorAt(float xn, float yn, float v) const
{
    RGBA c;
    switch (m_p.colorMode) {
    case Solid:
        c = m_g1;
        break;
    case HGradient:
        c = gradient(xn);
        break;
    case VGradient:
        c = gradient(yn);
        break;
    case Intensity:
        c = gradient(v);
        break;
    default: // Rainbow
        hsvToRgb(m_p.rbStart + m_p.rbSpan * xn + m_hue, m_p.rbSat, m_p.rbVal, c.r, c.g, c.b);
        c.a = 1.0f;
    }
    if (m_p.edgeFade > 0.0f) {
        const float d = std::min(xn, 1.0f - xn);
        if (d < m_p.edgeFade)
            c.a *= std::max(0.0f, d / m_p.edgeFade);
    }
    return c;
}

float SpectrumItem::yNorm(float y) const
{
    if (m_maxH <= 0)
        return 0;
    float t;
    switch (m_p.align) {
    case Top:
        t = y / m_maxH;
        break;
    case Center:
        t = std::fabs(y - m_h * 0.5f) / (m_maxH * 0.5f);
        break;
    default:
        t = (m_h - y) / m_maxH;
    }
    return std::clamp(t, 0.0f, 1.0f);
}

float SpectrumItem::levelY(float h, bool lower) const
{
    switch (m_p.align) {
    case Top:
        return h;
    case Center:
        return lower ? m_h * 0.5f + h * 0.5f : m_h * 0.5f - h * 0.5f;
    default:
        return m_h - h;
    }
}

// ---- geometry -------------------------------------------------------------

void SpectrumItem::push(float x, float y, const RGBA &c)
{
    const float a = std::clamp(c.a, 0.0f, 1.0f);
    QSGGeometry::ColoredPoint2D p;
    p.set(x, y, u8(c.r * a), u8(c.g * a), u8(c.b * a), u8(a)); // premultiplied
    m_verts.push_back(p);
}

// Glow vertices are written premultiplied with a much smaller alpha than their
// colour, which makes the (One, OneMinusSrcAlpha) blend mostly additive: halos
// light up the panel and brighten where they overlap instead of greying it out.
void SpectrumItem::pushGlow(float x, float y, const RGBA &c, float k)
{
    const float a = std::clamp(c.a * k, 0.0f, 1.0f);
    QSGGeometry::ColoredPoint2D p;
    p.set(x, y, u8(c.r * a), u8(c.g * a), u8(c.b * a), u8(a * 0.3f));
    m_verts.push_back(p);
}

// Soft halo around a (rounded) rect: two feathered rings, bright at the shape's
// edge and fading to nothing glowSize px out. Approximates a gaussian falloff.
void SpectrumItem::glowRect(float x0, float y0, float x1, float y1, float r, float v)
{
    const float w = x1 - x0, h = y1 - y0;
    if (w <= 0 || h <= 0)
        return;
    r = std::max(0.0f, std::min({r, w * 0.5f, h * 0.5f}));
    constexpr int seg = 4;
    constexpr int n = 4 * (seg + 1);
    const float cx[4] = {x0 + r, x1 - r, x1 - r, x0 + r};
    const float cy[4] = {y0 + r, y0 + r, y1 - r, y1 - r};
    const float start[4] = {180.0f, 270.0f, 0.0f, 90.0f};
    float px[n], py[n], dx[n], dy[n];
    RGBA col[n];
    int i = 0;
    for (int c = 0; c < 4; ++c) {
        for (int s = 0; s <= seg; ++s, ++i) {
            const float a = (start[c] + 90.0f * s / seg) * float(M_PI) / 180.0f;
            dx[i] = std::cos(a);
            dy[i] = std::sin(a);
            px[i] = cx[c] + r * dx[i];
            py[i] = cy[c] + r * dy[i];
            col[i] = colorAt(px[i] / m_w, yNorm(py[i]), v);
        }
    }
    const float g = m_p.glowSize, k = m_p.glowStrength;
    const float offs[3] = {0.0f, g * 0.35f, g};
    const float ks[3] = {k, k * 0.3f, 0.0f};
    for (int ring = 0; ring < 2; ++ring) {
        const float oa = offs[ring], ob = offs[ring + 1], ka = ks[ring], kb = ks[ring + 1];
        for (int a = 0; a < n; ++a) {
            const int b = (a + 1) % n;
            const float ax0 = px[a] + dx[a] * oa, ay0 = py[a] + dy[a] * oa;
            const float bx0 = px[b] + dx[b] * oa, by0 = py[b] + dy[b] * oa;
            const float ax1 = px[a] + dx[a] * ob, ay1 = py[a] + dy[a] * ob;
            const float bx1 = px[b] + dx[b] * ob, by1 = py[b] + dy[b] * ob;
            pushGlow(ax0, ay0, col[a], ka); pushGlow(bx0, by0, col[b], ka); pushGlow(bx1, by1, col[b], kb);
            pushGlow(ax0, ay0, col[a], ka); pushGlow(bx1, by1, col[b], kb); pushGlow(ax1, ay1, col[a], kb);
        }
    }
}

void SpectrumItem::quad(float x0, float y0, float x1, float y1, float v, float alphaMul)
{
    if (m_glowPass) {
        glowRect(x0, y0, x1, y1, 0.0f, v);
        return;
    }
    auto col = [&](float x, float y) {
        RGBA c = colorAt(x / m_w, yNorm(y), v);
        c.a *= alphaMul;
        return c;
    };
    const RGBA a = col(x0, y0), b = col(x1, y0), c = col(x1, y1), d = col(x0, y1);
    push(x0, y0, a); push(x1, y0, b); push(x1, y1, c);
    push(x0, y0, a); push(x1, y1, c); push(x0, y1, d);
}

void SpectrumItem::roundedRect(float x0, float y0, float x1, float y1, float r, float v)
{
    if (m_glowPass) {
        glowRect(x0, y0, x1, y1, r, v);
        return;
    }
    const float w = x1 - x0, h = y1 - y0;
    r = std::min({r, w * 0.5f, h * 0.5f});
    if (r < 0.5f) {
        quad(x0, y0, x1, y1, v);
        return;
    }
    const int seg = std::clamp(int(r), 2, 6);
    m_poly.clear();
    const QPointF centers[4] = {{x0 + r, y0 + r}, {x1 - r, y0 + r}, {x1 - r, y1 - r}, {x0 + r, y1 - r}};
    const float start[4] = {180.0f, 270.0f, 0.0f, 90.0f};
    for (int k = 0; k < 4; ++k) {
        for (int s = 0; s <= seg; ++s) {
            const float a = (start[k] + 90.0f * s / seg) * float(M_PI) / 180.0f;
            m_poly.emplace_back(centers[k].x() + r * std::cos(a), centers[k].y() + r * std::sin(a));
        }
    }
    const float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f;
    const RGBA cc = colorAt(cx / m_w, yNorm(cy), v);
    const size_t n = m_poly.size();
    for (size_t i = 0; i < n; ++i) {
        const QPointF &a = m_poly[i], &b = m_poly[(i + 1) % n];
        push(cx, cy, cc);
        push(a.x(), a.y(), colorAt(a.x() / m_w, yNorm(a.y()), v));
        push(b.x(), b.y(), colorAt(b.x() / m_w, yNorm(b.y()), v));
    }
}

void SpectrumItem::polyline(const std::vector<QPointF> &pts, float width)
{
    const size_t n = pts.size();
    if (n < 2)
        return;
    const float hw = width * 0.5f;
    auto normalAt = [&](size_t j) {
        const QPointF &a = pts[j == 0 ? 0 : j - 1];
        const QPointF &b = pts[j + 1 < n ? j + 1 : n - 1];
        float tx = b.x() - a.x(), ty = b.y() - a.y();
        const float len = std::hypot(tx, ty);
        if (len < 1e-4f)
            return QPointF(0, -1);
        return QPointF(-ty / len, tx / len);
    };
    if (m_glowPass) {
        const float g = m_p.glowSize, k = m_p.glowStrength;
        const float offs[3] = {hw, hw + g * 0.35f, hw + g};
        const float ks[3] = {k, k * 0.3f, 0.0f};
        QPointF na = normalAt(0);
        for (size_t j = 0; j + 1 < n; ++j) {
            const QPointF nb = normalAt(j + 1);
            const QPointF &p = pts[j], &q = pts[j + 1];
            const float yp = yNorm(p.y()), yq = yNorm(q.y());
            const RGBA cp = colorAt(p.x() / m_w, yp, yp), cq = colorAt(q.x() / m_w, yq, yq);
            for (float side : {1.0f, -1.0f}) {
                for (int ring = 0; ring < 2; ++ring) {
                    const float oa = offs[ring] * side, ob = offs[ring + 1] * side;
                    const float ka = ks[ring], kb = ks[ring + 1];
                    const float p0x = p.x() + na.x() * oa, p0y = p.y() + na.y() * oa;
                    const float q0x = q.x() + nb.x() * oa, q0y = q.y() + nb.y() * oa;
                    const float p1x = p.x() + na.x() * ob, p1y = p.y() + na.y() * ob;
                    const float q1x = q.x() + nb.x() * ob, q1y = q.y() + nb.y() * ob;
                    pushGlow(p0x, p0y, cp, ka); pushGlow(q0x, q0y, cq, ka); pushGlow(q1x, q1y, cq, kb);
                    pushGlow(p0x, p0y, cp, ka); pushGlow(q1x, q1y, cq, kb); pushGlow(p1x, p1y, cp, kb);
                }
            }
            na = nb;
        }
        return;
    }
    QPointF nPrev = normalAt(0);
    for (size_t j = 0; j + 1 < n; ++j) {
        const QPointF nNext = normalAt(j + 1);
        const QPointF &p = pts[j], &q = pts[j + 1];
        const float yp = yNorm(p.y()), yq = yNorm(q.y());
        const RGBA cp = colorAt(p.x() / m_w, yp, yp), cq = colorAt(q.x() / m_w, yq, yq);
        const float a0x = p.x() + nPrev.x() * hw, a0y = p.y() + nPrev.y() * hw;
        const float a1x = p.x() - nPrev.x() * hw, a1y = p.y() - nPrev.y() * hw;
        const float b0x = q.x() + nNext.x() * hw, b0y = q.y() + nNext.y() * hw;
        const float b1x = q.x() - nNext.x() * hw, b1y = q.y() - nNext.y() * hw;
        push(a0x, a0y, cp); push(a1x, a1y, cp); push(b0x, b0y, cq);
        push(a1x, a1y, cp); push(b1x, b1y, cq); push(b0x, b0y, cq);
        nPrev = nNext;
    }
}

void SpectrumItem::fillArea(const std::vector<QPointF> &top, const std::vector<QPointF> &bottom)
{
    const size_t n = std::min(top.size(), bottom.size());
    auto col = [&](const QPointF &p) {
        const float yn = yNorm(p.y());
        RGBA c = colorAt(p.x() / m_w, yn, yn);
        c.a *= m_p.fillOpacity;
        return c;
    };
    for (size_t j = 0; j + 1 < n; ++j) {
        const QPointF &a = top[j], &b = top[j + 1], &c = bottom[j + 1], &d = bottom[j];
        const RGBA ca = col(a), cb = col(b), cc = col(c), cd = col(d);
        push(a.x(), a.y(), ca); push(b.x(), b.y(), cb); push(c.x(), c.y(), cc);
        push(a.x(), a.y(), ca); push(c.x(), c.y(), cc); push(d.x(), d.y(), cd);
    }
}

void SpectrumItem::build()
{
    m_verts.clear();
    m_w = float(width());
    m_h = float(height());
    m_maxH = m_h * m_p.heightScale;
    const qsizetype count = m_display.size();
    if (count == 0 || m_w < 1 || m_h < 1)
        return;

    // Hue-cycle the user colours (cheap: 3 conversions per frame).
    auto shifted = [this](const RGBA &c) {
        if (m_p.hueSpeed == 0.0f || m_p.colorMode == Rainbow)
            return c;
        float h, s, v, a;
        QColor::fromRgbF(c.r, c.g, c.b, c.a).getHsvF(&h, &s, &v, &a);
        if (h < 0) // achromatic
            return c;
        RGBA o;
        hsvToRgb(h * 360.0f + m_hue, s, v, o.r, o.g, o.b);
        o.a = c.a;
        return o;
    };
    m_g1 = shifted(m_p.c1);
    m_g2 = shifted(m_p.c2);
    m_g3 = shifted(m_p.c3);

    // Halos first so the sharp shapes sit on top of them.
    if (m_p.glow && m_p.glowSize > 0.0f && m_p.glowStrength > 0.0f) {
        m_glowPass = true;
        buildShapes();
    }
    m_glowPass = false;
    buildShapes();
}

void SpectrumItem::buildShapes()
{
    const qsizetype count = m_display.size();
    const float slot = m_w / float(count);
    const bool peaks = m_p.peaks && m_peaks.size() == count;

    if (m_p.style == Bars || m_p.style == Blocks) {
        const float unit = m_p.blockHeight + m_p.blockGap;
        for (qsizetype i = 0; i < count; ++i) {
            const float v = m_display[i];
            float x0 = std::round(i * slot + m_p.spacing * 0.5f);
            float x1 = std::round((i + 1) * slot - m_p.spacing * 0.5f);
            if (x1 - x0 < 1.0f)
                x1 = x0 + 1.0f;
            const float h = std::max(m_p.minHeight, v * m_maxH);

            if (m_p.style == Bars) {
                if (h >= 0.5f)
                    roundedRect(x0, levelY(h), x1, m_p.align == Center ? levelY(h, true) : (m_p.align == Top ? 0.0f : m_h), m_p.radius, v);
                if (peaks && m_peaks[i] > 0.005f) {
                    const float ph = std::min(m_p.peakHeight, m_h);
                    const float top = std::max(m_peaks[i] * m_maxH, h) + 1.0f;
                    const float pv = m_peaks[i];
                    switch (m_p.align) {
                    case Top:
                        quad(x0, std::min(top, m_h - ph), x1, std::min(top + ph, m_h), pv);
                        break;
                    case Center: {
                        const float half = std::min(top * 0.5f, m_h * 0.5f - ph);
                        quad(x0, m_h * 0.5f - half - ph, x1, m_h * 0.5f - half, pv);
                        quad(x0, m_h * 0.5f + half, x1, m_h * 0.5f + half + ph, pv);
                        break;
                    }
                    default:
                        quad(x0, std::max(0.0f, m_h - top - ph), x1, std::max(ph, m_h - top), pv);
                    }
                }
            } else { // Blocks
                const float span = m_p.align == Center ? m_maxH * 0.5f : m_maxH;
                const int maxSeg = std::max(1, int((span + m_p.blockGap) / unit));
                int lit = int(std::lround(v * maxSeg));
                if (m_p.minHeight > 0 && lit < 1)
                    lit = 1;
                int peakSeg = -1;
                if (peaks && m_peaks[i] > 0.005f)
                    peakSeg = std::max(lit, int(std::lround(m_peaks[i] * maxSeg)) - 1);
                const float r = std::min(m_p.radius, m_p.blockHeight * 0.5f);
                auto seg = [&](int k) {
                    switch (m_p.align) {
                    case Top:
                        roundedRect(x0, k * unit, x1, k * unit + m_p.blockHeight, r, v);
                        break;
                    case Center: {
                        const float mid = m_h * 0.5f, g = m_p.blockGap * 0.5f;
                        roundedRect(x0, mid - g - k * unit - m_p.blockHeight, x1, mid - g - k * unit, r, v);
                        roundedRect(x0, mid + g + k * unit, x1, mid + g + k * unit + m_p.blockHeight, r, v);
                        break;
                    }
                    default:
                        roundedRect(x0, m_h - k * unit - m_p.blockHeight, x1, m_h - k * unit, r, v);
                    }
                };
                const int shown = std::min(lit, maxSeg);
                if (m_glowPass && shown > 0) {
                    // One halo around the whole lit column, not one per block.
                    const float colH = shown * unit - m_p.blockGap;
                    switch (m_p.align) {
                    case Top:
                        glowRect(x0, 0, x1, colH, r, v);
                        break;
                    case Center: {
                        const float mid = m_h * 0.5f, g = m_p.blockGap * 0.5f;
                        glowRect(x0, mid - g - colH, x1, mid - g, r, v);
                        glowRect(x0, mid + g, x1, mid + g + colH, r, v);
                        break;
                    }
                    default:
                        glowRect(x0, m_h - colH, x1, m_h, r, v);
                    }
                } else {
                    for (int k = 0; k < shown; ++k)
                        seg(k);
                }
                if (peakSeg >= lit && peakSeg < maxSeg)
                    seg(peakSeg);
            }
        }
        return;
    }

    // Line / Filled: build a (x, height) curve, optionally Catmull-Rom smoothed.
    m_curve.clear();
    auto hAt = [&](qsizetype i) {
        i = std::clamp<qsizetype>(i, 0, count - 1);
        return std::max(m_p.minHeight, m_display[i] * m_maxH);
    };
    m_curve.emplace_back(0.0, hAt(0));
    const int sub = m_p.smooth ? std::clamp(int(slot / 3.0f), 1, 8) : 1;
    for (qsizetype i = 0; i < count; ++i) {
        const float x = (i + 0.5f) * slot;
        if (sub == 1 || i + 1 >= count) {
            m_curve.emplace_back(x, hAt(i));
            continue;
        }
        const float p0 = hAt(i - 1), p1 = hAt(i), p2 = hAt(i + 1), p3 = hAt(i + 2);
        for (int s = 0; s < sub; ++s) {
            const float t = float(s) / sub, t2 = t * t, t3 = t2 * t;
            const float h = 0.5f * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3);
            m_curve.emplace_back(x + slot * t, std::clamp(h, 0.0f, m_maxH));
        }
    }
    m_curve.emplace_back(m_w, hAt(count - 1));

    // Map heights to screen y.
    m_curve2.resize(m_curve.size());
    for (size_t j = 0; j < m_curve.size(); ++j) {
        const float h = float(m_curve[j].y());
        m_curve2[j] = QPointF(m_curve[j].x(), levelY(h, true)); // lower edge (center mode) / unused
        m_curve[j].setY(levelY(h));
    }

    if (m_p.style == Filled && !m_glowPass) {
        if (m_p.align != Center) {
            const float base = m_p.align == Top ? 0.0f : m_h;
            for (auto &p : m_curve2)
                p.setY(base);
        }
        fillArea(m_curve, m_curve2);
    }
    polyline(m_curve, m_p.lineWidth);
    if (m_p.align == Center)
        polyline(m_curve2, m_p.lineWidth);
}

QSGNode *SpectrumItem::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    auto *node = static_cast<QSGGeometryNode *>(old);
    if (!node) {
        node = new QSGGeometryNode;
        auto *geom = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 3);
        geom->setDrawingMode(QSGGeometry::DrawTriangles);
        geom->setVertexDataPattern(QSGGeometry::StreamPattern);
        node->setGeometry(geom);
        node->setFlag(QSGNode::OwnsGeometry);
        node->setMaterial(new QSGVertexColorMaterial);
        node->setFlag(QSGNode::OwnsMaterial);
    }
    build();
    if (m_verts.empty()) {
        // Never hand the renderer an empty mesh: inside a layer (glow), Qt's batch
        // renderer skips a node that started with 0 vertices and never re-adds it.
        QSGGeometry::ColoredPoint2D z;
        z.set(0, 0, 0, 0, 0, 0);
        m_verts.assign(3, z);
    }
    QSGGeometry *geom = node->geometry();
    const int n = int(m_verts.size());
    if (geom->vertexCount() != n)
        geom->allocate(n);
    if (n)
        std::memcpy(geom->vertexDataAsColoredPoint2D(), m_verts.data(), size_t(n) * sizeof(QSGGeometry::ColoredPoint2D));
    geom->markVertexDataDirty();
    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}
