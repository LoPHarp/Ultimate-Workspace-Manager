#pragma once

#include "NeuralModule.h"

#include <QElapsedTimer>
#include <QImage>
#include <QPointer>
#include <QQuickImageProvider>
#include <QQuickItem>
#include <QQuickPaintedItem>
#include <QQuickTextDocument>
#include <QSyntaxHighlighter>

// Neon wires of the home screen: one scene graph node, light runs along them as pulses.
class Wires : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    // [{x1,y1,x2,y2,on}], the end is at the core
    Q_PROPERTY(QVariantList lines READ lines WRITE setLines NOTIFY linesChanged)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY lookChanged)
    Q_PROPERTY(int hovered MEMBER m_hovered NOTIFY lookChanged)
    Q_PROPERTY(bool alive MEMBER m_alive NOTIFY lookChanged)

public:
    explicit Wires(QQuickItem *parent = nullptr);
    QVariantList lines() const { return m_raw; }
    void setLines(const QVariantList &l);
    // level as in the journal: 0 accent, 1 green, 2 amber, 3 red. inward: from the module to the core
    Q_INVOKABLE void pulse(int line, int level, bool inward = true);
    Q_INVOKABLE void wave();  // a pulse from the core along every wire

signals:
    void linesChanged();
    void lookChanged();
    void arrived(int level);

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;

private:
    struct Line
    {
        QPointF a, b;
        bool on = false;
    };
    struct Pulse
    {
        int line;
        QColor color;
        bool inward;
        double t, speed;
        int level;
    };
    void advance();

    QVariantList m_raw;
    QList<Line> m_lines;
    QList<Pulse> m_pulses;
    QColor m_color;
    int m_hovered = -1;
    bool m_alive = true;
    QTimer m_timer;
    QElapsedTimer m_clock;
    double m_time = 0;
};

class PlotView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList values MEMBER m_values NOTIFY changed)
    Q_PROPERTY(QVariantList second MEMBER m_second NOTIFY changed)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY changed)
    Q_PROPERTY(QColor secondColor MEMBER m_color2 NOTIFY changed)
    Q_PROPERTY(double high MEMBER m_top NOTIFY changed)  // 0 = by the data
    Q_PROPERTY(double low MEMBER m_bottom NOTIFY changed)
    Q_PROPERTY(bool grid MEMBER m_grid NOTIFY changed)

public:
    explicit PlotView(QQuickItem *parent = nullptr);
    void paint(QPainter *p) override;

signals:
    void changed();

private:
    QVariantList m_values, m_second;
    QColor m_color{Qt::white}, m_color2{Qt::gray};
    double m_top = 0, m_bottom = 0;
    bool m_grid = true;
};

// y = f(x) with axes. The view is a centre and a scale, so QML can pan and zoom it.
class GraphView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString expression MEMBER m_expression NOTIFY changed)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY changed)
    Q_PROPERTY(double cursor MEMBER m_cursor NOTIFY changed)  // pixels, -1 = none
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit GraphView(QQuickItem *parent = nullptr);
    void paint(QPainter *p) override;
    QString error() const { return m_error; }

    Q_INVOKABLE void fit();                                // x from -10 to 10, y by the curve
    Q_INVOKABLE void pan(double dx, double dy);            // pixels
    Q_INVOKABLE void zoom(double factor, double x, double y);

signals:
    void changed();
    void errorChanged();

private:
    void sample();
    double m_cx = 0, m_cy = 0, m_sx = 0.02, m_sy = 0.02;  // centre, units per pixel
    QString m_expression, m_error;
    QColor m_color{Qt::white};
    double m_cursor = -1;
    QList<double> m_y;
};

// Decision map of the playground with the points on top.
class FieldView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(NeuralModule *module MEMBER m_module NOTIFY changed)

public:
    explicit FieldView(QQuickItem *parent = nullptr);
    void paint(QPainter *p) override;

signals:
    void changed();

private:
    NeuralModule *m_module = nullptr;
};

// Neurons and weights: thickness is the weight, colour its sign.
class NetView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(NeuralModule *module MEMBER m_module NOTIFY changed)

public:
    explicit NetView(QQuickItem *parent = nullptr);
    void paint(QPainter *p) override;

signals:
    void changed();

private:
    NeuralModule *m_module = nullptr;
};

class InkPad : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(NeuralModule *module MEMBER m_module NOTIFY changed)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY changed)
    Q_PROPERTY(bool blank READ blank NOTIFY drawn)

public:
    explicit InkPad(QQuickItem *parent = nullptr);
    void paint(QPainter *p) override;
    bool blank() const { return m_blank; }
    Q_INVOKABLE void clear();
    Q_INVOKABLE void stroke(const QVariantList &points);  // 0..1, for the demo

signals:
    void changed();
    void drawn();

protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;

private:
    void line(QPointF a, QPointF b);
    QImage m_ink;
    QPointF m_last;
    QColor m_color{Qt::white};
    NeuralModule *m_module = nullptr;
    bool m_blank = true;
};

// Colours for code, diffs and notes inside of a TextArea.
class CodeColors : public QSyntaxHighlighter
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument *document READ quickDocument WRITE setQuickDocument NOTIFY changed)
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY changed)  // code | diff | note | log

public:
    explicit CodeColors(QObject *parent = nullptr);
    QQuickTextDocument *quickDocument() const { return m_quick; }
    void setQuickDocument(QQuickTextDocument *d);
    QString mode() const { return m_mode; }
    void setMode(const QString &m);

signals:
    void changed();

protected:
    void highlightBlock(const QString &text) override;

private:
    QPointer<QQuickTextDocument> m_quick;
    QString m_mode = "code";
};

// image://app/firefox: icons of programs from the system theme
class AppIcons : public QQuickImageProvider
{
public:
    AppIcons() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requested) override;
};
