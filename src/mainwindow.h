#pragma once

#include <QMainWindow>
#include <QListWidget>
#include <QComboBox>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsSceneHoverEvent>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QAction>
#include <QActionGroup>
#include <QToolBar>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDropEvent>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QVector>
#include <QList>
#include <QGraphicsPolygonItem>
#include <QColor>
#include <QColorDialog>
#include <QLabel>
#include <QTabWidget>
#include <QTableWidget>
#include <QSplitter>
#include "gaugewidget.h"
#include <QMap>
#include <QCheckBox>
#include <QToolButton>
#include <QTimer>
#include <QStandardItemModel>
#include<QProgressDialog>

class MarkerItem : public QGraphicsEllipseItem {
public:
    enum MarkerShape {
        Ring = 0,   // Окружность (полупрозрачная заливка + контур)
        Filled = 1  // Круг (сплошная заливка)
    };

    MarkerItem(int number, double radius, int fontSize, const QPointF &textOffset, QGraphicsItem *parent = nullptr);
    void setTextOffset(const QPointF &offset);
    void setRadius(double radius);
    void setFontSize(int fontSize);
    void setNumber(int number);
    void setSelectedHighlight(bool selected);
    bool isSelectedHighlight() const { return m_isSelected; }
    void setAppearance(MarkerShape shape, double penWidth,
                       const QColor &normalColor, const QColor &selectedColor,
                       const QColor &normalTextColor, const QColor &selectedTextColor);

    QRectF boundingRect() const override;
    QPainterPath shape() const override;

protected:
    void hoverEnterEvent(QGraphicsSceneHoverEvent *event) override;
    void hoverLeaveEvent(QGraphicsSceneHoverEvent *event) override;

private:
    void updateVisualState(bool hovered);
    QGraphicsSimpleTextItem *m_textItem;
    bool m_isSelected = false;
    bool m_isHovered = false;
    MarkerShape m_shape = Ring;
    double m_penWidth = 2.0;
    QColor m_normalColor = Qt::red;
    QColor m_selectedColor = QColor("#0078D7");
    QColor m_normalTextColor = Qt::red;
    QColor m_selectedTextColor = QColor("#0078D7");
};

struct BreedStandard {
    QString name;
    QString latinName;
    double ciMin = 0.0;
    double ciMax = 0.0;
    double dsaMin = 0.0;
    double dsaMax = 0.0;
    double hiMin = 0.0;
    double hiMax = 0.0;
    double probMin = 0.0;
    double probMax = 0.0;
    QColor color = QColor("#888888");
};

class SampleBadgeItem : public QGraphicsPolygonItem
{
public:
    enum ShapeType {
        Hexagon = 0,
        Circle = 1
    };

    SampleBadgeItem(int number, ShapeType shape, double radius, int fontSize,
                    const QColor &fillColor, const QColor &borderColor, const QColor &textColor,
                    QGraphicsItem *parent = nullptr);

    void setNumber(int number);
    int number() const { return m_number; }
    void updateStyle(ShapeType shape, double radius, int fontSize,
                     const QColor &fillColor, const QColor &borderColor, const QColor &textColor);

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = nullptr) override;

private:
    void rebuildGeometry();

    int m_number = 1;
    ShapeType m_shape = Hexagon;
    double m_radius = 16.0;
    int m_fontSize = 12;
    QColor m_fillColor = QColor("#FFD54F");
    QColor m_borderColor = QColor("#333333");
    QColor m_textColor = QColor("#111111");
    QGraphicsSimpleTextItem *m_textItem = nullptr;
};
struct SampleImageAdjustments {
    bool hasCustom = false;
    double angleDeg = 0.0;
    bool flipH = false;
    bool flipV = false;
    int brightness = 0;   // -100 .. +100
    int contrast = 0;     // -100 .. +100
    int saturation = 0;   // -100 .. +100

    bool isDefault() const {
        return qAbs(angleDeg) < 1e-4 && !flipH && !flipV &&
               brightness == 0 && contrast == 0 && saturation == 0;
    }
    bool operator==(const SampleImageAdjustments &o) const {
        return qAbs(angleDeg - o.angleDeg) < 1e-4 &&
               flipH == o.flipH && flipV == o.flipV &&
               brightness == o.brightness && contrast == o.contrast && saturation == o.saturation;
    }
};

