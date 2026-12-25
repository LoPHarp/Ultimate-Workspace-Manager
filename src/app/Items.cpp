#include "Items.h"

#include "Calculator.h"

#include <QFile>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>
#include <QTextDocument>
#include <cmath>

static const QColor kGood("#3df08a"), kWarn("#ffc14d"), kBad("#ff5468"), kCyan("#26d6e0"), kMagenta("#ff4d8f");

static QColor levelColor(int level, const QColor &accent)
{
    return level == 1 ? kGood : level == 2 ? kWarn : level == 3 ? kBad : accent;
}

// ---------------------------------------------------------------- wires

Wires::Wires(QQuickItem *parent) : QQuickItem(parent)
{
    setFlag(ItemHasContents);
    m_timer.setInterval(16);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &Wires::advance);
    const auto wake = [this] {
        m_alive && isVisible() ? (m_timer.isActive() ? void() : (m_clock.restart(), m_timer.start())) : m_timer.stop();
        update();
    };
    connect(this, &Wires::lookChanged, this, wake);
    connect(this, &QQuickItem::visibleChanged, this, wake);
    m_clock.start();
    m_timer.start();
}

void Wires::setLines(const QVariantList &l)
{
    m_raw = l;
    m_lines.clear();
    for (const QVariant &v : l) {
        const QVariantMap m = v.toMap();
        m_lines.append({{m["x1"].toDouble(), m["y1"].toDouble()}, {m["x2"].toDouble(), m["y2"].toDouble()}, m["on"].toBool()});
    }
    emit linesChanged();
    update();
}

void Wires::pulse(int line, int level, bool inward)
{
    if (line < 0 || line >= m_lines.size() || !m_alive)
        return;
    m_pulses.append({line, levelColor(level, m_color), inward, 0, 1.15, level});
}

void Wires::wave()
{
    if (m_alive)
        for (int i = 0; i < m_lines.size(); ++i)
            m_pulses.append({i, m_color, false, 0, 0.95, 0});
}

void Wires::advance()
{
    const double dt = std::min(0.05, double(m_clock.restart()) / 1000);
    m_time += dt;
    for (qsizetype i = m_pulses.size() - 1; i >= 0; --i) {
        m_pulses[i].t += dt * m_pulses[i].speed;
        if (m_pulses[i].t > 1.25) {
            const Pulse p = m_pulses.takeAt(i);
            if (p.inward)
                emit arrived(p.level);
        }
    }
    update();
}

