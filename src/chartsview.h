
#pragma once

#include <QWidget>
#include <QSplitter>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QColor>
#include <QVector>
#include <QPointF>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QScatterSeries>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QtCharts/QAreaSeries>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QLegendMarker>
#include <QFrame>

#include "mainwindow.h"

// Индивидуальные параметры круговой диаграммы (сохраняются в settings.ini)
struct PieChartSettings {
    double pieSize = 0.54;
    double legLengthFactor = 0.16;
    int fontPixelSize = 11;
    double posX = 0.50;
    double posY = 0.50;
};

// Виджет-обёртка для графиков с поддержкой двойного клика
class InteractiveChartView : public QChartView {
    Q_OBJECT
public:
    explicit InteractiveChartView(QChart *chart, QWidget *parent = nullptr);

signals:
    void doubleClicked();

protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override;
};


// Виджет-обёртка для круговых диаграмм с многострочными выносками без наложений
class InteractivePieView : public QChartView {
    Q_OBJECT
public:
    explicit InteractivePieView(QChart *chart, QPieSeries *series, bool isDark,
                                const PieChartSettings &initialSettings, QWidget *parent = nullptr);
    void setManualEditMode(bool enabled);
    bool isManualEditMode() const { return m_manualMode; }
    void setDarkTheme(bool isDark);
    PieChartSettings currentSettings() const;

signals:
    void doubleClicked();
    void settingsCommitted(const PieChartSettings &settings);
    void statusMessageRequested(const QString &msg);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;


private:
    void applyBackgroundStyle();

    QPieSeries *m_series = nullptr;
    bool m_isDark = true;
    bool m_manualMode = false;
    double m_legLengthFactor = 0.16;
    int m_fontPixelSize = 11;
};


// Виджет-обёртка для столбчатых диаграмм с объёмными цилиндрами, постоянной шириной и многострочной легендой
class InteractiveBarView : public QWidget {
    Q_OBJECT
public:
    struct BarEntry {
        QString label;
        double value = 0.0;
        QColor color;
    };

    explicit InteractiveBarView(const QString &title,
                                const QString &bottomCaption,
                                const QVector<BarEntry> &entries,
                                bool isDark,
                                QWidget *parent = nullptr);

private:
    class CylinderChartView : public QChartView {
    public:
        CylinderChartView(QChart *chart, const QVector<BarEntry> &entries, bool isDark, QWidget *parent = nullptr);

    protected:
        void paintEvent(QPaintEvent *event) override;

    private:
        QVector<BarEntry> m_entries;
        bool m_isDark = true;
    };

    QChartView *m_chartView = nullptr;
};

// Виджет-обёртка для полноэкранного графика распределения с 3D-столбцами и верхней шкалой границ классов

// Виджет-обёртка для полноэкранного графика распределения с 3D-столбцами, 3D-лентой кривой и верхней шкалой
class FullscreenDistView : public InteractiveChartView {

public:
    FullscreenDistView(QChart *chart,
                       const QString &title,
                       const QVector<int> &hist,
                       const QVector<QPointF> &curvePts,
                       const QStringList &boundaryLabels,
                       int maxCount,
                       bool isDark,
                       QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_title;
    QVector<int> m_hist;
    QVector<QPointF> m_curvePts;
    QStringList m_boundaryLabels;
    int m_maxCount = 1;
    bool m_isDark = true;
};

// Виджет-обёртка для полноэкранной диаграммы рассеяния с 3D-осями, 3D-зонами пород и 3D-сферами образцов
class FullscreenScatterView : public InteractiveChartView {

public:
    struct BreedZone3D {
        QString name;
        QColor color;
        double xMin = 0.0;
        double xMax = 0.0;
        double yMin = 0.0;
        double yMax = 0.0;
    };

    struct ScatterPointInfo {
        QPointF pos;
        int sampleNumber = 1;
        QColor breedColor = QColor("#38BDF8");
        double ci = 0.0;
        bool hasDsa = false;
        double dsa = 0.0;
        bool hasHi = false;
        double hi = 0.0;
        bool hasProb = false;
        bool probInMm = false;
        double probVal = 0.0;
        double probPx = 0.0;
    };

    FullscreenScatterView(QChart *chart,
                          int pairType,
                          const QVector<ScatterPointInfo> &points,
                          const QVector<BreedZone3D> &breedZones,
                          const QRectF &ciRect,
                          double minX, double maxX,
                          double minY, double maxY,
                          bool isDark,
                          QWidget *parent = nullptr);

    void setAxisRanges(double minX, double maxX, double minY, double maxY);

protected:

    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    int m_pairType = 0;
    QVector<ScatterPointInfo> m_points;
    QVector<BreedZone3D> m_breedZones;
    QRectF m_ciRect;
    double m_minX = 0.0;
    double m_maxX = 10.0;
    double m_minY = 0.0;
    double m_maxY = 10.0;
    bool m_isDark = true;
    int m_hoveredIndex = -1;
};

// Основной контейнер вкладки «Графики»
class AnalysisChartsWidget : public QWidget {
    Q_OBJECT
public:
    enum class CurveStyle {
        MonotoneSpline = 0, // Монотонный кубический сплайн Фрича-Карлсона (PCHIP)
        Polyline = 1        // Ломаная линия
    };