struct NormPoint {
    double u = 0.0;
    double v = 0.0;
    bool valid = false;
};

struct SampleGroup {
    QVector<MarkerItem *> wingMarkers; // Слоты крыла (размер 3, 7 или 8; nullptr = удалённая метка)
    QVector<MarkerItem *> probMarkers; // Слоты хоботка (размер 0 или 2; nullptr = удалённая метка)
    QVector<NormPoint> normPts8;       // Нормализованные координаты узлов крыла относительно базиса P1–P2

    QPointF lastWingBadgePos;          // Сохранённая позиция номера крыла при удалении его точек
    bool hasLastWingPos = false;
    QPolygonF wingContour;             // Контур области крыла в координатах сцены
    QPolygonF probContour;             // Контур области хоботка в координатах сцены
    QVector<QPointF> predictedWingPts; // Кэш рассчитанных по жилкам координат крыла
    QVector<QPointF> predictedProbPts; // Кэш рассчитанных координат концов хоботка (P9, P10)
    bool predictionTried = false;      // true, если авторасчёт узлов уже выполнялся для текущих P1–P2
    SampleImageAdjustments imgAdj;     // Индивидуальные настройки изображения для образца
    double autoConfidence = 1.0;       // Достоверность авторазметки крыла (0.0 .. 1.0; 1.0 = ручная / проверено)
    bool needsManualReview = false;    // true, если достоверность ниже 90% и образец ещё не проверен пользователем
    QString lowConfidenceHint;         // Пояснение, какие метки требуют проверки

    int activeWingCount() const {
        int c = 0;
        for (MarkerItem *m : wingMarkers) if (m) ++c;
        return c;
    }
    int activeProbCount() const {
        int c = 0;
        for (MarkerItem *m : probMarkers) if (m) ++c;
        return c;
    }
    bool isEmpty() const {
        return activeWingCount() == 0 && activeProbCount() == 0;
    }
};

struct ColumnStats {
    double mean = 0.0;
    double stdDev = 0.0;
    double cv = 0.0;
    double ciMin = 0.0;
    double ciMax = 0.0;
};

struct AnalysisResult {
    bool valid = false;
    QString errorMessage;

    int schemeIdx = 4;
    int fullGroups = 0;
    int wingPointsCount = 8;
    bool canCalcDsa = false;
    bool canCalcHi = false;
    bool hasProboscis = false;
    bool probInMm = false;

    // Поштучные данные по каждому образцу (для таблиц и диаграмм рассеяния)
    QVector<int> sampleNumbers;
    QVector<double> ciVals;
    QVector<double> dsaVals;
    QVector<double> hiVals;
    QVector<double> probVals;
    QVector<double> probPxVals;
    QVector<int> sampleBreedIndices; // -1 = Помесь, >= 0 = индекс породы в m_breedStandards
    QVector<QString> sampleBreedLabels;

    // Статистика по столбцам (для таблиц и кривых нормального распределения)
    ColumnStats statCi;
    ColumnStats statDsa;
    ColumnStats statHi;
    ColumnStats statProb;

    // Итоги по методике А. Карташева
    QVector<double> kartashevPct;
    QVector<int> breedCounts;
    int hybridCount = 0;
    double hybridPct = 0.0;
    int prevailingBreedIdx = -1;
    double prevailingPct = 0.0;

    // Баллы и текстовые статусы
    int scoreHybrid = 0;
    int scorePrevailing = 0;
    int scoreCiIntegrity = 0;
    int statusCiIntegrity = 4;
    QString textCiIntegrity;

    int scoreHiIntegrity = 0;
    int statusHiIntegrity = 4;
    QString textHiIntegrity;

    int scoreHybCi = 0;
    int statusHybCi = 4;
    QString textHybCi;

    int scoreHybDsa = 0;
    int statusHybDsa = 4;
    QString textHybDsa;

    int scoreHybHi = 0;
    int statusHybHi = 4;
    QString textHybHi;

    int totalScore = 0;

    // Распределение по 40 биометрическим классам (для гистограмм)
    QVector<int> histCi;
    QVector<int> histDsA;
    QVector<int> histHi;
};