QSGNode *Wires::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    // Six vertices across: soft halo, solid thread, soft halo.
    static constexpr int kSegments = 56, kAcross = 6;
    static constexpr float kOffset[kAcross] = {-9.0f, -2.2f, -0.55f, 0.55f, 2.2f, 9.0f};
    static constexpr float kAlpha[kAcross] = {0, 0.16f, 1, 1, 0.16f, 0};

    const int lines = int(m_lines.size());
    const int vertices = lines * (kSegments + 1) * kAcross;
    const int indices = lines * kSegments * (kAcross - 1) * 6;
    auto *node = static_cast<QSGGeometryNode *>(old);
    if (!lines) {
        delete node;
        return nullptr;
    }
    if (!node) {
        node = new QSGGeometryNode;
        auto *g = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), vertices, indices, QSGGeometry::UnsignedIntType);
        g->setDrawingMode(QSGGeometry::DrawTriangles);
        g->setVertexDataPattern(QSGGeometry::StreamPattern);
        node->setGeometry(g);
        node->setFlag(QSGNode::OwnsGeometry);
        node->setMaterial(new QSGVertexColorMaterial);
        node->setFlag(QSGNode::OwnsMaterial);
    }
    QSGGeometry *g = node->geometry();
    if (g->vertexCount() != vertices)
        g->allocate(vertices, indices);

    auto *v = g->vertexDataAsColoredPoint2D();
    quint32 *index = g->indexDataAsUInt();
    quint32 base = 0;
    for (int l = 0; l < lines; ++l) {
        const Line &w = m_lines[l];
        const double reach = (w.b.x() - w.a.x()) * 0.55;
        const QPointF c1(w.a.x() + reach, w.a.y()), c2(w.b.x() - reach * 0.62, w.b.y() + (w.a.y() - w.b.y()) * 0.12);
        const bool hot = l == m_hovered;
        for (int s = 0; s <= kSegments; ++s) {
            const double t = double(s) / kSegments, u = 1 - t;
            const QPointF p = u * u * u * w.a + 3 * u * u * t * c1 + 3 * u * t * t * c2 + t * t * t * w.b;
            QPointF d = 3 * u * u * (c1 - w.a) + 6 * u * t * (c2 - c1) + 3 * t * t * (w.b - c2);
            const double len = std::max(1e-6, std::hypot(d.x(), d.y()));
            const QPointF n(-d.y() / len, d.x() / len);

            // resting light, brighter towards the core, with a slow breath on live wires
            double level = (w.on ? 0.34 + 0.05 * std::sin(m_time * 1.3 - t * 5 + l) : 0.13) + t * t * (w.on ? 0.22 : 0.08);
            if (hot)
                level = 0.95;
            double r = m_color.redF(), gr = m_color.greenF(), b = m_color.blueF(), wide = 1;
            for (const Pulse &pulse : std::as_const(m_pulses)) {
                if (pulse.line != l)
                    continue;
                const double at = pulse.inward ? pulse.t : 1 - pulse.t;
                const double x = pulse.inward ? at - t : t - at;  // > 0 behind the head
                const double k = x < 0 ? std::exp(x * 60) : std::exp(-x * 7.5);
                const double white = x < 0 ? 0 : std::exp(-x * 42) * 0.75;
                level = std::max(level, k);
                wide = std::max(wide, 1 + k * 1.5);
                r += (pulse.color.redF() + (1 - pulse.color.redF()) * white - r) * k;
                gr += (pulse.color.greenF() + (1 - pulse.color.greenF()) * white - gr) * k;
                b += (pulse.color.blueF() + (1 - pulse.color.blueF()) * white - b) * k;
            }
            const double edge = std::min(1.0, t * 14) * std::min(1.0, (1 - t) * 12 + 0.15);  // soft at the tile, melts into the core
            for (int k = 0; k < kAcross; ++k) {
                const double a = std::min(1.0, level * double(kAlpha[k]) * edge * (kAlpha[k] < 1 && hot ? 2 : 1));
                const QPointF q = p + n * double(kOffset[k]) * wide;
                v->set(float(q.x()), float(q.y()), uchar(r * a * 255), uchar(gr * a * 255), uchar(b * a * 255), uchar(a * 255));
                ++v;
            }
        }
        for (int s = 0; s < kSegments; ++s)
            for (int k = 0; k < kAcross - 1; ++k) {
                const quint32 i = base + quint32(s * kAcross + k), j = i + kAcross;
                *index++ = i;
                *index++ = i + 1;
                *index++ = j;
                *index++ = j;
                *index++ = i + 1;
                *index++ = j + 1;
            }
        base += (kSegments + 1) * kAcross;
    }
    node->markDirty(QSGNode::DirtyGeometry | QSGNode::DirtyMaterial);
    return node;
}

// ---------------------------------------------------------------- plot

PlotView::PlotView(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    connect(this, &PlotView::changed, this, [this] { update(); });
}

