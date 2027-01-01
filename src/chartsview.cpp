#include "chartsview.h"
#include <cmath>
#include <algorithm>
#include <QFont>
#include <QPen>
#include <QBrush>
#include <QSlider>
// --- InteractiveChartView ---

InteractiveChartView::InteractiveChartView(QChart *chart, QWidget *parent)
    : QChartView(chart, parent)
{
    setRenderHint(QPainter::Antialiasing, true);
}

void InteractiveChartView::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit doubleClicked();
        event->accept();
        return;
    }
    QChartView::mouseDoubleClickEvent(event);
}

// --- InteractivePieView ---

InteractivePieView::InteractivePieView(QChart *chart, QPieSeries *series, bool isDark,
                                       const PieChartSettings &initialSettings, QWidget *parent)
    : QChartView(chart, parent), m_series(series), m_isDark(isDark)
{
    setRenderHint(QPainter::Antialiasing, true);
    setFocusPolicy(Qt::StrongFocus);

    m_legLengthFactor = qBound(0.06, initialSettings.legLengthFactor, 0.65);
    m_fontPixelSize   = qBound(8, initialSettings.fontPixelSize, 24);
    if (m_series) {
        m_series->setPieSize(qBound(0.25, initialSettings.pieSize, 0.85));
        m_series->setHorizontalPosition(qBound(0.20, initialSettings.posX, 0.80));
        m_series->setVerticalPosition(qBound(0.20, initialSettings.posY, 0.80));
    }
    applyBackgroundStyle();
}

PieChartSettings InteractivePieView::currentSettings() const
{
    PieChartSettings cfg;
    cfg.legLengthFactor = m_legLengthFactor;
    cfg.fontPixelSize   = m_fontPixelSize;
    if (m_series) {
        cfg.pieSize = m_series->pieSize();
        cfg.posX    = m_series->horizontalPosition();
        cfg.posY    = m_series->verticalPosition();
    }
    return cfg;
}

void InteractivePieView::applyBackgroundStyle()
{
    if (!chart()) return;

    if (m_manualMode) {
        if (m_isDark) {
            chart()->setBackgroundBrush(QBrush(QColor("#1E3A5F")));
            chart()->setBackgroundPen(QPen(QColor("#38BDF8"), 2.2));
        } else {
            chart()->setBackgroundBrush(QBrush(QColor("#DBEAFE")));
            chart()->setBackgroundPen(QPen(QColor("#0284C7"), 2.2));
        }
    } else {
        if (m_isDark) {
            // Восстанавливаем штатный тёмный фон карточки БЕЗ вызова setTheme(),
            // чтобы не сбрасывать прозрачность плоских секторов QPieSlice
            chart()->setBackgroundBrush(QBrush(QColor("#1E1E24")));
            chart()->setBackgroundPen(QPen(QColor("#3F3F46"), 1.0));
        } else {
            chart()->setBackgroundBrush(QBrush(QColor("#E6ECF2")));
            chart()->setBackgroundPen(QPen(QColor("#94A3B8"), 1.0));
        }
    }
}

void InteractivePieView::setManualEditMode(bool enabled)
{
    bool wasEditing = m_manualMode;
    m_manualMode = enabled;
    applyBackgroundStyle();

    if (m_manualMode) {
        setFocus();
    } else if (wasEditing) {
        emit settingsCommitted(currentSettings());
    }
    viewport()->update();
}

void InteractivePieView::setDarkTheme(bool isDark)
{
    m_isDark = isDark;
    applyBackgroundStyle();
    viewport()->update();
}