struct MergedPageData {
    QString sourcePath;         // Исходный путь (.amp / .aek / .tps / изображение)
    QString imagePath;          // Путь к графическому файлу (пусто для .tps)
    bool hasImage = false;      // true, если графический файл существует и может быть показан
    int schemeIndex = 4;        // Индекс схемы меток листа
    double dpiX = 0.0;
    double dpiY = 0.0;
    QVector<QPointF> points;    // Координаты меток листа (в системе сцены / TPS)
    int startSampleIndex = 0;   // Глобальный индекс первого образца на этом листе (0-based)
    int sampleCount = 0;        // Количество образцов (полных и неполных) на этом листе
    double scale = 1.0;
    bool fitToWindow = true;
    int hScroll = 0;
    int vScroll = 0;
    SampleImageAdjustments imgAdj;
};

struct SeparateViewState {
    double scale = 1.0;
    bool fitToWindow = true;
    int hScroll = 0;
    int vScroll = 0;
    bool valid = false;
};

struct UndoSampleState {
    QVector<QPointF> wingPts;
    QVector<bool> hasWingPt;
    QVector<QPointF> probPts;
    QVector<bool> hasProbPt;
    QPointF lastWingBadgePos;
    bool hasLastWingPos = false;
    SampleImageAdjustments imgAdj;
    double autoConfidence = 1.0;
    bool needsManualReview = false;
    QString lowConfidenceHint;
};


struct UndoSnapshot {
    int schemeIndex = 4;
    QVector<UndoSampleState> samples;
};

struct PdfReportOptions {
    QString noteText;
    QString operatorName;
    bool includeSummary = true;
    bool includeCharts = true;
    bool includeBreeds = false;
    bool includeSamples = true;
    bool openAfterSave = true;
};

class QPagedPaintDevice;
class AnalysisChartsWidget;


class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    enum class WorkMode {
        Mark,        // Стандартный ручной режим ("Поставить")
        Pan,         // Перемещение холста ("Переместить")
        AutoTwoPts,  // Расстановка по 2 опорным точкам (P1, P2)
        CalibrateDpi // Калибровка DPI по эталонному отрезку (2 точки + длина в мм)
    };

    enum class AppTheme {
        System = 0,
        Light = 1,
        Dark = 2
    };

    enum class BatchMode {
        Single = 0,   // Обработка отдельного файла
        Merge = 1,    // Склейка файлов
        Separate = 2  // Раздельная обработка файлов
    };

    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void openFilesDialog();
    void saveFile();
    void saveFileAs();
    void showAboutDialog();
    void showHelpDialog();
    void checkForUpdates(bool silent = false);

    void updateTemplateDialog();
    void zoomIn();
    void zoomOut();
    void resetZoom();
    void onZoomComboChanged(int index);
    void clearMarkers();
    void calculateMorphometrics();
    void setWorkMode(WorkMode mode);
    void applyTheme(AppTheme theme);
    void updateGroupList();
    void onSchemeChanged(int newSchemeIdx);
    void openSettingsDialog();
    void promptMissingDpiDialog();
    void updateSampleBadges();
    void undo();
    void redo();
    void exportReportToPdf();

