#include "gaugewidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QEvent>
#include <QApplication>
#include <QtMath>
#include <QVector>

GaugeWidget::GaugeWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(450, 220);
    setMouseTracking(true);

    m_animation = new QPropertyAnimation(this, "currentValue", this);
    m_animation->setDuration(450);
    m_animation->setEasingCurve(QEasingCurve::OutCubic);
}

void GaugeWidget::setValue(int value)
{
    int clamped = qBound(0, value, 19);
    m_animation->stop();
    m_animation->setStartValue(m_currentValue);
    m_animation->setEndValue(static_cast<double>(clamped));
    m_animation->start();
}

void GaugeWidget::setCurrentValue(double val)
{
    m_currentValue = val;
    update();
}

void GaugeWidget::setTheme(int themeId)
{
    int clamped = qBound(0, themeId, 2);
    if (m_theme != clamped) {
        m_theme = clamped;
        update();
    }
}

bool GaugeWidget::isDarkTheme() const
{
    if (m_theme == 1) {
        return true;  // 1 - Тёмная тема
    }
    if (m_theme == 0) {
        return false; // 0 - Светлая тема
    }
    // 2 - Системная тема: определяем по яркости палитры окна ОС
    QColor winColor = QApplication::palette(this).color(QPalette::Window);
    return winColor.lightness() < 128;
}

void GaugeWidget::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::PaletteChange ||
        event->type() == QEvent::ApplicationPaletteChange ||
        event->type() == QEvent::StyleChange) {
        if (m_theme == 2) {
            update();
        }
    }
    QWidget::changeEvent(event);
}

void GaugeWidget::setInfoPanelRatio(double ratio)
{
    m_infoRatio = qBound(0.25, ratio, 0.75);
    update();
}

void GaugeWidget::setInfoPanelWidth(int panelWidth)
{
    int availableW = this->width() - 20 - m_splitterGap;
    if (availableW > 0) {
        setInfoPanelRatio(static_cast<double>(panelWidth) / availableW);
    }
}

QRect GaugeWidget::infoPanelRect() const
{
    const int margin = 10;
    int availableW = qMax(260, width() - margin * 2 - m_splitterGap);
    int infoW = qRound(availableW * m_infoRatio);

    return QRect(width() - margin - infoW, margin,
                 infoW, height() - margin * 2);
}

QRect GaugeWidget::splitterHandleRect() const
{
    QRect panel = infoPanelRect();
    return QRect(panel.left() - m_splitterGap, panel.top(),
                 m_splitterGap, panel.height());
}

void GaugeWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && splitterHandleRect().contains(event->pos())) {
        m_isDragging = true;
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void GaugeWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isDragging) {
        const int margin = 10;
        int availableW = qMax(260, width() - margin * 2 - m_splitterGap);
        int newInfoW = width() - margin - event->pos().x() - m_splitterGap / 2;
        setInfoPanelRatio(static_cast<double>(newInfoW) / availableW);
        event->accept();
        return;
    }

    if (splitterHandleRect().contains(event->pos())) {
        setCursor(Qt::SplitHCursor);
    } else {
        unsetCursor();
    }
    QWidget::mouseMoveEvent(event);
}

void GaugeWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_isDragging && event->button() == Qt::LeftButton) {
        m_isDragging = false;
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void GaugeWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const bool dark = isDarkTheme();

    // Палитра элементов в зависимости от выбранной темы
    const QColor primaryInk       = dark ? Qt::white             : QColor(32, 36, 44);
    const QColor noteTextColor    = dark ? QColor(215, 215, 222) : QColor(85, 90, 102);
    const QColor needleLeftColor  = dark ? Qt::white             : QColor(44, 52, 66);
    const QColor needleRightColor = dark ? QColor(200, 205, 215) : QColor(22, 26, 34);
    const QColor needleGlintColor = dark ? QColor(255, 255, 255, 180) : QColor(255, 255, 255, 90);
    const QColor splitterColor    = m_isDragging
                                     ? (dark ? QColor(145, 155, 180) : QColor(100, 110, 130))
                                     : (dark ? QColor(80, 85, 100)   : QColor(185, 190, 202));

    QRect panelRect = infoPanelRect();
    QRect handleRect = splitterHandleRect();

    // =========================================================================
    // ЧАСТЬ 1. ОТРИСОВКА СТРЕЛОЧНОГО ИНДИКАТОРА (ЛЕВАЯ ОБЛАСТЬ)
    // =========================================================================
    int gaugeAreaWidth = qMax(240, handleRect.left());
    int gaugeAreaHeight = height();

    const double contentWidth = 270.0;
    const double contentHeight = 200.0;
    const double topOffset = -118.0;

    double scale = qMin(gaugeAreaWidth / contentWidth, gaugeAreaHeight / contentHeight) * 0.94;

    painter.save();
    double centerY = gaugeAreaHeight / 2.0 - (topOffset + contentHeight / 2.0) * scale;
    painter.translate(gaugeAreaWidth / 2.0, centerY);
    painter.scale(scale, scale);

    const double radius = 90.0;
    const double arcWidth = 14.0;
    QRectF arcRect(-radius, -radius, radius * 2, radius * 2);

    // 1. Цветовые сегменты (-180° для 0, 0° для 19)
    struct Segment {
        double startVal;
        double endVal;
        QColor startColor;
        QColor endColor;
    };

    QVector<Segment> segments = {
        {0.0,  5.0,  QColor(115, 10, 48),   QColor(244, 67, 130)}, // Малиновый (темный -> светлый)
        {5.0,  10.0, QColor(125, 22, 16),   QColor(255, 105, 90)},  // Красный (темный -> светлый)
        {10.0, 15.0, QColor(165, 115, 0),   QColor(255, 232, 85)},  // Желтый (темный -> светлый)
        {15.0, 17.0, QColor(110, 238, 155), QColor(34, 150, 82)},   // Зеленый (светлый -> темный)
        {17.0, 19.0, QColor(42, 145, 78),   QColor(10, 58, 28)}     // Темно-зеленый (светлый -> темный)
    };

    for (const auto &seg : segments) {
        double degStart = -180.0 + (seg.startVal / m_maxValue) * 180.0;
        double degEnd   = -180.0 + (seg.endVal / m_maxValue) * 180.0;

        double qtStartAngle = -degStart;
        double qtEndAngle   = -degEnd;
        double qtSpanAngle  = qtEndAngle - qtStartAngle;

        QConicalGradient grad(QPointF(0, 0), qtEndAngle);
        double spanRatio = qAbs(qtSpanAngle) / 360.0;
        grad.setColorAt(0.0, seg.endColor);
        grad.setColorAt(spanRatio, seg.startColor);

        QPen arcPen(QBrush(grad), arcWidth, Qt::SolidLine, Qt::FlatCap);
        painter.setPen(arcPen);
        painter.drawArc(arcRect, qRound(qtStartAngle * 16), qRound(qtSpanAngle * 16));
    }

    // 2. Деления и наружные подписи
    QFont font = painter.font();
    font.setPointSize(7);
    font.setBold(true);
    painter.setFont(font);

    QVector<int> majorTicks = {0, 5, 10, 15, 17, 18, 19};
    const double outerEdge = radius + arcWidth / 2.0;

    for (int i = 0; i <= 19; ++i) {
        double angleDeg = -180.0 + (i / m_maxValue) * 180.0;
        double angleRad = qDegreesToRadians(angleDeg);
        bool isMajor = majorTicks.contains(i);

        double innerR = isMajor ? (radius - arcWidth / 2.0 - 6.0) : (radius - arcWidth / 2.0 - 3.0);
        double outerR = radius - arcWidth / 2.0 + 1.0;

        QPointF p1(innerR * qCos(angleRad), innerR * qSin(angleRad));
        QPointF p2(outerR * qCos(angleRad), outerR * qSin(angleRad));

        painter.setPen(QPen(primaryInk, isMajor ? 1.8 : 1.0));
        painter.drawLine(p1, p2);

        if (isMajor) {
            double textR = outerEdge + (i >= 17 ? 13.5 : 12.0);
            QPointF textPos(textR * qCos(angleRad), textR * qSin(angleRad));
            QRectF textRect(textPos.x() - 12, textPos.y() - 8, 24, 16);
            painter.setPen(primaryInk);
            painter.drawText(textRect, Qt::AlignCenter, QString::number(i));
        }
    }

    // 3. Объёмная стрелка
    painter.save();
    double needleRotation = -90.0 + (m_currentValue / m_maxValue) * 180.0;
    painter.rotate(needleRotation);

    const double tipY = -(radius - 3.0);
    const double tailY = 16.0;

    painter.save();
    painter.translate(1.5, 2.0);
    QPainterPath shadowPath;
    shadowPath.moveTo(0.0, tipY);
    shadowPath.lineTo(-4.2, 0.0);
    shadowPath.lineTo(-2.5, tailY);
    shadowPath.lineTo(2.5, tailY);
    shadowPath.lineTo(4.2, 0.0);
    shadowPath.closeSubpath();
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, dark ? 95 : 50));
    painter.drawPath(shadowPath);
    painter.restore();

    QPainterPath leftHalf;
    leftHalf.moveTo(0.0, tipY);
    leftHalf.lineTo(-4.0, 0.0);
    leftHalf.lineTo(-2.2, tailY);
    leftHalf.lineTo(0.0, tailY);
    leftHalf.closeSubpath();
    painter.setPen(Qt::NoPen);
    painter.setBrush(needleLeftColor);
    painter.drawPath(leftHalf);

    QPainterPath rightHalf;
    rightHalf.moveTo(0.0, tipY);
    rightHalf.lineTo(4.0, 0.0);
    rightHalf.lineTo(2.2, tailY);
    rightHalf.lineTo(0.0, tailY);
    rightHalf.closeSubpath();
    painter.setBrush(needleRightColor);
    painter.drawPath(rightHalf);

    painter.setPen(QPen(needleGlintColor, 0.6));
    painter.drawLine(QPointF(0.0, tipY + 2.0), QPointF(0.0, tailY - 1.0));
    painter.restore();

    // 4. Центральный колпачок
    QRadialGradient capGrad(QPointF(-2.5, -2.5), 11.0);
    if (dark) {
        capGrad.setColorAt(0.0, Qt::white);
        capGrad.setColorAt(0.7, QColor(210, 215, 225));
        capGrad.setColorAt(1.0, QColor(140, 145, 155));
    } else {
        capGrad.setColorAt(0.0, QColor(90, 98, 115));
        capGrad.setColorAt(0.7, QColor(44, 52, 66));
        capGrad.setColorAt(1.0, QColor(22, 26, 34));
    }
    painter.setPen(QPen(dark ? QColor(20, 20, 25, 180) : QColor(255, 255, 255, 180), 1.2));
    painter.setBrush(capGrad);
    painter.drawEllipse(QPointF(0, 0), 9.0, 9.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(dark ? QColor(32, 34, 40) : QColor(235, 238, 245));
    painter.drawEllipse(QPointF(0, 0), 5.0, 5.0);
    painter.setBrush(primaryInk);
    painter.drawEllipse(QPointF(0, 0), 2.0, 2.0);
    // 5. Итоговое значение со склонением слова "балл"
    int displayVal = qRound(m_currentValue);
    QString word;
    int mod100 = displayVal % 100;
    int mod10 = displayVal % 10;
    if (mod100 >= 11 && mod100 <= 14) {
        word = QStringLiteral("баллов");
    } else if (mod10 == 1) {
        word = QStringLiteral("балл");
    } else if (mod10 >= 2 && mod10 <= 4) {
        word = QStringLiteral("балла");
    } else {
        word = QStringLiteral("баллов");
    }
    font.setPointSize(11);
    painter.setFont(font);
    painter.setPen(primaryInk);
    painter.drawText(QRectF(-65, 22, 130, 20), Qt::AlignCenter,
                     QString("%1 %2").arg(displayVal).arg(word));
    // 6. Примечание внизу
    QFont noteFont = painter.font();
    noteFont.setPointSize(6);
    noteFont.setBold(false);
    painter.setFont(noteFont);
    painter.setPen(noteTextColor);
    const QString noteText = QStringLiteral(
        "Внимание! Исходя из того, что для браковки семьи для вывода маток "
        "достаточно четырех баллов отрицательные значения баллов стрелка индикатора не отображает"
        );
    painter.drawText(QRectF(-135, 44, 270, 38),
                     Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap,
                     noteText);
    painter.restore();
    // =========================================================================
    // ЧАСТЬ 2. РАЗДЕЛИТЕЛЬ ДЛЯ РЕГУЛИРОВКИ ШИРИНЫ МЫШЬЮ
    // =========================================================================
    int hx = handleRect.center().x();
    int hy = handleRect.center().y();
    painter.setPen(QPen(splitterColor, 2, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(hx, hy - 18, hx, hy + 18);
    // =========================================================================
    // ЧАСТЬ 3. ПРАВОЕ ИНФОРМАЦИОННОЕ ПОЛЕ (ЦВЕТ И ТЕКСТ ПО СЕКТОРАМ)
    // =========================================================================
    QString statusText;
    QColor cStart, cEnd;
    QColor cardTextColor = Qt::white;
    if (displayVal < 5) {
        statusText = QStringLiteral("Семья не пригодна для вывода маток");
        cStart = QColor(115, 10, 48);
        cEnd   = QColor(244, 67, 130);
    } else if (displayVal < 10) {
        statusText = QStringLiteral("Вывод маток себе и друзьям");
        cStart = QColor(125, 22, 16);
        cEnd   = QColor(255, 105, 90);
    } else if (displayVal < 15) {
        statusText = QStringLiteral("Семья пригодна для дальнейшей селекции");
        cStart = QColor(165, 115, 0);
        cEnd   = QColor(255, 232, 85);
        cardTextColor = QColor(25, 25, 28);
    } else if (displayVal < 17) {
        statusText = QStringLiteral("Возможно использование в качестве одной из семей репродуктора маток");
        cStart = QColor(110, 238, 155);
        cEnd   = QColor(34, 150, 82);
    } else {
        statusText = QStringLiteral("Возможно использование в качестве родоначальницы линии");
        cStart = QColor(42, 145, 78);
        cEnd   = QColor(10, 58, 28);
    }
    QLinearGradient panelGrad(panelRect.topLeft(), panelRect.bottomRight());
    panelGrad.setColorAt(0.0, cStart);
    panelGrad.setColorAt(1.0, cEnd);
    painter.setPen(QPen(dark ? QColor(255, 255, 255, 45) : QColor(0, 0, 0, 35), 1.0));
    painter.setBrush(panelGrad);
    painter.drawRoundedRect(panelRect, 12.0, 12.0);
    QFont infoFont = painter.font();
    int fontSize = qBound(10, panelRect.width() / 19, 16);
    infoFont.setPointSize(fontSize);
    infoFont.setBold(true);
    painter.setFont(infoFont);
    painter.setPen(cardTextColor);
    QRect textBounds = panelRect.adjusted(14, 12, -14, -12);
    painter.drawText(textBounds, Qt::AlignCenter | Qt::TextWordWrap, statusText);
}