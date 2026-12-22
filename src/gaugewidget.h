
#ifndef GAUGEWIDGET_H
#define GAUGEWIDGET_H

#include <QWidget>
#include <QPropertyAnimation>

class GaugeWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(double currentValue READ currentValue WRITE setCurrentValue)
    Q_PROPERTY(double infoPanelRatio READ infoPanelRatio WRITE setInfoPanelRatio)
    Q_PROPERTY(int theme READ theme WRITE setTheme)

public:
    explicit GaugeWidget(QWidget *parent = nullptr);

    double currentValue() const { return m_currentValue; }
    void setCurrentValue(double val);

    double infoPanelRatio() const { return m_infoRatio; }
    void setInfoPanelRatio(double ratio);
    void setInfoPanelWidth(int panelWidth);

    int theme() const { return m_theme; }

public slots:
    // Слот принимает целое число от 0 до 19
    void setValue(int value);

    // Слот принимает код темы: 0 - светлая, 1 - тёмная, 2 - системная
    void setTheme(int themeId);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    bool isDarkTheme() const;
    QRect infoPanelRect() const;
    QRect splitterHandleRect() const;

    double m_currentValue = 0.0;
    QPropertyAnimation *m_animation;

    double m_infoRatio = 0.5; // Начальная пропорция 50% / 50%
    bool m_isDragging = false;
    int m_theme = 2;          // По умолчанию 2 (системная тема)

    const double m_minValue = 0.0;
    const double m_maxValue = 19.0;
    const int m_splitterGap = 12;
};

#endif // GAUGEWIDGET_H
