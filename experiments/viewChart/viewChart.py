import sys
from PySide6.QtWidgets import QApplication, QWidget, QVBoxLayout, QLabel
from PySide6.QtCharts import (QCandlestickSeries, QCandlestickSet,
                              QChart, QChartView,
                              QBarSet, QBarSeries, QBarCategoryAxis,
                              QValueAxis, QDateTimeAxis)
from PySide6.QtCore import QDateTime, Qt, QPoint
from PySide6.QtGui import QPainter


class ChartView(QChartView):
    def __init__(self, chart, parent=None):
        super().__init__(chart, parent)
        self.setRenderHint(QPainter.Antialiasing)
        self.last_mouse_pos = None
        self.setRubberBand(QChartView.RectangleRubberBand)  # Kutu ile zoom

    def wheelEvent(self, event):
        # Fare tekerleği ile zoom
        zoom_factor = 1.2
        if event.angleDelta().y() > 0:
            self.chart().zoom(zoom_factor)
        else:
            self.chart().zoom(1/zoom_factor)

    def mousePressEvent(self, event):
        if event.button() == Qt.LeftButton:
            self.last_mouse_pos = event.pos()
            event.accept()
        else:
            super().mousePressEvent(event)

    def mouseMoveEvent(self, event):
        if self.last_mouse_pos is not None:
            delta = event.pos() - self.last_mouse_pos
            self.last_mouse_pos = event.pos()
            self.chart().scroll(-delta.x(), delta.y())
            event.accept()
        else:
            super().mouseMoveEvent(event)

    def mouseReleaseEvent(self, event):
        if event.button() == Qt.LeftButton:
            self.last_mouse_pos = None
            event.accept()
        else:
            super().mouseReleaseEvent(event)


def main():
    app = QApplication(sys.argv)

    # --- Example Data ---
    base_ts = QDateTime.currentDateTime().toMSecsSinceEpoch()
    candles = [
        {"ts": base_ts + i*60_000, "open": o, "high": h, "low": l, "close": c}
        for i,(o,h,l,c) in enumerate([
            (100.0, 105.0, 99.0, 104.0),
            (104.0, 107.0, 103.0, 105.5),
            (105.5, 110.0, 105.0, 109.0),
            (109.0, 111.0, 107.5, 108.0),
            (108.0, 112.0, 107.0, 111.0),
            (111.0, 113.0, 109.0, 110.0),
        ])
    ]

    # --- TR and ATR ---
    prev_close = None
    trs = []
    for c in candles:
        if prev_close is None:
            tr = c["high"] - c["low"]
        else:
            tr = max(c["high"] - c["low"], abs(c["high"] - prev_close), abs(c["low"] - prev_close))
        trs.append(tr)
        prev_close = c["close"]
    period = 3
    atrs = []
    for i in range(len(trs)):
        w = trs[max(0, i-period+1):i+1]
        atrs.append(sum(w)/len(w))

    # --- Candlestick chart ---
    cs = QCandlestickSeries()
    cs.setIncreasingColor(Qt.green)
    cs.setDecreasingColor(Qt.red)
    cs.setBodyWidth(0.6)
    for c in candles:
        s = QCandlestickSet(c["open"], c["high"], c["low"], c["close"], c["ts"])
        cs.append(s)

    chart = QChart()
    chart.addSeries(cs)
    chart.setTitle("Candlestick + Zoom/Pan")
    chart.legend().hide()

    axis_x = QDateTimeAxis()
    axis_x.setFormat("hh:mm")
    axis_x.setTickCount(len(candles))
    axis_y = QValueAxis()
    axis_y.setLabelFormat("%.2f")

    chart.addAxis(axis_x, Qt.AlignBottom)
    chart.addAxis(axis_y, Qt.AlignLeft)
    cs.attachAxis(axis_x)
    cs.attachAxis(axis_y)

    # --- ATR bar chart ---
    barset = QBarSet("ATR")
    for v in atrs:
        barset.append(v)
    barseries = QBarSeries()
    barseries.append(barset)

    chart2 = QChart()
    chart2.addSeries(barseries)
    chart2.legend().hide()
    chart2.setTitle(f"ATR (period={period})")

    categories = [QDateTime.fromMSecsSinceEpoch(c["ts"]).toString("hh:mm") for c in candles]
    axis_cat = QBarCategoryAxis()
    axis_cat.append(categories)
    axis_val = QValueAxis()
    chart2.addAxis(axis_cat, Qt.AlignBottom)
    chart2.addAxis(axis_val, Qt.AlignLeft)
    barseries.attachAxis(axis_cat)
    barseries.attachAxis(axis_val)

    # --- Chart views ---
    view = ChartView(chart)   # zoom/pan özellikli view
    view2 = QChartView(chart2)
    view2.setRenderHint(QPainter.Antialiasing)

    # Hover label
    info = QLabel("Hover a candle to see values")
    def on_hover(status, cs_set):
        if status and cs_set:
            dt = QDateTime.fromMSecsSinceEpoch(int(cs_set.timestamp())).toString("yyyy-MM-dd hh:mm")
            info.setText(f"{dt}  O:{cs_set.open():.2f} H:{cs_set.high():.2f} L:{cs_set.low():.2f} C:{cs_set.close():.2f}")
        else:
            info.setText("")
    cs.hovered.connect(on_hover)

    # --- Layout ---
    win = QWidget()
    lay = QVBoxLayout(win)
    lay.addWidget(view, stretch=3)
    lay.addWidget(view2, stretch=1)
    lay.addWidget(info)
    win.setWindowTitle("Qt Candlestick + ATR with Zoom/Pan")
    win.resize(1000, 700)
    win.show()

    sys.exit(app.exec())

if __name__ == "__main__":
    main()