private:
    bool renderPdfReport(QPagedPaintDevice *device, const PdfReportOptions &opts) const;
    QString buildReportSourceDescription() const;

    void setupActions();
    void setupMenuBar();
    void setupToolBar();
    void setupTabs();
    void loadSettings();
    void saveSettings();
    void loadImageFromPath(const QString &imagePath);
    void loadAmpFromPath(const QString &ampPath);
    void loadAekFromPath(const QString &aekPath);
    void loadTpsFromPath(const QString &tpsPath);
    void closeImage();
    bool writeAmpToPath(const QString &savePath);
    QAction *m_checkUpdatesAct = nullptr;
    QAction *m_aboutAct = nullptr;
    QAction *m_helpAct = nullptr;
    QDialog *m_helpDialog = nullptr;
    static constexpr const char *kAppVersion = "1.0.1";// версия программы
    static constexpr const char *kGithubRepo = "beekeping/AMP";
    void cleanupOldExecutable();
    void downloadAndInstallUpdate(const QString &downloadUrl, const QString &newVersion);


    enum class BreedsEditMode {
        None = 0,
        InsertNew = 1,
        EditRow = 2
    };

    QVector<BreedStandard> m_breedStandards;
    BreedsEditMode m_breedsEditMode = BreedsEditMode::None;
    int m_breedsActiveRow = -1;
    QString m_breedsCellBackupText;
    QVector<BreedStandard> m_breedsBackupList;
    bool m_breedsIgnoreCellChange = false;
    bool m_breedsValidationAlertActive = false;
    QLabel *m_breedsHintLabel = nullptr;

    void initDefaultBreeds();
    void loadBreedsFromSettings();
    void saveBreedsToSettings();
    void rebuildBreedsTable();
    void onBreedsTableContextMenu(const QPoint &pos);
    void resetBreedsHintText();
    void highlightBreedsRow(int row, const QColor &bg, const QColor &fg);
    void clearBreedsRowHighlight(int row);
    void cancelBreedsOperation();
    bool validateBreedCell(int row, int col, const QString &rawText, double &outVal, QString &outError) const;
    void finishInsertNewBreed(int row);
    void onBreedsCellChanged(int row, int col);



    AnalysisResult runMorphometricAnalysis(const QVector<QPointF> &points, int schemeIdx,
                                           const QVector<int> &sampleNumbers = QVector<int>()) const;
    void populateResultsTables(const AnalysisResult &res);
    void runBackgroundAnalysis();
    void calculateAndShowIndices(const QVector<QPointF> &points, int schemeIdx, const QString &sourceTitle,
                                 const QVector<int> &sampleNumbers = QVector<int>());

    AnalysisResult m_lastAnalysis;
    AnalysisChartsWidget *m_chartsWidget = nullptr;
    QString m_chartsHintLeft;
    QString m_chartsHintRight;
    QString m_chartsHintSecondCenter;


    QToolBar *m_chartsToolBar = nullptr;
    QToolButton *m_chartDiagramStyleBtn = nullptr;
    QToolButton *m_chartCurveStyleBtn = nullptr;
    QToolButton *m_chartBottomModeBtn = nullptr;
    QToolButton *m_chartProboscisSplitBtn = nullptr;
    void setupChartsMenuButtons();
    void updateChartsMenuButtons();

    // === Блок настройки изображения (модульный, для быстрого отключения) ===

    QAction *m_imageAdjustAct = nullptr;
    QAction *m_useSampleImageAdjAct = nullptr;
    QDialog *m_imageAdjustDialog = nullptr;
    QImage m_originalImage;


    SampleImageAdjustments m_currentImgAdj;
    SampleImageAdjustments m_lastRenderedColorAdj;
    SampleImageAdjustments m_pendingImgAdj;
    QTimer *m_imgAdjDebounceTimer = nullptr;
    QImage m_previewSmallImage;
    int m_activeSampleForImgAdj = -1;
    bool m_updatingImgAdjUi = false;
    bool m_isDraggingImgAdjSlider = false;


    void openImageAdjustDialog();
    void applyImageAdjustments(const SampleImageAdjustments &adj, bool recordToActiveSample = true);
    void resetImageAdjustments(bool resetSceneTransform = true);
    void syncImageAdjustDialogControls();
    void onSampleSelectedForImageAdj(int localSampleIdx);
    QTransform buildImageAdjustTransform() const;
    QPointF mapSceneToImage(const QPointF &scenePos) const;
    QPointF mapImageToScene(const QPointF &imgPos) const;



    // ---- Метрика скана: единственный источник масштаба ----
    double mmToPx(double mm, double fallbackLen12Px = 0.0) const;

    // ---- Субпиксельное уточнение точек ----
    struct RefinedPoint {
        QPointF imgPos;        // уточнённая позиция в координатах сырого изображения
        bool refined = false;  // найден ли реальный признак
        double contrast = 0.0; // мера контраста (уровни сигнала, от DPI не зависит)
    };
    RefinedPoint refineDarkStructure(const QPointF &imgPos, double radiusMm, double refLen12Px = 0.0) const;
    RefinedPoint refineProboscisTipImg(const QPointF &imgTip, const QPointF &outwardDir,
                                       double searchMm, double refLen12Px = 0.0) const;

    // ---- Нормализованное хранение разметки ----
    static NormPoint normalizeAgainstBase(const QPointF &p, const QPointF &p1, const QPointF &p2);
    static QPointF denormalizeAgainstBase(const NormPoint &np, const QPointF &p1, const QPointF &p2);

    bool detectSingleProboscisForWing(const QVector<QPointF> &wingPts8Scene,
                                      QPointF &outStartScene,
                                      QPointF &outEndScene,
                                      int &outPixels);

    void updateZoomActions();
    void syncZoomComboText();
    void setDropHighlight(bool active);
    void addMarkerAt(const QPointF &scenePos);
    void removeMarker(MarkerItem *marker);
    void clearMarkerSelection();
    void removeSelectedMarkers();
    void zoomAt(double factor, const QPointF &viewPos);
    void applyTransform();
    void applyMarkerSettings();
    void applyEffectiveDpi();
    void autoPlaceFromTwoAnchors(const QPointF &p1, const QPointF &p2);
    void autoPlaceFromTwoAnchorsRefined(const QPointF &sceneP1, const QPointF &sceneP2);

    QVector<QPointF> predictWingFromTwoAnchors(const QPointF &rawP1, const QPointF &rawP2);



    void updateSampleContours();

    bool isSampleIncomplete(int sampleIdx) const;
    bool isPointInsideCompletedPart(const QPointF &scenePos, int *outSampleIdx = nullptr) const;
    void updateHoverContext(const QPointF &scenePos);
    QPolygonF predictWingZonePolygon(int sampleIdx,
                                     double padLeft, double padRight,
                                     double padTop, double padBottom) const;
    bool isPointForbiddenOutsideMarkerZone(const QPointF &scenePos) const;
    bool isPointNearMissingLandmark(const QPointF &scenePos) const;
    void computePendingPredictions();


    void rebuildMarkerNumbers();
    void sortSamplesSpatially();
    void setTopConsoleText(const QString &text);
    void setTopConsoleSections(const QString &left, const QString &center, const QString &right);
    void updateTopConsoleIdleStatus();
    void updateTopConsoleForSample(int sampleIdx = -1);
    void showLoadedFileSummaryInTopConsole();
    void updateBottomConsoleContext();

    void updateGroupListHighlights();
    void setBottomConsoleText(const QString &text);
    void setBottomConsoleSections(const QString &left, const QString &center, const QString &right);
    void updateBottomConsoleFileStatus(const QString &openedFilePath, const QString &linkedImagePath, bool imageLoaded);
    void estimateDpiFromFirstWing(bool snapToScannerGrid);
    QCursor buildZoneTargetCursor(bool inverted) const;
    void applyCursorStyle(int cursorIdx);
    void populateReadOnlyGroupList(int count);
    void centerOnClamped(const QPointF &scenePos);
    void focusOnSample(int localIdx);
    void applyLoadedFileView(bool hasCustomScale, double customScale, int hScroll = 0, int vScroll = 0, int pageStartSampleIdx = 0);


    void ensureSampleSlots(SampleGroup &grp) const;
    int findBestMissingSlot(int sampleIdx, const QPointF &scenePos, bool &outIsWing) const; 
    QString validateSampleMarkers(int sampleIdx, int resIdx) const;
    bool confirmSaveIfDirty();//проверка изменений перед закрытием

    bool m_keepZoomPointAtEdges = true; // true = удерживать точку под курсором при уменьшении (с полями), false = без пустых полей
    bool m_highlightMarkerZone = true; // true = менять курсор на прицел со стрелками над узлом неполного крыла (>= 2 меток)
    int m_loadViewBehavior = 0;        // 0 = весь лист, 1 = первый образец, 2 = последний образец
    bool m_isFileLoadSummaryActive = false;
    bool m_hasFirstAnchor = false;



    bool m_autoModeSuppressed = false;
    bool m_cursorOverCompleteSample = false;

    bool m_cursorForbiddenZone = false;

    int m_hoveredIncompleteSample = -1;

    bool m_cursorInMarkerZone = false;

    int m_hoveredBreedRow = -1;
    void updateBreedsHoverHighlight(int hoverRow, int hoverCol);
    QPointF m_firstAnchorPos;
    QGraphicsEllipseItem *m_anchorPreviewItem = nullptr;
    int m_prevSchemeIdx = 4;
    QColor m_samplePlotColor = QColor("#0000ff");
    QTabWidget *m_tabWidget = nullptr;
    QTableWidget *m_breedsTable = nullptr;
    QTableWidget *m_resultsTable = nullptr;
    QTableWidget *m_kartashevTable = nullptr;
    GaugeWidget *m_kartashevGauge = nullptr;

    QSplitter *m_resultsSplitter = nullptr;
    QWidget *m_leftResWidget = nullptr;
    QWidget *m_rightResWidget = nullptr;
    QLabel *m_resultsTitleLabel = nullptr;
    QPushButton *m_exportPdfBtn = nullptr;

    QByteArray m_savedSplitterState;
    int m_fullscreenResultsTable = 0; // 0 = предпросмотр (обе таблицы), 1 = левая на весь экран, 2 = правая на весь экран
    QTableWidget *m_resizingTable = nullptr;
    int m_resizingCol = -1;
    int m_resizingRow = -1;
    QPoint m_resizeStartPos;
    int m_resizeStartColW = 0;
    int m_resizeStartRowH = 0;

    void toggleResultsTableFullscreen(int tableIndex);
    void fitResultsTablesToSplitter();
    void updateResultsBottomConsole();

    QListWidget *m_groupList = nullptr;
    QComboBox *m_schemeCombo = nullptr;
    QComboBox *m_zoomCombo = nullptr;

    QComboBox *m_traceModeCombo = nullptr;
    QComboBox *m_autoConfidenceCombo = nullptr;
    QAction *m_autoConfidenceAct = nullptr;
    QAction *m_startAutoTraceAct = nullptr;


    QGraphicsView *m_view = nullptr;
    QGraphicsScene *m_scene = nullptr;
    QGraphicsPixmapItem *m_pixmapItem = nullptr;
    QGraphicsPixmapItem *m_placeholderPixmapItem = nullptr;
    void showPlaceholderImage();
    void fitPlaceholderImage();
    QVector<QPointF> m_tpsPoints;
    int m_tpsSchemeIdx = 4;


    QMenu *m_zoomMenu = nullptr;
    QMenu *m_radiusMenu = nullptr;
    QMenu *m_fontMenu = nullptr;
    QMenu *m_cursorMenu = nullptr;
    QVector<QCheckBox *> m_cursorCheckBoxes;

    QImage m_cachedGrayImage;
    double m_sheetBgGray = 245.0;
    QToolBar *m_toolBar = nullptr;
    QLabel *m_topConsoleLabel = nullptr;
    QLabel *m_bottomConsoleLabel = nullptr;

    QAction *m_openAct = nullptr;
    QAction *m_saveAct = nullptr;
    QAction *m_saveAsAct = nullptr;
    QAction *m_exportPdfAct = nullptr;
    QAction *m_undoAct = nullptr;

    QAction *m_redoAct = nullptr;
    QAction *m_exitAct = nullptr;


    QAction *m_clearMarkersAct = nullptr;
    QAction *m_calcIndicesAct = nullptr;
    QAction *m_showTemplateAct = nullptr;
    QAction *m_showBreedsAct = nullptr;

    QAction *m_modeMarkAct = nullptr;
    QAction *m_modePanAct = nullptr;
    QAction *m_modeAutoAct = nullptr;
    QAction *m_autoScanSheetAct = nullptr;

    QAction *m_zoomInAct = nullptr;
    QAction *m_zoomOutAct = nullptr;
    QAction *m_resetZoomAct = nullptr;
    QAction *m_radiusIncAct = nullptr;
    QAction *m_radiusDecAct = nullptr;
    QAction *m_fontIncAct = nullptr;
    QAction *m_fontDecAct = nullptr;
    QAction *m_toggleGroupListAct = nullptr;
    QAction *m_toggleToolBarAct = nullptr;
    QAction *m_disableAutoHoverAct = nullptr;
    QAction *m_themeLightAct = nullptr;
    QAction *m_themeDarkAct = nullptr;
    QAction *m_themeSystemAct = nullptr;

    QString m_currentOpenedFilePath;
    QString m_currentImagePath;
    QString m_currentAmpPath;
    QList<MarkerItem*> m_markers;
    bool m_fitToWindow = true;
    WorkMode m_workMode = WorkMode::Mark;
    int m_cursorStyle = 0;
    AppTheme m_currentTheme = AppTheme::Dark;
    QString m_lastOpenDir;
    QString m_lastSaveDir;
    double m_scale = 1.0;
    double m_imageDpiX = 0.0;
    double m_imageDpiY = 0.0;
    double m_pxPerMmX = 0.0;
    double m_pxPerMmY = 0.0;
    bool m_isPanning = false;
    bool m_isSelectingRect = false;
    QPointF m_selectStartScenePos;
    QGraphicsRectItem *m_selectionRectItem = nullptr;
    QList<MarkerItem *> m_selectedMarkers;
    QPointF m_lastPanPos;
    MarkerItem *m_draggedMarker = nullptr;
    QPointF m_draggedMarkerStartPos;
    QPointF m_draggedMarkerGrabOffset;


    QVector<SampleBadgeItem *> m_wingBadges;
    QVector<SampleBadgeItem *> m_probBadges;
    QVector <SampleGroup>m_samples;
    // Параметры вида и положения меток
    int m_markerRadius = 2;
    int m_markerFontSize = 11;
    int m_markerOffsetX = 8;
    int m_markerOffsetY = 7;
    int m_markerShape = 1; // 0 = Окружность, 1 = Круг
    double m_markerPenWidth = 1.5;
    QColor m_markerNormalColor = QColor("#192191");
    QColor m_markerSelectedColor = QColor("#20f919");
    QColor m_markerNormalTextColor = QColor("#192191");
    QColor m_markerSelectedTextColor = QColor("#192191");
    // Раздельные настройки нумерации крыльев
    int m_wingBadgeShape = 0;
    int m_wingBadgeRadius = 16;
    int m_wingBadgeFontSize = 16;
    int m_wingBadgeOpacity = 100; // 10..100 %
    QColor m_wingBadgeFillColor = QColor("#ff7800");
    QColor m_wingBadgeBorderColor = QColor("#222222");
    QColor m_wingBadgeTextColor = QColor("#111111");
    int m_wingBadgeOffsetX = 0;
    int m_wingBadgeOffsetY = 0;

    // Раздельные настройки нумерации хоботков
    int m_probBadgeShape = 0;
    int m_probBadgeRadius = 16;
    int m_probBadgeFontSize = 12;
    int m_probBadgeOpacity = 100; // 10..100 %
    QColor m_probBadgeFillColor = QColor("#FFD54F");
    QColor m_probBadgeBorderColor = QColor("#222222");
    QColor m_probBadgeTextColor = QColor("#111111");
    int m_probPosPercent = 75;
    int m_probBadgeOffsetX = 0;
    int m_probBadgeOffsetY = 0;
    // Разрешение сканера (DPI)
    bool m_autoDetectDpi = true;
    double m_manualDpiX = 600.0;
    double m_manualDpiY = 600.0;
    double m_fileDetectedDpiX = 0.0;
    double m_fileDetectedDpiY = 0.0;
    QAction *m_badgeSettingsAct = nullptr;
    QAction *m_calibrateDpiAct = nullptr;
    int m_pendingDpiEstimateMode = 0;
    bool m_suppressDpiPrompt = false;
    bool m_suppressNoProboscisWarning = false;
    int expectedWingCount() const;
    bool currentSchemeHasProboscis() const;

    // Распределение выборки по 40 биометрическим классам (методика А. Карташева)

    QVector<int> m_savedLeftColWidths;
    QVector<int> m_savedRightColWidths;

    // Сохранённые настройки геометрии вкладки «Результаты»
    QByteArray m_persistedSplitterState;
    QMap<int, QVector<int>> m_persistedLeftColWidths; // ключ = кол-во столбцов (3, 4, 5 или 6)
    int m_persistedLeftHeaderH = 42;
    QVector<int> m_persistedLeftFooterH = { 38, 46, 38, 28, 38, 38 }; // 6 нижних строк

    QVector<int> m_persistedRightColWidths = { 359, 129, 62 };
    QVector<int> m_persistedRightRowHeights = { 38, 36, 47, 42, 38, 38, 38, 30, 30, 30, 32 };


    void captureResultsLayoutState();

    BatchMode m_batchMode = BatchMode::Single;
    bool m_isSavedMergedFile = false;        // true, если открыт готовый склеенный .amp файл
    QVector<MergedPageData> m_mergedPages;   // Листы в режиме «Склейка файлов»
    int m_currentMergedPageIdx = -1;         // Индекс активного отображаемого листа в m_mergedPages
    QStringList m_separateFiles;             // Список файлов в режиме «Обработать раздельно»
    int m_currentSeparateIdx = -1;           // Индекс текущего файла в m_separateFiles
    bool m_currentFileDirty = false;         // Были ли изменения на текущем файле

    QVector<SeparateViewState> m_separateViewStates;
    QVector<MergedPageData> m_separateInnerPages;
    int m_currentSeparateInnerIdx = -1;

    QToolButton *m_navLeftBtn  = nullptr;
    QToolButton *m_navRightBtn = nullptr;
    QToolButton *m_navUpBtn    = nullptr;
    QToolButton *m_navDownBtn  = nullptr;
    void hideAnalysisTabs();//скрытие вкладок
    void setupCanvasNavButtons();
    void updateCanvasNavButtons();
    bool canNavigateMerged(int delta) const;
    bool canNavigateSeparate(int delta) const;
    bool canNavigateSeparateInner(int delta) const;
    void loadSeparateInnerPage(int pageIdx);
    void navigateSeparateInnerPage(int delta);
    void syncCurrentInnerPageToSeparateData();
    bool m_cursorOverMarker = false;

    void handleSelectedFiles(const QStringList &filePaths);
    void startMergeMode(const QStringList &filePaths);
    void startSeparateMode(const QStringList &filePaths);
    void startBatchAutoMode(const QStringList &filePaths);
    void syncCurrentPageToMergedData();
    void loadMergedPage(int pageIdx, int focusGlobalSampleIdx = -1);
    void navigateMergedPage(int delta);
    void loadSeparateFile(int idx);
    void navigateSeparateFile(int delta);
    void recalculateMergedRanges();
    int totalMergedSamplesCount() const;
    int findMergedPageForGlobalSample(int globalSampleIdx) const;
    bool parseFileForMerge(const QString &filePath, MergedPageData &outPage) const;
    bool m_cursorInverted = false;
    bool m_cursorOutsideImage = false;

    struct ConsoleSegment {
        QString html;
        Qt::Alignment align = Qt::AlignLeft;
    };
    void renderBottomConsoleFlow(const QVector<ConsoleSegment> &segments);

    // Автосохранение и восстановление сеанса
    QTimer *m_autosaveTimer = nullptr;
    int m_autosaveIntervalSec = 10;
    bool m_autosaveDisabled = false;

    QString autosaveFilePath() const;
    QString sessionLockFilePath() const;
    void performAutosave();
    void updateAutosaveTimer();
    void setFileDirty(bool dirty);
    void checkAndRestoreCrashSession();
    void clearSessionLock();

    // История отмены и повтора действий (Ctrl+Z / Ctrl+Y)
    static constexpr int kMaxUndoSteps = 100;
    QVector<UndoSnapshot> m_undoStack;
    QVector<UndoSnapshot> m_redoStack;
    bool m_isRestoringUndo = false;

    UndoSnapshot captureUndoSnapshot() const;
    void pushUndoSnapshot(const UndoSnapshot &snap);
    void restoreUndoSnapshot(const UndoSnapshot &snap);
    void clearUndoHistory();
    void updateUndoRedoActions();



    double evaluateWingPlacementConfidence(const QImage &srcRgb,
                                           const QVector<QPointF> &ptsOrig,
                                           QVector<int> &outWeakSlots) const;



    void debugTestRadialAnchorsF6();

    struct NormalizedWingCrop {
        QImage alignedRgb;          // Выровненный по освещению и повёрнутый горизонтально кроп
        QImage veinBinary;          // Чистая чёрно-белая карта жилок (0 = фон/плёнка, 255 = жилка)
        QTransform toOriginal;      // Обратная матрица: из координат alignedRgb -> в координаты исходного скана
        double sharpness = 0.0;     // Метрика резкости (дисперсия лапласиана)
        bool valid = false;
    };


    QVector<QRect> detectWingCropsFromSheet(const QImage &srcRgb) const;
    NormalizedWingCrop normalizeAndAlignWingCrop(const QImage &srcRgb, const QRect &wingRect) const;

    bool findRadialCellBoxInWing(const NormalizedWingCrop &normCrop,
                                 QPolygonF &outRadialBoxOrig,
                                 QPointF &outP1Orig,
                                 QPointF &outP2Orig) const;



};

