#include <QApplication>
#include <QtCharts>
#include <QFile>
#include <QTextStream>
#include <QStringList>
#include <cmath>
#include <algorithm>
#include <QWheelEvent>
#include <QMouseEvent>

using namespace QtCharts;

struct Candle {
    QString feature;
    qint64 open_time;
    double open;
    double high;
    double low;
    double close;
    qint64 close_time;
    QString candleSide;
    double medianPrice;
    double ATR;
    double TR;
};

QList<Candle> readCandlesFromCSV(const QString &filePath) {
    QList<Candle> candles;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning("CSV file could not be opened.");
        return candles;
    }

    QTextStream in(&file);
    bool firstLine = true;
    while (!in.atEnd()) {
        QString line = in.readLine();
        if (firstLine) {
            firstLine = false;
            continue;
        }
        QStringList parts = line.split(",");
        if (parts.size() < 11) continue;

        Candle c;
        c.feature = parts[0];
        c.open_time = parts[1].toLongLong();
        c.open = parts[2].toDouble();
        c.high = parts[3].toDouble();
        c.low = parts[4].toDouble();
        c.close = parts[5].toDouble();
        c.close_time = parts[6].toLongLong();
        c.candleSide = parts[7];
        c.medianPrice = parts[8].toDouble();
        c.ATR = parts[9].toDouble();
        c.TR = parts[10].toDouble();
        candles.append(c);
    }
    return candles;
}


class InteractiveChartView : public QChartView {
    Q_OBJECT
public:
    InteractiveChartView(QChart *chart) : QChartView(chart) {
        setRenderHint(QPainter::Antialiasing);
        setDragMode(QGraphicsView::NoDrag);
        setMouseTracking(true);
    }

protected:
    void wheelEvent(QWheelEvent *event) override {
        const QPointF p0 = chart()->mapToValue(event->pos());
        qreal factor = 1.15;
        if (event->angleDelta().y() > 0) {
            chart()->zoom(factor);
        } else {
            chart()->zoom(1.0 / factor);
        }

        const QPointF p1 = chart()->mapToPosition(p0);
        const QPointF delta = p1 - event->pos();
        chart()->scroll(delta.x(), 0);
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::RightButton) {
            m_lastMousePos = event->pos();
            m_panning = true;
            setCursor(Qt::ClosedHandCursor);
        }
        QChartView::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (m_panning) {
            QPointF delta = event->pos() - m_lastMousePos;
            chart()->scroll(-delta.x(), 0);
            m_lastMousePos = event->pos();
        }
        QChartView::mouseMoveEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        if (event->button() == Qt::RightButton) {
            m_panning = false;
            setCursor(Qt::ArrowCursor);
        }
        QChartView::mouseReleaseEvent(event);
    }

private:
    bool m_panning = false;
    QPoint m_lastMousePos;
};


int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QList<Candle> candles = readCandlesFromCSV("../TestData/data.csv");
    if (candles.isEmpty()) {
        qWarning("No candle data found.");
        return -1;
    }

    QCandlestickSeries *series = new QCandlestickSeries();
    series->setIncreasingColor(Qt::green);
    series->setDecreasingColor(Qt::red);

    QScatterSeries *markerSeries = new QScatterSeries();
    markerSeries->setMarkerShape(QScatterSeries::MarkerShapeCircle);
    markerSeries->setMarkerSize(10.0);

    // Colors:
    QMap<QString, QColor> featureColors = {
        {"SwingHigh", Qt::red},
        {"SwingLow", Qt::blue},
        {"BullishFVG", Qt::green},
        {"BearishFVG", Qt::darkRed},
        {"ITH", Qt::yellow},
        {"ITL", Qt::cyan},
        {"LTH", Qt::magenta},
        {"LTL", Qt::gray}
    };

    for (const Candle &c : candles) {
        QCandlestickSet *set = new QCandlestickSet(c.open, c.high, c.low, c.close, c.open_time);
        series->append(set);

        QStringList features = c.feature.split(" ", Qt::SkipEmptyParts);

        for (const QString &feat : features) {
            QColor color = featureColors.value(feat.trimmed(), Qt::black);
            markerSeries->setColor(color);

            QPointF pos;
            if (feat == "SwingHigh" || feat == "ITH" || feat == "LTH") {
                pos = QPointF(c.open_time, c.high + 0.5);
            } else if (feat == "SwingLow" || feat == "ITL" || feat == "LTL") {
                pos = QPointF(c.open_time, c.low - 0.5);
            } else if (feat == "BullishFVG") {
                pos = QPointF(c.open_time, c.close + 0.5);
            } else if (feat == "BearishFVG") {
                pos = QPointF(c.open_time, c.close - 0.5);
            } else {
                pos = QPointF(c.open_time, c.medianPrice); // Default
            }
            markerSeries->append(pos);
        }
    }

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->addSeries(markerSeries);
    chart->setTitle("Candlestick Chart with Interactive Zoom & Pan");
    chart->legend()->hide();

    QDateTimeAxis *axisX = new QDateTimeAxis();
    axisX->setFormat("yyyy-MM-dd hh:mm");
    axisX->setTitleText("Time");

    QValueAxis *axisY = new QValueAxis();
    axisY->setTitleText("Price");

    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisX);
    series->attachAxis(axisY);
    markerSeries->attachAxis(axisX);
    markerSeries->attachAxis(axisY);

    InteractiveChartView *view = new InteractiveChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);

    QWidget window;
    QVBoxLayout *layout = new QVBoxLayout(&window);
    layout->addWidget(view);
    window.resize(1000, 700);
    window.show();

    return app.exec();
}