void InteractivePieView::paintEvent(QPaintEvent *event)
{
    QChartView::paintEvent(event);

    if (!m_series || !chart() || m_series->slices().isEmpty()) return;

    QRectF plotArea = chart()->plotArea();
    if (plotArea.width() < 40.0 || plotArea.height() < 40.0) return;

    double minPlotDim = qMin(plotArea.width(), plotArea.height());
    double rxOuter = (minPlotDim * m_series->pieSize()) * 0.54;
    if (rxOuter < 12.0) return;

    // Параметры 3D-перспективы (наклонный эллипс + высота стенки экструзии)
    const double tiltRatio = 0.64;               // Сжатие по вертикали для 3D-наклона
    double ryOuter = rxOuter * tiltRatio;
    double holeRatio = qBound(0.20, m_series->holeSize(), 0.75);
    double rxInner = rxOuter * holeRatio;
    double ryInner = ryOuter * holeRatio;
    double extrudeH = qBound(10.0, rxOuter * 0.22, 26.0); // Толщина (высота) бублика

    QPointF center(
        plotArea.left() + plotArea.width() * m_series->horizontalPosition(),
        plotArea.top() + plotArea.height() * m_series->verticalPosition() - extrudeH * 0.35
        );

    QRectF outerTopRect(center.x() - rxOuter, center.y() - ryOuter, rxOuter * 2.0, ryOuter * 2.0);
    QRectF innerTopRect(center.x() - rxInner, center.y() - ryInner, rxInner * 2.0, ryInner * 2.0);
    QRectF outerBotRect = outerTopRect.translated(0.0, extrudeH);
    //QRectF innerBotRect = innerTopRect.translated(0.0, extrudeH);

    // Вспомогательная функция: точка на эллипсе по углу QtCharts (0° = верх/12ч, по часовой)
    auto ellipsePt = [&](double degClockwise, double rx, double ry, double yOff = 0.0) -> QPointF {
        double rad = qDegreesToRadians(degClockwise);
        return QPointF(center.x() + std::sin(rad) * rx,
                       center.y() - std::cos(rad) * ry + yOff);
    };

    // Перевод угла QtCharts (0° = 12ч, по часовой) в угол QPainter (0° = 3ч, против часовой)
    auto toQtPainterAngle = [](double degClockwise) -> double {
        return 90.0 - degClockwise;
    };

    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 1. Мягкая падающая тень под бубликом
    {
        QRadialGradient shadowGrad(center.x(), center.y() + extrudeH + ryOuter * 0.12, rxOuter * 1.08);
        shadowGrad.setColorAt(0.0, QColor(0, 0, 0, m_isDark ? 95 : 55));
        shadowGrad.setColorAt(0.75, QColor(0, 0, 0, m_isDark ? 45 : 22));
        shadowGrad.setColorAt(1.0, QColor(0, 0, 0, 0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(shadowGrad);
        painter.drawEllipse(outerBotRect.adjusted(-6, 2, 6, 8));
    }

    struct SliceGeom {
        QPieSlice *slice = nullptr;
        double startDeg = 0.0;
        double spanDeg = 0.0;
        double midDeg = 0.0;
    };

    auto getSliceColor = [](QPieSlice *sl) -> QColor {
        QVariant v = sl->property("sliceColor");
        return v.isValid() ? v.value<QColor>() : sl->color();
    };

    QVector<SliceGeom> activeSlices;
    for (QPieSlice *sl : m_series->slices()) {
        if (sl->percentage() <= 0.0) continue;
        activeSlices.append({ sl, sl->startAngle(), sl->angleSpan(), sl->startAngle() + sl->angleSpan() * 0.5 });
    }


    // 2. Внутренняя стенка отверстия бублика (видна в верхней дуге отверстия: от 270° через 0° до 90°)
    for (const SliceGeom &sg : activeSlices) {
        double s1 = sg.startDeg;
        double s2 = sg.startDeg + sg.spanDeg;
        // Разбиваем сектор на мелкие шаги, чтобы корректно отрисовать видимую часть внутренней стенки
        int steps = qMax(1, qCeil(sg.spanDeg / 3.0));
        double dStep = sg.spanDeg / steps;
        QColor sideCol = getSliceColor(sg.slice).darker(165);
        for (int k = 0; k < steps; ++k) {
            double a0 = s1 + k * dStep;
            double a1 = a0 + dStep;
            double aMid = (a0 + a1) * 0.5;
            double radMid = qDegreesToRadians(aMid);
            // Внутренняя стенка видна, когда нормаль смотрит вниз (cos(radMid) > 0, т.е. верхняя половина кольца)
            if (std::cos(radMid) > -0.05) {
                QPainterPath wall;
                wall.moveTo(ellipsePt(a0, rxInner, ryInner, 0.0));
                wall.lineTo(ellipsePt(a1, rxInner, ryInner, 0.0));
                wall.lineTo(ellipsePt(a1, rxInner, ryInner, extrudeH));
                wall.lineTo(ellipsePt(a0, rxInner, ryInner, extrudeH));
                wall.closeSubpath();

                double shade = 0.72 + 0.28 * std::sin(radMid);
                QColor c = sideCol;
                c.setRgbF(qBound(0.0, c.redF() * shade, 1.0),
                          qBound(0.0, c.greenF() * shade, 1.0),
                          qBound(0.0, c.blueF() * shade, 1.0));
                painter.setPen(QPen(c, 0.6));
                painter.setBrush(c);
                painter.drawPath(wall);
            }
        }
        Q_UNUSED(s2);
    }

    // 3. Внешняя боковая стенка бублика (видна в нижней дуге: от 90° через 180° до 270°)
    for (const SliceGeom &sg : activeSlices) {
        int steps = qMax(1, qCeil(sg.spanDeg / 3.0));
        double dStep = sg.spanDeg / steps;
        QColor baseSide = getSliceColor(sg.slice).darker(145);

        for (int k = 0; k < steps; ++k) {
            double a0 = sg.startDeg + k * dStep;
            double a1 = a0 + dStep;
            double aMid = (a0 + a1) * 0.5;
            double radMid = qDegreesToRadians(aMid);
            // Внешняя стенка видна в передней (нижней) полусфере (cos(radMid) <= 0.05)
            if (std::cos(radMid) <= 0.05) {
                QPainterPath wall;
                wall.moveTo(ellipsePt(a0, rxOuter, ryOuter, 0.0));
                wall.lineTo(ellipsePt(a1, rxOuter, ryOuter, 0.0));
                wall.lineTo(ellipsePt(a1, rxOuter, ryOuter, extrudeH));
                wall.lineTo(ellipsePt(a0, rxOuter, ryOuter, extrudeH));
                wall.closeSubpath();

                // Плавное боковое освещение слева направо
                double light = 0.85 - 0.22 * std::sin(radMid);
                QColor c = baseSide;
                c.setRgbF(qBound(0.0, c.redF() * light, 1.0),
                          qBound(0.0, c.greenF() * light, 1.0),
                          qBound(0.0, c.blueF() * light, 1.0));
                painter.setPen(QPen(c, 0.6));
                painter.setBrush(c);
                painter.drawPath(wall);
            }
        }
    }

    // Нижняя контурная линия передней стенки для чёткости границы
    {
        QPen botRimPen(m_isDark ? QColor(15, 15, 18, 180) : QColor(40, 40, 45, 140), 1.2);
        painter.setPen(botRimPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawArc(outerBotRect, 180 * 16, 180 * 16);
    }

    // 4. Верхняя объёмная поверхность секторов бублика с лёгким градиентом блика
    QColor borderCol = m_isDark ? QColor("#1E1E24") : QColor("#2D3748");
    for (const SliceGeom &sg : activeSlices) {
        double qtStart = toQtPainterAngle(sg.startDeg);
        double qtSpan = -sg.spanDeg;

        QPainterPath ringSlice;
        ringSlice.moveTo(ellipsePt(sg.startDeg, rxOuter, ryOuter));
        ringSlice.arcTo(outerTopRect, qtStart, qtSpan);
        ringSlice.lineTo(ellipsePt(sg.startDeg + sg.spanDeg, rxInner, ryInner));
        ringSlice.arcTo(innerTopRect, qtStart + qtSpan, -qtSpan);
        ringSlice.closeSubpath();

        QColor baseCol = getSliceColor(sg.slice);
        QLinearGradient topGrad(outerTopRect.topLeft(), outerTopRect.bottomRight());
        topGrad.setColorAt(0.0, baseCol.lighter(118));
        topGrad.setColorAt(0.55, baseCol);
        topGrad.setColorAt(1.0, baseCol.darker(115));

        painter.setPen(QPen(borderCol, 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(topGrad);
        painter.drawPath(ringSlice);
    }

    // Тонкий световой ободок по верхнему краю для эффекта объёмной фаски
    {
        painter.setPen(QPen(QColor(255, 255, 255, m_isDark ? 55 : 95), 1.1));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(outerTopRect.adjusted(0.8, 0.8, -0.8, -0.8));
    }

    // 5. Многострочные выноски ("ноги" + полки + перенос текста без перекрытий)
    struct CalloutItem {
        QPieSlice *slice = nullptr;
        QString text;
        bool isRight = true;
        QPointF anchorPt;
        QPointF elbowPt;
        double targetY = 0.0;
        double textW = 0.0;
        double textH = 0.0;
    };

    QFont labelFont = font();
    labelFont.setPixelSize(m_fontPixelSize);
    QFontMetrics fm(labelFont);

    const double legLen = qMax(14.0, rxOuter * m_legLengthFactor);
    const double shelfLen = 12.0;
    const double padEdge = 8.0;
    const double textGap = 5.0;

    QVector<CalloutItem> leftItems;
    QVector<CalloutItem> rightItems;

    for (const SliceGeom &sg : activeSlices) {
        double rad = qDegreesToRadians(sg.midDeg);
        double dx = std::sin(rad);
        double dy = -std::cos(rad);

        CalloutItem item;
        item.slice = sg.slice;
        item.text = sg.slice->label();
        item.isRight = (dx >= 0.0);

        // Точка крепления на внешнем 3D-эллипсе
        item.anchorPt = QPointF(center.x() + dx * rxOuter, center.y() + dy * ryOuter);
        item.elbowPt = QPointF(center.x() + dx * (rxOuter + legLen),
                               center.y() + dy * (ryOuter + legLen * tiltRatio));
        item.targetY = item.elbowPt.y();

        double maxAvailW = item.isRight
                               ? (width() - padEdge - (item.elbowPt.x() + shelfLen + textGap))
                               : ((item.elbowPt.x() - shelfLen - textGap) - padEdge);
        maxAvailW = qBound(68.0, maxAvailW, 240.0);

        QRect textRect = fm.boundingRect(QRect(0, 0, qRound(maxAvailW), 400),
                                         Qt::TextWordWrap | (item.isRight ? Qt::AlignLeft : Qt::AlignRight),
                                         item.text);
        item.textW = maxAvailW;
        item.textH = textRect.height() + 2.0;

        if (item.isRight) rightItems.append(item);
        else leftItems.append(item);
    }

    auto resolveSideOverlaps = [&](QVector<CalloutItem> &list) {
        if (list.isEmpty()) return;
        std::sort(list.begin(), list.end(), [](const CalloutItem &a, const CalloutItem &b) {
            return a.targetY < b.targetY;
        });
        const double vSpacing = 4.0;
        const double topLimit = 28.0;
        const double botLimit = height() - 6.0;
        if (list[0].targetY - list[0].textH * 0.5 < topLimit) {
            list[0].targetY = topLimit + list[0].textH * 0.5;
        }

        for (int i = 1; i < list.size(); ++i) {
            double prevBottom = list[i - 1].targetY + list[i - 1].textH * 0.5;
            double curTop = list[i].targetY - list[i].textH * 0.5;
            if (curTop < prevBottom + vSpacing) {
                list[i].targetY = prevBottom + vSpacing + list[i].textH * 0.5;
            }
        }
        double lastBottom = list.last().targetY + list.last().textH * 0.5;
        if (lastBottom > botLimit) {
            list.last().targetY = botLimit - list.last().textH * 0.5;
            for (int i = list.size() - 2; i >= 0; --i) {
                double nextTop = list[i + 1].targetY - list[i + 1].textH * 0.5;
                double curBottom = list[i].targetY + list[i].textH * 0.5;
                if (curBottom > nextTop - vSpacing) {
                    list[i].targetY = nextTop - vSpacing - list[i].textH * 0.5;
                }
            }
        }
    };
    resolveSideOverlaps(leftItems);
    resolveSideOverlaps(rightItems);
    painter.setFont(labelFont);
    QColor textColor = m_isDark ? QColor("#F1F5F9") : QColor("#1E293B");
    QColor lineColor = m_isDark ? QColor("#94A3B8") : QColor("#475569");
    auto drawSide = [&](const QVector<CalloutItem> &list) {

        for (const CalloutItem &it : list) {
            double sign = it.isRight ? 1.0 : -1.0;
            QPointF kneePt(it.elbowPt.x(), it.targetY);
            QPointF shelfEnd(kneePt.x() + sign * shelfLen, it.targetY);
            QPen linePen(lineColor, 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter.setPen(linePen);
            painter.setBrush(Qt::NoBrush);
            QPainterPath path;
            path.moveTo(it.anchorPt);
            path.lineTo(kneePt);
            path.lineTo(shelfEnd);
            painter.drawPath(path);
           painter.setBrush(getSliceColor(it.slice));
            painter.drawEllipse(it.anchorPt, 2.6, 2.6);
            painter.setPen(textColor);
            QRectF box = it.isRight
                             ? QRectF(shelfEnd.x() + textGap, it.targetY - it.textH * 0.5, it.textW, it.textH)
                             : QRectF(shelfEnd.x() - textGap - it.textW, it.targetY - it.textH * 0.5, it.textW, it.textH);
            int flags = Qt::TextWordWrap | Qt::AlignVCenter | (it.isRight ? Qt::AlignLeft : Qt::AlignRight);
            painter.drawText(box, flags, it.text);
        }
    };
    drawSide(leftItems);
    drawSide(rightItems);
}

void InteractivePieView::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit doubleClicked();
        event->accept();
        return;
    }
    QChartView::mouseDoubleClickEvent(event);
}

void InteractivePieView::wheelEvent(QWheelEvent *event)
{
    if (!m_manualMode || !m_series) {
        QChartView::wheelEvent(event);
        return;
    }

    int delta = event->angleDelta().y();
    if (delta == 0) return;
    double stepSign = (delta > 0) ? 1.0 : -1.0;

    Qt::KeyboardModifiers mods = event->modifiers();
    if ((mods & Qt::ControlModifier) && (mods & Qt::ShiftModifier)) {
        m_fontPixelSize = qBound(8, m_fontPixelSize + static_cast<int>(stepSign), 24);
        viewport()->update();
        event->accept();
        return;
    }

    if (mods & Qt::ControlModifier) {
        m_legLengthFactor = qBound(0.06, m_legLengthFactor + stepSign * 0.03, 0.65);
        viewport()->update();
        event->accept();
        return;
    }

    if (mods & Qt::ShiftModifier) {
        m_fontPixelSize = qBound(8, m_fontPixelSize + static_cast<int>(stepSign), 24);
        viewport()->update();
        event->accept();
        return;
    }

    double newSize = qBound(0.25, m_series->pieSize() + stepSign * 0.04, 0.85);
    m_series->setPieSize(newSize);
    viewport()->update();
    event->accept();
}

void InteractivePieView::keyPressEvent(QKeyEvent *event)
{
    if (!m_manualMode || !m_series) {
        QChartView::keyPressEvent(event);
        return;
    }

    const double moveStep = 0.02;
    switch (event->key()) {
    case Qt::Key_Left:
        m_series->setHorizontalPosition(qBound(0.20, m_series->horizontalPosition() - moveStep, 0.80));
        viewport()->update();
        event->accept();
        return;
    case Qt::Key_Right:
        m_series->setHorizontalPosition(qBound(0.20, m_series->horizontalPosition() + moveStep, 0.80));
        viewport()->update();
        event->accept();
        return;
    case Qt::Key_Up:
        m_series->setVerticalPosition(qBound(0.20, m_series->verticalPosition() - moveStep, 0.80));
        viewport()->update();
        event->accept();
        return;
    case Qt::Key_Down:
        m_series->setVerticalPosition(qBound(0.20, m_series->verticalPosition() + moveStep, 0.80));
        viewport()->update();
        event->accept();
        return;
    case Qt::Key_Escape:
        setManualEditMode(false);
        emit statusMessageRequested("Ручная настройка диаграммы завершена");
        event->accept();
        return;
    default:
        break;
    }
    QChartView::keyPressEvent(event);
}

void InteractivePieView::focusOutEvent(QFocusEvent *event)
{
    if (m_manualMode) {
        setManualEditMode(false);
        emit statusMessageRequested("Ручная настройка диаграммы завершена");
    }
    QChartView::focusOutEvent(event);
}


// --- AnalysisChartsWidget ---

AnalysisChartsWidget::AnalysisChartsWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *rootLay = new QVBoxLayout(this);
    rootLay->setContentsMargins(6, 6, 6, 6);
    rootLay->setSpacing(6);


    m_mainSplitter = new QSplitter(Qt::Vertical, this);

    m_topSplitter = new QSplitter(Qt::Horizontal, m_mainSplitter);
    auto createCell = [](QSplitter *parentSplitter, QHBoxLayout *&outLay) -> QWidget * {
        auto *w = new QWidget(parentSplitter);
        outLay = new QHBoxLayout(w);
        outLay->setContentsMargins(2, 2, 2, 2);
        return w;
    };

    m_topSplitter->addWidget(createCell(m_topSplitter, m_topCell1));
    m_topSplitter->addWidget(createCell(m_topSplitter, m_topCell2));
    m_topSplitter->addWidget(createCell(m_topSplitter, m_topCell3));

    m_bottomSplitter = new QSplitter(Qt::Horizontal, m_mainSplitter);
    m_bottomSplitter->addWidget(createCell(m_bottomSplitter, m_botCell1));
    m_bottomSplitter->addWidget(createCell(m_bottomSplitter, m_botCell2));
    m_bottomSplitter->addWidget(createCell(m_bottomSplitter, m_botCell3));

    m_mainSplitter->addWidget(m_topSplitter);
    m_mainSplitter->addWidget(m_bottomSplitter);
    m_mainSplitter->setSizes({ 500, 500 });

    rootLay->addWidget(m_mainSplitter, 1);

}


void AnalysisChartsWidget::clearLayout(QLayout *lay)
{
    if (!lay) return;
    while (QLayoutItem *item = lay->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            delete w;
        }
        delete item;
    }
}

bool AnalysisChartsWidget::canToggleDiagramStyle() const
{
    return (m_fullscreen == FullscreenChart::None) && !m_proboscisSplitView;
}

bool AnalysisChartsWidget::canToggleCurveStyle() const
{
    if (m_fullscreen != FullscreenChart::None) {
        return (m_fullscreen == FullscreenChart::HistCi ||
                m_fullscreen == FullscreenChart::HistDsa ||
                m_fullscreen == FullscreenChart::HistHi);
    }
    return !m_proboscisSplitView;
}

bool AnalysisChartsWidget::canShowScatterBottom() const
{
    return (m_fullscreen == FullscreenChart::None) &&
           !m_proboscisSplitView &&
           (m_bottomMode == BottomViewMode::Composition);
}


bool AnalysisChartsWidget::canToggleProboscisSplit() const
{
    return (m_fullscreen == FullscreenChart::None) &&
           m_res.valid && m_res.hasProboscis && m_res.probInMm;
}

void AnalysisChartsWidget::setDiagramStyle(DiagramStyle style)
{
    if (m_diagramStyle == style) return;
    m_diagramStyle = style;
    updateToolbarControls();
    rebuildAll();
}

void AnalysisChartsWidget::setCurveStyle(CurveStyle style)
{
    if (m_curveStyle == style) return;
    m_curveStyle = style;
    updateToolbarControls();
    rebuildAll();
}

void AnalysisChartsWidget::setBottomViewMode(BottomViewMode mode)
{
    if (m_bottomMode == mode) return;
    m_bottomMode = mode;
    updateToolbarControls();
    rebuildAll();
}

void AnalysisChartsWidget::setProboscisSplitView(bool enabled)
{
    bool canSplit = (m_res.valid && m_res.hasProboscis && m_res.probInMm);
    bool target = enabled && canSplit;
    if (m_proboscisSplitView == target) return;
    m_proboscisSplitView = target;
    updateToolbarControls();
    rebuildAll();
}

void AnalysisChartsWidget::updateToolbarControls()
{
    bool hasProb = (m_res.valid && m_res.hasProboscis && m_res.probInMm);
    if (!hasProb && m_proboscisSplitView) {
        m_proboscisSplitView = false;
    }

    emit controlsStateChanged();
}
void AnalysisChartsWidget::exitFullscreen()
{
    if (m_fullscreen == FullscreenChart::None) return;
    m_fullscreen = FullscreenChart::None;
    updateToolbarControls();
    rebuildAll();
}
void AnalysisChartsWidget::updateData(const AnalysisResult &res,
                                      const QVector<BreedStandard> &breeds,
                                      const QColor &hybridColor,
                                      bool isDarkTheme)
{
    m_res = res;
    m_breeds = breeds;
    m_hybridColor = hybridColor;
    m_isDark = isDarkTheme;
    m_fullscreen = FullscreenChart::None;
    updateToolbarControls();
    rebuildAll();
}

void AnalysisChartsWidget::setTheme(bool isDarkTheme)
{
    if (m_isDark == isDarkTheme) return;
    m_isDark = isDarkTheme;
    rebuildAll();
}
void AnalysisChartsWidget::setPieSettings(const PieChartSettings &actualCfg, const PieChartSettings &probCfg)
{
    m_actualPieSettings = actualCfg;
    m_probPieSettings   = probCfg;
    if (m_res.valid && m_res.fullGroups >= 2) {
        rebuildAll();
    }
}


void AnalysisChartsWidget::applyChartThemeStyle(QChart *chart) const
{
    if (!chart) return;
    const QPalette savedAppPal = qApp->palette();
    chart->setTheme(m_isDark ? QChart::ChartThemeDark : QChart::ChartThemeLight);
    qApp->setPalette(savedAppPal);

    if (m_isDark) {
        return;
    }

    // Мягкий приглушённый серо-сланцевый фон карточки и области сетки для светлой темы

    chart->setBackgroundBrush(QBrush(QColor("#E6ECF2")));
    chart->setBackgroundPen(QPen(QColor("#94A3B8"), 1.0));
    chart->setPlotAreaBackgroundVisible(true);
    chart->setPlotAreaBackgroundBrush(QBrush(QColor("#DCE3EC")));

    QColor titleCol("#0F172A");
    QColor axisLabelCol("#1E293B");
    QColor axisLineCol("#475569");
    QColor gridLineCol("#94A3B8"); // Чёткие, хорошо различимые линии сетки

    chart->setTitleBrush(QBrush(titleCol));
    if (chart->legend()) {
        chart->legend()->setLabelColor(titleCol);
    }

    for (QAbstractAxis *ax : chart->axes()) {
        ax->setLinePen(QPen(axisLineCol, 1.2));
        ax->setGridLinePen(QPen(gridLineCol, 0.9));
        ax->setLabelsBrush(QBrush(axisLabelCol));
        ax->setTitleBrush(QBrush(titleCol));
    }
}


// Алгоритм монотонного кубического сплайна Эрмита (Fritsch-Carlson / PCHIP)
QVector<QPointF> AnalysisChartsWidget::buildMonotoneSpline(const QVector<QPointF> &knots, int subdivisions)
{
    const int n = knots.size();
    if (n <= 2 || subdivisions <= 1) {
        return knots;
    }

    QVector<double> h(n - 1);
    QVector<double> delta(n - 1);
    for (int i = 0; i < n - 1; ++i) {
        h[i] = knots[i + 1].x() - knots[i].x();
        if (qAbs(h[i]) < 1e-12) h[i] = 1e-12;
        delta[i] = (knots[i + 1].y() - knots[i].y()) / h[i];
    }
    QVector<double> m(n, 0.0);
    m[0] = delta[0];
    m[n - 1] = delta[n - 2];
    for (int i = 1; i < n - 1; ++i) {
        if (delta[i - 1] * delta[i] <= 0.0) {
            m[i] = 0.0;
        } else {
            double w1 = 2.0 * h[i] + h[i - 1];
            double w2 = h[i] + 2.0 * h[i - 1];
            m[i] = (w1 + w2) / (w1 / delta[i - 1] + w2 / delta[i]);
        }
    }
    for (int i = 0; i < n - 1; ++i) {
        if (qAbs(delta[i]) < 1e-12) {
            m[i] = 0.0;
            m[i + 1] = 0.0;
        } else {
            double alpha = m[i] / delta[i];
            double beta = m[i + 1] / delta[i];
            double hyp = std::hypot(alpha, beta);
            if (hyp > 3.0) {
                double tau = 3.0 / hyp;
                m[i] = tau * alpha * delta[i];
                m[i + 1] = tau * beta * delta[i];
            }
        }
    }
    QVector<QPointF>  curve;
    curve.reserve((n - 1) * subdivisions + 1);
    for (int i = 0; i < n - 1; ++i) {
        double x0 = knots[i].x();
        double y0 = knots[i].y();
        double y1 = knots[i + 1].y();
        double step = h[i];
        for (int s = 0; s < subdivisions; ++s) {
         double t = static_cast<double>(s) / subdivisions;

            double t2 = t * t;
            double t3 = t2 * t;
            double h00 = 2.0 * t3 - 3.0 * t2 + 1.0;
            double h10 = t3 - 2.0 * t2 + t;
            double h01 = -2.0 * t3 + 3.0 * t2;
            double h11 = t3 - t2;
            double x = x0 + t * step;
            double y = h00 * y0 + h10 * step * m[i] + h01 * y1 + h11 * step * m[i + 1];
            if (y < 0.0) y = 0.0;
            curve.append(QPointF(x, y));
        }
    }
    curve.append(knots.last());
    return curve;
}
void AnalysisChartsWidget::rebuildAll()
{
    if (m_isDark) {
        setStyleSheet("");
    } else {
        setStyleSheet("AnalysisChartsWidget { background-color: #CBD5E1; }");
    }

    clearLayout(m_topCell1);
    clearLayout(m_topCell2);
    clearLayout(m_topCell3);
    clearLayout(m_botCell1);
    clearLayout(m_botCell2);
    clearLayout(m_botCell3);
    if (!m_res.valid || m_res.fullGroups < 2) {
        emit bottomHintChanged("Недостаточно данных для построения графиков (нужно минимум 2 полных образца).", "");
        return;
    }
    // --- Полноэкранный режим ---
    if (m_fullscreen != FullscreenChart::None) {
        m_topSplitter->setVisible(true);
        m_bottomSplitter->setVisible(false);
        m_mainSplitter->setSizes({ 1000, 0 });
        m_topSplitter->setSizes({ 1000, 0, 0 });
        QWidget *fullWidget = nullptr;
        switch (m_fullscreen) {
        case FullscreenChart::HistCi:       fullWidget = createDistributionFullscreen(0); break;
        case FullscreenChart::HistDsa:      fullWidget = createDistributionFullscreen(1); break;
        case FullscreenChart::HistHi:       fullWidget = createDistributionFullscreen(2); break;
        case FullscreenChart::ScatterDsaCi: fullWidget = createScatterChart(0, true); break;
        case FullscreenChart::ScatterDsaHi: fullWidget = createScatterChart(1, true); break;
        case FullscreenChart::ScatterHiCi:  fullWidget = createScatterChart(2, true); break;
        case FullscreenChart::ScatterCiDh:  fullWidget = createScatterChart(3, true); break;
        case FullscreenChart::ScatterDsaDh: fullWidget = createScatterChart(4, true); break;
        case FullscreenChart::ScatterHiDh:  fullWidget = createScatterChart(5, true); break;
        default: break;
        }
        if (fullWidget) {
            m_topCell1->addWidget(fullWidget);
        }
        emit bottomHintChanged("Полноэкранный просмотр графика", "Двойной клик мышкой или Esc вернёт сетку графиков");
        return;
    }
    // --- Обычный режим сетки ---
    m_topSplitter->setVisible(true);
    m_bottomSplitter->setVisible(true);
    m_mainSplitter->setSizes({ 480, 520 });

    if (m_proboscisSplitView && m_res.hasProboscis && m_res.probInMm) {
        if (!m_res.canCalcDsa) {
            auto *lbl = new QLabel("Диаграммы рассеяния доступны для схем на 7 или 8 меток (где рассчитывается DsA).", this);
            lbl->setAlignment(Qt::AlignCenter);
            m_topCell1->addWidget(lbl);
            m_topSplitter->setSizes({ 1000, 0, 0 });
            m_bottomSplitter->setSizes({ 0, 0, 0 });
            return;
        }

        // Верхняя панель: рассеяние без хоботков (DsA/Ci, DsA/Hi, Hi/Ci)
        m_topCell1->addWidget(createScatterChart(0, false));
        int tw2 = 0, tw3 = 0;
        if (m_res.canCalcHi) {
            m_topCell2->addWidget(createScatterChart(1, false));
            m_topCell3->addWidget(createScatterChart(2, false));
            tw2 = 1;
            tw3 = 1;
        }
        m_topSplitter->setSizes({ 400, tw2 * 400, tw3 * 400 });

        // Нижняя панель: рассеяние с хоботками (Ci/Dh, DsA/Dh, Hi/Dh)
        m_botCell1->addWidget(createScatterChart(3, false));
        m_botCell2->addWidget(createScatterChart(4, false));
        int bw3 = 0;
        if (m_res.canCalcHi) {
            m_botCell3->addWidget(createScatterChart(5, false));
            bw3 = 1;
        }
        m_bottomSplitter->setSizes({ 400, 400, bw3 * 400 });

        emit bottomHintChanged(
            "Диаграммы рассеяния по признакам крыла и длине хоботка",
            "Двойной клик по любому графику развернёт его на весь экран с эталонными зонами пород"
            );
        return;
    }

    m_topCell1->addWidget(createDistributionPreview(0));
    int topW1 = 1, topW2 = 0, topW3 = 0;
    if (m_res.canCalcDsa && !m_res.histDsA.isEmpty()) {
        m_topCell2->addWidget(createDistributionPreview(1));
        topW2 = 1;
    }
    if (m_res.canCalcHi && !m_res.histHi.isEmpty()) {
        m_topCell3->addWidget(createDistributionPreview(2));
        topW3 = 1;
    }
    m_topSplitter->setSizes({ topW1 * 400, topW2 * 400, topW3 * 400 });

    if (m_bottomMode == BottomViewMode::Composition) {
        if (m_diagramStyle == DiagramStyle::Pie) {
            m_botCell1->addWidget(createCompositionPie(false));
            m_botCell2->addWidget(createCompositionPie(true));
        } else {
            m_botCell1->addWidget(createCompositionBar(false));
            m_botCell2->addWidget(createCompositionBar(true));
        }
        m_bottomSplitter->setSizes({ 500, 500, 0 });
        emit bottomHintChanged(
            "Предварительный просмотр распределений и диаграмм",
            "Двойной клик на любом распределении развернет его на весь экран и выведет дополнительную информацию",
            "Двойной клик мышкой на любой диаграмме вызовет режим настройки параметров выбранной диаграммы"
            );
    } else {
        if (!m_res.canCalcDsa) {
            auto *lbl = new QLabel("Диаграммы рассеяния доступны для схем на 7 или 8 меток (где рассчитывается DsA).", this);
            lbl->setAlignment(Qt::AlignCenter);
            m_botCell1->addWidget(lbl);
            m_bottomSplitter->setSizes({ 1000, 0, 0 });
            return;
        }
        m_botCell1->addWidget(createScatterChart(0, false));
        int w2 = 0, w3 = 0;
        if (m_res.canCalcHi) {
            m_botCell2->addWidget(createScatterChart(1, false));
            m_botCell3->addWidget(createScatterChart(2, false));
            w2 = 1;
            w3 = 1;
        }
        m_bottomSplitter->setSizes({ 400, w2 * 400, w3 * 400 });
        emit bottomHintChanged(
            "Предварительный просмотр распределений и диаграмм рассеяния",
            "Двойной клик по любому графику развернёт его на весь экран с эталонными зонами пород"
            );
    }

}
QWidget *AnalysisChartsWidget::createDistributionPreview(int metricType)
{
    const QVector<int>  &hist = (metricType == 0) ? m_res.histCi
                          : (metricType == 1) ? m_res.histDsA
                                              : m_res.histHi;
    QString title = (metricType == 0) ? "Распределение по кубитальному индексу"
                    : (metricType == 1) ? "Распределение по дискоидальному смещению"
                                        : "Распределение по гантельному индексу";
    QString xTitle = (metricType == 0) ? "Классы по Ф. Руттнеру" : "Классы по В. Круберу";
    int firstNonZero = 1;
    while (firstNonZero <= 40 && hist[firstNonZero - 1] == 0) firstNonZero++;
    int lastNonZero = 40;
    while (lastNonZero >= 1 && hist[lastNonZero - 1] == 0) lastNonZero--;
    if (firstNonZero > lastNonZero) {
        firstNonZero = 1;
        lastNonZero = 40;
    }
    int padLeft = (firstNonZero > 2) ? 2 : (firstNonZero == 2 ? 1 : 0);
    int padRight = (lastNonZero < 39) ? 2 : (lastNonZero == 39 ? 1 : 0);
    int xMin = qMax(1, firstNonZero - padLeft);
    int xMax = qMin(40, lastNonZero + padRight);
    int maxCount = 1;
    QVector <QPointF>knots;
    for (int cls = xMin; cls <= xMax; ++cls) {
        int val = hist[cls - 1];
        if (val > maxCount) maxCount = val;
        knots.append(QPointF(cls, val));
    }
    auto *chart = new QChart();


    chart->setTitle(title);
    QFont tFont = chart->titleFont();
    tFont.setBold(true);
    tFont.setPointSize(10);
    chart->setTitleFont(tFont);
    chart->legend()->setVisible(false);
    chart->setMargins(QMargins(6, 6, 6, 6));
    auto *axisX = new QValueAxis(chart);
    axisX->setRange(xMin, xMax);
    axisX->setTickCount(qMin(15, xMax - xMin + 1));
    axisX->setLabelFormat("%i");
    axisX->setTitleText(xTitle);
    chart->addAxis(axisX, Qt::AlignBottom);
    auto *axisY = new QValueAxis(chart);
    axisY->setRange(0, maxCount + 1);
    axisY->setTickCount(qMin(12, maxCount + 2));
    axisY->setLabelFormat("%i");
    axisY->setTitleText("Число пчёл в классе");
    chart->addAxis(axisY, Qt::AlignLeft);
    applyChartThemeStyle(chart);
    QVector<QPointF> pts = (m_curveStyle == CurveStyle::MonotoneSpline)
                               ? buildMonotoneSpline(knots, 16)
                               : knots;

    // 1. Внешний тёмно-синий контур (создаёт толщину и рельеф объёмной кривой без сдвинутой тени сбоку)
    auto *outlineSeries = new QLineSeries(chart);
    outlineSeries->setPen(QPen(m_isDark ? QColor("#0369A1") : QColor("#1E3A8A"),
                               4.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    for (const QPointF &p : pts) {
        outlineSeries->append(p);
    }
    chart->addSeries(outlineSeries);
    outlineSeries->attachAxis(axisX);
    outlineSeries->attachAxis(axisY);

    // 2. Основное тело объёмной кривой
    auto *series = new QLineSeries(chart);
    series->setPen(QPen(m_isDark ? QColor("#0EA5E9") : QColor("#2563EB"),
                        2.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    for (const QPointF &p : pts) {
        series->append(p);
    }
    chart->addSeries(series);
    series->attachAxis(axisX);
    series->attachAxis(axisY);

    // 3. Тонкий верхний световой блик (эффект глянцевого объёма)
    auto *highlightSeries = new QLineSeries(chart);
    highlightSeries->setPen(QPen(m_isDark ? QColor("#BAE6FD") : QColor("#93C5FD"),
                                 1.1, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    double yLightShift = (maxCount + 1) * 0.004;
    for (const QPointF &p : pts) {
        highlightSeries->append(QPointF(p.x(), p.y() + yLightShift));
    }
    chart->addSeries(highlightSeries);
    highlightSeries->attachAxis(axisX);
    highlightSeries->attachAxis(axisY);


    auto *view = new InteractiveChartView(chart, this);
     connect(view, &InteractiveChartView::doubleClicked, this, [this, metricType]() {

        m_fullscreen = (metricType == 0) ? FullscreenChart::HistCi
                       : (metricType == 1) ? FullscreenChart::HistDsa
                                           : FullscreenChart::HistHi;
        updateToolbarControls();
        rebuildAll();
    });
    return view;
}

QWidget *AnalysisChartsWidget::createDistributionFullscreen(int metricType)
{
    static const double vecCi_min[40] = {
        0.71,0.76,0.81,0.87,0.93,1.00,1.07,1.14,1.22,1.31,
        1.40,1.50,1.61,1.73,1.86,2.00,2.16,2.33,2.53,2.75,
        3.00,3.29,3.62,4.00,4.45,5.00,5.67,6.50,7.57,9.00,
        9.63,10.30,11.02,11.79,12.62,13.50,14.45,15.46,16.54,17.70
    };
    static const double vecCi_max[40] = {
        0.76,0.81,0.87,0.93,1.00,1.07,1.14,1.22,1.31,1.40,
        1.50,1.61,1.73,1.86,2.00,2.16,2.33,2.53,2.75,3.00,
        3.29,3.62,4.00,4.45,5.00,5.67,6.50,7.57,9.00,9.63,
        10.30,11.02,11.79,12.62,13.50,14.45,15.46,16.54,17.70,18.94
    };
    static const double vecDsA_min[40] = {
        -21.29,-20.28,-19.27,-18.27,-17.28,-16.29,-15.31,-14.33,-13.36,-12.39,
        -11.42,-10.46,-9.50,-8.54,-7.59,-6.63,-5.68,-4.73,-3.78,-2.84,
        -1.89,-0.95,0.00,0.95,1.89,2.84,3.78,4.73,5.68,6.63,
        7.59,8.54,9.50,10.46,11.42,12.39,13.36,14.33,15.31,16.29
    };
    static const double vecDsA_max[40] = {
        -20.28,-19.27,-18.27,-17.28,-16.29,-15.31,-14.33,-13.36,-12.39,-11.42,
        -10.46,-9.50,-8.54,-7.59,-6.63,-5.68,-4.73,-3.78,-2.84,-1.89,
        -0.95,0.00,0.95,1.89,2.84,3.78,4.73,5.68,6.63,7.59,
        8.54,9.50,10.46,11.42,12.39,13.36,14.33,15.31,16.29,17.28
    };
    static const double vecHi_min[40] = {
        0.523,0.538,0.553,0.568,0.584,0.600,0.616,0.630,0.648,0.666,
        0.685,0.704,0.724,0.744,0.765,0.786,0.807,0.829,0.852,0.875,
        0.899,0.923,0.948,0.974,1.000,1.027,1.053,1.083,1.113,1.143,
        1.174,1.206,1.239,1.272,1.308,1.344,1.381,1.420,1.458,1.497
    };
    static const double vecHi_max[40] = {
        0.538,0.553,0.568,0.584,0.600,0.616,0.630,0.648,0.666,0.685,
        0.704,0.724,0.744,0.765,0.786,0.807,0.829,0.852,0.875,0.899,
        0.923,0.948,0.974,1.000,1.027,1.053,1.083,1.113,1.143,1.174,
        1.206,1.239,1.272,1.308,1.344,1.381,1.420,1.458,1.497,1.537
    };


    const QVector<int> &hist = (metricType == 0) ? m_res.histCi
                               : (metricType == 1) ? m_res.histDsA
                                                   : m_res.histHi;
    const double *minArr = (metricType == 0) ? vecCi_min
                           : (metricType == 1) ? vecDsA_min
                                               : vecHi_min;
    const double *maxArr = (metricType == 0) ? vecCi_max
                           : (metricType == 1) ? vecDsA_max
                                               : vecHi_max;

    QString title = (metricType == 0) ? "Распределение по классам по кубитальному индексу"
                    : (metricType == 1) ? "Распределение по классам по дискоидальному смещению"
                                        : "Распределение по классам по гантельному индексу";
    QString xTitle = (metricType == 0) ? "Классы по Ф. Руттнеру" : "Классы по В. Круберу";

    double stdMin = 0.0, stdMax = 0.0;
    if (m_res.prevailingBreedIdx >= 0 && m_res.prevailingBreedIdx < m_breeds.size()) {
        const BreedStandard &pb = m_breeds[m_res.prevailingBreedIdx];
        if (metricType == 0) { stdMin = pb.ciMin; stdMax = pb.ciMax; }
        else if (metricType == 1) { stdMin = pb.dsaMin; stdMax = pb.dsaMax; }
        else { stdMin = pb.hiMin; stdMax = pb.hiMax; }
    }
    if (stdMax < stdMin) std::swap(stdMin, stdMax);

    int idxLow = 0, idxHigh = 39;
    for (int i = 0; i < 40; ++i) {
        if (stdMin <= maxArr[i]) { idxLow = i; break; }
    }
    for (int i = 0; i < 40; ++i) {
        if (stdMax <= maxArr[i]) { idxHigh = i; break; }
    }

    int maxCount = 1;
    QStringList catClasses, boundaryLabels;
    boundaryLabels << QString::number(minArr[0], 'g', 4); // 0-я граница (левый край 1-го класса)

    // Прозрачный каркас столбцов для легенды и сетки (3D-объём рисуется в FullscreenDistView::paintEvent)
    auto *barSet = new QBarSet("Гистограмма выборки");
    barSet->setColor(QColor("#3B82F6"));
    barSet->setBorderColor(Qt::transparent);

    for (int i = 0; i < 40; ++i) {
        *barSet << hist[i];
        catClasses << QString::number(i + 1);
        boundaryLabels << QString::number(maxArr[i], 'g', 4);
        if (hist[i] > maxCount) maxCount = hist[i];
    }

    auto *chart = new QChart();


    chart->setMargins(QMargins(10, 84, 16, 8));

    // Оставляем место сверху под вертикальные подписи верхней шкалы (от 0 до 40)

    auto *barSeries = new QBarSeries(chart);
    barSeries->append(barSet);

    auto *axisCatBottom = new QBarCategoryAxis(chart);
    axisCatBottom->append(catClasses);
    axisCatBottom->setGridLineVisible(false);
    axisCatBottom->setTitleText(xTitle);
    chart->addAxis(axisCatBottom, Qt::AlignBottom);

    auto *axisX = new QValueAxis(chart);
    axisX->setRange(0.0, 40.0);
    axisX->setTickCount(41);
    axisX->setLineVisible(false);
    axisX->setLabelsVisible(false);
    chart->addAxis(axisX, Qt::AlignBottom);

    // Верхняя ось от 0 до 40 (числа рисуются поверх стыков в FullscreenDistView::paintEvent)
    auto *axisTop = new QValueAxis(chart);
    axisTop->setRange(0.0, 40.0);
    axisTop->setTickCount(41);
    axisTop->setLabelsVisible(false);
    axisTop->setGridLineVisible(false);
    chart->addAxis(axisTop, Qt::AlignTop);

    auto *axisY = new QValueAxis(chart);
    axisY->setRange(0, maxCount + 1);
    axisY->setTickCount(qMin(12, maxCount + 2));
    axisY->setLabelFormat("%i");
    axisY->setTitleText("Число пчёл в классе");
    chart->addAxis(axisY, Qt::AlignLeft);
    applyChartThemeStyle(chart);
    double breedLeft = idxLow;
    double breedRight = idxHigh + 1;
    auto *breedTop = new QLineSeries(chart);
    *breedTop << QPointF(breedLeft, maxCount + 1) << QPointF(breedRight, maxCount + 1);
    auto *breedArea = new QAreaSeries(breedTop, nullptr);
    breedArea->setOpacity(0.32);
    breedArea->setColor(QColor("#22C55E"));
    breedArea->setPen(Qt::NoPen);
    breedArea->setName("Диапазон превалирующей породы");
    chart->addSeries(breedArea);
    breedArea->attachAxis(axisX);
    breedArea->attachAxis(axisY);

    double crit1Left = qMax(0.0, breedLeft - 3.0);
    double crit1Right = qMin(40.0, breedRight + 3.0);
    auto *crit1Top = new QLineSeries(chart);
    *crit1Top << QPointF(crit1Left, maxCount + 1)
              << QPointF(breedLeft, maxCount + 1)
              << QPointF(breedLeft, 0.0)
              << QPointF(breedRight, 0.0)
              << QPointF(breedRight, maxCount + 1)
              << QPointF(crit1Right, maxCount + 1);
    auto *crit1Area = new QAreaSeries(crit1Top, nullptr);
    crit1Area->setOpacity(0.35);
    crit1Area->setColor(QColor("#EAB308"));
    crit1Area->setPen(Qt::NoPen);
    crit1Area->setName("Критическая область 1-го ранга");
    chart->addSeries(crit1Area);
    crit1Area->attachAxis(axisX);
    crit1Area->attachAxis(axisY);

    auto *crit2Top = new QLineSeries(chart);
    *crit2Top << QPointF(0.0, maxCount + 1)
              << QPointF(crit1Left, maxCount + 1)
              << QPointF(crit1Left, 0.0)
              << QPointF(crit1Right, 0.0)
              << QPointF(crit1Right, maxCount + 1)
              << QPointF(40.0, maxCount + 1);
    auto *crit2Area = new QAreaSeries(crit2Top, nullptr);
    crit2Area->setOpacity(0.28);
    crit2Area->setColor(QColor("#EF4444"));
    crit2Area->setPen(Qt::NoPen);
    crit2Area->setName("Критическая область 2-го ранга");
    chart->addSeries(crit2Area);
    crit2Area->attachAxis(axisX);
    crit2Area->attachAxis(axisY);

    chart->addSeries(barSeries);
    barSeries->attachAxis(axisCatBottom);
    barSeries->attachAxis(axisY);
    barSet->setColor(Qt::transparent);

    // Узлы сплайна проходят через начало (левый край) и конец (правый край) диаметра верха каждого цилиндра
    const double padRatio = 0.08; // совпадает с cylPad / colStep в FullscreenDistView::paintEvent
    QVector<QPointF> knots;
    knots.reserve(82);
    knots.append(QPointF(0.0, 0.0));

    for (int i = 0; i < 40; ++i) {
        if (hist[i] > 0) {
            knots.append(QPointF(i + padRatio, hist[i]));
            knots.append(QPointF(i + 1.0 - padRatio, hist[i]));
        } else {
            knots.append(QPointF(i + 0.5, 0.0));
        }
    }
    knots.append(QPointF(40.0, 0.0));


    QVector<QPointF> curvePts = (m_curveStyle == CurveStyle::MonotoneSpline)
                                    ? buildMonotoneSpline(knots, 16)
                                    : knots;

    // Пустая серия-заглушка только для отображения пункта «Вариационная кривая» в легенде
    QColor ribbonLegendCol = m_isDark ? QColor("#F59E0B") : QColor("#D97706");

    // Пустая серия-заглушка только для отображения пункта «Вариационная кривая» в легенде
    auto *curveSeries = new QLineSeries(chart);
    curveSeries->setName("Вариационная кривая");
    curveSeries->setPen(QPen(ribbonLegendCol, 3.0));
    chart->addSeries(curveSeries);
    curveSeries->attachAxis(axisX);
    curveSeries->attachAxis(axisY);

    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);

    if (!chart->legend()->markers(barSeries).isEmpty()) {
        chart->legend()->markers(barSeries).first()->setBrush(QColor("#3B82F6"));
    }

    if (!chart->legend()->markers(curveSeries).isEmpty()) {
        chart->legend()->markers(curveSeries).first()->setPen(QPen(ribbonLegendCol, 3.0));
        chart->legend()->markers(curveSeries).first()->setBrush(QBrush(ribbonLegendCol));
    }

    auto *view = new FullscreenDistView(chart, title, hist, curvePts, boundaryLabels, maxCount, m_isDark, this);
    connect(view, &InteractiveChartView::doubleClicked, this, &AnalysisChartsWidget::exitFullscreen);
    return view;


}


QWidget *AnalysisChartsWidget::createCompositionPie(bool probabilistic)
{
    auto *series = new QPieSeries();
    series->setPieSize(0.54);
    series->setHoleSize(0.38);

    auto formatPieText = [](double pct, const QString &name) -> QString {
        return QString("%1\n%2%").arg(name.trimmed()).arg(pct, 0, 'f', 2);
    };



    int total = m_res.fullGroups;
    double knownPctSum = 0.0;

    if (!probabilistic) {
        for (int i = 0; i < m_breeds.size() && i < m_res.breedCounts.size(); ++i) {
            int cnt = m_res.breedCounts[i];
            if (cnt > 0) {
                double pct = std::floor(10000.0 * cnt / total) / 100.0;
                knownPctSum += pct;
                auto *sl = new QPieSlice(formatPieText(pct, m_breeds[i].name), pct);
                sl->setBrush(m_breeds[i].color);
                sl->setPen(QPen(m_isDark ? QColor("#222222") : QColor("#333333"), 1.5));
                sl->setLabelVisible(false);
                series->append(sl);
            }
        }
        if (m_res.hybridCount > 0) {
            double hybPct = qMax(0.0, 100.0 - knownPctSum);
            auto *sl = new QPieSlice(formatPieText(hybPct, "Помесь"), hybPct);
            sl->setBrush(m_hybridColor);
            sl->setPen(QPen(m_isDark ? QColor("#222222") : QColor("#333333"), 1.5));
            sl->setLabelVisible(false);
            series->append(sl);
        }
    } else {
        for (int i = 0; i < m_breeds.size() && i < m_res.kartashevPct.size(); ++i) {
            double pct = m_res.kartashevPct[i];
            if (pct > 0.0) {
                knownPctSum += pct;
                auto *sl = new QPieSlice(formatPieText(pct, m_breeds[i].name), pct);
                sl->setBrush(m_breeds[i].color);
                sl->setPen(QPen(m_isDark ? QColor("#222222") : QColor("#333333"), 1.5));
                sl->setLabelVisible(false);
                series->append(sl);
            }
        }
        if (knownPctSum < 99.99) {
            double hybPct = qMax(0.0, 100.0 - knownPctSum);
            auto *sl = new QPieSlice(formatPieText(hybPct, "Помесь"), hybPct);
            sl->setBrush(m_hybridColor);
            sl->setPen(QPen(m_isDark ? QColor("#222222") : QColor("#333333"), 1.5));
            sl->setLabelVisible(false);
            series->append(sl);
        }
    }

    auto *chart = new QChart();
 applyChartThemeStyle(chart);

    chart->addSeries(series);
    for (QPieSlice *sl : series->slices()) {
        sl->setProperty("sliceColor", sl->brush().color());
        sl->setBrush(QBrush(Qt::transparent));
        sl->setPen(QPen(Qt::transparent));
    }
    chart->setTitle(probabilistic
                        ? "Породный состав семьи по вероятностной оценке"
                        : "Породный состав исследованной семьи");
    if (!m_isDark) {
        chart->setTitleBrush(QBrush(QColor("#0F172A")));
    }
    QFont f = chart->titleFont();
    f.setBold(true);
    f.setPointSize(11);
    chart->setTitleFont(f);
    chart->legend()->setVisible(false);
    chart->setMargins(QMargins(10, 8, 10, 8));

    const PieChartSettings &initialCfg = probabilistic ? m_probPieSettings : m_actualPieSettings;
    auto *view = new InteractivePieView(chart, series, m_isDark, initialCfg, this);

    connect(view, &InteractivePieView::settingsCommitted, this, [this, probabilistic](const PieChartSettings &cfg) {
        if (probabilistic) {
            m_probPieSettings = cfg;
        } else {
            m_actualPieSettings = cfg;
        }
        emit pieSettingsChanged(m_actualPieSettings, m_probPieSettings);
    });

    connect(view, &InteractivePieView::statusMessageRequested, this, [this](const QString &) {
        emit bottomHintChanged(
            "Предварительный просмотр распределений и диаграмм",
            "Двойной клик на любом распределении развернет его на весь экран и выведет дополнительную информацию",
            "Двойной клик мышкой на любой диаграмме вызовет режим настройки параметров выбранной диаграммы"
            );
    });

    connect(view, &InteractivePieView::doubleClicked, this, [this, view]() {
        bool nextMode = !view->isManualEditMode();
        view->setManualEditMode(nextMode);

        if (nextMode) {
            emit bottomHintChanged(
                "Ручная настройка диаграммы",
                "Двойной клик по диаграмме - завершение настроек",
                "1. Колесо мышки - размер диаграммы. 2. Ctrl+колесо мышки - длина выносок. 3. Shift+колесо - размер шрифта. 4. Стрелки - сдвиг диаграммы."
                );
        } else {

            emit bottomHintChanged(
                "Предварительный просмотр распределений и диаграмм",
                "Двойной клик на любом распределении развернет его на весь экран и выведет дополнительную информацию",
                "Двойной клик мышкой на любой диаграмме вызовет режим настройки параметров выбранной диаграммы"
                );
        }
    });
    return view;

}
QWidget *AnalysisChartsWidget::createCompositionBar(bool probabilistic)
{
    QVector<InteractiveBarView::BarEntry> entries;
    int total = m_res.fullGroups;
    double knownPctSum = 0.0;

    auto addEntry = [&](const QString &label, double val, const QColor &col) {
        if (val <= 0.0) return;
        entries.append({ label, val, col });
    };

    if (!probabilistic) {
        for (int i = 0; i < m_breeds.size() && i < m_res.breedCounts.size(); ++i) {
            int cnt = m_res.breedCounts[i];
            if (cnt > 0) {
                double pct = std::floor(10000.0 * cnt / total) / 100.0;
                knownPctSum += pct;
                addEntry(m_breeds[i].name, pct, m_breeds[i].color);
            }
        }
        if (m_res.hybridCount > 0) {
            addEntry("Помесь", qMax(0.0, 100.0 - knownPctSum), m_hybridColor);
        }
    } else {
        for (int i = 0; i < m_breeds.size() && i < m_res.kartashevPct.size(); ++i) {
            double pct = m_res.kartashevPct[i];
            if (pct > 0.0) {
                knownPctSum += pct;
                addEntry(m_breeds[i].name, pct, m_breeds[i].color);
            }
        }
        if (knownPctSum < 99.99) {
            addEntry("Помесь", qMax(0.0, 100.0 - knownPctSum), m_hybridColor);
        }
    }

    const QString title = probabilistic
                              ? "Породный состав семьи по вероятностной оценке"
                              : "Породный состав исследованной семьи";
    const QString bottomCaption = probabilistic
                                      ? "Вероятностная оценка"
                                      : "Проба пчёл";

    return new InteractiveBarView(title, bottomCaption, entries, m_isDark, this);
}


QWidget *AnalysisChartsWidget::createScatterChart(int pairType, bool fullscreen)
{
    const QVector<double> *xVec = nullptr;
    const QVector<double> *yVec = nullptr;
    QString title, xTitle, yTitle;
    ColumnStats stX, stY;
    switch (pairType) {
    case 0:
        xVec = &m_res.ciVals; yVec = &m_res.dsaVals;
        stX = m_res.statCi; stY = m_res.statDsa;
        title = "Распределение DsA / Ci";
        xTitle = "Кубитальный индекс (Ci)";
        yTitle = "Дискоидальное смещение (DsA)";
        break;
    case 1:
        xVec = &m_res.hiVals; yVec = &m_res.dsaVals;
        stX = m_res.statHi; stY = m_res.statDsa;
        title = "Распределение DsA / Hi";
        xTitle = "Гантельный индекс (Hi)";
        yTitle = "Дискоидальное смещение (DsA)";
        break;
    case 2:
        xVec = &m_res.ciVals; yVec = &m_res.hiVals;
        stX = m_res.statCi; stY = m_res.statHi;
        title = "Распределение Hi / Ci";
        xTitle = "Кубитальный индекс (Ci)";
        yTitle = "Гантельный индекс (Hi)";
        break;
    case 3:
        xVec = &m_res.probVals; yVec = &m_res.ciVals;
        stX = m_res.statProb; stY = m_res.statCi;
        title = "Распределение Ci / Dh";
        xTitle = "Длина хоботка (Dh), мм";
        yTitle = "Кубитальный индекс (Ci)";
        break;
    case 4:
        xVec = &m_res.probVals; yVec = &m_res.dsaVals;
        stX = m_res.statProb; stY = m_res.statDsa;
        title = "Распределение DsA / Dh";
        xTitle = "Длина хоботка (Dh), мм";
        yTitle = "Дискоидальное смещение (DsA)";
        break;
    default:
        xVec = &m_res.probVals; yVec = &m_res.hiVals;
        stX = m_res.statProb; stY = m_res.statHi;
        title = "Распределение Hi / Dh";
        xTitle = "Длина хоботка (Dh), мм";
        yTitle = "Гантельный индекс (Hi)";
        break;
    }
    auto getBreedBounds = [&](const BreedStandard &b, double &x1, double &x2, double &y1, double &y2) {
        switch (pairType) {
        case 0:  x1 = b.ciMin;   x2 = b.ciMax;   y1 = b.dsaMin; y2 = b.dsaMax; break;
        case 1:  x1 = b.hiMin;   x2 = b.hiMax;   y1 = b.dsaMin; y2 = b.dsaMax; break;
        case 2:  x1 = b.ciMin;   x2 = b.ciMax;   y1 = b.hiMin;  y2 = b.hiMax;  break;
        case 3:  x1 = b.probMin; x2 = b.probMax; y1 = b.ciMin;  y2 = b.ciMax;  break;
        case 4:  x1 = b.probMin; x2 = b.probMax; y1 = b.dsaMin; y2 = b.dsaMax; break;
        default: x1 = b.probMin; x2 = b.probMax; y1 = b.hiMin;  y2 = b.hiMax;  break;
        }
        if (x2 < x1) std::swap(x1, x2);
        if (y2 < y1) std::swap(y1, y2);
    };

    double sampleMinX = 1e18, sampleMaxX = -1e18, sampleMinY = 1e18, sampleMaxY = -1e18;
    int count = qMin(xVec->size(), yVec->size());
    for (int i = 0; i < count; ++i) {
        sampleMinX = qMin(sampleMinX, (*xVec)[i]);
        sampleMaxX = qMax(sampleMaxX, (*xVec)[i]);
        sampleMinY = qMin(sampleMinY, (*yVec)[i]);
        sampleMaxY = qMax(sampleMaxY, (*yVec)[i]);
    }
    if (fullscreen && count > 1) {
        sampleMinX = qMin(sampleMinX, stX.ciMin);
        sampleMaxX = qMax(sampleMaxX, stX.ciMax);
        sampleMinY = qMin(sampleMinY, stY.ciMin);
        sampleMaxY = qMax(sampleMaxY, stY.ciMax);
    }
    if (sampleMinX > sampleMaxX) { sampleMinX = 0.0; sampleMaxX = 10.0; }
    if (sampleMinY > sampleMaxY) { sampleMinY = 0.0; sampleMaxY = 10.0; }

    double sSpanX = sampleMaxX - sampleMinX;
    double sSpanY = sampleMaxY - sampleMinY;
    double sPadX = (sSpanX > 1e-6) ? (sSpanX * 0.15) : 0.15;
    double sPadY = (sSpanY > 1e-6) ? (sSpanY * 0.15) : 0.15;
    sampleMinX -= sPadX; sampleMaxX += sPadX;
    sampleMinY -= sPadY; sampleMaxY += sPadY;

    double allMinX = sampleMinX, allMaxX = sampleMaxX;
    double allMinY = sampleMinY, allMaxY = sampleMaxY;
    if (fullscreen && !m_breeds.isEmpty()) {
        double bMinX = sampleMinX, bMaxX = sampleMaxX;
        double bMinY = sampleMinY, bMaxY = sampleMaxY;
        for (const BreedStandard &b : m_breeds) {
            double bx1, bx2, by1, by2;
            getBreedBounds(b, bx1, bx2, by1, by2);
            bMinX = qMin(bMinX, bx1);
            bMaxX = qMax(bMaxX, bx2);
            bMinY = qMin(bMinY, by1);
            bMaxY = qMax(bMaxY, by2);
        }
        double aSpanX = bMaxX - bMinX;
        double aSpanY = bMaxY - bMinY;
        double aPadX = (aSpanX > 1e-6) ? (aSpanX * 0.08) : 0.15;
        double aPadY = (aSpanY > 1e-6) ? (aSpanY * 0.08) : 0.15;
        allMinX = bMinX - aPadX;
        allMaxX = bMaxX + aPadX;
        allMinY = bMinY - aPadY;
        allMaxY = bMaxY + aPadY;
    }

    double minX = sampleMinX, maxX = sampleMaxX;
    double minY = sampleMinY, maxY = sampleMaxY;

    auto *chart = new QChart();

    chart->setTitle(title);
    QFont tFont = chart->titleFont();
    tFont.setBold(true);
    tFont.setPointSize(fullscreen ? 14 : 10);
    chart->setTitleFont(tFont);
    auto *axisX = new QValueAxis(chart);
    axisX->setRange(minX, maxX);
    axisX->setTickCount(fullscreen ? 11 : 6);
    axisX->setTitleText(xTitle);
    chart->addAxis(axisX, Qt::AlignBottom);
    auto *axisY = new QValueAxis(chart);
    axisY->setRange(minY, maxY);
    axisY->setTickCount(fullscreen ? 11 : 6);
    axisY->setTitleText(yTitle);
    chart->addAxis(axisY, Qt::AlignLeft);
    applyChartThemeStyle(chart);

    if (minY < 0.0 && maxY > 0.0) {
        auto *zeroLine = new QLineSeries(chart);
        *zeroLine << QPointF(minX, 0.0) << QPointF(maxX, 0.0);
        zeroLine->setPen(QPen(m_isDark ? QColor("#888888") : QColor("#444444"), 1.2));
        chart->addSeries(zeroLine);
        zeroLine->attachAxis(axisX);
        zeroLine->attachAxis(axisY);
        if (!chart->legend()->markers(zeroLine).isEmpty()) {
            chart->legend()->markers(zeroLine).first()->setVisible(false);
        }
    }
    auto *scatter = new QScatterSeries(chart);
    scatter->setName("Исследованные образцы");
    scatter->setMarkerSize(fullscreen ? 8.0 : 6.0);
    scatter->setColor(m_isDark ? QColor("#38BDF8") : QColor("#0055CC"));
    scatter->setBorderColor(m_isDark ? QColor("#0F172A") : QColor("#FFFFFF"));
    for (int i = 0; i < count; ++i) {
        scatter->append((*xVec)[i], (*yVec)[i]);
    }
    chart->addSeries(scatter);
    scatter->attachAxis(axisX);
    scatter->attachAxis(axisY);
    if (fullscreen) {
        // Плоский scatter скрываем (рисуем объёмные 3D-сферы в FullscreenScatterView), оставляя пункт в легенде
        scatter->setColor(Qt::transparent);
        scatter->setBorderColor(Qt::transparent);

        QVector<FullscreenScatterView::ScatterPointInfo> rawPts;
        rawPts.reserve(count);
        for (int i = 0; i < count; ++i) {
            FullscreenScatterView::ScatterPointInfo info;
            info.pos = QPointF((*xVec)[i], (*yVec)[i]);
            info.sampleNumber = (i < m_res.sampleNumbers.size()) ? m_res.sampleNumbers[i] : (i + 1);
            int bIdx = (i < m_res.sampleBreedIndices.size()) ? m_res.sampleBreedIndices[i] : -1;
            info.breedColor = (bIdx >= 0 && bIdx < m_breeds.size()) ? m_breeds[bIdx].color : m_hybridColor;
            info.ci = (i < m_res.ciVals.size()) ? m_res.ciVals[i] : 0.0;
            info.hasDsa = m_res.canCalcDsa && (i < m_res.dsaVals.size());
            info.dsa = info.hasDsa ? m_res.dsaVals[i] : 0.0;
            info.hasHi = m_res.canCalcHi && (i < m_res.hiVals.size());
            info.hi = info.hasHi ? m_res.hiVals[i] : 0.0;
            info.hasProb = m_res.hasProboscis && (i < m_res.probVals.size());
            info.probInMm = m_res.probInMm;
            info.probVal = info.hasProb ? m_res.probVals[i] : 0.0;
            info.probPx = (info.hasProb && i < m_res.probPxVals.size()) ? m_res.probPxVals[i] : 0.0;
            rawPts.append(info);
        }


        QVector<FullscreenScatterView::BreedZone3D> breedZones;
        for (const BreedStandard &b : m_breeds) {
            double bx1, bx2, by1, by2;
            getBreedBounds(b, bx1, bx2, by1, by2);
            breedZones.append({ b.name, b.color, bx1, bx2, by1, by2 });

            auto *topS = new QLineSeries(chart);
            auto *botS = new QLineSeries(chart);
            *topS << QPointF(bx1, by2) << QPointF(bx2, by2);
            *botS << QPointF(bx1, by1) << QPointF(bx2, by1);
            auto *boxArea = new QAreaSeries(topS, botS);
            boxArea->setPen(QPen(Qt::transparent));
            boxArea->setBrush(Qt::transparent);
            boxArea->setName(b.name);
            chart->addSeries(boxArea);
            boxArea->attachAxis(axisX);
            boxArea->attachAxis(axisY);

            if (!chart->legend()->markers(boxArea).isEmpty()) {
                QColor legFill = b.color;
                legFill.setAlpha(90);
                chart->legend()->markers(boxArea).first()->setBrush(legFill);
                chart->legend()->markers(boxArea).first()->setPen(QPen(b.color, 2.0, Qt::DashLine));
            }
        }

        auto *ciTop = new QLineSeries(chart);
        auto *ciBot = new QLineSeries(chart);
        *ciTop << QPointF(stX.ciMin, stY.ciMax) << QPointF(stX.ciMax, stY.ciMax);
        *ciBot << QPointF(stX.ciMin, stY.ciMin) << QPointF(stX.ciMax, stY.ciMin);
        auto *ciArea = new QAreaSeries(ciTop, ciBot);
        ciArea->setPen(QPen(Qt::transparent));
        ciArea->setBrush(Qt::NoBrush);
        ciArea->setName("Доверительный интервал (95%)");
        chart->addSeries(ciArea);
        ciArea->attachAxis(axisX);
        ciArea->attachAxis(axisY);

        chart->legend()->setVisible(true);
        chart->legend()->setAlignment(Qt::AlignRight);

        if (!chart->legend()->markers(scatter).isEmpty()) {
            chart->legend()->markers(scatter).first()->setBrush(m_isDark ? QColor("#38BDF8") : QColor("#0284C7"));
            chart->legend()->markers(scatter).first()->setPen(QPen(m_isDark ? QColor("#0F172A") : QColor("#1E3A8A"), 1.0));
        }
        if (!chart->legend()->markers(ciArea).isEmpty()) {
            QColor legStroke = m_isDark ? QColor("#F1F5F9") : QColor("#1E293B");
            QColor legFill   = legStroke;
            legFill.setAlpha(m_isDark ? 65 : 55);
            chart->legend()->markers(ciArea).first()->setPen(QPen(legStroke, 2.4, Qt::SolidLine));
            chart->legend()->markers(ciArea).first()->setBrush(QBrush(legFill, Qt::SolidPattern));
        }



        QRectF ciRect(QPointF(stX.ciMin, stY.ciMin), QPointF(stX.ciMax, stY.ciMax));
        auto *container = new QWidget(this);
        auto *vLay = new QVBoxLayout(container);
        vLay->setContentsMargins(0, 0, 0, 0);
        vLay->setSpacing(6);

        auto *view = new FullscreenScatterView(chart, pairType, rawPts, breedZones, ciRect, minX, maxX, minY, maxY, m_isDark, container);
        connect(view, &InteractiveChartView::doubleClicked, this, &AnalysisChartsWidget::exitFullscreen);
        vLay->addWidget(view, 1);

        // Нижняя панель со слайдером масштаба шкалы
        auto *sliderBar = new QFrame(container);
        sliderBar->setObjectName("scatterZoomBar");
        const QString barBg     = m_isDark ? "#1E1E24" : "#E6ECF2";
        const QString barBorder = m_isDark ? "#3F3F46" : "#94A3B8";
        const QString textColor = m_isDark ? "#E2E8F0" : "#1E293B";
        const QString subColor  = m_isDark ? "#94A3B8" : "#475569";
        const QString grooveBg  = m_isDark ? "#334155" : "#CBD5E1";

        sliderBar->setStyleSheet(QString(
                                     "QFrame#scatterZoomBar {"
                                     "  background-color: %1;"
                                     "  border: 1px solid %2;"
                                     "  border-radius: 6px;"
                                     "}"
                                     "QLabel { color: %3; font-size: 11px; background: transparent; border: none; }"
                                     "QLabel#subHint { color: %4; font-size: 11px; }"
                                     "QSlider::groove:horizontal {"
                                     "  height: 6px;"
                                     "  background: %5;"
                                     "  border-radius: 3px;"
                                     "}"
                                     "QSlider::sub-page:horizontal {"
                                     "  background: #0284C7;"
                                     "  border-radius: 3px;"
                                     "}"
                                     "QSlider::handle:horizontal {"
                                     "  background: #38BDF8;"
                                     "  border: 2px solid #0F172A;"
                                     "  width: 16px;"
                                     "  height: 16px;"
                                     "  margin: -6px 0;"
                                     "  border-radius: 9px;"
                                     "}"
                                     "QSlider::handle:horizontal:hover {"
                                     "  background: #7DD3FC;"
                                     "}"
                                     ).arg(barBg, barBorder, textColor, subColor, grooveBg));

        auto *sLay = new QHBoxLayout(sliderBar);
        sLay->setContentsMargins(16, 6, 16, 6);
        sLay->setSpacing(12);

        auto *titleLbl = new QLabel("Охват шкалы:", sliderBar);
        QFont bFont = titleLbl->font();
        bFont.setBold(true);
        titleLbl->setFont(bFont);

        auto *leftLbl = new QLabel("Область выборки", sliderBar);
        leftLbl->setObjectName("subHint");

        class BoundedSlider : public QSlider {
        public:
            using QSlider::QSlider;
        protected:
            void mouseMoveEvent(QMouseEvent *ev) override {
                QRect safeZone = rect().adjusted(-12, -24, 12, 24);
                if (isSliderDown() && !safeZone.contains(ev->pos())) {
                    setSliderDown(false);
                    QMouseEvent releaseEv(QEvent::MouseButtonRelease, ev->position(), ev->globalPosition(),
                                          Qt::LeftButton, Qt::NoButton, ev->modifiers());
                    QSlider::mouseReleaseEvent(&releaseEv);
                    return;
                }
                QSlider::mouseMoveEvent(ev);
            }
        };

        auto *scaleSlider = new BoundedSlider(Qt::Horizontal, sliderBar);
        scaleSlider->setRange(0, 100);
        scaleSlider->setValue(0);
        scaleSlider->setFixedHeight(32);
        scaleSlider->setCursor(Qt::PointingHandCursor);
        scaleSlider->setMinimumWidth(260);
        scaleSlider->setMaximumWidth(460);




        auto *rightLbl = new QLabel("Все эталонные породы", sliderBar);
        rightLbl->setObjectName("subHint");

        auto *pctLbl = new QLabel("Выборка", sliderBar);
        pctLbl->setMinimumWidth(90);
        pctLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

        sLay->addStretch();
        sLay->addWidget(titleLbl);
        sLay->addWidget(leftLbl);
        sLay->addWidget(scaleSlider, 1);
        sLay->addWidget(rightLbl);
        sLay->addWidget(pctLbl);
        sLay->addStretch();

        connect(scaleSlider, &QSlider::valueChanged, view,
                [view, axisX, axisY, pctLbl, sampleMinX, sampleMaxX, sampleMinY, sampleMaxY, allMinX, allMaxX, allMinY, allMaxY](int val) {
                    double t = val / 100.0;
                    // Плавная квадратично-линейная кривая, чтобы в начале хода было легче тонко подстраивать выборку
                    double k = t * (0.35 + 0.65 * t);
                    double curMinX = sampleMinX + (allMinX - sampleMinX) * k;
                    double curMaxX = sampleMaxX + (allMaxX - sampleMaxX) * k;
                    double curMinY = sampleMinY + (allMinY - sampleMinY) * k;
                    double curMaxY = sampleMaxY + (allMaxY - sampleMaxY) * k;

                    axisX->setRange(curMinX, curMaxX);
                    axisY->setRange(curMinY, curMaxY);
                    view->setAxisRanges(curMinX, curMaxX, curMinY, curMaxY);

                    if (val == 0) pctLbl->setText("Выборка");
                    else if (val == 100) pctLbl->setText("Все породы");
                    else pctLbl->setText(QString("Обзор: %1%").arg(val));
                });

        vLay->addWidget(sliderBar, 0);
        return container;
    }

    else {
        chart->legend()->setVisible(false);
    }
    auto *view = new InteractiveChartView(chart, this);
   connect(view, &InteractiveChartView::doubleClicked, this, [this, pairType, fullscreen]() {
        if (fullscreen) {
            exitFullscreen();
        } else {
            switch (pairType) {
            case 0: m_fullscreen = FullscreenChart::ScatterDsaCi; break;
            case 1: m_fullscreen = FullscreenChart::ScatterDsaHi; break;
            case 2: m_fullscreen = FullscreenChart::ScatterHiCi;  break;
            case 3: m_fullscreen = FullscreenChart::ScatterCiDh;  break;
            case 4: m_fullscreen = FullscreenChart::ScatterDsaDh; break;
            default: m_fullscreen = FullscreenChart::ScatterHiDh; break;
            }
            updateToolbarControls();
            rebuildAll();
        }
    });
    return view;
}


// --- InteractiveBarView::CylinderChartView ---

InteractiveBarView::CylinderChartView::CylinderChartView(QChart *chart,
                                                         const QVector<BarEntry> &entries,
                                                         bool isDark,
                                                         QWidget *parent)
    : QChartView(chart, parent), m_entries(entries), m_isDark(isDark)
{
    setRenderHint(QPainter::Antialiasing, true);
}


void InteractiveBarView::CylinderChartView::paintEvent(QPaintEvent *event)
{
    QChartView::paintEvent(event);

    if (m_entries.isEmpty() || !chart()) return;

    QRectF plotArea = chart()->plotArea();
    if (plotArea.width() < 30.0 || plotArea.height() < 30.0) return;

    QVector<BarEntry> visibleEntries;
    visibleEntries.reserve(m_entries.size());
    for (const BarEntry &e : m_entries) {
        if (e.value > 0.0) visibleEntries.append(e);
    }
    if (visibleEntries.isEmpty()) return;

    int count = visibleEntries.size();
    const double singleBarShare = 0.13;
    double barW = qBound(18.0, plotArea.width() * singleBarShare, 68.0);
    double gap = qBound(8.0, barW * 0.28, 22.0);


    double totalGroupW = count * barW + (count - 1) * gap;
    if (totalGroupW > plotArea.width() * 0.90) {
        double scaleDown = (plotArea.width() * 0.90) / totalGroupW;
        barW *= scaleDown;
        gap *= scaleDown;
        totalGroupW = count * barW + (count - 1) * gap;
    }

    double capRy = qBound(4.0, barW * 0.24, 14.0);
    double depthX = qBound(10.0, capRy * 1.4, 18.0); // Перспективный сдвиг глубины вправо
    double depthY = qBound(8.0, capRy * 1.15, 15.0); // Перспективный сдвиг глубины вверх

    double wallShiftX  = depthX * 0.45;
    double leftFrontX  = plotArea.left() + 1.0;
    double leftBackX   = leftFrontX + wallShiftX;
    double rightBackX  = plotArea.right();
    double rightFrontX = rightBackX - wallShiftX;

    double slabH     = qBound(5.0, depthY * 0.55, 8.0); // Толщина плиты основания
    double botFrontY = plotArea.bottom() - slabH;
    double botBackY  = botFrontY - depthY;
    double topBackY  = plotArea.top();
    double topFrontY = topBackY + depthY;

    // Смещаем основание цилиндров на площадку 3D-подиума
    double baseY  = botFrontY - depthY * 0.20;
    double maxH   = qMax(20.0, baseY - topFrontY);
    double innerW = qMax(40.0, rightFrontX - leftFrontX);
    double startX = leftFrontX + (innerW - totalGroupW) * 0.5;

    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing, true);

    // =========================================================================
    // 1. ОБЪЁМНАЯ 3D-ОСЬ (ЛЕВАЯ СТЕНКА ОСИ Y + ПОДИУМ ОСИ X)
    // =========================================================================


    // 1.1. Левая боковая перспективная стенка (ось Y)
    {
        QPainterPath leftWall;
        leftWall.moveTo(leftFrontX, topFrontY);
        leftWall.lineTo(leftBackX, topBackY);
        leftWall.lineTo(leftBackX, botBackY);
        leftWall.lineTo(leftFrontX, botFrontY);
        leftWall.closeSubpath();

        QLinearGradient wallGrad(leftFrontX, topFrontY, leftBackX, topBackY);
        if (m_isDark) {
            wallGrad.setColorAt(0.0, QColor(58, 63, 74, 210));
            wallGrad.setColorAt(1.0, QColor(36, 40, 48, 190));
        } else {
            wallGrad.setColorAt(0.0, QColor(218, 224, 234, 220));
            wallGrad.setColorAt(1.0, QColor(238, 242, 248, 200));
        }

        painter.setPen(QPen(m_isDark ? QColor(110, 118, 135) : QColor(140, 150, 168), 1.0));
        painter.setBrush(wallGrad);
        painter.drawPath(leftWall);

        // Перспективные деления (риски 0..100%) на левой стенке
        QPen gridTickPen(m_isDark ? QColor(148, 163, 184, 110) : QColor(100, 116, 139, 110), 0.9);
        painter.setPen(gridTickPen);
        for (int step = 1; step < 10; ++step) {
            double t = step / 10.0;
            double yB = botBackY - t * (botBackY - topBackY);
            double yF = botFrontY - t * (botFrontY - topFrontY);
            painter.drawLine(QPointF(leftFrontX, yF), QPointF(leftBackX, yB));
        }
    }

    // 1.2. Верхняя горизонтальная площадка подиума (плоскость основания цилиндров)
    {
        QPainterPath floorPoly;
        floorPoly.moveTo(leftFrontX, botFrontY);
        floorPoly.lineTo(leftBackX, botBackY);
        floorPoly.lineTo(rightBackX, botBackY);
        floorPoly.lineTo(rightFrontX, botFrontY);
        floorPoly.closeSubpath();

        QLinearGradient floorGrad(leftBackX, botBackY, leftFrontX, botFrontY);
        if (m_isDark) {
            floorGrad.setColorAt(0.0, QColor(42, 46, 56, 220));
            floorGrad.setColorAt(1.0, QColor(72, 78, 92, 235));
        } else {
            floorGrad.setColorAt(0.0, QColor(232, 237, 245, 225));
            floorGrad.setColorAt(1.0, QColor(202, 210, 224, 240));
        }

        painter.setPen(QPen(m_isDark ? QColor(120, 130, 148) : QColor(135, 145, 162), 1.0));
        painter.setBrush(floorGrad);
        painter.drawPath(floorPoly);
    }

    // 1.3. Передний торец (толщина) 3D-подиума оси X
    {
        QRectF frontFace(leftFrontX, botFrontY, rightFrontX - leftFrontX, slabH);
        QLinearGradient frontGrad(frontFace.topLeft(), frontFace.bottomLeft());
        if (m_isDark) {
            frontGrad.setColorAt(0.0, QColor(88, 96, 112));
            frontGrad.setColorAt(1.0, QColor(48, 52, 62));
        } else {
            frontGrad.setColorAt(0.0, QColor(186, 195, 210));
            frontGrad.setColorAt(1.0, QColor(148, 158, 176));
        }

        painter.setPen(QPen(m_isDark ? QColor(130, 140, 158) : QColor(115, 125, 142), 1.0));
        painter.setBrush(frontGrad);
        painter.drawRect(frontFace);

        // Правая боковая грань толщины подиума
        QPainterPath rightEdge;
        rightEdge.moveTo(rightFrontX, botFrontY);
        rightEdge.lineTo(rightBackX, botBackY);
        rightEdge.lineTo(rightBackX, botBackY + slabH);
        rightEdge.lineTo(rightFrontX, botFrontY + slabH);
        rightEdge.closeSubpath();
        painter.setBrush(m_isDark ? QColor(38, 42, 50) : QColor(130, 140, 158));
        painter.drawPath(rightEdge);
    }

    // =========================================================================
    // 2. ОБЪЁМНЫЕ 3D-ЦИЛИНДРЫ НА ПОДИУМЕ
    // =========================================================================
    QColor outlineCol = m_isDark ? QColor("#1E1E24") : QColor("#334155");

    for (int i = 0; i < count; ++i) {
        const BarEntry &item = visibleEntries[i];

        double ratio = qBound(0.0, item.value / 100.0, 1.0);
        double cylH = qMax(3.0, ratio * maxH);


        double leftX = startX + i * (barW + gap);
        double rightX = leftX + barW;
        double topY = baseY - cylH;

        QRectF botEllipse(leftX, baseY - capRy, barW, capRy * 2.0);
        QRectF topEllipse(leftX, topY - capRy, barW, capRy * 2.0);

        // Тень на площадке подиума
        QRadialGradient shadowGrad(botEllipse.center().x() + 3.0, botEllipse.center().y() + 2.0, barW * 0.65);
        shadowGrad.setColorAt(0.0, QColor(0, 0, 0, m_isDark ? 105 : 60));
        shadowGrad.setColorAt(1.0, QColor(0, 0, 0, 0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(shadowGrad);
        painter.drawEllipse(botEllipse.adjusted(-4, 1, 6, 4));

        // Боковая стенка цилиндра
        QPainterPath bodyPath;
        bodyPath.moveTo(leftX, topY);
        bodyPath.lineTo(leftX, baseY);
        bodyPath.arcTo(botEllipse, 180.0, 180.0);
        bodyPath.lineTo(rightX, topY);
        bodyPath.arcTo(topEllipse, 0.0, -180.0);
        bodyPath.closeSubpath();

        QLinearGradient sideGrad(leftX, topY, rightX, topY);
        sideGrad.setColorAt(0.00, item.color.darker(130));
        sideGrad.setColorAt(0.28, item.color.lighter(128));
        sideGrad.setColorAt(0.65, item.color);
        sideGrad.setColorAt(1.00, item.color.darker(155));

        painter.setPen(QPen(outlineCol, 1.1, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(sideGrad);
        painter.drawPath(bodyPath);

        // Верхний торец
        QLinearGradient topGrad(topEllipse.topLeft(), topEllipse.bottomRight());
        topGrad.setColorAt(0.0, item.color.lighter(135));
        topGrad.setColorAt(1.0, item.color.lighter(105));

        painter.setPen(QPen(outlineCol, 1.1));
        painter.setBrush(topGrad);
        painter.drawEllipse(topEllipse);

        // Внутренняя световая фаска
        painter.setPen(QPen(QColor(255, 255, 255, m_isDark ? 70 : 120), 0.9));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(topEllipse.adjusted(1.0, 0.8, -1.0, -0.8));
    }
}
// --- InteractiveBarView ---

InteractiveBarView::InteractiveBarView(const QString &title,
                                       const QString &bottomCaption,
                                       const QVector<BarEntry> &entries,
                                       bool isDark,
                                       QWidget *parent)
    : QWidget(parent)
{
    auto *outerLay = new QHBoxLayout(this);
    outerLay->setContentsMargins(0, 0, 0, 0);
    outerLay->setSpacing(6);

    auto *chart = new QChart();
    const QPalette savedAppPal = qApp->palette();
    chart->setTheme(isDark ? QChart::ChartThemeDark : QChart::ChartThemeLight);
    qApp->setPalette(savedAppPal);



    chart->setTitle(title);
    QFont titleFont = chart->titleFont();
    titleFont.setBold(true);
    titleFont.setPointSize(11);
    chart->setTitleFont(titleFont);
    chart->legend()->setVisible(false);
    chart->setMargins(QMargins(6, 6, 4, 6));

    // Прозрачная базовая серия для корректной привязки осей и сетки
    auto *series = new QBarSeries(chart);
    for (const BarEntry &item : entries) {
        auto *set = new QBarSet(item.label);
        *set << item.value;
        set->setColor(Qt::transparent);
        set->setBorderColor(Qt::transparent);
        series->append(set);
    }
    chart->addSeries(series);

    auto *axisX = new QBarCategoryAxis(chart);
    axisX->append(QStringList{ "" });
    axisX->setLabelsVisible(false);
    axisX->setGridLineVisible(false);
    axisX->setLineVisible(true);
    axisX->setTitleText(bottomCaption);
    QFont xTitleFont = axisX->titleFont();
    xTitleFont.setPointSize(10);
    xTitleFont.setBold(false);
    axisX->setTitleFont(xTitleFont);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    auto *axisY = new QValueAxis(chart);
    axisY->setRange(0.0, 100.0);
    axisY->setTickCount(11);
    axisY->setLabelFormat("%i");
    axisY->setTitleText("Доля, %");
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    if (!isDark) {
        chart->setBackgroundBrush(QBrush(QColor("#E6ECF2")));
        chart->setBackgroundPen(QPen(QColor("#94A3B8"), 1.0));
        chart->setPlotAreaBackgroundVisible(true);
        chart->setPlotAreaBackgroundBrush(QBrush(QColor("#DCE3EC")));
        chart->setTitleBrush(QBrush(QColor("#0F172A")));
        for (QAbstractAxis *ax : chart->axes()) {
            ax->setLinePen(QPen(QColor("#475569"), 1.2));
            ax->setGridLinePen(QPen(QColor("#94A3B8"), 0.9));
            ax->setLabelsBrush(QBrush(QColor("#1E293B")));
            ax->setTitleBrush(QBrush(QColor("#0F172A")));
        }

    }

    m_chartView = new CylinderChartView(chart, entries, isDark, this);
    outerLay->addWidget(m_chartView, 1);

    // Вынесенная многострочная легенда справа
    auto *legendPanel = new QWidget(this);
    if (!isDark) {
        legendPanel->setStyleSheet("QWidget { background-color: #E6ECF2; }");
    }

    legendPanel->setMinimumWidth(145);
    legendPanel->setMaximumWidth(230);
    auto *legendLay = new QVBoxLayout(legendPanel);
    legendLay->setContentsMargins(2, 28, 6, 12);
    legendLay->setSpacing(8);
    legendLay->addStretch(1);

    const QString textColorHex = isDark ? "#F1F5F9" : "#1E293B";
    const QString borderHex = isDark ? "#475569" : "#94A3B8";

    for (const BarEntry &item : entries) {
        auto *rowW = new QWidget(legendPanel);
        auto *rowLay = new QHBoxLayout(rowW);
        rowLay->setContentsMargins(0, 0, 0, 0);
        rowLay->setSpacing(7);

        auto *swatch = new QFrame(rowW);
        swatch->setFixedSize(13, 13);
        swatch->setStyleSheet(QString(
                                  "QFrame { background-color: %1; border: 1px solid %2; border-radius: 2px; }"
                                  ).arg(item.color.name(), borderHex));

        auto *lbl = new QLabel(
            QString("%1 (%2%)").arg(item.label.trimmed()).arg(item.value, 0, 'f', 2),
            rowW
            );
        lbl->setWordWrap(true);
        lbl->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        lbl->setStyleSheet(QString("QLabel { color: %1; font-size: 11px; }").arg(textColorHex));

        rowLay->addWidget(swatch, 0, Qt::AlignTop);
        rowLay->addWidget(lbl, 1);
        legendLay->addWidget(rowW);
    }

    legendLay->addStretch(1);
    outerLay->addWidget(legendPanel, 0);
}


FullscreenDistView::FullscreenDistView(QChart *chart,
                                       const QString &title,
                                       const QVector<int> &hist,
                                       const QVector<QPointF> &curvePts,
                                       const QStringList &boundaryLabels,
                                       int maxCount,
                                       bool isDark,
                                       QWidget *parent)
    : InteractiveChartView(chart, parent),
    m_title(title),
    m_hist(hist),
    m_curvePts(curvePts),
    m_boundaryLabels(boundaryLabels),
    m_maxCount(qMax(1, maxCount)),
    m_isDark(isDark)
{
}

void FullscreenDistView::paintEvent(QPaintEvent *event)
{
    InteractiveChartView::paintEvent(event);

    if (!chart()) return;
    QRectF plotArea = chart()->plotArea();
    if (plotArea.width() < 40.0 || plotArea.height() < 40.0) return;

    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    // 0. Заголовок графика над верхней шкалой
    {
        QFont titleFont = font();
        titleFont.setBold(true);
        titleFont.setPointSize(14);
        painter.setFont(titleFont);
        painter.setPen(m_isDark ? QColor("#F8FAFC") : QColor("#0F172A"));
        painter.drawText(QRectF(0.0, 6.0, width(), 30.0), Qt::AlignCenter, m_title);
    }

    double colStep = plotArea.width() / 40.0;
    double yMaxVal = static_cast<double>(m_maxCount + 1);

    // 1. Верхняя шкала границ классов (41 метка строго на стыках столбцов 0..40)
    QFont topFont = font();
    topFont.setPointSize(8);
    painter.setFont(topFont);
    QColor labelColor = m_isDark ? QColor("#CBD5E1") : QColor("#334155");
    QColor tickColor  = m_isDark ? QColor("#64748B") : QColor("#94A3B8");

    int countLabels = qMin(41, m_boundaryLabels.size());
    for (int i = 0; i < countLabels; ++i) {
        double x = plotArea.left() + i * colStep;
        painter.setPen(QPen(tickColor, 1.0));
        painter.drawLine(QPointF(x, plotArea.top() - 4.0), QPointF(x, plotArea.top()));

        painter.save();
        painter.translate(x, plotArea.top() - 6.0);
        painter.rotate(-90.0);
        painter.setPen(labelColor);
        painter.drawText(QRectF(0.0, -colStep * 0.5, 48.0, colStep),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         m_boundaryLabels[i]);
        painter.restore();
    }

    // Параметры 3D-перспективы (строго внутри plotArea: не перекрывают ни левую, ни нижнюю шкалу)
    double depthX = qBound(18.0, colStep * 0.65, 22.0);
    double depthY = qBound(20.0, depthX * 0.85, 20.0);
    double slabH  = qBound(6.0, depthY * 0.28, 8.0);

    // Сдвиг левой стенки вправо, чтобы её передний край начинался строго от plotArea.left() + 1.0
    double wallShiftX = depthX * 0.52;
    double innerLeftX = plotArea.left() + wallShiftX + 1.0;
    double innerW     = qMax(40.0, plotArea.right() - innerLeftX);
    double innerColStep = innerW / 40.0;

    // Вертикальные границы подиума и запас сверху под крышку цилиндра + 3D-ленту

    double baseY     = plotArea.bottom() - slabH;
    double botFrontY = baseY;
    double botBackY  = baseY - depthY;
    double maxH      = baseY - plotArea.top();


    // =========================================================================
    // 2. ОБЪЁМНАЯ 3D-ОСЬ (ЛЕВАЯ СТЕНКА ОСИ Y БЕЗ ПЕРЕКРЫТИЯ ЦИФР + ПОДИУМ ОСИ X)
    // =========================================================================
    double leftBackX   = innerLeftX;
    double rightBackX  = plotArea.right();
    double topBackY    = plotArea.top();

    double leftFrontX  = leftBackX - wallShiftX; // Строго >= plotArea.left() + 1.0
    double rightFrontX = rightBackX - wallShiftX;
    double topFrontY   = topBackY + depthY;



    // 2.1. Левая перспективная стенка оси Y
    {
        QPainterPath leftWall;
        leftWall.moveTo(leftFrontX, topFrontY);
        leftWall.lineTo(leftBackX, topBackY);
        leftWall.lineTo(leftBackX, botBackY);
        leftWall.lineTo(leftFrontX, botFrontY);
        leftWall.closeSubpath();

        QLinearGradient wallGrad(leftFrontX, topFrontY, leftBackX, topBackY);
        if (m_isDark) {
            wallGrad.setColorAt(0.0, QColor(58, 63, 74, 210));
            wallGrad.setColorAt(1.0, QColor(36, 40, 48, 190));
        } else {
            wallGrad.setColorAt(0.0, QColor(218, 224, 234, 220));
            wallGrad.setColorAt(1.0, QColor(238, 242, 248, 200));
        }

        painter.setPen(QPen(m_isDark ? QColor(110, 118, 135) : QColor(140, 150, 168), 1.0));
        painter.setBrush(wallGrad);
        painter.drawPath(leftWall);

        // Перспективные риски по делениям оси Y
        QPen gridTickPen(m_isDark ? QColor(148, 163, 184, 115) : QColor(100, 116, 139, 115), 0.9);
        painter.setPen(gridTickPen);
        int steps = qMin(12, m_maxCount + 1);
        for (int s = 1; s < steps; ++s) {
            double t = static_cast<double>(s) / steps;
            double yB = botBackY - t * (botBackY - topBackY);
            double yF = botFrontY - t * (botFrontY - topFrontY);
            painter.drawLine(QPointF(leftFrontX, yF), QPointF(leftBackX, yB));
        }
    }

    // 2.2. Верхняя площадка 3D-подиума оси X
    {
        QPainterPath floorPoly;
        floorPoly.moveTo(leftFrontX, botFrontY);
        floorPoly.lineTo(leftBackX, botBackY);
        floorPoly.lineTo(rightBackX, botBackY);
        floorPoly.lineTo(rightFrontX, botFrontY);
        floorPoly.closeSubpath();

        QLinearGradient floorGrad(leftBackX, botBackY, leftFrontX, botFrontY);
        if (m_isDark) {
            floorGrad.setColorAt(0.0, QColor(42, 46, 56, 220));
            floorGrad.setColorAt(1.0, QColor(72, 78, 92, 235));
        } else {
            floorGrad.setColorAt(0.0, QColor(232, 237, 245, 225));
            floorGrad.setColorAt(1.0, QColor(202, 210, 224, 240));
        }

        painter.setPen(QPen(m_isDark ? QColor(120, 130, 148) : QColor(135, 145, 162), 1.0));
        painter.setBrush(floorGrad);
        painter.drawPath(floorPoly);
    }

    // 2.3. Передний и правый торцы плиты 3D-подиума
    {
        QRectF frontFace(leftFrontX, botFrontY, rightFrontX - leftFrontX, slabH);
        QLinearGradient frontGrad(frontFace.topLeft(), frontFace.bottomLeft());
        if (m_isDark) {
            frontGrad.setColorAt(0.0, QColor(88, 96, 112));
            frontGrad.setColorAt(1.0, QColor(48, 52, 62));
        } else {
            frontGrad.setColorAt(0.0, QColor(186, 195, 210));
            frontGrad.setColorAt(1.0, QColor(148, 158, 176));
        }

        painter.setPen(QPen(m_isDark ? QColor(130, 140, 158) : QColor(115, 125, 142), 1.0));
        painter.setBrush(frontGrad);
        painter.drawRect(frontFace);

        QPainterPath rightEdge;
        rightEdge.moveTo(rightFrontX, botFrontY);
        rightEdge.lineTo(rightBackX, botBackY);
        rightEdge.lineTo(rightBackX, botBackY + slabH);
        rightEdge.lineTo(rightFrontX, botFrontY + slabH);
        rightEdge.closeSubpath();
        painter.setBrush(m_isDark ? QColor(38, 42, 50) : QColor(130, 140, 158));
        painter.drawPath(rightEdge);
    }

    // =========================================================================
    // 3. ОБЪЁМНЫЕ 3D-ЦИЛИНДРЫ (ВЕРХНИЙ КРАЙ КАСАЕТСЯ НИЖНЕГО КРАЯ ЛЕНТЫ)
    // =========================================================================
    double cylPad = qMax(1.0, innerColStep * 0.08);
    double cylW   = qMax(3.0, innerColStep - cylPad * 2.0);
    double capRy  = qBound(1.8, cylW * 0.24, depthY * 0.42);

    // Ширина ленты вглубь подиума (верх ленты = линия сетки, низ ленты = верхний край цилиндра)
    double ribDx  = depthX * 0.24;
    double ribDy  = depthY * 0.24;

    painter.setClipRect(QRectF(leftFrontX - 2.0, plotArea.top() - 2.0,
                               (rightBackX - leftFrontX) + depthX + 6.0,
                               (botFrontY + slabH - plotArea.top()) + 4.0));

    QColor baseCylCol = QColor("#3B82F6");
    QColor outlineCol = m_isDark ? QColor("#1E293B") : QColor("#1E3A8A");

    for (int i = 0; i < 40 && i < m_hist.size(); ++i) {
        int val = m_hist[i];
        if (val <= 0) continue;

        double gridY    = baseY - (val / yMaxVal) * maxH; // Точная линия сетки для значения val
        double lowRibY  = gridY + ribDy;                  // Нижний (передний) край ленты
        double topY     = lowRibY + capRy;                // Центр верхнего овала (верх овала = lowRibY)
        double cylH     = qMax(2.0, baseY - topY);
        topY = baseY - cylH;

        double leftX  = innerLeftX + i * innerColStep + cylPad;
        double rightX = leftX + cylW;

        QRectF botEllipse(leftX, baseY - capRy, cylW, capRy * 2.0);
        QRectF topEllipse(leftX, topY - capRy, cylW, capRy * 2.0);

        // Тень на площадке подиума
        QRadialGradient shadowGrad(botEllipse.center().x() + 1.5, botEllipse.center().y() + 1.5, cylW * 0.62);
        shadowGrad.setColorAt(0.0, QColor(0, 0, 0, m_isDark ? 95 : 55));
        shadowGrad.setColorAt(1.0, QColor(0, 0, 0, 0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(shadowGrad);
        painter.drawEllipse(botEllipse.adjusted(-2, 0.5, 3, 2.5));

        // Боковая стенка цилиндра
        QPainterPath bodyPath;
        bodyPath.moveTo(leftX, topY);
        bodyPath.lineTo(leftX, baseY);
        bodyPath.arcTo(botEllipse, 180.0, 180.0);
        bodyPath.lineTo(rightX, topY);
        bodyPath.arcTo(topEllipse, 0.0, -180.0);
        bodyPath.closeSubpath();

        QLinearGradient sideGrad(leftX, topY, rightX, topY);
        sideGrad.setColorAt(0.00, baseCylCol.darker(130));
        sideGrad.setColorAt(0.28, baseCylCol.lighter(128));
        sideGrad.setColorAt(0.65, baseCylCol);
        sideGrad.setColorAt(1.00, baseCylCol.darker(155));

        painter.setPen(QPen(outlineCol, 0.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(sideGrad);
        painter.drawPath(bodyPath);

        // Верхний торец
        QLinearGradient topGrad(topEllipse.topLeft(), topEllipse.bottomRight());
        topGrad.setColorAt(0.0, baseCylCol.lighter(138));
        topGrad.setColorAt(1.0, baseCylCol.lighter(108));

        painter.setPen(QPen(outlineCol, 0.9));
        painter.setBrush(topGrad);
        painter.drawEllipse(topEllipse);

        if (cylW >= 6.0) {
            painter.setPen(QPen(QColor(255, 255, 255, m_isDark ? 80 : 130), 0.7));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(topEllipse.adjusted(0.8, 0.6, -0.8, -0.6));
        }
    }

    // =========================================================================
    // 4. 3D-ЛЕНТА ВАРИАЦИОННОЙ КРИВОЙ (ВЕРХНИЙ КРАЙ = ТОЧНАЯ ЛИНИЯ СЕТКИ,
    //    НИЖНИЙ КРАЙ = ВЕРХНЯЯ ТОЧКА ЦИЛИНДРА)
    // =========================================================================
    if (m_curvePts.size() >= 2) {
        QVector<QPointF> fPts; // Нижняя (передняя) кромка ленты
        QVector<QPointF> bPts; // Верхняя (задняя) кромка ленты — лежит строго на линии сетки
        fPts.reserve(m_curvePts.size());
        bPts.reserve(m_curvePts.size());

        for (const QPointF &pt : m_curvePts) {
            double px = innerLeftX + (pt.x() / 40.0) * innerW;
            double gridY = baseY - (pt.y() / yMaxVal) * maxH;

            if (pt.y() <= 0.001) {
                gridY = baseY - ribDy;
            }

            QPointF backPt(px + ribDx * 0.5, gridY);
            QPointF frontPt(px - ribDx * 0.5, gridY + ribDy);

            bPts.append(backPt);
            fPts.append(frontPt);
        }

        // 4.1. Тень от ленты на верхние торцы цилиндров
        QPainterPath shadowPath;
        shadowPath.moveTo(fPts.first() + QPointF(0.0, 2.0));
        for (int i = 1; i < fPts.size(); ++i) {
            shadowPath.lineTo(fPts[i] + QPointF(0.0, 2.0));
        }
        painter.setPen(QPen(QColor(0, 0, 0, m_isDark ? 115 : 55), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(shadowPath);

        // 4.2. Поверхность 3D-ленты
        QColor baseRibCol = m_isDark ? QColor("#F59E0B") : QColor("#D97706");

        for (int i = 0; i < fPts.size() - 1; ++i) {
            const QPointF &p0 = fPts[i];
            const QPointF &p1 = fPts[i + 1];
            const QPointF &q0 = bPts[i];
            const QPointF &q1 = bPts[i + 1];

            double dx = p1.x() - p0.x();
            double dy = p1.y() - p0.y();
            double len = std::hypot(dx, dy);
            if (len < 0.02) continue;

            double tx = dx / len;
            double ty = dy / len;
            double lightDot = -tx * 0.35 - ty * 0.85;

            QColor segCol;
            if (lightDot >= 0.0) {
                segCol = baseRibCol.lighter(100 + qRound(lightDot * 45.0));
            } else {
                segCol = baseRibCol.darker(100 + qRound((-lightDot) * 45.0));
            }
            segCol.setAlpha(240);

            QPolygonF stripQuad;
            stripQuad << p0 << p1 << q1 << q0;

            painter.setPen(QPen(segCol, 0.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.setBrush(segCol);
            painter.drawPolygon(stripQuad);
        }

        // 4.3. Тонкий световой блик по нижней (передней) кромке ленты
        QPainterPath frontEdge;
        frontEdge.moveTo(fPts.first());
        for (int i = 1; i < fPts.size(); ++i) {
            frontEdge.lineTo(fPts[i]);
        }
        painter.setPen(QPen(QColor(255, 255, 255, m_isDark ? 190 : 175),
                            1.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(frontEdge);
    }







}
// --- FullscreenScatterView ---

FullscreenScatterView::FullscreenScatterView(QChart *chart,
                                             int pairType,
                                             const QVector<ScatterPointInfo> &points,
                                             const QVector<BreedZone3D> &breedZones,
                                             const QRectF &ciRect,
                                             double minX, double maxX,
                                             double minY, double maxY,
                                             bool isDark,
                                             QWidget *parent)
    : InteractiveChartView(chart, parent),
    m_pairType(pairType),
    m_points(points),
    m_breedZones(breedZones),
    m_ciRect(ciRect),
    m_minX(minX),
    m_maxX(maxX),
    m_minY(minY),
    m_maxY(maxY),
    m_isDark(isDark)
{
    setMouseTracking(true);
    if (viewport()) {
        viewport()->setMouseTracking(true);
    }
}

void FullscreenScatterView::setAxisRanges(double minX, double maxX, double minY, double maxY)
{
    m_minX = minX;
    m_maxX = maxX;
    m_minY = minY;
    m_maxY = maxY;
    if (viewport()) {
        viewport()->update();
    }
}

void FullscreenScatterView::mouseMoveEvent(QMouseEvent *event)
{
    InteractiveChartView::mouseMoveEvent(event);

    if (!chart() || m_points.isEmpty()) return;
    QRectF plotArea = chart()->plotArea();
    if (plotArea.width() < 40.0 || plotArea.height() < 40.0) return;

    double spanX = qMax(1e-9, m_maxX - m_minX);
    double spanY = qMax(1e-9, m_maxY - m_minY);

    QPointF cursorPos = event->position();
    int bestIdx = -1;
    double bestDist = 11.0;

    for (int i = 0; i < m_points.size(); ++i) {
        const QPointF &pt = m_points[i].pos;
        double sx = plotArea.left() + ((pt.x() - m_minX) / spanX) * plotArea.width();
        double sy = plotArea.bottom() - ((pt.y() - m_minY) / spanY) * plotArea.height();
        double d = std::hypot(cursorPos.x() - sx, cursorPos.y() - sy);
        if (d <= bestDist) {
            bestDist = d;
            bestIdx = i;
        }
    }

    if (m_hoveredIndex != bestIdx) {
        m_hoveredIndex = bestIdx;
        setCursor(m_hoveredIndex >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        if (viewport()) {
            viewport()->update();
        }
    }
}

void FullscreenScatterView::leaveEvent(QEvent *event)
{
    InteractiveChartView::leaveEvent(event);
    if (m_hoveredIndex != -1) {
        m_hoveredIndex = -1;
        setCursor(Qt::ArrowCursor);
        if (viewport()) {
            viewport()->update();
        }
    }
}


void FullscreenScatterView::paintEvent(QPaintEvent *event)
{
    InteractiveChartView::paintEvent(event);

    if (!chart()) return;
    QRectF plotArea = chart()->plotArea();
    if (plotArea.width() < 40.0 || plotArea.height() < 40.0) return;

    double spanX = qMax(1e-9, m_maxX - m_minX);
    double spanY = qMax(1e-9, m_maxY - m_minY);

    // Перевод координат данных (x, y) в экранные координаты сетки plotArea
    auto mapDataToScreen = [&](double vx, double vy) -> QPointF {
        double sx = plotArea.left() + ((vx - m_minX) / spanX) * plotArea.width();
        double sy = plotArea.bottom() - ((vy - m_minY) / spanY) * plotArea.height();
        return QPointF(sx, sy);
    };

    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Параметры 3D-перспективы (строго в пределах plotArea, не перекрывают шкалы осей)
    double depthX     = qBound(14.0, plotArea.width() * 0.024, 26.0);
    double depthY     = qBound(12.0, depthX * 0.82, 22.0);
    double slabH      = qBound(5.0, depthY * 0.30, 7.0);
    double wallShiftX = depthX * 0.50;

    double leftBackX   = plotArea.left() + wallShiftX + 1.0;
    double rightBackX  = plotArea.right();
    double topBackY    = plotArea.top();
    double botFrontY   = plotArea.bottom() - slabH;
    double botBackY    = botFrontY - depthY;

    double leftFrontX  = leftBackX - wallShiftX;
    double rightFrontX = rightBackX - wallShiftX;
    double topFrontY   = topBackY + depthY;

    // =========================================================================
    // 1. ОБЪЁМНАЯ 3D-ОСЬ (ЛЕВАЯ СТЕНКА ОСИ Y + ПОДИУМ ОСИ X)
    // =========================================================================
    {
        QPainterPath leftWall;
        leftWall.moveTo(leftFrontX, topFrontY);
        leftWall.lineTo(leftBackX, topBackY);
        leftWall.lineTo(leftBackX, botBackY);
        leftWall.lineTo(leftFrontX, botFrontY);
        leftWall.closeSubpath();

        QLinearGradient wallGrad(leftFrontX, topFrontY, leftBackX, topBackY);
        if (m_isDark) {
            wallGrad.setColorAt(0.0, QColor(58, 63, 74, 195));
            wallGrad.setColorAt(1.0, QColor(36, 40, 48, 175));
        } else {
            wallGrad.setColorAt(0.0, QColor(218, 224, 234, 205));
            wallGrad.setColorAt(1.0, QColor(238, 242, 248, 185));
        }

        painter.setPen(QPen(m_isDark ? QColor(110, 118, 135) : QColor(140, 150, 168), 1.0));
        painter.setBrush(wallGrad);
        painter.drawPath(leftWall);

        // Перспективные риски по делениям оси Y
        QPen tickPen(m_isDark ? QColor(148, 163, 184, 110) : QColor(100, 116, 139, 110), 0.9);
        painter.setPen(tickPen);
        for (int s = 1; s < 10; ++s) {
            double t = s / 10.0;
            double yB = botBackY - t * (botBackY - topBackY);
            double yF = botFrontY - t * (botFrontY - topFrontY);
            painter.drawLine(QPointF(leftFrontX, yF), QPointF(leftBackX, yB));
        }

        // Верхняя площадка подиума оси X
        QPainterPath floorPoly;
        floorPoly.moveTo(leftFrontX, botFrontY);
        floorPoly.lineTo(leftBackX, botBackY);
        floorPoly.lineTo(rightBackX, botBackY);
        floorPoly.lineTo(rightFrontX, botFrontY);
        floorPoly.closeSubpath();

        QLinearGradient floorGrad(leftBackX, botBackY, leftFrontX, botFrontY);
        if (m_isDark) {
            floorGrad.setColorAt(0.0, QColor(42, 46, 56, 200));
            floorGrad.setColorAt(1.0, QColor(72, 78, 92, 220));
        } else {
            floorGrad.setColorAt(0.0, QColor(232, 237, 245, 210));
            floorGrad.setColorAt(1.0, QColor(202, 210, 224, 225));
        }
        painter.setPen(QPen(m_isDark ? QColor(120, 130, 148) : QColor(135, 145, 162), 1.0));
        painter.setBrush(floorGrad);
        painter.drawPath(floorPoly);

        // Передний торец подиума
        QRectF frontFace(leftFrontX, botFrontY, rightFrontX - leftFrontX, slabH);
        QLinearGradient frontGrad(frontFace.topLeft(), frontFace.bottomLeft());
        if (m_isDark) {
            frontGrad.setColorAt(0.0, QColor(88, 96, 112));
            frontGrad.setColorAt(1.0, QColor(48, 52, 62));
        } else {
            frontGrad.setColorAt(0.0, QColor(186, 195, 210));
            frontGrad.setColorAt(1.0, QColor(148, 158, 176));
        }
        painter.setPen(QPen(m_isDark ? QColor(130, 140, 158) : QColor(115, 125, 142), 1.0));
        painter.setBrush(frontGrad);
        painter.drawRect(frontFace);
    }

    painter.setClipRect(plotArea.adjusted(-1, -1, 1, 1));

    // =========================================================================
    // 2. ОБЪЁМНЫЕ 3D-ЗОНЫ ЭТАЛОННЫХ ПОРОД (ПОЛУПРОЗРАЧНЫЕ 3D-ПРИЗМЫ)
    // =========================================================================
    double zoneDx = depthX * 0.42;
    double zoneDy = depthY * 0.42;

    for (const BreedZone3D &bz : m_breedZones) {
        QPointF pBL = mapDataToScreen(bz.xMin, bz.yMin);
        QPointF pTR = mapDataToScreen(bz.xMax, bz.yMax);
        QRectF frontRect = QRectF(pBL, pTR).normalized();
        if (frontRect.width() < 2.0 || frontRect.height() < 2.0) continue;

        double x0 = frontRect.left();
        double x1 = frontRect.right();
        double y0 = frontRect.top();
        double y1 = frontRect.bottom();

        // Верхняя перспективная грань призмы
        QPainterPath topFace;
        topFace.moveTo(x0, y0);
        topFace.lineTo(x0 + zoneDx, y0 - zoneDy);
        topFace.lineTo(x1 + zoneDx, y0 - zoneDy);
        topFace.lineTo(x1, y0);
        topFace.closeSubpath();

        // Правая боковая перспективная грань призмы
        QPainterPath rightFace;
        rightFace.moveTo(x1, y0);
        rightFace.lineTo(x1 + zoneDx, y0 - zoneDy);
        rightFace.lineTo(x1 + zoneDx, y1 - zoneDy);
        rightFace.lineTo(x1, y1);
        rightFace.closeSubpath();

        QColor topCol = bz.color.lighter(125);
        topCol.setAlpha(48);
        QColor sideCol = bz.color.darker(135);
        sideCol.setAlpha(45);
        QColor frontCol = bz.color;
        frontCol.setAlpha(30);

        painter.setPen(QPen(bz.color, 1.1, Qt::DotLine));
        painter.setBrush(topCol);
        painter.drawPath(topFace);

        painter.setBrush(sideCol);
        painter.drawPath(rightFace);

        painter.setPen(QPen(bz.color, 2.2, Qt::DashLine));
        painter.setBrush(frontCol);
        painter.drawRect(frontRect);
    }
    // =========================================================================
    // 3. ИНВЕРТИРОВАННАЯ 3D-ПЛАСТИНА ДОВЕРИТЕЛЬНОГО ИНТЕРВАЛА (95%)
    //    (светло-серебристая в тёмной теме / графитово-тёмная в светлой теме)
    // =========================================================================
    if (!m_points.isEmpty() && (m_ciRect.width() >= 0.0 || m_ciRect.height() >= 0.0)) {
        QPointF cBL = mapDataToScreen(m_ciRect.left(), m_ciRect.top());
        QPointF cTR = mapDataToScreen(m_ciRect.right(), m_ciRect.bottom());
        QRectF baseRect = QRectF(cBL, cTR).normalized();
        if (baseRect.width() < 2.0) baseRect.adjust(-1.0, 0.0, 1.0, 0.0);
        if (baseRect.height() < 2.0) baseRect.adjust(0.0, -1.0, 0.0, 1.0);


        // Выносим пластину ДИ вперёд по оси Z относительно призм пород
        double popDx = -zoneDx * 0.75;
        double popDy =  zoneDy * 0.75;
        QRectF ciFront = baseRect.translated(popDx, popDy);

        // Толщина 3D-пластины (уходит назад к плоскости пород)
        double plateDx = -popDx;
        double plateDy = -popDy;

        double x0 = ciFront.left();
        double x1 = ciFront.right();
        double y0 = ciFront.top();
        double y1 = ciFront.bottom();

        // Палитра с инверсией под текущую тему
        QColor mainStrokeCol = m_isDark ? QColor("#F1F5F9") : QColor("#1E293B"); // Жемчужно-светлый / графитово-тёмный
        QColor contrastRim   = m_isDark ? QColor("#0F172A") : QColor("#FFFFFF"); // Контрастная подложка для читаемости на любых породах

        // 3.1. Падающая тень от парящей пластины ДИ
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, m_isDark ? 105 : 45));
        painter.drawRect(baseRect.translated(3.0, 4.0));

        // 3.2. Боковые 3D-грани толщины стеклянной пластины (верхняя и правая кромки)
        QPainterPath topEdge3D;
        topEdge3D.moveTo(x0, y0);
        topEdge3D.lineTo(x0 + plateDx, y0 + plateDy);
        topEdge3D.lineTo(x1 + plateDx, y0 + plateDy);
        topEdge3D.lineTo(x1, y0);
        topEdge3D.closeSubpath();

        QPainterPath rightEdge3D;
        rightEdge3D.moveTo(x1, y0);
        rightEdge3D.lineTo(x1 + plateDx, y0 + plateDy);
        rightEdge3D.lineTo(x1 + plateDx, y1 + plateDy);
        rightEdge3D.lineTo(x1, y1);
        rightEdge3D.closeSubpath();

        QColor glassSideCol = mainStrokeCol;
        glassSideCol.setAlpha(m_isDark ? 95 : 80);
        painter.setPen(QPen(mainStrokeCol, 0.9));
        painter.setBrush(glassSideCol);
        painter.drawPath(topEdge3D);
        painter.drawPath(rightEdge3D);

        // 3.3. Сплошная полупрозрачная заливка цвета рамки (эффект матового 3D-стекла)
        QColor fillCol = mainStrokeCol;
        fillCol.setAlpha(m_isDark ? 45 : 38);
        painter.setPen(Qt::NoPen);
        painter.setBrush(fillCol);
        painter.drawRect(ciFront);

        // 3.4. Мягкое внешнее свечение / ореол вокруг контура
        QColor glowCol = mainStrokeCol;
        glowCol.setAlpha(m_isDark ? 55 : 40);
        painter.setPen(QPen(glowCol, 6.5, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(ciFront);

        // 3.5. Двойной контрастный контур: подложка + основная сплошная рамка
        QColor rimBg = contrastRim;
        rimBg.setAlpha(m_isDark ? 215 : 200);
        painter.setPen(QPen(rimBg, 3.8, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
        painter.drawRect(ciFront);

        painter.setPen(QPen(mainStrokeCol, 2.2, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
        painter.drawRect(ciFront);

        // 3.6. Усиленные L-образные угловые скобки на углах ДИ
        double bracketLen = qMin(16.0, qMin(ciFront.width(), ciFront.height()) * 0.28);
        if (bracketLen >= 5.0) {
            QPen bracketOuterPen(rimBg, 4.4, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin);
            QPen bracketInnerPen(mainStrokeCol, 2.6, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin);

            auto drawCornerBrackets = [&](const QPen &pen) {
                painter.setPen(pen);
                painter.drawLine(QPointF(x0, y0 + bracketLen), QPointF(x0, y0));
                painter.drawLine(QPointF(x0, y0), QPointF(x0 + bracketLen, y0));

                painter.drawLine(QPointF(x1 - bracketLen, y0), QPointF(x1, y0));
                painter.drawLine(QPointF(x1, y0), QPointF(x1, y0 + bracketLen));

                painter.drawLine(QPointF(x0, y1 - bracketLen), QPointF(x0, y1));
                painter.drawLine(QPointF(x0, y1), QPointF(x0 + bracketLen, y1));

                painter.drawLine(QPointF(x1 - bracketLen, y1), QPointF(x1, y1));
                painter.drawLine(QPointF(x1, y1), QPointF(x1, y1 - bracketLen));
            };

            drawCornerBrackets(bracketOuterPen);
            drawCornerBrackets(bracketInnerPen);
        }

        // 3.7. Перекрестие среднего значения выборки в центре ДИ
        QPointF centerPt = ciFront.center();
        const double crossR = 6.0;
        painter.setPen(QPen(rimBg, 2.6));
        painter.drawLine(centerPt + QPointF(-crossR, 0), centerPt + QPointF(crossR, 0));
        painter.drawLine(centerPt + QPointF(0, -crossR), centerPt + QPointF(0, crossR));
        painter.setPen(QPen(mainStrokeCol, 1.4));
        painter.drawLine(centerPt + QPointF(-crossR, 0), centerPt + QPointF(crossR, 0));
        painter.drawLine(centerPt + QPointF(0, -crossR), centerPt + QPointF(0, crossR));
    }

    // =========================================================================
    // 4. ОБЪЁМНЫЕ 3D-СФЕРЫ ИССЛЕДОВАННЫХ ОБРАЗЦОВ И ПОДСВЕТКА ПРИ НАВЕДЕНИИ
    // =========================================================================
    const double sphereR = 5.4;
    QColor baseSphereCol = m_isDark ? QColor("#38BDF8") : QColor("#0284C7");
    QColor rimCol        = m_isDark ? QColor("#0F172A") : QColor("#1E3A8A");

    // 4.1. Пунктирные проекции к осям X и Y для активной точки
    if (m_hoveredIndex >= 0 && m_hoveredIndex < m_points.size()) {
        const ScatterPointInfo &hov = m_points[m_hoveredIndex];
        QPointF sc = mapDataToScreen(hov.pos.x(), hov.pos.y());
        QColor guideCol = m_isDark ? QColor(241, 245, 249, 155) : QColor(30, 41, 59, 150);
        QPen guidePen(guideCol, 1.2, Qt::DashLine);
        painter.setPen(guidePen);
        painter.drawLine(QPointF(plotArea.left(), sc.y()), sc);
        painter.drawLine(QPointF(sc.x(), plotArea.bottom()), sc);
    }

    // 4.2. Отрисовка всех сфер (активная — крупнее и со светящимся кольцом)
    for (int i = 0; i < m_points.size(); ++i) {
        const ScatterPointInfo &info = m_points[i];
        QPointF sc = mapDataToScreen(info.pos.x(), info.pos.y());
        bool isHovered = (i == m_hoveredIndex);
        double r = isHovered ? 7.6 : sphereR;

        if (isHovered) {
            QColor haloCol = info.breedColor.isValid() ? info.breedColor : baseSphereCol;
            haloCol.setAlpha(m_isDark ? 95 : 80);
            painter.setPen(QPen(m_isDark ? QColor("#F8FAFC") : QColor("#0F172A"), 1.6));
            painter.setBrush(haloCol);
            painter.drawEllipse(sc, r + 3.4, r + 3.4);
        }

        // Падающая тень от сферы
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, m_isDark ? 115 : 60));
        painter.drawEllipse(sc + QPointF(1.6, 2.2), r, r * 0.85);

        // Радиальный 3D-градиент со световым бликом сверху-слева
        QColor fillSphereCol = isHovered
                                   ? (info.breedColor.isValid() ? info.breedColor : baseSphereCol)
                                   : baseSphereCol;
        QRadialGradient sphereGrad(sc + QPointF(-r * 0.35, -r * 0.35), r * 1.45);
        sphereGrad.setColorAt(0.00, QColor("#FFFFFF"));
        sphereGrad.setColorAt(0.28, fillSphereCol.lighter(135));
        sphereGrad.setColorAt(0.75, fillSphereCol);
        sphereGrad.setColorAt(1.00, fillSphereCol.darker(155));

        painter.setPen(QPen(rimCol, isHovered ? 1.3 : 0.9));
        painter.setBrush(sphereGrad);
        painter.drawEllipse(sc, r, r);
    }

    // =========================================================================
    // 5. КАСТОМНАЯ КАРТОЧКА-ПОДСКАЗКА С ПРОМЕРАМИ ОБРАЗЦА
    // =========================================================================
    if (m_hoveredIndex >= 0 && m_hoveredIndex < m_points.size()) {
        painter.setClipping(false);

        const ScatterPointInfo &hov = m_points[m_hoveredIndex];
        QPointF sc = mapDataToScreen(hov.pos.x(), hov.pos.y());

        // Определяем, какие два промера являются осями текущего графика
        bool activeCi = (m_pairType == 0 || m_pairType == 2 || m_pairType == 3);
        bool activeDsa = (m_pairType == 0 || m_pairType == 1 || m_pairType == 4);
        bool activeHi = (m_pairType == 1 || m_pairType == 2 || m_pairType == 5);
        bool activeDh = (m_pairType == 3 || m_pairType == 4 || m_pairType == 5);

        struct MetricRow {
            QString name;
            QString value;
            bool isAxis = false;
        };

        QVector<MetricRow> rows;
        rows.append({ "Ci:", QString::number(hov.ci, 'f', 3), activeCi });
        if (hov.hasDsa) {
            rows.append({ "DsA:", QString("%1°").arg(hov.dsa, 0, 'f', 2), activeDsa });
        }
        if (hov.hasHi) {
            rows.append({ "Hi:", QString::number(hov.hi, 'f', 3), activeHi });
        }
        if (hov.hasProb) {
            QString dhText = hov.probInMm
                                 ? QString("%1 мм").arg(hov.probVal, 0, 'f', 2)
                                 : QString("%1 px").arg(hov.probPx, 0, 'f', 1);
            rows.append({ "Dh:", dhText, activeDh });
        }

        // Сортируем так, чтобы текущие оси графика шли первыми
        std::stable_sort(rows.begin(), rows.end(), [](const MetricRow &a, const MetricRow &b) {
            return a.isAxis && !b.isAxis;
        });

        QFont headerFont = font();
        headerFont.setPointSize(10);
        headerFont.setBold(true);

        QFont normalRowFont = font();
        normalRowFont.setPointSize(9);

        QFont boldRowFont = normalRowFont;
        boldRowFont.setBold(true);

        QFontMetrics fmHdr(headerFont);
        QFontMetrics fmBold(boldRowFont);

        const QString titleText = QString("Образец №%1").arg(hov.sampleNumber);
        const int accentBarW = 4;
        const int padL = 10;
        const int padR = 11;
        const int padT = 7;
        const int padB = 7;
        const int colGap = 14;
        const int rowGap = 3;

        int maxNameW = 0;
        int maxValW = 0;
        for (const MetricRow &r : rows) {
            maxNameW = qMax(maxNameW, fmBold.horizontalAdvance(r.name));
            maxValW = qMax(maxValW, fmBold.horizontalAdvance(r.value));
        }

        int contentW = qMax(fmHdr.horizontalAdvance(titleText), maxNameW + colGap + maxValW);
        int cardW = accentBarW + padL + contentW + padR;
        int headerH = fmHdr.height();
        int rowH = fmBold.height();
        int cardH = padT + headerH + 6 + rows.size() * rowH + qMax(0, rows.size() - 1) * rowGap + padB;

        // Умное позиционирование карточки относительно точки без выхода за пределы графика
        const double offset = 15.0;
        bool placeLeft = (sc.x() + offset + cardW > plotArea.right() - 4.0);
        bool placeBelow = (sc.y() - offset - cardH < plotArea.top() + 4.0);

        double cardX = placeLeft ? (sc.x() - offset - cardW) : (sc.x() + offset);
        double cardY = placeBelow ? (sc.y() + offset) : (sc.y() - offset - cardH);

        cardX = qBound(plotArea.left() + 4.0, cardX, plotArea.right() - cardW - 4.0);
        cardY = qBound(plotArea.top() + 4.0, cardY, plotArea.bottom() - cardH - 4.0);

        QRectF cardRect(cardX, cardY, cardW, cardH);

        // Тонкая линия-выноска от точки к ближайшему краю карточки
        QPointF anchorEdge(placeLeft ? cardRect.right() : cardRect.left(),
                           qBound(cardRect.top() + 10.0, sc.y(), cardRect.bottom() - 10.0));
        QColor calloutLineCol = m_isDark ? QColor(148, 163, 184, 200) : QColor(71, 85, 105, 200);
        painter.setPen(QPen(calloutLineCol, 1.3));
        painter.drawLine(sc, anchorEdge);

        // Падающая тень карточки
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, m_isDark ? 120 : 55));
        painter.drawRoundedRect(cardRect.translated(2.0, 3.0), 8.0, 8.0);

        // Фон и рамка карточки
        QColor cardBg = m_isDark ? QColor(28, 30, 36, 235) : QColor(248, 250, 252, 242);
        QColor cardBorder = m_isDark ? QColor(100, 116, 139, 190) : QColor(148, 163, 184, 210);
        painter.setPen(QPen(cardBorder, 1.2));
        painter.setBrush(cardBg);
        painter.drawRoundedRect(cardRect, 8.0, 8.0);

        // Левая цветная акцентная полоска породы (со скруглением левых углов)
        QColor accentCol = hov.breedColor.isValid() ? hov.breedColor : baseSphereCol;
        QPainterPath cardClip;
        cardClip.addRoundedRect(cardRect.adjusted(0.6, 0.6, -0.6, -0.6), 7.5, 7.5);
        painter.save();
        painter.setClipPath(cardClip);
        painter.fillRect(QRectF(cardRect.left(), cardRect.top(), accentBarW, cardRect.height()), accentCol);
        painter.restore();

        // Заголовок карточки («Образец №...»)
        double textLeft = cardRect.left() + accentBarW + padL;
        double textRight = cardRect.right() - padR;
        double curY = cardRect.top() + padT;

        painter.setFont(headerFont);
        painter.setPen(m_isDark ? QColor("#F8FAFC") : QColor("#0F172A"));
        painter.drawText(QRectF(textLeft, curY, textRight - textLeft, headerH),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         titleText);

        curY += headerH + 3.0;
        QColor sepCol = m_isDark ? QColor(255, 255, 255, 32) : QColor(15, 23, 42, 28);
        painter.setPen(QPen(sepCol, 1.0));
        painter.drawLine(QPointF(textLeft, curY), QPointF(textRight, curY));
        curY += 3.0;

        // Строки параметров (название слева, значение справа; оси текущего графика выделены жирным)
        QColor activeNameCol   = m_isDark ? QColor("#E2E8F0") : QColor("#1E293B");
        QColor activeValCol    = m_isDark ? QColor("#FFFFFF") : QColor("#0F172A");
        QColor secondaryNameCol = m_isDark ? QColor("#94A3B8") : QColor("#64748B");
        QColor secondaryValCol  = m_isDark ? QColor("#CBD5E1") : QColor("#334155");

        for (const MetricRow &r : rows) {
            painter.setFont(r.isAxis ? boldRowFont : normalRowFont);
            painter.setPen(r.isAxis ? activeNameCol : secondaryNameCol);
            painter.drawText(QRectF(textLeft, curY, maxNameW + 4.0, rowH),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             r.name);

            painter.setPen(r.isAxis ? activeValCol : secondaryValCol);
            painter.drawText(QRectF(textLeft + maxNameW, curY, textRight - (textLeft + maxNameW), rowH),
                             Qt::AlignRight | Qt::AlignVCenter,
                             r.value);

            curY += rowH + rowGap;
        }
    }
}