    enum class BottomViewMode {
        Composition = 0,    // Диаграммы породного состава
        Scatter = 1         // Диаграммы рассеяния
    };

    enum class DiagramStyle {
        Pie = 0,            // Круговая диаграмма
        Bar = 1             // Столбчатая диаграмма
    };

    enum class ScatterGroup {
        WingOnly = 0,       // DsA/Ci, DsA/Hi, Hi/Ci
        WithProboscis = 1   // Ci/Dh, DsA/Dh, Hi/Dh
    };

    enum class FullscreenChart {
        None = 0,
        HistCi = 1,
        HistDsa = 2,
        HistHi = 3,
        ScatterDsaCi = 4,
        ScatterDsaHi = 5,
        ScatterHiCi = 6,
        ScatterCiDh = 7,
        ScatterDsaDh = 8,
        ScatterHiDh = 9,
        PieActual = 10,
        PieProbabilistic = 11
    };

    explicit AnalysisChartsWidget(QWidget *parent = nullptr);

    void updateData(const AnalysisResult &res,
                    const QVector<BreedStandard> &breeds,
                    const QColor &hybridColor,
                    bool isDarkTheme);
    void setTheme(bool isDarkTheme);
    bool isFullscreen() const { return m_fullscreen != FullscreenChart::None; }
    void exitFullscreen();
    void setPieSettings(const PieChartSettings &actualCfg, const PieChartSettings &probCfg);
    PieChartSettings actualPieSettings() const { return m_actualPieSettings; }
    PieChartSettings probabilisticPieSettings() const { return m_probPieSettings; }

    void setDiagramStyle(DiagramStyle style);
    DiagramStyle diagramStyle() const { return m_diagramStyle; }

    void setCurveStyle(CurveStyle style);
    CurveStyle curveStyle() const { return m_curveStyle; }

    void setBottomViewMode(BottomViewMode mode);
    BottomViewMode bottomViewMode() const { return m_bottomMode; }

    void setProboscisSplitView(bool enabled);
    bool isProboscisSplitView() const { return m_proboscisSplitView; }

    bool canToggleDiagramStyle() const;
    bool canToggleCurveStyle() const;
    bool canShowScatterBottom() const;
    bool canToggleProboscisSplit() const;


signals:
    void bottomHintChanged(const QString &leftText, const QString &rightText, const QString &secondLineCenterText = QString());
    void pieSettingsChanged(const PieChartSettings &actualCfg, const PieChartSettings &probCfg);
    void controlsStateChanged();

private:
    void rebuildAll();
    void clearLayout(QLayout *lay);
    void updateToolbarControls();
    void applyChartThemeStyle(QChart *chart) const;


    // Построение графиков
    QWidget *createDistributionPreview(int metricType); // 0=Ci, 1=DsA, 2=Hi
    QWidget *createDistributionFullscreen(int metricType);
    QWidget *createCompositionPie(bool probabilistic);
    QWidget *createCompositionBar(bool probabilistic);
    QWidget *createScatterChart(int pairType, bool fullscreen); // 0=DsA/Ci, 1=DsA/Hi, 2=Hi/Ci, 3=Ci/Dh, 4=DsA/Dh, 5=Hi/Dh

    // Монотонный кубический сплайн Эрмита (алгоритм Фрича-Карлсона)
    static QVector<QPointF> buildMonotoneSpline(const QVector<QPointF> &knots, int subdivisions = 16);

    AnalysisResult m_res;
    QVector<BreedStandard> m_breeds;
    QColor m_hybridColor = QColor("#0000ff");
    bool m_isDark = true;
    PieChartSettings m_actualPieSettings;
    PieChartSettings m_probPieSettings;


    CurveStyle m_curveStyle = CurveStyle::MonotoneSpline;
    BottomViewMode m_bottomMode = BottomViewMode::Composition;
    DiagramStyle m_diagramStyle = DiagramStyle::Pie;
    ScatterGroup m_scatterGroup = ScatterGroup::WingOnly;
    bool m_proboscisSplitView = false;
    FullscreenChart m_fullscreen = FullscreenChart::None;

    QPushButton *m_exitFullscreenBtn = nullptr;


    // Сплиттеры и ячейки компоновки
    QSplitter *m_mainSplitter = nullptr;
    QSplitter *m_topSplitter = nullptr;
    QSplitter *m_bottomSplitter = nullptr;

    QHBoxLayout *m_topCell1 = nullptr;
    QHBoxLayout *m_topCell2 = nullptr;
    QHBoxLayout *m_topCell3 = nullptr;

    QHBoxLayout *m_botCell1 = nullptr;
    QHBoxLayout *m_botCell2 = nullptr;
    QHBoxLayout *m_botCell3 = nullptr;
};