void PlotView::paint(QPainter *p)
{
    p->setRenderHint(QPainter::Antialiasing);
    const double w = width(), h = height();
    if (m_grid) {
        p->setPen(QPen(QColor(255, 255, 255, 14), 1));
        for (int i = 1; i < 4; ++i)
            p->drawLine(QPointF(0, std::round(h * i / 4) + 0.5), QPointF(w, std::round(h * i / 4) + 0.5));
    }
    double top = m_top;
    if (top <= m_bottom) {
        top = m_bottom + 1e-9;
        for (const auto *l : {&m_values, &m_second})
            for (const QVariant &v : *l)
                top = std::max(top, v.toDouble());
        top = m_bottom + (top - m_bottom) * 1.12;
    }
    const auto draw = [&](const QVariantList &list, const QColor &c) {
        if (list.size() < 2)
            return;
        QPolygonF line;
        for (qsizetype i = 0; i < list.size(); ++i)
            line << QPointF(w * double(i) / double(list.size() - 1), h - 1.5 - (h - 4) * std::clamp((list[i].toDouble() - m_bottom) / (top - m_bottom), 0.0, 1.0));
        QPainterPath fill;
        fill.addPolygon(line);
        fill.lineTo(w, h);
        fill.lineTo(0, h);
        fill.closeSubpath();
        QLinearGradient g(0, 0, 0, h);
        QColor a = c, b = c;
        a.setAlphaF(0.34f);
        b.setAlphaF(0.02f);
        g.setColorAt(0, a);
        g.setColorAt(1, b);
        p->fillPath(fill, g);
        QColor glow = c;
        glow.setAlphaF(0.22f);
        p->setPen(QPen(glow, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p->drawPolyline(line);
        p->setPen(QPen(c, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p->drawPolyline(line);
    };
    draw(m_second, m_color2);
    draw(m_values, m_color);
}

GraphView::GraphView(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    connect(this, &GraphView::changed, this, [this] { sample(); });
    connect(this, &QQuickItem::widthChanged, this, [this] { sample(); });
}

void GraphView::sample()
{
    QString e;
    const int n = std::max(2, int(width()));
    m_y = Calculator::curve(m_expression, m_cx - m_sx * width() / 2, m_cx + m_sx * width() / 2, n, &e);
    if (e != m_error) {
        m_error = e;
        emit errorChanged();
    }
    update();
}

void GraphView::fit()
{
    if (width() < 2 || height() < 2)
        return;
    m_cx = 0;
    m_sx = 20.0 / width();
    sample();
    QList<double> v;
    for (double y : std::as_const(m_y))
        if (std::isfinite(y))
            v.append(y);
    if (!v.isEmpty()) {
        // Without the outer 3 %, or 1/x would squeeze everything into a line.
        std::sort(v.begin(), v.end());
        const double lo = std::min(0.0, v[v.size() * 3 / 100]), hi = std::max(0.0, v[v.size() - 1 - v.size() * 3 / 100]);
        const double span = std::max(hi - lo, 1e-6);
        m_cy = (hi + lo) / 2;
        m_sy = span * 1.25 / height();
    }
    update();
}

void GraphView::pan(double dx, double dy)
{
    m_cx -= dx * m_sx;
    m_cy += dy * m_sy;
    sample();
}

void GraphView::zoom(double factor, double x, double y)
{
    const double ux = m_cx + (x - width() / 2) * m_sx, uy = m_cy - (y - height() / 2) * m_sy;
    m_sx = std::clamp(m_sx * factor, 1e-9, 1e9);
    m_sy = std::clamp(m_sy * factor, 1e-9, 1e9);
    m_cx = ux - (x - width() / 2) * m_sx;
    m_cy = uy + (y - height() / 2) * m_sy;
    sample();
}

void GraphView::paint(QPainter *p)
{
    p->setRenderHint(QPainter::Antialiasing);
    const double w = width(), h = height();
    const auto px = [&](double x) { return (x - m_cx) / m_sx + w / 2; };
    const auto py = [&](double y) { return h / 2 - (y - m_cy) / m_sy; };
    // 1, 2, 5 × 10ⁿ, about 90 px apart
    const auto step = [](double units) {
        const double raw = units * 90, base = std::pow(10, std::floor(std::log10(raw))), k = raw / base;
        return base * (k < 1.5 ? 1 : k < 3.5 ? 2 : k < 7.5 ? 5 : 10);
    };
    QFont small("JetBrains Mono");
    small.setPixelSize(11);
    p->setFont(small);
    const QPen thin(QColor(255, 255, 255, 15), 1), axis(QColor(255, 255, 255, 60), 1), text(QColor(0x9a, 0xa3, 0xc7));
    const double gx = step(m_sx), gy = step(m_sy);
    const double ax = std::clamp(py(0), 0.0, h - 18), ay = std::clamp(px(0), 0.0, w - 40);
    const auto label = [](double v, double g) { return QString::number(std::abs(v) < g / 1e3 ? 0 : v, 'g', 6); };
    for (double x = std::ceil((m_cx - w / 2 * m_sx) / gx) * gx; px(x) < w; x += gx) {
        const double at = std::round(px(x)) + 0.5;
        p->setPen(std::abs(x) < gx / 1e3 ? axis : thin);
        p->drawLine(QPointF(at, 0), QPointF(at, h));
        p->setPen(text);
        p->drawText(QPointF(at + 5, ax + 14), label(x, gx));
    }
    for (double y = std::ceil((m_cy - h / 2 * m_sy) / gy) * gy; py(y) > 0; y += gy) {
        const double at = std::round(py(y)) + 0.5;
        const bool zero = std::abs(y) < gy / 1e3;
        p->setPen(zero ? axis : thin);
        p->drawLine(QPointF(0, at), QPointF(w, at));
        p->setPen(text);
        if (!zero)
            p->drawText(QPointF(ay + 5, at - 4), label(y, gy));
    }
    QPainterPath path;
    bool down = false;
    double before = 0;
    for (qsizetype i = 0; i < m_y.size(); ++i) {
        const double y = std::isfinite(m_y[i]) ? py(m_y[i]) : 0;
        // A jump from far above to far below is a pole, not a line.
        const bool gap = !std::isfinite(m_y[i]) || (down && (y - before > 2 * h || before - y > 2 * h));
        const QPointF at(double(i) * w / double(m_y.size() - 1), std::clamp(y, -4 * h, 5 * h));
        if (gap)
            down = false;
        if (std::isfinite(m_y[i])) {
            down ? path.lineTo(at) : path.moveTo(at);
            down = true;
            before = y;
        }
    }
    p->setClipRect(QRectF(0, 0, w, h));
    QColor glow = m_color;
    glow.setAlphaF(0.20f);
    p->setPen(QPen(glow, 7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p->drawPath(path);
    p->setPen(QPen(m_color.lighter(125), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p->drawPath(path);
    if (m_cursor >= 0 && m_cursor < double(m_y.size())) {
        const double v = m_y[qsizetype(m_cursor)];
        if (std::isfinite(v)) {
            const QPointF at(m_cursor, py(v));
            p->setPen(QPen(QColor(255, 255, 255, 70), 1, Qt::DashLine));
            p->drawLine(QPointF(at.x(), 0), QPointF(at.x(), h));
            p->setPen(Qt::NoPen);
            p->setBrush(QColor("#ffffff"));
            p->drawEllipse(at, 4, 4);
            const QString s = QString("x %1   y %2").arg(m_cx + (m_cursor - w / 2) * m_sx, 0, 'g', 4).arg(v, 0, 'g', 6);
            const double tw = p->fontMetrics().horizontalAdvance(s) + 18;
            const QRectF box(std::clamp(at.x() + 12, 0.0, w - tw), 10, tw, 24);
            p->setBrush(QColor("#191c2c"));
            p->setPen(QPen(QColor("#2a2f47"), 1));
            p->drawRoundedRect(box, 6, 6);
            p->setPen(QColor("#e9ecff"));
            p->drawText(box, Qt::AlignCenter, s);
        }
    }
}

// ---------------------------------------------------------------- neural

FieldView::FieldView(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    connect(this, &FieldView::changed, this, [this] {
        if (m_module)
            connect(m_module, &NeuralModule::learned, this, [this] { update(); });
        update();
    });
}

void FieldView::paint(QPainter *p)
{
    if (!m_module)
        return;
    p->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    const QRectF r(0, 0, width(), height());
    QPainterPath clip;
    clip.addRoundedRect(r, 10, 10);
    p->setClipPath(clip);
    p->drawImage(r, m_module->field());
    for (const auto &pt : m_module->points()) {
        const QPointF c((double(pt.x) + 1.2) / 2.4 * width(), (1.2 - double(pt.y)) / 2.4 * height());
        p->setPen(QPen(QColor(8, 9, 18, 200), 1.4));
        p->setBrush(pt.label ? kMagenta.lighter(118) : kCyan.lighter(112));
        p->drawEllipse(c, 3.3, 3.3);
    }
}

NetView::NetView(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    connect(this, &NetView::changed, this, [this] {
        if (m_module)
            connect(m_module, &NeuralModule::learned, this, [this] { update(); });
        update();
    });
}

void NetView::paint(QPainter *p)
{
    if (!m_module)
        return;
    p->setRenderHint(QPainter::Antialiasing);
    Neural &net = m_module->net();
    const auto &layers = net.layers();
    if (layers.size() < 2)
        return;
    const double w = width(), h = height(), side = 16;
    const auto at = [&](size_t l, int i) {
        const int n = layers[l];
        const double gap = std::min(34.0, (h - 24) / std::max(1, n));
        return QPointF(side + (w - side * 2) * double(l) / double(layers.size() - 1), h / 2 + (i - (n - 1) / 2.0) * gap);
    };
    for (size_t l = 0; l + 1 < layers.size(); ++l)
        for (int to = 0; to < layers[l + 1]; ++to)
            for (int from = 0; from < layers[l]; ++from) {
                const double v = double(net.weight(int(l), to, from));
                QColor c = v > 0 ? kMagenta : kCyan;
                const double k = std::min(1.0, std::fabs(v) / 2.2);
                c.setAlphaF(float(0.06 + 0.7 * k));
                p->setPen(QPen(c, 0.6 + 2.6 * k));
                const QPointF a = at(l, from), b = at(l + 1, to);
                QPainterPath path(a);
                const double mid = (b.x() - a.x()) * 0.45;
                path.cubicTo(a + QPointF(mid, 0), b - QPointF(mid, 0), b);
                p->drawPath(path);
            }
    for (size_t l = 0; l < layers.size(); ++l)
        for (int i = 0; i < layers[l]; ++i) {
            const float v = i < int(net.out(int(l)).size()) ? net.out(int(l))[size_t(i)] : 0;
            QColor c = v >= 0 ? kMagenta : kCyan;
            const double k = std::min(1.0, 0.25 + std::fabs(double(v)) * 0.75);
            p->setPen(QPen(c, 1.6));
            p->setBrush(QColor::fromRgbF(float(0.07 + (c.redF() - 0.07) * k), float(0.08 + (c.greenF() - 0.08) * k), float(0.14 + (c.blueF() - 0.14) * k)));
            p->drawEllipse(at(l, i), 7, 7);
        }
}

InkPad::InkPad(QQuickItem *parent) : QQuickPaintedItem(parent), m_ink(140, 140, QImage::Format_Grayscale8)
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton);
    m_ink.fill(0);
    connect(this, &InkPad::changed, this, [this] { update(); });
}

void InkPad::paint(QPainter *p)
{
    p->setRenderHint(QPainter::SmoothPixmapTransform);
    QImage tinted(m_ink.size(), QImage::Format_ARGB32_Premultiplied);
    for (int y = 0; y < m_ink.height(); ++y) {
        const uchar *s = m_ink.constScanLine(y);
        auto *d = reinterpret_cast<QRgb *>(tinted.scanLine(y));
        for (int x = 0; x < m_ink.width(); ++x)
            d[x] = qPremultiply(qRgba(m_color.red(), m_color.green(), m_color.blue(), s[x]));
    }
    p->drawImage(QRectF(0, 0, width(), height()), tinted);
}

void InkPad::line(QPointF a, QPointF b)
{
    QPainter p(&m_ink);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(Qt::white, 13, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (a == b)
        p.drawPoint(a);
    else
        p.drawLine(a, b);
    m_blank = false;
    update();
}

static QPointF toInk(const QQuickItem *item, QPointF p)
{
    return {p.x() / item->width() * 140, p.y() / item->height() * 140};
}

void InkPad::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::RightButton) {
        clear();
        return;
    }
    m_last = toInk(this, e->position());
    line(m_last, m_last);
}

void InkPad::mouseMoveEvent(QMouseEvent *e)
{
    const QPointF p = toInk(this, e->position());
    line(m_last, p);
    m_last = p;
    if (m_module)
        m_module->readDigit(m_ink);
    emit drawn();
}

void InkPad::mouseReleaseEvent(QMouseEvent *)
{
    if (m_module)
        m_module->readDigit(m_ink);
    emit drawn();
}

void InkPad::clear()
{
    m_ink.fill(0);
    m_blank = true;
    if (m_module)
        m_module->readDigit(m_ink);
    emit drawn();
    update();
}

void InkPad::stroke(const QVariantList &points)
{
    for (qsizetype i = 0; i + 3 < points.size(); i += 2)
        line(QPointF(points[i].toDouble(), points[i + 1].toDouble()) * 140, QPointF(points[i + 2].toDouble(), points[i + 3].toDouble()) * 140);
    if (m_module)
        m_module->readDigit(m_ink);
    emit drawn();
}

// ---------------------------------------------------------------- code colours

CodeColors::CodeColors(QObject *parent) : QSyntaxHighlighter(parent) {}

void CodeColors::setQuickDocument(QQuickTextDocument *d)
{
    m_quick = d;
    setDocument(d ? d->textDocument() : nullptr);
    emit changed();
}

void CodeColors::setMode(const QString &m)
{
    if (m == m_mode)
        return;
    m_mode = m;
    rehighlight();
    emit changed();
}

void CodeColors::highlightBlock(const QString &text)
{
    using Re = QRegularExpression;
    const auto paint = [this](int from, int n, const char *color, bool bold = false) {
        QTextCharFormat f;
        f.setForeground(QColor(color));
        if (bold)
            f.setFontWeight(QFont::DemiBold);
        setFormat(from, n, f);
    };
    const int n = int(text.size());
    if (m_mode == "plain")
        return;
    if (m_mode == "diff") {
        if (text.startsWith("+++") || text.startsWith("---") || text.startsWith("diff ") || text.startsWith("index "))
            paint(0, n, "#9aa3c7", true);
        else if (text.startsWith("@@"))
            paint(0, n, "#8f9bff");
        else if (text.startsWith('+'))
            paint(0, n, "#5ff0a0");
        else if (text.startsWith('-'))
            paint(0, n, "#ff7f8f");
        return;
    }
    if (m_mode == "log") {
        if (text.startsWith("$ "))
            paint(0, n, "#ffffff", true);
        return;
    }
    if (m_mode == "note") {
        static const Re head("^#{1,4} .*"), todo(R"(^\s*[-*] \[ \])"), done(R"(^\s*[-*] \[x\].*)"), link(R"(https?://\S+)"), tag(R"((^|\s)#[\p{L}\d_-]+)");
        if (const auto m = head.match(text); m.hasMatch())
            paint(0, n, "#ffffff", true);
        if (const auto m = todo.match(text); m.hasMatch())
            paint(0, int(m.capturedLength()), "#ffc14d");
        if (const auto m = done.match(text); m.hasMatch())
            paint(0, n, "#5ff0a0");
        for (auto it = link.globalMatch(text); it.hasNext();)
            if (const auto m = it.next(); true)
                paint(int(m.capturedStart()), int(m.capturedLength()), "#7cc7ff");
        for (auto it = tag.globalMatch(text); it.hasNext();)
            if (const auto m = it.next(); !text.startsWith("# "))
                paint(int(m.capturedStart()), int(m.capturedLength()), "#c79bff");
        return;
    }

    // One set of rules for the C family, Python, JS, shell: this is reading help, not a compiler.
    static const Re keyword(R"(\b(?:alignas|and|as|async|auto|await|bool|break|case|catch|char|class|concept|const|consteval|constexpr|continue|def|default|del|delete|do|double|elif|else|enum|except|explicit|export|extends|extern|False|finally|float|fn|for|friend|from|func|function|global|if|impl|import|in|inline|int|interface|is|lambda|let|long|match|mut|namespace|new|noexcept|None|nonlocal|not|null|nullptr|operator|or|override|package|pass|private|protected|public|pub|raise|return|self|short|signed|sizeof|static|struct|super|switch|template|this|throw|True|true|false|try|type|typedef|typename|union|unsigned|use|using|var|virtual|void|volatile|while|with|yield)\b)");
    static const Re number(R"(\b(?:0x[0-9a-fA-F]+|\d+\.?\d*(?:[eE][+-]?\d+)?)[uUlLfF]*\b)");
    static const Re call(R"(\b[A-Za-z_]\w*(?=\s*\())"), type(R"(\b[A-Z][A-Za-z0-9_]+\b)");
    static const Re pre(R"(^\s*#\s*(?:include|define|if|ifdef|ifndef|endif|else|elif|pragma|undef)\b.*)"), deco(R"(^\s*@\w+)");
    static const Re string(R"("(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*'|`[^`]*`)"), comment(R"((?:(?<!:)//|(?:^|\s)#(?!include|define|if|endif|else|pragma|undef|ifdef|ifndef)).*$)");
    const auto each = [&](const Re &re, const char *color, bool bold = false) {
        for (auto it = re.globalMatch(text); it.hasNext();) {
            const auto m = it.next();
            paint(int(m.capturedStart()), int(m.capturedLength()), color, bold);
        }
    };
    if (text.startsWith("```") || text.startsWith("## ") || text.startsWith("=====")) {
        paint(0, n, "#8f9bff", true);
        return;
    }
    each(type, "#7fe0d4");
    each(call, "#8fb8ff");
    each(keyword, "#c79bff");
    each(number, "#ffb37a");
    each(pre, "#ff8fb8");
    each(deco, "#ff8fb8");
    each(string, "#b6e88a");
    each(comment, "#8790b5");

    setCurrentBlockState(0);
    qsizetype from = previousBlockState() == 1 ? 0 : text.indexOf("/*");
    while (from >= 0) {
        const auto to = text.indexOf("*/", from);
        const auto len = to < 0 ? text.size() - from : to - from + 2;
        paint(int(from), int(len), "#8790b5");
        if (to < 0) {
            setCurrentBlockState(1);
            break;
        }
        from = text.indexOf("/*", to + 2);
    }
}

QPixmap AppIcons::requestPixmap(const QString &id, QSize *size, const QSize &requested)
{
    const QSize want = requested.isValid() ? requested : QSize(64, 64);
    // Several names go through "|": the first one that the theme knows.
    QPixmap pix;
    for (const QString &name : QUrl::fromPercentEncoding(id.toUtf8()).split('|', Qt::SkipEmptyParts)) {
        if (name.endsWith(".exe", Qt::CaseInsensitive)) // Windows keeps the icon inside the program
            pix = QFileIconProvider().icon(QFileInfo(name)).pixmap(want);
        else if (name.startsWith('/') ? QFile::exists(name) : QIcon::hasThemeIcon(name))
            pix = (name.startsWith('/') ? QIcon(name) : QIcon::fromTheme(name)).pixmap(want);
        if (!pix.isNull())
            break;
    }
    // A program without an icon gets a calm sign of ours instead of the broken picture.
    if (pix.isNull()) {
        pix = QPixmap(want);
        pix.fill(Qt::transparent);
        QPainter painter(&pix);
        painter.setRenderHint(QPainter::Antialiasing);
        QFont font("Phosphor");
        font.setPixelSize(want.height());
        painter.setFont(font);
        painter.setPen(QColor("#9aa3c7"));
        painter.drawText(pix.rect(), Qt::AlignCenter, QChar(0xe5da)); // app-window
    }
    if (size)
        *size = pix.size();
    return pix;
}
