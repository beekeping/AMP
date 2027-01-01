#include "mainwindow.h"
#include <QApplication>
#include <QStyleFactory>
#include <QStyleHints>
#include <QPalette>
#include <QMenuBar>
#include <QMenu>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QDialog>
#include <QHeaderView>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QPushButton>
#include <QClipboard>
#include <QMimeData>
#include <QUrl>
#include <QFileInfo>
#include <QImageReader>
#include <QStatusBar>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QScrollBar>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <QSettings>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QDir>
#include <QtMath>
#include <QRadioButton>
#include <QInputDialog>
#include <QLineEdit>
#include <QSplitter>
#include <QPixmap>
#include <QCursor>
#include <cmath>
#include <algorithm>
#include <QGroupBox>
#include <QCheckBox>
#include <QGridLayout>
#include <QTimer>
#include <QWidgetAction>
#include <QPainterPath>
#include <QEnterEvent>
#include "chartsview.h"
#include <QTextBrowser>
#include <QSlider>
#include <QDateTime>
#include <QScreen>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QVersionNumber>
#include <QProcess>
#include <QPdfWriter>
#include <QPageSize>
#include <QPageLayout>
#include <QPrinter>
#include <QPrintPreviewDialog>
#include <QDesktopServices>
#include <array>
#include <QPointer>
#include <QTranslator>




// --- Реализация плашки номера крыла / хоботка SampleBadgeItem ---

SampleBadgeItem::SampleBadgeItem(int number, ShapeType shape, double radius, int fontSize,
                                 const QColor &fillColor, const QColor &borderColor, const QColor &textColor,
                                 QGraphicsItem *parent)
    : QGraphicsPolygonItem(parent),
      m_number(number),
      m_shape(shape),
      m_radius(radius),
      m_fontSize(fontSize),
      m_fillColor(fillColor),
      m_borderColor(borderColor),
      m_textColor(textColor)
{
    setFlag(QGraphicsItem::ItemIgnoresTransformations, true);
    setZValue(900);

    m_textItem = new QGraphicsSimpleTextItem(QString::number(m_number), this);
    rebuildGeometry();
}

void SampleBadgeItem::setNumber(int number)
{
    m_number = number;
    if (m_textItem) {
        m_textItem->setText(QString::number(m_number));
        QRectF tr = m_textItem->boundingRect();
        m_textItem->setPos(-tr.width() / 2.0, -tr.height() / 2.0);
    }
    update();
}

void SampleBadgeItem::updateStyle(ShapeType shape, double radius, int fontSize,
                                  const QColor &fillColor, const QColor &borderColor, const QColor &textColor)
{
    prepareGeometryChange();
    m_shape = shape;
    m_radius = radius;
    m_fontSize = fontSize;
    m_fillColor = fillColor;
    m_borderColor = borderColor;
    m_textColor = textColor;
    rebuildGeometry();
    update();
}

void SampleBadgeItem::rebuildGeometry()
{
    QPolygonF hex;
    for (int i = 0; i < 6; ++i) {
        double angleRad = qDegreesToRadians(60.0 * i);
        hex << QPointF(m_radius * std::cos(angleRad), m_radius * std::sin(angleRad));
    }
    setPolygon(hex);
    setPen(QPen(m_borderColor, 1.8));
    setBrush(QBrush(m_fillColor));

    if (m_textItem) {
        QFont font("Arial", m_fontSize, QFont::Bold);
        m_textItem->setFont(font);
        m_textItem->setBrush(QBrush(m_textColor));
        m_textItem->setText(QString::number(m_number));
        QRectF tr = m_textItem->boundingRect();
        m_textItem->setPos(-tr.width() / 2.0, -tr.height() / 2.0);
    }
}

QRectF SampleBadgeItem::boundingRect() const
{
    double pad = 2.5;
    return QRectF(-m_radius - pad, -m_radius - pad, (m_radius + pad) * 2.0, (m_radius + pad) * 2.0);
}

void SampleBadgeItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(m_borderColor, 1.8));
    painter->setBrush(QBrush(m_fillColor));

    if (m_shape == Circle) {
        painter->drawEllipse(QPointF(0.0, 0.0), m_radius, m_radius);
    } else {
        painter->drawPolygon(polygon());
    }
}

// --- Реализация класса метки MarkerItem ---

MarkerItem::MarkerItem(int number, double radius, int fontSize, const QPointF &textOffset, QGraphicsItem *parent)
    : QGraphicsEllipseItem(-radius, -radius, radius * 2.0, radius * 2.0, parent)
{
    setFlags(QGraphicsItem::ItemIsMovable |
             QGraphicsItem::ItemIgnoresTransformations);
    setZValue(920);
    setHandlesChildEvents(true);
    setAcceptHoverEvents(true);


    m_textItem = new QGraphicsSimpleTextItem(QString::number(number), this);

    setFontSize(fontSize);
    setTextOffset(textOffset);
    updateVisualState(false);
}

QRectF MarkerItem::boundingRect() const
{
    return QGraphicsEllipseItem::boundingRect().united(childrenBoundingRect());
}

QPainterPath MarkerItem::shape() const
{
    QPainterPath path = QGraphicsEllipseItem::shape();
    if (m_textItem) {
        path.addRect(m_textItem->mapRectToParent(m_textItem->boundingRect()));
    }
    return path;
}

void MarkerItem::setAppearance(MarkerShape shape, double penWidth,
                               const QColor &normalColor, const QColor &selectedColor,
                               const QColor &normalTextColor, const QColor &selectedTextColor)
{
    prepareGeometryChange();
    m_shape = shape;
    m_penWidth = penWidth;
    m_normalColor = normalColor;
    m_selectedColor = selectedColor;
    m_normalTextColor = normalTextColor;
    m_selectedTextColor = selectedTextColor;
    updateVisualState(m_isHovered);
}

void MarkerItem::updateVisualState(bool hovered)
{
    m_isHovered = hovered;
    bool active = m_isSelected || m_isHovered;
    QColor bodyColor = active ? m_selectedColor : m_normalColor;
    QColor textColor = active ? m_selectedTextColor : m_normalTextColor;

    if (m_shape == Filled) {
        setPen(QPen(bodyColor, 1.0));
        setBrush(QBrush(bodyColor));
    } else {
        setPen(QPen(bodyColor, m_penWidth));
        QColor fillColor = bodyColor;
        fillColor.setAlpha(45);
        setBrush(QBrush(fillColor));
    }

    if (m_textItem) {
        m_textItem->setBrush(QBrush(textColor));
    }
    update();
}

void MarkerItem::hoverEnterEvent(QGraphicsSceneHoverEvent *event)
{
    updateVisualState(true);
    QGraphicsEllipseItem::hoverEnterEvent(event);
}

void MarkerItem::hoverLeaveEvent(QGraphicsSceneHoverEvent *event)
{
    updateVisualState(false);
    QGraphicsEllipseItem::hoverLeaveEvent(event);
}

void MarkerItem::setRadius(double radius)
{
    prepareGeometryChange();
    setRect(-radius, -radius, radius * 2.0, radius * 2.0);
}

void MarkerItem::setFontSize(int fontSize)
{
    prepareGeometryChange();
    QFont font("Arial", fontSize, QFont::Bold);
    m_textItem->setFont(font);
}

void MarkerItem::setTextOffset(const QPointF &offset)
{
    prepareGeometryChange();
    m_textItem->setPos(offset);
}

void MarkerItem::setNumber(int number)
{
    prepareGeometryChange();
    m_textItem->setText(QString::number(number));
}

void MarkerItem::setSelectedHighlight(bool selected)
{
    m_isSelected = selected;
    updateVisualState(m_isHovered);
}

// --- Реализация MainWindow ---

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{

    setWindowTitle(QString("АМП %1").arg(kAppVersion));

    setMinimumSize(1100, 600);
    resize(1250, 800);
    setAcceptDrops(true);

    setupActions();
    setupMenuBar();
    setupToolBar();
    setupTabs();

    // Нижняя консоль (отдельный виджет внизу окна вместо нативного QStatusBar)
    statusBar()->hide();

    m_bottomConsoleLabel = new QLabel(this);
    m_bottomConsoleLabel->setObjectName("bottomConsole");
    m_bottomConsoleLabel->setTextFormat(Qt::RichText);
    m_bottomConsoleLabel->setWordWrap(true);
    m_bottomConsoleLabel->setContentsMargins(8, 4, 8, 4);
    m_bottomConsoleLabel->setMinimumHeight(24);
    m_bottomConsoleLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);

    QWidget *centralWrapper = new QWidget(this);
    auto *wrapperLayout = new QVBoxLayout(centralWrapper);
    wrapperLayout->setContentsMargins(0, 0, 0, 0);
    wrapperLayout->setSpacing(0);
    wrapperLayout->addWidget(m_tabWidget, 1);
    wrapperLayout->addWidget(m_bottomConsoleLabel, 0);
    setCentralWidget(centralWrapper);
    setBottomConsoleSections("", "", "");
    loadSettings();
    updateZoomActions();
    m_autosaveTimer = new QTimer(this);
    connect(m_autosaveTimer, &QTimer::timeout, this, &MainWindow::performAutosave);
    updateAutosaveTimer();

    QTimer::singleShot(100, this, &MainWindow::checkAndRestoreCrashSession);
    cleanupOldExecutable();
    QTimer::singleShot(3000, this, [this]() { checkForUpdates(true); });


}


void MainWindow::setupTabs()
{
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setMouseTracking(true);
    m_tabWidget->setFocusPolicy(Qt::NoFocus);

    // --- Вкладка 1: Главное окно ---
    auto *mainTab = new QWidget(m_tabWidget);
    auto *mainTabVLayout = new QVBoxLayout(mainTab);
    mainTabVLayout->setContentsMargins(0, 0, 0, 0);
    mainTabVLayout->setSpacing(0);

    // Верхняя консоль на всю ширину вкладки над боковой панелью и окном просмотра
    m_topConsoleLabel = new QLabel(mainTab);
    m_topConsoleLabel->setObjectName("topConsole");
    m_topConsoleLabel->setTextFormat(Qt::RichText);
    m_topConsoleLabel->setWordWrap(true);
    m_topConsoleLabel->setContentsMargins(8, 4, 8, 4);
    m_topConsoleLabel->setMinimumHeight(24);
    m_topConsoleLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    m_topConsoleLabel->setText("");
    mainTabVLayout->addWidget(m_topConsoleLabel, 0);

    auto *workAreaWidget = new QWidget(mainTab);
    auto *workHLayout = new QHBoxLayout(workAreaWidget);
    workHLayout->setContentsMargins(0, 0, 0, 0);
    workHLayout->setSpacing(0);

    m_groupList = new QListWidget(workAreaWidget);
    m_groupList->setFixedWidth(50);
    m_groupList->setMouseTracking(true);
    m_groupList->setFocusPolicy(Qt::NoFocus);
    m_groupList->setFrameShape(QFrame::NoFrame);
    m_groupList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_groupList->setVisible(false);

    m_scene = new QGraphicsScene(this);
    m_view = new QGraphicsView(m_scene, workAreaWidget);
    m_view->viewport()->setMouseTracking(true);
    m_view->viewport()->installEventFilter(this);
    m_view->installEventFilter(this);
    m_view->setDragMode(QGraphicsView::NoDrag);

    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setRenderHint(QPainter::SmoothPixmapTransform);
    m_view->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_view->setTransformationAnchor(QGraphicsView::NoAnchor);
    m_view->setResizeAnchor(QGraphicsView::NoAnchor);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_view->setAcceptDrops(false);
    m_view->setMouseTracking(true);

    connect(m_groupList, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (!item) return;
        m_isFileLoadSummaryActive = false;
        int globalIdx = m_groupList->row(item);


        if (m_batchMode == BatchMode::Merge) {
            int targetPage = findMergedPageForGlobalSample(globalIdx);
            if (targetPage < 0 || targetPage >= m_mergedPages.size() || !m_mergedPages[targetPage].hasImage) {
                return;
            }
            if (targetPage != m_currentMergedPageIdx) {
                loadMergedPage(targetPage, globalIdx);
                return;
            }
            int localIdx = globalIdx - m_mergedPages[targetPage].startSampleIndex;
            if (localIdx < 0 || localIdx >= m_samples.size()) return;
            onSampleSelectedForImageAdj(localIdx);
            focusOnSample(localIdx);
            updateTopConsoleForSample(localIdx);
            return;
        }

        if (!m_pixmapItem) return;
        int s = globalIdx;
        if (s < 0 || s >= m_samples.size()) return;

        onSampleSelectedForImageAdj(s);
        focusOnSample(s);
        updateTopConsoleForSample(s);
    });




    workHLayout->addWidget(m_groupList, 0);
    workHLayout->addWidget(m_view, 1);
    setupCanvasNavButtons();
    mainTabVLayout->addWidget(workAreaWidget, 1);
    m_tabWidget->addTab(mainTab, "Главное окно");


    // --- Вкладка 2: Эталоны пород ---
    auto *breedsTab = new QWidget(m_tabWidget);
    auto *breedsLayout = new QVBoxLayout(breedsTab);
    breedsLayout->setContentsMargins(6, 6, 6, 6);
    breedsLayout->setSpacing(6);

    auto *breedsTitle = new QLabel("Диапазоны изменения эталонных параметров", breedsTab);
    breedsTitle->setAlignment(Qt::AlignCenter);
    QFont breedsTitleFont = breedsTitle->font();
    breedsTitleFont.setPointSize(16);
    breedsTitle->setFont(breedsTitleFont);
    breedsLayout->addWidget(breedsTitle);

    m_breedsTable = new QTableWidget(0, 11, breedsTab);
    m_breedsTable->setMouseTracking(true);
    m_breedsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_breedsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_breedsTable->setWordWrap(true);
    m_breedsTable->setShowGrid(true);
    m_breedsTable->setGridStyle(Qt::SolidLine);
    m_breedsTable->setFrameShape(QFrame::Box);
    m_breedsTable->setLineWidth(1);
    m_breedsTable->setStyleSheet(
                "QTableWidget {"
                "  gridline-color: #777777;"
                "  border: 1px solid #777777;"
                "}"
                );
    class BreedsGridDelegate : public QStyledItemDelegate {
    public:
        explicit BreedsGridDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}
        void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
            QStyledItemDelegate::paint(painter, option, index);
            painter->save();
            painter->setPen(QPen(QColor("#777777"), 1));
            if (index.row() == 0) {
                painter->drawLine(option.rect.topLeft(), option.rect.topRight());
            }
            if (index.column() == 0) {
                painter->drawLine(option.rect.topLeft(), option.rect.bottomLeft());
            }
            painter->drawLine(option.rect.topRight(), option.rect.bottomRight());
            painter->drawLine(option.rect.bottomLeft(), option.rect.bottomRight());
            painter->restore();
        }
    };
    m_breedsTable->setItemDelegate(new BreedsGridDelegate(m_breedsTable));
    m_breedsTable->horizontalHeader()->setVisible(false);
    m_breedsTable->verticalHeader()->setVisible(false);
    m_breedsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);

    m_breedsTable->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_breedsTable, &QTableWidget::customContextMenuRequested,
            this, &MainWindow::onBreedsTableContextMenu);
    m_breedsTable->installEventFilter(this);
    m_breedsTable->viewport()->installEventFilter(this);
    connect(m_breedsTable, &QTableWidget::cellEntered, this, [this](int row, int col) {
        updateBreedsHoverHighlight(row, col);
    });
    connect(m_breedsTable, &QTableWidget::cellDoubleClicked, this, [this](int row, int col) {
        if (m_breedsEditMode == BreedsEditMode::EditRow && row == m_breedsActiveRow && col >= 1 && col <= 10) {
            if (auto *it = m_breedsTable->item(row, col)) {
                m_breedsCellBackupText = it->text();
            }
        }
    });
    connect(m_breedsTable, &QTableWidget::currentCellChanged, this, [this](int row, int col, int, int) {
        if (m_breedsEditMode == BreedsEditMode::EditRow && row == m_breedsActiveRow && col >= 1 && col <= 10) {
            if (auto *it = m_breedsTable->item(row, col)) {
                m_breedsCellBackupText = it->text();
            }
        }
    });

    connect(m_breedsTable, &QTableWidget::cellChanged, this, &MainWindow::onBreedsCellChanged);
    breedsLayout->addWidget(m_breedsTable, 1);

    m_breedsHintLabel = new QLabel(breedsTab);
    m_breedsHintLabel->setTextFormat(Qt::RichText);
    m_breedsHintLabel->setWordWrap(true);
    m_breedsHintLabel->setContentsMargins(2, 4, 2, 2);
    resetBreedsHintText();
    breedsLayout->addWidget(m_breedsHintLabel, 0);

    m_tabWidget->addTab(breedsTab, "Эталоны пород");

    // --- Вкладка 3: Результаты ---
    auto *resultsTab = new QWidget(m_tabWidget);
    auto *resultsLayout = new QVBoxLayout(resultsTab);
    resultsLayout->setContentsMargins(6, 6, 6, 6);

    m_resultsSplitter = new QSplitter(Qt::Horizontal, resultsTab);
    m_resultsSplitter->setSizes({ 600, 600 });
    connect(m_resultsSplitter, &QSplitter::splitterMoved, this, [this](int, int) {
        fitResultsTablesToSplitter();
        captureResultsLayoutState();
    });

    m_leftResWidget = new QWidget(m_resultsSplitter);
    auto *leftResLayout = new QVBoxLayout(m_leftResWidget);
    leftResLayout->setContentsMargins(0, 0, 4, 0);
    m_resultsTitleLabel = new QLabel("Результаты морфометрии", m_leftResWidget);
    m_resultsTitleLabel->setTextFormat(Qt::RichText);
    m_resultsTitleLabel->setAlignment(Qt::AlignCenter);
    m_resultsTitleLabel->setWordWrap(true);
    m_resultsTitleLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    QFont titleFont = m_resultsTitleLabel->font();
    titleFont.setPointSize(13);
    m_resultsTitleLabel->setFont(titleFont);





    m_resultsTable = new QTableWidget(m_leftResWidget);
    m_resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_resultsTable->horizontalHeader()->setVisible(false);
    m_resultsTable->verticalHeader()->setVisible(false);
    m_resultsTable->setMouseTracking(true);
    m_resultsTable->viewport()->setMouseTracking(true);
    m_resultsTable->viewport()->installEventFilter(this);

    leftResLayout->addWidget(m_resultsTitleLabel);
    leftResLayout->addWidget(m_resultsTable);


    m_rightResWidget = new QWidget(m_resultsSplitter);
    auto *rightResLayout = new QVBoxLayout(m_rightResWidget);
    rightResLayout->setContentsMargins(4, 0, 0, 0);
    rightResLayout->setSpacing(6);

    auto *rightHeaderLayout = new QHBoxLayout();

    auto *titleRight = new QLabel("Анализ результатов исследований по методике А. Карташева", m_rightResWidget);
    titleRight->setAlignment(Qt::AlignCenter);
    titleRight->setWordWrap(true);
    titleRight->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    titleRight->setFont(titleFont);

    auto *kartashevInfoBtn = new QPushButton("Примечания и критерии...", m_rightResWidget);
    kartashevInfoBtn->setCursor(Qt::PointingHandCursor);
    kartashevInfoBtn->setToolTip("Показать методику начисления баллов и критерии оценки семьи");
    connect(kartashevInfoBtn, &QPushButton::clicked, this, [this]() {
        QDialog dlg(this);
        dlg.setWindowTitle("Методика оценки и примечания (А. Карташев)");
        dlg.setMinimumWidth(680);
        auto *lay = new QVBoxLayout(&dlg);
        lay->setContentsMargins(14, 14, 14, 14);
        lay->setSpacing(10);

        auto *infoLabel = new QLabel(&dlg);
        infoLabel->setWordWrap(true);
        infoLabel->setTextFormat(Qt::RichText);
        infoLabel->setText(
                    "<h3>1. Порядок начисления баллов по показателям</h3>"
                    "<ul>"
                    "<li><b>Неидентифицированные (помесные) образцы:</b> за каждые 5 % (после округления) начисляется <b>−1 балл</b>.</li>"
                    "<li><b>Соответствие признакам превалирующей породы:</b> за 100 % начисляется <b>+5 баллов</b>; за каждые 10 % снижения начисляется <b>−1 балл</b>.</li>"
                    "<li><b>Целостность семьи по кубитальному индексу:</b> идеальная — Cv до 12,5 % (<b>2 балла</b>); нормальная — от 12,5 до 20,0 % (<b>1 балл</b>); не обеспечена — более 20,0 % (<b>0 баллов</b>).</li>"
                    "<li><b>Целостность семьи по гантельному индексу:</b> идеальная — Cv до 6,5 % (<b>2 балла</b>); нормальная — от 6,5 до 7,5 % (<b>1 балл</b>); не обеспечена — более 7,5 % (<b>0 баллов</b>).</li>"
                    "<li><b>Степень гибридизации (по каждому признаку):</b> отсутствует (<b>3 балла</b>), несущественная (<b>2 балла</b>), в допустимых пределах (<b>1 балл</b>), гибрид (<b>0 баллов</b>).</li>"
                    "</ul>"
                    "<h3>2. Критерии оценки вариантов использования семьи по сумме баллов</h3>"
                    "<ul>"
                    "<li><b>Не менее 17 баллов</b> — возможно использование в качестве родоначальницы линии;</li>"
                    "<li><b>От 15 до 17 баллов</b> — возможно использование в качестве одной из семей репродуктора маток;</li>"
                    "<li><b>От 10 до 15 баллов</b> — семья пригодна для дальнейшей селекции;</li>"
                    "<li><b>От 5 до 10 баллов</b> — вывод маток себе и друзьям;</li>"
                    "<li><b>Менее 5 баллов</b> — семья не пригодна для вывода маток.</li>"
                    "</ul>"
                    );

        lay->addWidget(infoLabel);
        auto *closeBtn = new QPushButton("Закрыть", &dlg);
        closeBtn->setDefault(true);
        connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
        auto *btnBox = new QHBoxLayout();
        btnBox->addStretch();
        btnBox->addWidget(closeBtn);
        lay->addLayout(btnBox);
        dlg.exec();
    });
    m_exportPdfBtn = new QPushButton("Экспорт в PDF...", m_rightResWidget);
    m_exportPdfBtn->setCursor(Qt::PointingHandCursor);
    m_exportPdfBtn->setToolTip("Сформировать и сохранить отчёт в формате PDF (Ctrl+E)");
    connect(m_exportPdfBtn, &QPushButton::clicked, this, &MainWindow::exportReportToPdf);

    rightHeaderLayout->addWidget(titleRight, 1);
    rightHeaderLayout->addWidget(m_exportPdfBtn, 0);
    rightHeaderLayout->addWidget(kartashevInfoBtn, 0);

    m_kartashevTable = new QTableWidget(m_rightResWidget);
    m_kartashevTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_kartashevTable->horizontalHeader()->setVisible(false);
    m_kartashevTable->verticalHeader()->setVisible(false);
    m_kartashevTable->setMouseTracking(true);
    m_kartashevTable->viewport()->setMouseTracking(true);
    m_kartashevTable->viewport()->installEventFilter(this);
    m_kartashevGauge = new GaugeWidget(m_rightResWidget);
    m_kartashevGauge->setMinimumHeight(230);
    rightResLayout->addLayout(rightHeaderLayout, 0);
    rightResLayout->addWidget(m_kartashevTable, 0);
    rightResLayout->addWidget(m_kartashevGauge, 1);
    resultsLayout->addWidget(m_resultsSplitter);
    m_tabWidget->addTab(resultsTab, "Результаты");
    // Обновляем нижнюю консоль при переключении вкладок
    // Обновляем нижнюю консоль и видимость панели инструментов при переключении вкладок
    connect(m_tabWidget, &QTabWidget::currentChanged, this, [this](int idx) {
        if (idx != 1 && m_tabWidget->isTabVisible(1)) {
            if (m_breedsEditMode != BreedsEditMode::None) {
                cancelBreedsOperation();
            }
            m_tabWidget->setTabVisible(1, false);
        }


        bool isChartsFull = (idx == 3 && m_chartsWidget && m_chartsWidget->isFullscreen());
        if (m_toolBar) {
            m_toolBar->setVisible(idx == 0 && (!m_toggleToolBarAct || m_toggleToolBarAct->isChecked()));
        }
        if (m_chartsToolBar) {
            m_chartsToolBar->setVisible(idx == 3 && !isChartsFull);
        }



        updateZoomActions();

        if (idx == 0 && !m_pixmapItem && m_placeholderPixmapItem) {
            QTimer::singleShot(0, this, [this]() { fitPlaceholderImage(); });
        }
        if (idx == 2) {
            QTimer::singleShot(0, this, [this]() { fitResultsTablesToSplitter(); });
        }
        updateChartsMenuButtons();
        updateBottomConsoleContext();
        if (idx == 3 && menuBar()) {
            menuBar()->setStyleSheet(menuBar()->styleSheet());
            menuBar()->updateGeometry();
            menuBar()->update();
        }
    });




    // --- Вкладка 4: Графики ---
    m_chartsWidget = new AnalysisChartsWidget(m_tabWidget);
    connect(m_chartsWidget, &AnalysisChartsWidget::controlsStateChanged, this, [this]() {
        updateChartsMenuButtons();

    });

    connect(m_chartsWidget, &AnalysisChartsWidget::bottomHintChanged, this,
            [this](const QString &leftTxt, const QString &rightTxt, const QString &secondCenterTxt) {
        m_chartsHintLeft = leftTxt;
        m_chartsHintRight = rightTxt;
        m_chartsHintSecondCenter = secondCenterTxt;
        if (m_tabWidget && m_tabWidget->currentIndex() == 3) {
            updateBottomConsoleContext();
        }
    });
    connect(m_chartsWidget, &AnalysisChartsWidget::pieSettingsChanged, this,
            [this](const PieChartSettings &, const PieChartSettings &) {
        saveSettings();
    });
    m_tabWidget->addTab(m_chartsWidget, "Графики");

    // При запуске до открытия файла видна только вкладка «Главное окно»
    m_tabWidget->setTabVisible(1, false);
    m_tabWidget->setTabVisible(2, false);
    m_tabWidget->setTabVisible(3, false);
}



void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_F1) {
        showHelpDialog();
        return;
    }
    if (m_tabWidget && m_tabWidget->currentIndex() == 3 && m_chartsWidget && m_chartsWidget->isFullscreen()) {
        m_chartsWidget->exitFullscreen();
        return;
    }

    if (!m_tabWidget || m_tabWidget->currentIndex() == 0) {
        if (event->key() == Qt::Key_Left || event->key() == Qt::Key_Right) {
            int delta = (event->key() == Qt::Key_Right) ? 1 : -1;
            if (m_batchMode == BatchMode::Merge) {
                navigateMergedPage(delta);
                return;
            }
            if (m_batchMode == BatchMode::Separate) {
                navigateSeparateFile(delta);
                return;
            }
        }
        if (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down) {
            int delta = (event->key() == Qt::Key_Down) ? 1 : -1;
            if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
                navigateSeparateInnerPage(delta);
                return;
            }
        }
    }

    if (event->key() == Qt::Key_Delete) {

        bool hasSelectionRect = (m_selectionRectItem && m_selectionRectItem->isVisible());
        if (!m_selectedMarkers.isEmpty() || hasSelectionRect) {
            removeSelectedMarkers();
            return;
        }
    }
    if (event->key() == Qt::Key_Escape) {
        if (m_tabWidget && m_tabWidget->currentIndex() == 1) {
            if (m_breedsEditMode != BreedsEditMode::None) {
                cancelBreedsOperation();
            }
            return;
        }
        if (!m_selectedMarkers.isEmpty() || (m_selectionRectItem && m_selectionRectItem->isVisible())) {
            clearMarkerSelection();
            setTopConsoleText("Выделение меток снято");
            return;
        }

        if (m_workMode != WorkMode::Mark) {
            m_modeMarkAct->setChecked(true);
            setWorkMode(WorkMode::Mark);
            return;
        }
    }
    QMainWindow::keyPressEvent(event);
}
void MainWindow::loadSettings()
{
    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(configDir);
    const QString iniPath = configDir + "/settings.ini";
    QSettings settings(iniPath, QSettings::IniFormat);
    const QString defaultDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);

    // Вид и положение меток
    m_markerRadius = settings.value("Markers/Radius", 2).toInt();
    m_markerFontSize = settings.value("Markers/FontSize", 11).toInt();
    m_markerOffsetX = settings.value("Markers/OffsetX", 8).toInt();
    m_markerOffsetY = settings.value("Markers/OffsetY", 7).toInt();
    m_markerShape = settings.value("Markers/Shape", 1).toInt();
    m_markerPenWidth = settings.value("Markers/PenWidth", 1.5).toDouble();
    m_markerNormalColor = QColor(settings.value("Markers/NormalColor", "#192191").toString());
    m_markerSelectedColor = QColor(settings.value("Markers/SelectedColor", "#20f919").toString());
    m_markerNormalTextColor = QColor(settings.value("Markers/NormalTextColor", "#192191").toString());
    m_markerSelectedTextColor = QColor(settings.value("Markers/SelectedTextColor", "#192191").toString());

    int schemeIndex = settings.value("Markers/SchemeIndex", 4).toInt();
    if (schemeIndex >= 0 && schemeIndex < m_schemeCombo->count()) {
        m_schemeCombo->setCurrentIndex(schemeIndex);
        m_prevSchemeIdx = m_schemeCombo->currentIndex();
    }

    int themeVal = settings.value("View/Theme", static_cast<int>(AppTheme::System)).toInt();
    AppTheme savedTheme = static_cast<AppTheme>(themeVal);
    if (savedTheme == AppTheme::Light) {
        m_themeLightAct->setChecked(true);
    } else if (savedTheme == AppTheme::System) {
        m_themeSystemAct->setChecked(true);
    } else {
        m_themeDarkAct->setChecked(true);
    }
    applyTheme(savedTheme);

    m_cursorStyle = settings.value("View/CursorStyle", 0).toInt();
    applyCursorStyle(m_cursorStyle);

    m_lastOpenDir = settings.value("Paths/LastOpenDir", defaultDir).toString();
    m_lastSaveDir = settings.value("Paths/LastSaveDir", defaultDir).toString();

    // Нумерация крыльев
    m_wingBadgeShape = settings.value("Badges/WingShape", 0).toInt();
    m_wingBadgeRadius = settings.value("Badges/WingRadius", 16).toInt();
    m_wingBadgeFontSize = settings.value("Badges/WingFontSize", 16).toInt();
    m_wingBadgeOpacity = settings.value("Badges/WingOpacity", 100).toInt();
    m_wingBadgeFillColor = QColor(settings.value("Badges/WingFillColor", "#ff7800").toString());
    m_wingBadgeBorderColor = QColor(settings.value("Badges/WingBorderColor", "#222222").toString());
    m_wingBadgeTextColor = QColor(settings.value("Badges/WingTextColor", "#111111").toString());
    m_wingBadgeOffsetX = settings.value("Badges/WingOffsetX", 0).toInt();
    m_wingBadgeOffsetY = settings.value("Badges/WingOffsetY", 0).toInt();

    // Нумерация хоботков
    m_probBadgeShape = settings.value("Badges/ProbShape", 0).toInt();
    m_probBadgeRadius = settings.value("Badges/ProbRadius", 16).toInt();
    m_probBadgeFontSize = settings.value("Badges/ProbFontSize", 12).toInt();
    m_probBadgeOpacity = settings.value("Badges/ProbOpacity", 100).toInt();
    m_probBadgeFillColor = QColor(settings.value("Badges/ProbFillColor", "#ffd54f").toString());
    m_probBadgeBorderColor = QColor(settings.value("Badges/ProbBorderColor", "#222222").toString());
    m_probBadgeTextColor = QColor(settings.value("Badges/ProbTextColor", "#111111").toString());
    m_probPosPercent = settings.value("Badges/ProbPosPercent", 75).toInt();
    m_probBadgeOffsetX = settings.value("Badges/ProbOffsetX", 0).toInt();
    m_probBadgeOffsetY = settings.value("Badges/ProbOffsetY", 0).toInt();

    // Разрешение сканера
    m_autoDetectDpi = settings.value("Scanner/AutoDetectDpi", true).toBool();
    m_manualDpiX = settings.value("Scanner/ManualDpiX", 600.0).toDouble();
    m_manualDpiY = settings.value("Scanner/ManualDpiY", 600.0).toDouble();
    m_keepZoomPointAtEdges = settings.value("View/KeepZoomPointAtEdges", true).toBool();
    m_highlightMarkerZone  = settings.value("View/HighlightMarkerZone", true).toBool();
    m_loadViewBehavior     = qBound(0, settings.value("View/LoadViewBehavior", 0).toInt(), 2);
    m_autosaveIntervalSec = settings.value("Autosave/IntervalSec", 10).toInt();

    m_autosaveDisabled    = settings.value("Autosave/Disabled", false).toBool();

    const QByteArray winGeometry = settings.value("Window/Geometry").toByteArray();
    if (!winGeometry.isEmpty()) {
        restoreGeometry(winGeometry);
    } else if (QScreen *scr = QGuiApplication::primaryScreen()) {
        const QRect avail = scr->availableGeometry();
        move(avail.center() - rect().center());
    }

    applyEffectiveDpi();


    // Геометрия таблиц и сплиттера на вкладке «Результаты»
    m_persistedLeftColWidths[5] = { 85, 115, 115, 115, 238 };
    m_persistedLeftColWidths[6] = { 85, 115, 112, 115, 105, 136 };
    m_persistedRightColWidths   = { 359, 129, 62 };
    m_persistedRightRowHeights  = { 38, 36, 47, 42, 38, 38, 38, 30, 30, 30, 32 };

    const QByteArray defaultSplitterState(
        "\x00\x00\x00\xff\x00\x00\x00\x01\x00\x00\x00\x02\x00\x00\x02\xa2\x00\x00\x02\x2c\x01\xff\xff\xff\xff\x01\x00\x00\x00\x01\x00",
        31
    );
    m_persistedSplitterState = settings.value("ResultsLayout/SplitterState", defaultSplitterState).toByteArray();
    if (m_resultsSplitter) {
        if (!m_persistedSplitterState.isEmpty()) {
            m_resultsSplitter->restoreState(m_persistedSplitterState);
        } else {
            m_resultsSplitter->setSizes({ 674, 556 });
        }
    }

    m_persistedLeftHeaderH = settings.value("ResultsLayout/LeftHeaderH", 42).toInt();
    const QStringList leftFooterStr = settings.value("ResultsLayout/LeftFooterH").toStringList();
    if (leftFooterStr.size() == 6) {
        for (int i = 0; i < 6; ++i) {
            m_persistedLeftFooterH[i] = qMax(18, leftFooterStr[i].toInt());
        }
    }

    for (int cols = 3; cols <= 6; ++cols) {
        const QStringList wList = settings.value(QString("ResultsLayout/LeftColWidths_%1").arg(cols)).toStringList();
        if (wList.size() == cols) {
            QVector<int> wVec(cols);
            for (int c = 0; c < cols; ++c) wVec[c] = qMax(30, wList[c].toInt());
            m_persistedLeftColWidths[cols] = wVec;
        }
    }

    const QStringList rightColsStr = settings.value("ResultsLayout/RightColWidths").toStringList();
    if (rightColsStr.size() == 3) {
        for (int c = 0; c < 3; ++c) m_persistedRightColWidths[c] = qMax(30, rightColsStr[c].toInt());
    }

    const QStringList rightRowsStr = settings.value("ResultsLayout/RightRowHeights").toStringList();
    if (rightRowsStr.size() == 11) {
        for (int r = 0; r < 11; ++r) m_persistedRightRowHeights[r] = qMax(18, rightRowsStr[r].toInt());
    }

    loadBreedsFromSettings();
    rebuildBreedsTable();
    if (m_chartsWidget) {
        PieChartSettings actCfg;
        actCfg.pieSize         = settings.value("Charts/ActualPieSize", 0.66).toDouble();
        actCfg.legLengthFactor = settings.value("Charts/ActualPieLeg", 0.37).toDouble();
        actCfg.fontPixelSize   = settings.value("Charts/ActualPieFont", 12).toInt();
        actCfg.posX            = settings.value("Charts/ActualPiePosX", 0.48).toDouble();
        actCfg.posY            = settings.value("Charts/ActualPiePosY", 0.48).toDouble();

        PieChartSettings probCfg;
        probCfg.pieSize         = settings.value("Charts/ProbPieSize", 0.54).toDouble();
        probCfg.legLengthFactor = settings.value("Charts/ProbPieLeg", 0.43).toDouble();
        probCfg.fontPixelSize   = settings.value("Charts/ProbPieFont", 11).toInt();
        probCfg.posX            = settings.value("Charts/ProbPiePosX", 0.50).toDouble();
        probCfg.posY            = settings.value("Charts/ProbPiePosY", 0.50).toDouble();

        m_chartsWidget->setPieSettings(actCfg, probCfg);
    }


}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (QWidget *fw = QApplication::focusWidget()) {
        fw->clearFocus();
    }
    if (!confirmSaveIfDirty()) {
        event->ignore();
        return;
    }
    clearSessionLock();
    if (m_fullscreenResultsTable != 0) {
        toggleResultsTableFullscreen(m_fullscreenResultsTable);
    }
    saveSettings();
    QMainWindow::closeEvent(event);
}

void MainWindow::saveSettings()
{
    captureResultsLayoutState();
    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(configDir);
    const QString iniPath = configDir + "/settings.ini";
    QSettings settings(iniPath, QSettings::IniFormat);

    // Вид и положение меток
    settings.setValue("Markers/Radius", m_markerRadius);
    settings.setValue("Markers/FontSize", m_markerFontSize);
    settings.setValue("Markers/OffsetX", m_markerOffsetX);
    settings.setValue("Markers/OffsetY", m_markerOffsetY);
    settings.setValue("Markers/Shape", m_markerShape);
    settings.setValue("Markers/PenWidth", m_markerPenWidth);
    settings.setValue("Markers/NormalColor", m_markerNormalColor.name());
    settings.setValue("Markers/SelectedColor", m_markerSelectedColor.name());
    settings.setValue("Markers/NormalTextColor", m_markerNormalTextColor.name());
    settings.setValue("Markers/SelectedTextColor", m_markerSelectedTextColor.name());
    settings.setValue("Markers/SchemeIndex", m_schemeCombo->currentIndex());

    settings.setValue("View/Theme", static_cast<int>(m_currentTheme));
    settings.setValue("View/CursorStyle", m_cursorStyle);
    settings.setValue("Paths/LastOpenDir", m_lastOpenDir);
    settings.setValue("Paths/LastSaveDir", m_lastSaveDir);

    // Нумерация крыльев
    settings.setValue("Badges/WingShape", m_wingBadgeShape);
    settings.setValue("Badges/WingRadius", m_wingBadgeRadius);
    settings.setValue("Badges/WingFontSize", m_wingBadgeFontSize);
    settings.setValue("Badges/WingOpacity", m_wingBadgeOpacity);
    settings.setValue("Badges/WingFillColor", m_wingBadgeFillColor.name());
    settings.setValue("Badges/WingBorderColor", m_wingBadgeBorderColor.name());
    settings.setValue("Badges/WingTextColor", m_wingBadgeTextColor.name());
    settings.setValue("Badges/WingOffsetX", m_wingBadgeOffsetX);
    settings.setValue("Badges/WingOffsetY", m_wingBadgeOffsetY);

    // Нумерация хоботков
    settings.setValue("Badges/ProbShape", m_probBadgeShape);
    settings.setValue("Badges/ProbRadius", m_probBadgeRadius);
    settings.setValue("Badges/ProbFontSize", m_probBadgeFontSize);
    settings.setValue("Badges/ProbOpacity", m_probBadgeOpacity);
    settings.setValue("Badges/ProbFillColor", m_probBadgeFillColor.name());
    settings.setValue("Badges/ProbBorderColor", m_probBadgeBorderColor.name());
    settings.setValue("Badges/ProbTextColor", m_probBadgeTextColor.name());
    settings.setValue("Badges/ProbPosPercent", m_probPosPercent);
    settings.setValue("Badges/ProbOffsetX", m_probBadgeOffsetX);
    settings.setValue("Badges/ProbOffsetY", m_probBadgeOffsetY);

    // Разрешение сканера
    settings.setValue("Scanner/AutoDetectDpi", m_autoDetectDpi);
    settings.setValue("Scanner/ManualDpiX", m_manualDpiX);
    settings.setValue("Scanner/ManualDpiY", m_manualDpiY);
    settings.setValue("View/KeepZoomPointAtEdges", m_keepZoomPointAtEdges);
    settings.setValue("View/HighlightMarkerZone", m_highlightMarkerZone);
    settings.setValue("View/LoadViewBehavior", m_loadViewBehavior);


    // Геометрия таблиц и сплиттера на вкладке «Результаты»
    if (!m_persistedSplitterState.isEmpty()) {
        settings.setValue("ResultsLayout/SplitterState", m_persistedSplitterState);
    }
    settings.setValue("ResultsLayout/LeftHeaderH", m_persistedLeftHeaderH);

    QStringList leftFooterStr;
    for (int h : m_persistedLeftFooterH) leftFooterStr << QString::number(h);
    settings.setValue("ResultsLayout/LeftFooterH", leftFooterStr);

    for (auto it = m_persistedLeftColWidths.constBegin(); it != m_persistedLeftColWidths.constEnd(); ++it) {
        QStringList wList;
        for (int w : it.value()) wList << QString::number(w);
        settings.setValue(QString("ResultsLayout/LeftColWidths_%1").arg(it.key()), wList);
    }

    QStringList rightColsStr;
    for (int w : m_persistedRightColWidths) rightColsStr << QString::number(w);
    settings.setValue("ResultsLayout/RightColWidths", rightColsStr);

    QStringList rightRowsStr;
    for (int h : m_persistedRightRowHeights) rightRowsStr << QString::number(h);
    settings.setValue("ResultsLayout/RightRowHeights", rightRowsStr);
    settings.setValue("Autosave/IntervalSec", m_autosaveIntervalSec);
    settings.setValue("Autosave/Disabled", m_autosaveDisabled);
    settings.setValue("Window/Geometry", saveGeometry());

    saveBreedsToSettings();

    if (m_chartsWidget) {
        PieChartSettings actCfg = m_chartsWidget->actualPieSettings();
        settings.setValue("Charts/ActualPieSize", actCfg.pieSize);
        settings.setValue("Charts/ActualPieLeg",  actCfg.legLengthFactor);
        settings.setValue("Charts/ActualPieFont", actCfg.fontPixelSize);
        settings.setValue("Charts/ActualPiePosX", actCfg.posX);
        settings.setValue("Charts/ActualPiePosY", actCfg.posY);

        PieChartSettings probCfg = m_chartsWidget->probabilisticPieSettings();
        settings.setValue("Charts/ProbPieSize", probCfg.pieSize);
        settings.setValue("Charts/ProbPieLeg",  probCfg.legLengthFactor);
        settings.setValue("Charts/ProbPieFont", probCfg.fontPixelSize);
        settings.setValue("Charts/ProbPiePosX", probCfg.posX);
        settings.setValue("Charts/ProbPiePosY", probCfg.posY);
    }

}

void MainWindow::applyTheme(AppTheme theme)
{

    qApp->setStyle(QStyleFactory::create("Fusion"));
    if (theme == AppTheme::System) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        qApp->styleHints()->unsetColorScheme();
#endif
        qApp->setPalette(QPalette());
    } else if (theme == AppTheme::Light) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        qApp->styleHints()->setColorScheme(Qt::ColorScheme::Light);
#endif
        QPalette lightPal;
        lightPal.setColor(QPalette::Window, QColor(240, 240, 240));
        lightPal.setColor(QPalette::WindowText, Qt::black);
        lightPal.setColor(QPalette::Base, Qt::white);
        lightPal.setColor(QPalette::AlternateBase, QColor(245, 245, 245));
        lightPal.setColor(QPalette::ToolTipBase, Qt::white);
        lightPal.setColor(QPalette::ToolTipText, Qt::black);
        lightPal.setColor(QPalette::Text, Qt::black);
        lightPal.setColor(QPalette::Button, QColor(240, 240, 240));
        lightPal.setColor(QPalette::ButtonText, Qt::black);
        lightPal.setColor(QPalette::BrightText, Qt::red);
        lightPal.setColor(QPalette::Highlight, QColor(0, 120, 215));
        lightPal.setColor(QPalette::HighlightedText, Qt::white);
        lightPal.setColor(QPalette::Disabled, QPalette::Text, QColor(140, 140, 145));
        lightPal.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(140, 140, 145));
        lightPal.setColor(QPalette::Disabled, QPalette::WindowText, QColor(140, 140, 145));
        qApp->setPalette(lightPal);
    } else if (theme == AppTheme::Dark) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        qApp->styleHints()->setColorScheme(Qt::ColorScheme::Dark);
#endif
        QPalette darkPal;
        darkPal.setColor(QPalette::Window, QColor(45, 45, 48));
        darkPal.setColor(QPalette::WindowText, Qt::white);
        darkPal.setColor(QPalette::Base, QColor(30, 30, 30));
        darkPal.setColor(QPalette::AlternateBase, QColor(45, 45, 48));
        darkPal.setColor(QPalette::ToolTipBase, QColor(45, 45, 48));
        darkPal.setColor(QPalette::ToolTipText, Qt::white);
        darkPal.setColor(QPalette::Text, Qt::white);
        darkPal.setColor(QPalette::Button, QColor(55, 55, 58));
        darkPal.setColor(QPalette::ButtonText, Qt::white);
        darkPal.setColor(QPalette::BrightText, Qt::red);
        darkPal.setColor(QPalette::Highlight, QColor(0, 120, 215));
        darkPal.setColor(QPalette::HighlightedText, Qt::white);
        darkPal.setColor(QPalette::Disabled, QPalette::Text, QColor(127, 127, 127));
        darkPal.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(127, 127, 127));
        darkPal.setColor(QPalette::Disabled, QPalette::WindowText, QColor(127, 127, 127));
        qApp->setPalette(darkPal);

    }

    bool isDark = (theme == AppTheme::Dark);
    if (theme == AppTheme::System) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        isDark = (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
#else
        isDark = (qApp->palette().color(QPalette::Window).lightness() < 128);
#endif
    }
    if (m_chartsWidget) {
        m_chartsWidget->setTheme(isDark);
    }

    m_currentTheme = theme;
    if (m_groupList) {
        const QColor borderCol = isDark ? QColor("#FFFFFF") : QColor("#333333");

        class GroupListDelegate : public QStyledItemDelegate {
        public:
            QColor borderColor;
            explicit GroupListDelegate(const QColor &bCol, QObject *parent = nullptr)
                : QStyledItemDelegate(parent), borderColor(bCol) {}
            void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
                painter->save();
                QRect r = option.rect.adjusted(1, 1, -1, -1);

                bool isSelected = (option.state & QStyle::State_Selected);
                bool isHovered  = (option.state & QStyle::State_MouseOver);
                bool isEnabled  = (option.state & QStyle::State_Enabled);

                QVariant bgVar = index.data(Qt::BackgroundRole);
                QVariant fgVar = index.data(Qt::ForegroundRole);
                bool hasCustomBg = bgVar.isValid() && bgVar.canConvert<QBrush>();

                QColor bgColor("#F4F4F4");
                QColor fgColor("#1E1E1E");

                if (hasCustomBg) {
                    bgColor = bgVar.value<QBrush>().color();
                    fgColor = fgVar.isValid() ? fgVar.value<QBrush>().color() : Qt::white;
                    if (isSelected) {
                        bgColor = bgColor.darker(120);
                    } else if (isHovered) {
                        bgColor = bgColor.lighter(112);
                    }
                } else if (!isEnabled) {
                    bgColor = QColor(160, 160, 160, 65);
                    fgColor = QColor("#888888");
                } else if (isSelected) {
                    bgColor = QColor("#0078D7");
                    fgColor = Qt::white;
                } else if (isHovered) {
                    bgColor = QColor("#E2E8F0");
                }

                painter->setRenderHint(QPainter::Antialiasing, true);
                painter->setPen(QPen(isEnabled ? borderColor : QColor("#777777"), isSelected ? 1.5 : 1.0));
                painter->setBrush(bgColor);
                painter->drawRoundedRect(r, 2, 2);

                painter->setPen(fgColor);
                painter->setFont(option.font);
                painter->drawText(r, Qt::AlignCenter, index.data(Qt::DisplayRole).toString());
                painter->restore();
            }
        };

        m_groupList->setStyleSheet("QListWidget { padding: 1px; }");
        delete m_groupList->itemDelegate();
        m_groupList->setItemDelegate(new GroupListDelegate(borderCol, m_groupList));
        updateGroupListHighlights();

    }



    if (m_topConsoleLabel) {
        const QString topBg = isDark ? "#38383D" : "#F8F9FA";
        const QString topFg = isDark ? "#EAEAEA" : "#1E1E1E";
        const QString topBorder = isDark ? "#525258" : "#D0D4DC";
        m_topConsoleLabel->setStyleSheet(QString(
                                             "QLabel#topConsole {"
                                             "  background-color: %1;"
                                             "  color: %2;"
                                             "  border-bottom: 1px solid %3;"
                                             "}"
                                             ).arg(topBg, topFg, topBorder));
    }

    if (m_bottomConsoleLabel) {
        const QString botBg = isDark ? "#38383D" : "#F8F9FA";
        const QString botFg = isDark ? "#EAEAEA" : "#1E1E1E";
        const QString botBorder = isDark ? "#525258" : "#D0D4DC";
        m_bottomConsoleLabel->setStyleSheet(QString(
                                                "QLabel#bottomConsole {"
                                                "  background-color: %1;"
                                                "  color: %2;"
                                                "  border-top: 1px solid %3;"
                                                "}"
                                                ).arg(botBg, botFg, botBorder));
    }
    const QString menuDisabledFg = isDark ? "#7A7A82" : "#9CA3AF";
    const QString menuEnabledFg  = isDark ? "#F3F4F6" : "#111827";
    const QString menuBg         = isDark ? "#2D2D30" : "#F3F4F6";
    const QString menuHoverBg    = "#0078D7";

    menuBar()->setStyleSheet(QString(
        "QMenuBar { background-color: %1; color: %2; }"
        "QMenuBar::item { background: transparent; padding: 4px 8px; color: %2; }"
        "QMenuBar::item:selected { background: %3; color: #FFFFFF; }"
        "QMenuBar::item:disabled { color: %4; }"
        "QMenu { background-color: %1; color: %2; border: 1px solid %4; }"
        "QMenu::item { padding: 4px 24px 4px 12px; color: %2; }"
        "QMenu::item:selected { background-color: %3; color: #FFFFFF; }"
        "QMenu::item:disabled { color: %4; }"
    ).arg(menuBg, menuEnabledFg, menuHoverBg, menuDisabledFg));

    setDropHighlight(false);

    if (!m_currentOpenedFilePath.isEmpty() && (!m_tabWidget || m_tabWidget->currentIndex() != 1)) {
        if (m_currentOpenedFilePath.endsWith(".tps", Qt::CaseInsensitive)) {
            const QString badgeBg =  isDark ? "#52525B" : "#DCE0E7";//цвет плашки
            const QString badgeFg = isDark ? "#FFFFFF" : "#111111";
            const QString tpsName = QFileInfo(m_currentOpenedFilePath).fileName().toHtmlEscaped();
            setBottomConsoleSections(
                        QString("Режим: <span style='background-color: %1; color: %2;'>&nbsp;Обработка отдельного файла&nbsp;</span>.&nbsp; "
                                "Открыт файл: <span style='background-color: %1; color: %2;'>&nbsp;%3&nbsp;</span>")
                        .arg(badgeBg, badgeFg, tpsName),
                        "",
                        ""
                        );
        } else {
            updateBottomConsoleFileStatus(m_currentOpenedFilePath, m_currentImagePath, m_pixmapItem != nullptr);
        }
    }


    if (m_pixmapItem && m_markers.isEmpty() && m_workMode == WorkMode::Mark) {
        updateTopConsoleIdleStatus();
    }
    if (m_kartashevGauge) {
        int gaugeThemeId = 2; // Системная
        if (theme == AppTheme::Light) gaugeThemeId = 0;
        else if (theme == AppTheme::Dark) gaugeThemeId = 1;
        m_kartashevGauge->setTheme(gaugeThemeId);
    }
    const QColor tblBaseBg = isDark ? QColor(30, 30, 32)   : QColor(255, 255, 255);
    const QColor tblTextFg = isDark ? QColor(235, 235, 235) : QColor(20, 20, 20);
    const QString gridCol  = isDark ? "#55555A" : "#888888";

    auto applyStatusColors = [&](QTableWidgetItem *it, int level) {
        QColor bg, fg;
        if (level == 1) { // Отлично (идеальная / отсутствует)
            bg = isDark ? QColor("#163826") : QColor("#DCFCE7");
            fg = isDark ? QColor("#86EFAC") : QColor("#14532D");
        } else if (level == 2) { // Хорошо (несущественная)
            bg = isDark ? QColor("#253A1B") : QColor("#ECFCCB");
            fg = isDark ? QColor("#BEF264") : QColor("#365314");
        } else if (level == 3) { // Средне (нормальная / в допустимых пределах)
            bg = isDark ? QColor("#3F2E14") : QColor("#FEF3C7");
            fg = isDark ? QColor("#FDE047") : QColor("#78350F");
        } else if (level == 4) { // Плохо (не обеспечена / гибрид)
            bg = isDark ? QColor("#451A1E") : QColor("#FEE2E2");
            fg = isDark ? QColor("#FCA5A5") : QColor("#7F1D1D");
        }
        it->setBackground(bg);
        it->setForeground(fg);
    };

    auto recolorTable = [&](QTableWidget *tbl) {
        if (!tbl) return;
        tbl->setStyleSheet(QString(
                               "QTableWidget {"
                               "  background-color: %1;"
                               "  color: %2;"
                               "  gridline-color: %3;"
                               "  border: 1px solid %3;"
                               "}"
                               ).arg(tblBaseBg.name(), tblTextFg.name(), gridCol));

        for (int r = 0; r < tbl->rowCount(); ++r) {
            for (int c = 0; c < tbl->columnCount(); ++c) {
                QTableWidgetItem *it = tbl->item(r, c);
                if (!it) continue;
                int statusLevel = it->data(Qt::UserRole).toInt();
                if (statusLevel > 0) {
                    applyStatusColors(it, statusLevel);
                } else {
                    it->setBackground(tblBaseBg);
                    it->setForeground(tblTextFg);
                }
            }
        }
    };

    recolorTable(m_resultsTable);
    recolorTable(m_kartashevTable);
    if (m_breedsTable) {
        rebuildBreedsTable();
    }

    if (m_tabWidget && m_tabWidget->currentIndex() == 2) updateResultsBottomConsole();// чтобы при смене темы плашка в нижней консоли обновляла свой оттенок.)
    updateBottomConsoleContext();
    updateTopConsoleForSample(-1);

}


void MainWindow::applyCursorStyle(int cursorIdx)
{
    m_cursorStyle = cursorIdx;
    for (int i = 0; i < m_cursorCheckBoxes.size(); ++i) {
        if (m_cursorCheckBoxes[i]) {
            QSignalBlocker b(m_cursorCheckBoxes[i]);
            m_cursorCheckBoxes[i]->setChecked(i == cursorIdx);
        }
    }
    if (!m_view || !m_view->viewport()) return;

    m_view->setCursor(Qt::ArrowCursor);
    if (m_view->horizontalScrollBar()) m_view->horizontalScrollBar()->setCursor(Qt::ArrowCursor);
    if (m_view->verticalScrollBar())   m_view->verticalScrollBar()->setCursor(Qt::ArrowCursor);

    if (m_workMode == WorkMode::Pan) {
        m_view->viewport()->setCursor(Qt::OpenHandCursor);
        return;
    }
    if (m_workMode == WorkMode::CalibrateDpi) {
        m_view->viewport()->setCursor(Qt::CrossCursor);
        return;
    }

    if (m_cursorOverMarker || m_cursorOverCompleteSample || m_cursorOutsideImage || m_cursorForbiddenZone) {
        m_view->viewport()->setCursor(Qt::ArrowCursor);
        return;
    }


    // Специальный прицел со стрелками при нахождении в зоне установки метки (удалите этот блок для отката)
    if (m_cursorInMarkerZone && m_cursorStyle != 4) {
        m_view->viewport()->setCursor(buildZoneTargetCursor(m_cursorInverted));
        return;
    }

    const char *resPaths[4] = {

        ":/Images/17.png",
        ":/Images/1.cur",
        ":/Images/2.cur",
        ":/Images/5.cur"
    };
    if (cursorIdx >= 0 && cursorIdx < 4) {
        QPixmap pm(resPaths[cursorIdx]);
        if (pm.isNull() && cursorIdx == 0) {
            pm = QPixmap(":/Images/17.png");
        }
        if (!pm.isNull()) {
            if (m_cursorInverted) {
                QImage img = pm.toImage().convertToFormat(QImage::Format_ARGB32);
                img.invertPixels(QImage::InvertRgb);
                pm = QPixmap::fromImage(img);
            }
            m_view->viewport()->setCursor(QCursor(pm, pm.width() / 2, pm.height() / 2));
            return;
        }
    }

    m_view->viewport()->setCursor(Qt::ArrowCursor);
}




void MainWindow::updateTemplateDialog()
{
    QDialog *dlg = findChild<QDialog *>("templatePreviewDialog");
    if (!dlg) return;

    int schemeIdx = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;
    QString resPath;
    switch (schemeIdx) {
    case 0: resPath = ":/Images/3333.png"; break; // 3 метки без хоботка
    case 1: resPath = ":/Images/333.png";  break; // 3 метки с хоботком
    case 2: resPath = ":/Images/7777.png"; break; // 7 меток без хоботка
    case 3: resPath = ":/Images/777.png";  break; // 7 меток с хоботком
    case 4: resPath = ":/Images/8888.png"; break; // 8 меток без хоботка
    case 5: resPath = ":/Images/888.png"; break; // 8 меток с хоботком
    default: resPath = ":/Images/8888.png"; break;
    }

    dlg->setWindowTitle("Образец расстановки меток — " + (m_schemeCombo ? m_schemeCombo->currentText() : ""));
    if (auto *lbl = dlg->findChild<QLabel *>("templatePreviewLabel")) {
        QPixmap pm(resPath);
        if (!pm.isNull()) {
            lbl->setPixmap(pm.scaled(820, 600, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            lbl->setPixmap(QPixmap());
            lbl->setText("Не удалось загрузить изображение образца: " + resPath);
        }
    }
    dlg->adjustSize();
}


void MainWindow::setupActions()
{
    m_openAct = new QAction(QIcon(":/Images/15.ico"), "Открыть...", this);
    m_openAct->setShortcut(QKeySequence::Open);
    connect(m_openAct, &QAction::triggered, this, &MainWindow::openFilesDialog);

    m_saveAct = new QAction(QIcon(":/Images/20.ico"), "Сохранить", this);
    m_saveAct->setShortcut(QKeySequence::Save);
    connect(m_saveAct, &QAction::triggered, this, &MainWindow::saveFile);

    m_saveAsAct = new QAction(QIcon(":/Images/21.ico"), "Сохранить как...", this);
    m_saveAsAct->setShortcut(QKeySequence::SaveAs);
    connect(m_saveAsAct, &QAction::triggered, this, &MainWindow::saveFileAs);

    m_exportPdfAct = new QAction("Экспорт отчёта в PDF...", this);
    m_exportPdfAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_E));
    m_exportPdfAct->setEnabled(false);
    connect(m_exportPdfAct, &QAction::triggered, this, &MainWindow::exportReportToPdf);

    m_undoAct = new QAction(QIcon::fromTheme("edit-undo", style()->standardIcon(QStyle::SP_ArrowBack)), "Отменить", this);

    m_undoAct->setShortcut(QKeySequence::Undo);
    m_undoAct->setEnabled(false);
    connect(m_undoAct, &QAction::triggered, this, &MainWindow::undo);

    m_redoAct = new QAction(QIcon::fromTheme("edit-redo", style()->standardIcon(QStyle::SP_ArrowForward)), "Повторить", this);
    m_redoAct->setShortcuts({ QKeySequence::Redo, QKeySequence(Qt::CTRL | Qt::Key_Y) });
    m_redoAct->setEnabled(false);
    connect(m_redoAct, &QAction::triggered, this, &MainWindow::redo);

    m_exitAct = new QAction("Выход", this);
    m_exitAct->setShortcut(QKeySequence::Quit);
    connect(m_exitAct, &QAction::triggered, this, &QWidget::close);


    // Инструменты
    m_zoomOutAct = new QAction(QIcon(":/Images/17.ico"), "Уменьшить на 25%", this);
    m_zoomOutAct->setShortcut(QKeySequence::ZoomOut);
    connect(m_zoomOutAct, &QAction::triggered, this, &MainWindow::zoomOut);

    m_zoomInAct = new QAction(QIcon(":/Images/16.ico"), "Увеличить на 25%", this);
    m_zoomInAct->setShortcut(QKeySequence::ZoomIn);
    connect(m_zoomInAct, &QAction::triggered, this, &MainWindow::zoomIn);

    m_resetZoomAct = new QAction(QIcon(":/Images/19.ico"), "Сбросить масштаб", this);
    m_resetZoomAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_0));
    connect(m_resetZoomAct, &QAction::triggered, this, &MainWindow::resetZoom);

    m_radiusDecAct = new QAction(QIcon(":/Images/12.ico"), "Уменьшить диаметр метки", this);
    connect(m_radiusDecAct, &QAction::triggered, this, [this]() {
        m_markerRadius = qMax(2, m_markerRadius - 1);
        applyMarkerSettings();
        saveSettings();
    });

    m_radiusIncAct = new QAction(QIcon(":/Images/11.ico"), "Увеличить диаметр метки", this);
    connect(m_radiusIncAct, &QAction::triggered, this, [this]() {
        m_markerRadius = qMin(100, m_markerRadius + 1);
        applyMarkerSettings();
        saveSettings();
    });

    m_fontDecAct = new QAction(QIcon(":/Images/14.png"), "Уменьшить размер цифры метки", this);
    connect(m_fontDecAct, &QAction::triggered, this, [this]() {
        m_markerFontSize = qMax(6, m_markerFontSize - 1);
        applyMarkerSettings();
        saveSettings();
    });

    m_fontIncAct = new QAction(QIcon(":/Images/13.png"), "Увеличить размер цифры метки", this);
    connect(m_fontIncAct, &QAction::triggered, this, [this]() {
        m_markerFontSize = qMin(72, m_markerFontSize + 1);
        applyMarkerSettings();
        saveSettings();
    });

    m_badgeSettingsAct = new QAction(QIcon(":/Images/10.ico"), "Настройки...", this);
    connect(m_badgeSettingsAct, &QAction::triggered, this, &MainWindow::openSettingsDialog);

    m_calibrateDpiAct = new QAction("Определить DPI...", this);
    connect(m_calibrateDpiAct, &QAction::triggered, this, &MainWindow::promptMissingDpiDialog);

    // Режим
    m_showTemplateAct = new QAction(QIcon(":/Images/10.png"), "Показать образец расстановки меток", this);
    connect(m_showTemplateAct, &QAction::triggered, this, [this]() {
        QDialog *dlg = findChild<QDialog *>("templatePreviewDialog");
        if (!dlg) {
            dlg = new QDialog(this);
            dlg->setObjectName("templatePreviewDialog");
            dlg->setAttribute(Qt::WA_DeleteOnClose);
            auto *lay = new QVBoxLayout(dlg);
            auto *lbl = new QLabel(dlg);
            lbl->setObjectName("templatePreviewLabel");
            lbl->setAlignment(Qt::AlignCenter);
            lay->addWidget(lbl);
        }
        updateTemplateDialog();
        dlg->show();
        dlg->raise();
        dlg->activateWindow();
    });


    m_showBreedsAct = new QAction(QIcon(":/Images/16.png"), "Показать таблицу эталонов пород", this);
    connect(m_showBreedsAct, &QAction::triggered, this, [this]() {
        if (m_tabWidget) {
            m_tabWidget->setTabVisible(1, true);
            m_tabWidget->setCurrentIndex(1);
        }
    });

    m_clearMarkersAct = new QAction(QIcon(":/Images/11.png"), "Удалить все метки на открытом файле", this);
    m_clearMarkersAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Delete));
    connect(m_clearMarkersAct, &QAction::triggered, this, [this]() {
        if (m_markers.isEmpty() && m_samples.isEmpty()) return;

        auto ans = QMessageBox::question(
            this,
            "Подтверждение удаления",
            "Вы действительно хотите удалить все метки на открытом файле?",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );
        if (ans == QMessageBox::Yes) {
            clearMarkers();
        }
    });


    m_calcIndicesAct = new QAction(QIcon(":/Images/48.ico"), "Начать анализ", this);
    m_calcIndicesAct->setShortcut(QKeySequence(Qt::Key_F5));
    connect(m_calcIndicesAct, &QAction::triggered, this, &MainWindow::calculateMorphometrics);

    auto *modeGroup = new QActionGroup(this);
    modeGroup->setExclusive(true);

    m_modeMarkAct = new QAction("Ручная разметка", this);
    m_modeMarkAct->setCheckable(true);
    m_modeMarkAct->setChecked(true);
    m_modeMarkAct->setShortcut(QKeySequence(Qt::Key_1));
    modeGroup->addAction(m_modeMarkAct);
    connect(m_modeMarkAct, &QAction::triggered, this, [this]() {
        m_autoModeSuppressed = false;
        setWorkMode(WorkMode::Mark);
    });

    m_modePanAct = new QAction("Перемещение холста (рука)", this);
    m_modePanAct->setCheckable(true);
    m_modePanAct->setShortcut(QKeySequence(Qt::Key_2));
    modeGroup->addAction(m_modePanAct);
    connect(m_modePanAct, &QAction::triggered, this, [this]() {
        setWorkMode(WorkMode::Pan);
    });

    m_modeAutoAct = new QAction("Авто по 2 точкам (P1, P2)", this);
    m_modeAutoAct->setCheckable(true);
    m_modeAutoAct->setShortcut(QKeySequence(Qt::Key_3));
    modeGroup->addAction(m_modeAutoAct);
    connect(m_modeAutoAct, &QAction::triggered, this, [this]() {
        setWorkMode(WorkMode::AutoTwoPts);
    });

    m_autoScanSheetAct = new QAction("Автопоиск крыльев и хоботков на листе", this);
    connect(m_autoScanSheetAct, &QAction::triggered, this, &MainWindow::debugTestRadialAnchorsF6);



    // Вид -> Тема
    auto *themeGroup = new QActionGroup(this);
    themeGroup->setExclusive(true);

    m_themeLightAct = new QAction("Светлая", this);
    m_themeLightAct->setCheckable(true);
    themeGroup->addAction(m_themeLightAct);
    connect(m_themeLightAct, &QAction::triggered, this, [this]() { applyTheme(AppTheme::Light); });

    m_themeDarkAct = new QAction("Тёмная", this);
    m_themeDarkAct->setCheckable(true);
    m_themeDarkAct->setChecked(true);
    themeGroup->addAction(m_themeDarkAct);
    connect(m_themeDarkAct, &QAction::triggered, this, [this]() { applyTheme(AppTheme::Dark); });

    m_themeSystemAct = new QAction("Системная", this);
    m_themeSystemAct->setCheckable(true);
    themeGroup->addAction(m_themeSystemAct);
    connect(m_themeSystemAct, &QAction::triggered, this, [this]() { applyTheme(AppTheme::System); });

    // Вид -> Вид курсора


    m_disableAutoHoverAct = new QAction("Отключить переключение при выходе за пределы образца", this);
    m_disableAutoHoverAct->setCheckable(true);
    m_toggleGroupListAct = new QAction("Панель списка образцов", this);
    m_toggleGroupListAct->setCheckable(true);
    m_toggleGroupListAct->setChecked(true);
    connect(m_toggleGroupListAct, &QAction::toggled, this, [this](bool visible) {
        if (m_groupList) {
            bool hasContent = (m_pixmapItem != nullptr) || (m_groupList->count() > 0);
            m_groupList->setVisible(visible && hasContent);
        }
    });
    m_imageAdjustAct = new QAction(QIcon(":/Images/10.ico"), "Настройка изображения...", this);
    connect(m_imageAdjustAct, &QAction::triggered, this, &MainWindow::openImageAdjustDialog);

    m_useSampleImageAdjAct = new QAction("Применять индивидуальные настройки образцов", this);
    m_useSampleImageAdjAct->setCheckable(true);
    m_useSampleImageAdjAct->setChecked(false);




    m_toggleToolBarAct = new QAction("Панель инструментов", this);
    m_toggleToolBarAct->setCheckable(true);
    m_toggleToolBarAct->setChecked(true);

    m_helpAct = new QAction(style()->standardIcon(QStyle::SP_DialogHelpButton), "Руководство пользователя", this);
    m_helpAct->setShortcut(QKeySequence::HelpContents); // F1
    connect(m_helpAct, &QAction::triggered, this, &MainWindow::showHelpDialog);

    m_aboutAct = new QAction("О программе", this);
    connect(m_aboutAct, &QAction::triggered, this, &MainWindow::showAboutDialog);


    m_checkUpdatesAct = new QAction("Проверить обновления...", this);
    connect(m_checkUpdatesAct, &QAction::triggered, this, [this]() { checkForUpdates(false); });



}


void MainWindow::setupMenuBar()
{
    menuBar()->setNativeMenuBar(false);
    QMenu *fileMenu = menuBar()->addMenu("Файл");
    fileMenu->addAction(m_openAct);
    fileMenu->addSeparator();
    fileMenu->addAction(m_saveAct);
    fileMenu->addAction(m_saveAsAct);
    fileMenu->addSeparator();
    fileMenu->addAction(m_exportPdfAct);
    fileMenu->addSeparator();
    fileMenu->addAction(m_exitAct);



    QMenu *editMenu = menuBar()->addMenu("Правка");
    editMenu->addAction(m_undoAct);
    editMenu->addAction(m_redoAct);

    QMenu *toolsMenu = menuBar()->addMenu("Инструменты");
    m_zoomMenu = toolsMenu->addMenu("Масштаб");

    m_zoomMenu->addAction(m_zoomOutAct);
    m_zoomMenu->addAction(m_zoomInAct);
    m_zoomMenu->addAction(m_resetZoomAct);

    m_radiusMenu = toolsMenu->addMenu("Размер метки");
    m_radiusMenu->addAction(m_radiusDecAct);
    m_radiusMenu->addAction(m_radiusIncAct);

    m_fontMenu = toolsMenu->addMenu("Размер цифры метки");
    m_fontMenu->addAction(m_fontDecAct);
    m_fontMenu->addAction(m_fontIncAct);

    toolsMenu->addSeparator();
    toolsMenu->addAction(m_badgeSettingsAct);
    toolsMenu->addAction(m_calibrateDpiAct);

    QMenu *modeMenu = menuBar()->addMenu("Режим");
    modeMenu->addAction(m_modeMarkAct);
    modeMenu->addAction(m_modePanAct);
    modeMenu->addAction(m_modeAutoAct);
    modeMenu->addAction(m_autoScanSheetAct);
    modeMenu->addSeparator();
    modeMenu->addAction(m_showTemplateAct);
    modeMenu->addAction(m_showBreedsAct);
    modeMenu->addAction(m_clearMarkersAct);
    modeMenu->addAction(m_calcIndicesAct);

    QMenu *viewMenu = menuBar()->addMenu("Вид");
    QMenu *themeMenu = viewMenu->addMenu("Тема");
    themeMenu->addAction(m_themeLightAct);
    themeMenu->addAction(m_themeDarkAct);
    themeMenu->addAction(m_themeSystemAct);

    m_cursorMenu = viewMenu->addMenu("Вид курсора");
    m_cursorCheckBoxes.clear();

    viewMenu->addSeparator();
    viewMenu->addAction(m_imageAdjustAct);
    viewMenu->addAction(m_useSampleImageAdjAct);
    viewMenu->addSeparator();

    auto addCursorMenuItem = [&](int idx, const QString &title, const QString &iconPath) {
        auto *wAct = new QWidgetAction(m_cursorMenu);
        auto *rowWidget = new QWidget(m_cursorMenu);
        auto *rowLayout = new QHBoxLayout(rowWidget);
        rowLayout->setContentsMargins(10, 4, 14, 4);
        rowLayout->setSpacing(10);

        auto *chk = new QCheckBox(title, rowWidget);
        chk->setChecked(m_cursorStyle == idx);
        m_cursorCheckBoxes.append(chk);

        auto *iconLbl = new QLabel(rowWidget);
        iconLbl->setFixedSize(20, 20);
        iconLbl->setAlignment(Qt::AlignCenter);
        if (!iconPath.isEmpty()) {
            QPixmap pm(iconPath);
            if (!pm.isNull()) {
                iconLbl->setPixmap(pm.scaled(18, 18, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            }
        }

        rowLayout->addWidget(chk, 1);
        rowLayout->addWidget(iconLbl, 0);
        wAct->setDefaultWidget(rowWidget);

        connect(chk, &QCheckBox::clicked, this, [this, idx]() {
            applyCursorStyle(idx);
            if (m_cursorMenu) m_cursorMenu->close();
        });

        m_cursorMenu->addAction(wAct);
    };

    addCursorMenuItem(0, "Прицел 1", ":/Images/17.png");
    addCursorMenuItem(1, "Прицел 2", ":/Images/1.cur.png");
    addCursorMenuItem(2, "Прицел 3", ":/Images/2.cur.png");
    addCursorMenuItem(3, "Прицел 4", ":/Images/5.cur.png");
    addCursorMenuItem(4, "Системный", "");

    viewMenu->addSeparator();
    viewMenu->addAction(m_disableAutoHoverAct);
    viewMenu->addAction(m_toggleGroupListAct);
    viewMenu->addAction(m_toggleToolBarAct);


    QMenu *helpMenu = menuBar()->addMenu("Справка");
    helpMenu->addAction(m_helpAct);
    helpMenu->addSeparator();
    helpMenu->addAction(m_checkUpdatesAct);
    helpMenu->addAction(m_aboutAct);



    for (QAction *topAct : menuBar()->actions()) {
        if (QMenu *m = topAct->menu()) {
            m->setSeparatorsCollapsible(false);
            for (QAction *a : m->actions()) {
                a->setVisible(true);
                if (QMenu *sub = a->menu()) {
                    sub->setSeparatorsCollapsible(false);
                    for (QAction *sa : sub->actions()) {
                        sa->setVisible(true);
                    }
                }
            }
        }
    }
}



void MainWindow::setupToolBar()
{
    m_toolBar = addToolBar("Панель инструментов");
    m_toolBar->setMovable(false);
    m_toolBar->setIconSize(QSize(24, 24));

    connect(m_toggleToolBarAct, &QAction::toggled, this, [this](bool visible) {
        if (m_toolBar) {
            int idx = m_tabWidget ? m_tabWidget->currentIndex() : 0;
            m_toolBar->setVisible(idx == 0 && visible);
        }
    });


    // 1. Открыть
    m_toolBar->addAction(m_openAct);
    m_toolBar->addSeparator();

    // 2. Сохранить, Сохранить как
    m_toolBar->addAction(m_saveAct);
    m_toolBar->addAction(m_saveAsAct);
    m_toolBar->addSeparator();

    // 2.1. Отменить, Повторить
    m_toolBar->addAction(m_undoAct);
    m_toolBar->addAction(m_redoAct);
    m_toolBar->addSeparator();


    // 3. Масштаб -, окно масштаба, Масштаб +, Сброс масштаба
    m_toolBar->addAction(m_zoomOutAct);
    m_zoomCombo = new QComboBox(this);
    m_zoomCombo->setEditable(true);
    m_zoomCombo->setFixedWidth(72);
    m_zoomCombo->addItems({"25%", "50%", "75%", "100%", "150%", "200%", "400%", "По окну"});
    m_zoomCombo->setCurrentText("100%");
    connect(m_zoomCombo, &QComboBox::currentIndexChanged, this, &MainWindow::onZoomComboChanged);
    m_toolBar->addWidget(m_zoomCombo);
    m_toolBar->addAction(m_zoomInAct);
    m_toolBar->addAction(m_resetZoomAct);
    m_toolBar->addSeparator();

    // 4. Размер метки -, Размер метки +
    m_toolBar->addAction(m_radiusDecAct);
    m_toolBar->addAction(m_radiusIncAct);
    m_toolBar->addSeparator();

    m_toolBar->addAction(m_fontDecAct);
    m_toolBar->addAction(m_fontIncAct);
    m_toolBar->addSeparator();

    // 5. Бокс выбора количества меток, Показать образец, Таблица эталонов, Удалить все метки
    m_schemeCombo = new QComboBox(this);
    m_schemeCombo->setToolTip("Выбор количества меток (схемы разметки)");
    m_schemeCombo->addItem("3 метки без хоботка", 3);
    m_schemeCombo->addItem("3 метки с хоботком", 5);
    m_schemeCombo->addItem("7 меток без хоботка", 7);
    m_schemeCombo->addItem("7 меток с хоботком", 9);
    m_schemeCombo->addItem("8 меток без хоботка", 8);
    m_schemeCombo->addItem("8 меток с хоботком", 10);
    m_schemeCombo->setCurrentIndex(4);
    connect(m_schemeCombo, &QComboBox::currentIndexChanged, this, &MainWindow::onSchemeChanged);
    m_toolBar->addWidget(m_schemeCombo);

    // Отступ между выбором схемы меток и выбором режима трассировки
    auto *schemeTraceSpacer = new QWidget(this);
    schemeTraceSpacer->setFixedWidth(18);
    m_toolBar->addWidget(schemeTraceSpacer);


    // Выбор режима трассировки (Ручная / По двум точкам / Автоматическая)
    m_traceModeCombo = new QComboBox(this);
    m_traceModeCombo->setToolTip("Выбор режима трассировки меток");
    m_traceModeCombo->addItem("Ручная", 0);
    m_traceModeCombo->addItem("По двум точкам", 1);
    m_traceModeCombo->addItem("Автоматическая", 2);
    m_traceModeCombo->setCurrentIndex(0);
    m_toolBar->addWidget(m_traceModeCombo);

    // Переключатель порога достоверности автоматической расстановки (видим при выборе «Автоматическая трассировка»)
    m_autoConfidenceCombo = new QComboBox(this);
    m_autoConfidenceCombo->setToolTip("Минимальный порог достоверности автоматической расстановки меток");
    m_autoConfidenceCombo->addItem("Высокая (≥ 90%)", 0.90);
    m_autoConfidenceCombo->addItem("Средняя (≥ 50%)", 0.50);
    m_autoConfidenceCombo->addItem("Низкая (все подряд)", 0.00);
    m_autoConfidenceCombo->setCurrentIndex(0);
    m_autoConfidenceAct = m_toolBar->addWidget(m_autoConfidenceCombo);
    m_autoConfidenceAct->setVisible(false);



    m_toolBar->addSeparator();
    m_toolBar->addAction(m_showTemplateAct);
    m_toolBar->addAction(m_showBreedsAct);
    m_toolBar->addAction(m_clearMarkersAct);

    auto *spacer = new QWidget(this);
    spacer->setFixedWidth(24);
    m_toolBar->addWidget(spacer);
    m_toolBar->addAction(m_imageAdjustAct);
    m_toolBar->addAction(m_calcIndicesAct);

    // Растягивающийся отступ в правый край панели инструментов
    auto *rightPushSpacer = new QWidget(this);
    rightPushSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(rightPushSpacer);

    // Программная цветная векторная иконка для автотрассировки (крупное созвездие узлов)
    auto buildAutoTraceIcon = []() -> QIcon {
        QIcon icon;
        const int sizes[2] = { 24, 48 };
        for (int sz : sizes) {
            QPixmap pm(sz, sz);
            pm.fill(Qt::transparent);

            QPainter p(&pm);
            p.setRenderHint(QPainter::Antialiasing, true);
            p.scale(sz / 48.0, sz / 48.0); // Базовая сетка 48x48 во всю ширину кнопки

            // Координаты 8 узлов созвездия, растянутые на всю область кнопки
            const QPointF pts[8] = {
                QPointF(6.5,  14.0), // P1 (опорный левый)
                QPointF(42.0, 14.0), // P2 (опорный правый)
                QPointF(24.0, 18.0), // P3
                QPointF(14.5, 19.5), // P4
                QPointF(21.0, 29.0), // P5
                QPointF(29.5, 31.0), // P6
                QPointF(37.5, 28.0), // P7
                QPointF(22.5, 41.5)  // P8 (нижний)
            };

            // 1. Соединительные линии созвездия (ярко-голубые с тёмной подложкой для читаемости на любой теме)
            const int edges[9][2] = {
                {0, 3}, {3, 2}, {2, 1},
                {3, 4}, {2, 5},
                {4, 5}, {5, 6}, {6, 1},
                {4, 7}
            };

            p.setPen(QPen(QColor(15, 23, 42, 180), 3.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            for (const auto &e : edges) {
                p.drawLine(pts[e[0]], pts[e[1]]);
            }

            p.setPen(QPen(QColor("#38BDF8"), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            for (const auto &e : edges) {
                p.drawLine(pts[e[0]], pts[e[1]]);
            }

            // 2. Крупные контрастные точки-метки
            for (int i = 0; i < 8; ++i) {
                bool isAnchor = (i == 0 || i == 1 || i == 7);
                double r = isAnchor ? 4.4 : 3.8;
                QColor fillCol = isAnchor ? QColor("#F59E0B") : QColor("#EF4444"); // Янтарные опорные и красные узлы

                p.setPen(QPen(QColor("#111827"), 1.6));
                p.setBrush(Qt::white);
                p.drawEllipse(pts[i], r + 0.8, r + 0.8);

                p.setPen(Qt::NoPen);
                p.setBrush(fillCol);
                p.drawEllipse(pts[i], r - 0.5, r - 0.5);
            }

            // 3. Крупная 4-лучевая звезда автопоиска в правом нижнем углу
            QPainterPath star;
            QPointF sc(39.0, 39.0);
            for (int i = 0; i < 8; ++i) {
                double rad = (i % 2 == 0) ? 7.2 : 2.3;
                double ang = qDegreesToRadians(i * 45.0 - 90.0);
                QPointF v(sc.x() + rad * std::cos(ang), sc.y() + rad * std::sin(ang));
                if (i == 0) star.moveTo(v);
                else star.lineTo(v);
            }
            star.closeSubpath();
            p.setPen(QPen(QColor("#111827"), 1.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(QColor("#22C55E"));
            p.drawPath(star);

            icon.addPixmap(pm);
        }
        return icon;
    };


    m_startAutoTraceAct = new QAction(buildAutoTraceIcon(), "Начать трассировку", this);
    m_startAutoTraceAct->setToolTip("Выполнить автоматическую расстановку меток на изображении");
    m_startAutoTraceAct->setVisible(false);
    connect(m_startAutoTraceAct, &QAction::triggered, this, &MainWindow::debugTestRadialAnchorsF6);
    m_toolBar->addAction(m_startAutoTraceAct);



    connect(m_traceModeCombo, &QComboBox::currentIndexChanged, this, [this](int idx) {
        if (m_autoConfidenceAct) {
            m_autoConfidenceAct->setVisible(idx == 2);
            m_autoConfidenceAct->setEnabled(idx == 2 && m_pixmapItem != nullptr);
        }
        if (m_autoConfidenceCombo) {
            m_autoConfidenceCombo->setEnabled(idx == 2 && m_pixmapItem != nullptr);
        }

        if (m_startAutoTraceAct) {
            m_startAutoTraceAct->setVisible(idx == 2);
            m_startAutoTraceAct->setEnabled(idx == 2 && m_pixmapItem != nullptr);
        }

        if (idx == 0) {
            m_autoModeSuppressed = false;
            if (m_modeMarkAct) m_modeMarkAct->setChecked(true);
            setWorkMode(WorkMode::Mark);
        } else if (idx == 1) {
            if (m_modeAutoAct) m_modeAutoAct->setChecked(true);
            setWorkMode(WorkMode::AutoTwoPts);
        } else if (idx == 2) {
            m_autoModeSuppressed = false;
            if (m_modeMarkAct) m_modeMarkAct->setChecked(true);
            setWorkMode(WorkMode::Mark);
            if (m_pixmapItem) {
                setTopConsoleText("Режим: Автоматическая трассировка — нажмите кнопку «Начать трассировку» справа на панели");
            }
        }
        updateZoomActions();
    });

    setupChartsMenuButtons();


}


void MainWindow::onZoomComboChanged(int index)
{
    if (!m_pixmapItem || !m_zoomCombo || !m_view) return;
    const QString text = m_zoomCombo->itemText(index);
    if (text == "По окну") {
        resetZoom();
        return;
    }
    bool ok = false;
    double pct = text.trimmed().remove('%').toDouble(&ok);
    if (ok && pct > 0.0 && pct <= 1500.0) {
        QRectF imgRect = m_pixmapItem->sceneBoundingRect();
        QSizeF vpSize = m_view->viewport()->size();

        double minScale = 0.05;
        if (!imgRect.isEmpty() && !vpSize.isEmpty()) {
            double fitScale = qMin(vpSize.width() / imgRect.width(), vpSize.height() / imgRect.height());
            minScale = qMin(fitScale, 1.0);
        }

        double targetScale = qBound(minScale, pct / 100.0, 15.0);
        m_fitToWindow = (qAbs(targetScale - minScale) < 1e-4);
        m_scale = targetScale;
        applyTransform();
        updateZoomActions();
    }
}

void MainWindow::syncZoomComboText()
{
    if (!m_zoomCombo) return;
    QSignalBlocker b(m_zoomCombo);
    m_zoomCombo->setCurrentText(QString("%1%").arg(qRound(m_scale * 100.0)));
}
void MainWindow::updateGroupList()
{
    if (m_batchMode == BatchMode::Merge) {
        int currentScheme = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;
        bool isThreePointScheme = (currentScheme == 0 || currentScheme == 1);
        if (m_modeAutoAct) {
            m_modeAutoAct->setEnabled(!isThreePointScheme && m_pixmapItem != nullptr);
        }
        if (isThreePointScheme && m_workMode == WorkMode::AutoTwoPts) {
            setWorkMode(WorkMode::Mark);
        }

        recalculateMergedRanges();
        int totalItems = totalMergedSamplesCount();
        m_groupList->clear();
        for (int g = 0; g < totalItems; ++g) {
            auto *item = new QListWidgetItem(QString::number(g + 1));
            item->setTextAlignment(Qt::AlignCenter);
            item->setSizeHint(QSize(44, 20));
            int pgIdx = findMergedPageForGlobalSample(g);
            if (pgIdx >= 0 && !m_mergedPages[pgIdx].hasImage) {
                item->setFlags(Qt::NoItemFlags);
            }
            m_groupList->addItem(item);
        }
        bool showList = (m_toggleGroupListAct && m_toggleGroupListAct->isChecked()) && (totalItems > 0 || m_pixmapItem != nullptr);
        m_groupList->setVisible(showList);

        if (m_currentMergedPageIdx >= 0 && m_currentMergedPageIdx < m_mergedPages.size() && !m_samples.isEmpty()) {
            int activeRow = m_mergedPages[m_currentMergedPageIdx].startSampleIndex + m_samples.size() - 1;
            if (activeRow >= 0 && activeRow < m_groupList->count()) {
                m_groupList->setCurrentRow(activeRow);
            }
        }
        updateSampleBadges();
        updateZoomActions();
        runBackgroundAnalysis();
        updateGroupListHighlights();
        return;
    }

    if (!m_pixmapItem && !m_tpsPoints.isEmpty()) {
        updateZoomActions();
        return;
    }
    int currentScheme = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;
    bool isThreePointScheme = (currentScheme == 0 || currentScheme == 1);
    if (m_modeAutoAct) {
        m_modeAutoAct->setEnabled(!isThreePointScheme && m_pixmapItem != nullptr);
    }
    if (isThreePointScheme && m_workMode == WorkMode::AutoTwoPts) {
        setWorkMode(WorkMode::Mark);
    }
    int expectedItems = m_samples.size();
    while (m_groupList->count() < expectedItems) {
        int nextItemNumber = m_groupList->count() + 1;
        auto *item = new QListWidgetItem(QString::number(nextItemNumber));
        item->setTextAlignment(Qt::AlignCenter);
        item->setSizeHint(QSize(44, 20));
        m_groupList->addItem(item);
        m_groupList->setCurrentRow(m_groupList->count() - 1);
    }
    while (m_groupList->count() > expectedItems) {
        delete m_groupList->takeItem(m_groupList->count() - 1);
    }
    updateSampleBadges();
    updateZoomActions();
    runBackgroundAnalysis();
    updateGroupListHighlights();
}

void MainWindow::setTopConsoleText(const QString &text)
{
    setTopConsoleSections(text, "", "");
}

void MainWindow::setTopConsoleSections(const QString &left, const QString &center, const QString &right)
{
    if (!m_topConsoleLabel) return;

    if (left.isEmpty() && center.isEmpty() && right.isEmpty()) {
        m_topConsoleLabel->clear();
        return;
    }

    auto formatCell = [](const QString &raw) -> QString {
        QString res = raw;
        return res.replace("\n", "<br>");
    };

    auto plainLen = [](const QString &raw) -> int {
        if (raw.isEmpty()) return 0;
        QString plain = raw;
        plain.remove(QRegularExpression("<[^>]*>"));
        plain.replace("&nbsp;", " ");
        int m = 0;
        for (const QString &line : plain.split('\n')) {
            m = qMax(m, line.length());
        }
        return m;
    };

    int lenL = plainLen(left);
    int lenC = plainLen(center);
    int lenR = plainLen(right);

    int wL = 0, wC = 0, wR = 0;
    int total = lenL + lenC + lenR;
    if (total > 0) {
        wL = lenL > 0 ? qMax(10, qRound(100.0 * lenL / total)) : 0;
        wC = lenC > 0 ? qMax(10, qRound(100.0 * lenC / total)) : 0;
        wR = lenR > 0 ? qMax(10, qRound(100.0 * lenR / total)) : 0;

        int sumW = wL + wC + wR;
        if (sumW != 100) {
            if (wL >= wC && wL >= wR && wL > 0) wL += (100 - sumW);
            else if (wC >= wL && wC >= wR && wC > 0) wC += (100 - sumW);
            else if (wR > 0) wR += (100 - sumW);
        }
    }

    QString cells;
    if (wL > 0) {
        cells += QString("<td width='%1%' align='left' valign='middle' style='padding-right: 12px;'>%2</td>")
                .arg(wL).arg(formatCell(left));
    }
    if (wC > 0) {
        cells += QString("<td width='%1%' align='center' valign='middle' style='padding: 0 12px;'>%2</td>")
                .arg(wC).arg(formatCell(center));
    }
    if (wR > 0) {
        cells += QString("<td width='%1%' align='right' valign='middle' style='padding-left: 12px;'>%2</td>")
                .arg(wR).arg(formatCell(right));
    }

    const QString html = QString(
                "<table width='100%' border='0' cellspacing='0' cellpadding='0'>"
                "<tr>%1</tr>"
                "</table>"
                ).arg(cells);

    m_topConsoleLabel->setText(html);
}
void MainWindow::updateTopConsoleIdleStatus()
{
    if (!m_pixmapItem || m_currentImagePath.isEmpty()) {
        setTopConsoleText("");
        return;
    }

    bool isDark = (m_currentTheme == AppTheme::Dark);
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (m_currentTheme == AppTheme::System)
        isDark = (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
#endif
    const QString badgeBg =  isDark ? "#52525B" : "#DCE0E7";//цвет плашки
    const QString badgeFg = isDark ? "#FFFFFF" : "#111111";

    auto badge = [&](const QString &text) -> QString {
        return QString("<span style='background-color: %1; color: %2;'>&nbsp;%3&nbsp;</span>")
                .arg(badgeBg, badgeFg, text.toHtmlEscaped());
    };

    const QString schemeText = m_schemeCombo ? m_schemeCombo->currentText() : QString();
    const QString fileName = QFileInfo(m_currentImagePath).fileName();

    const QString leftHtml = QString("Режим: %1").arg(badge(schemeText));
    const QString centerHtml = QString("Открыт файл: %1").arg(badge(fileName));
    const QString rightHtml = "Нет установленных меток";

    setTopConsoleSections(leftHtml, centerHtml, rightHtml);
}
void MainWindow::updateResultsBottomConsole()
{
    updateBottomConsoleContext();
}


void MainWindow::captureResultsLayoutState()
{
    if (m_resultsSplitter && m_resultsSplitter->width() > 100) {
        if (m_fullscreenResultsTable == 0) {
            m_persistedSplitterState = m_resultsSplitter->saveState();
        } else if (!m_savedSplitterState.isEmpty()) {
            m_persistedSplitterState = m_savedSplitterState;
        }
    }

    if (m_resultsTable && m_resultsTable->columnCount() > 0 && m_resultsTable->rowCount() >= 7) {
        int cols = m_resultsTable->columnCount();
        QVector<int> widths(cols);
        if (m_fullscreenResultsTable == 1 && m_savedLeftColWidths.size() == cols) {
            widths = m_savedLeftColWidths;
        } else {
            for (int c = 0; c < cols; ++c) {
                widths[c] = m_resultsTable->columnWidth(c);
            }
        }
        m_persistedLeftColWidths[cols] = widths;

        m_persistedLeftHeaderH = m_resultsTable->rowHeight(0);
        int totalR = m_resultsTable->rowCount();
        m_persistedLeftFooterH.resize(6);
        for (int i = 0; i < 6; ++i) {
            m_persistedLeftFooterH[i] = m_resultsTable->rowHeight(totalR - 6 + i);
        }
    }

    if (m_kartashevTable && m_kartashevTable->columnCount() == 3 && m_kartashevTable->rowCount() == 11) {
        if (m_fullscreenResultsTable == 2 && m_savedRightColWidths.size() == 3) {
            m_persistedRightColWidths = m_savedRightColWidths;
        } else {
            for (int c = 0; c < 3; ++c) {
                m_persistedRightColWidths[c] = m_kartashevTable->columnWidth(c);
            }
        }
        for (int r = 0; r < 11; ++r) {
            m_persistedRightRowHeights[r] = m_kartashevTable->rowHeight(r);
        }
    }
}

void MainWindow::toggleResultsTableFullscreen(int tableIndex)
{
    if (!m_resultsSplitter || !m_leftResWidget || !m_rightResWidget) return;

    auto fitTableColumnsToWidth = [](QTableWidget *tbl, const QVector<int> &baseWidths) {
        if (!tbl || tbl->columnCount() == 0 || baseWidths.size() != tbl->columnCount()) return;
        int targetW = tbl->viewport()->width();
        if (targetW <= 50) return;

        int sumBase = 0;
        for (int w : baseWidths) sumBase += w;
        if (sumBase <= 0) return;

        int usedW = 0;
        for (int c = 0; c < tbl->columnCount(); ++c) {
            if (c == tbl->columnCount() - 1) {
                tbl->setColumnWidth(c, qMax(40, targetW - usedW));
            } else {
                int newW = qMax(40, qRound(static_cast<double>(baseWidths[c]) * targetW / sumBase));
                tbl->setColumnWidth(c, newW);
                usedW += newW;
            }
        }
    };

    if (m_fullscreenResultsTable == 0) {
        m_savedSplitterState = m_resultsSplitter->saveState();
        m_fullscreenResultsTable = tableIndex;

        // Сохраняем текущие ширины столбцов обеих таблиц
        m_savedLeftColWidths.clear();
        if (m_resultsTable) {
            for (int c = 0; c < m_resultsTable->columnCount(); ++c) {
                m_savedLeftColWidths.append(m_resultsTable->columnWidth(c));
            }
        }
        m_savedRightColWidths.clear();
        if (m_kartashevTable) {
            for (int c = 0; c < m_kartashevTable->columnCount(); ++c) {
                m_savedRightColWidths.append(m_kartashevTable->columnWidth(c));
            }
        }

        if (tableIndex == 1) {
            m_rightResWidget->setVisible(false);
            m_leftResWidget->setVisible(true);
            QTimer::singleShot(0, this, [this]() {
                fitResultsTablesToSplitter();
            });
        }
        else if (tableIndex == 2) {
            m_leftResWidget->setVisible(false);
            m_rightResWidget->setVisible(true);
            if (m_kartashevGauge) m_kartashevGauge->setVisible(true);
            QTimer::singleShot(0, this, [this, fitTableColumnsToWidth]() {
                fitTableColumnsToWidth(m_kartashevTable, m_savedRightColWidths);
            });
        }
    } else {
        int prevMode = m_fullscreenResultsTable;
        m_fullscreenResultsTable = 0;
        m_leftResWidget->setVisible(true);
        m_rightResWidget->setVisible(true);
        if (m_kartashevGauge) m_kartashevGauge->setVisible(true);

        if (!m_savedSplitterState.isEmpty()) {
            m_resultsSplitter->restoreState(m_savedSplitterState);
        }

        // Восстанавливаем исходные ширины столбцов
        if (prevMode == 1 && m_resultsTable && m_savedLeftColWidths.size() == m_resultsTable->columnCount()) {
            for (int c = 0; c < m_resultsTable->columnCount(); ++c) {
                m_resultsTable->setColumnWidth(c, m_savedLeftColWidths[c]);
            }
        } else if (prevMode == 2 && m_kartashevTable && m_savedRightColWidths.size() == m_kartashevTable->columnCount()) {
            for (int c = 0; c < m_kartashevTable->columnCount(); ++c) {
                m_kartashevTable->setColumnWidth(c, m_savedRightColWidths[c]);
            }
        }QTimer::singleShot(0, this, [this]() { fitResultsTablesToSplitter(); });
    }

    updateResultsBottomConsole();
}
void MainWindow::fitResultsTablesToSplitter()
{
    // Левая таблица: меняется только последний столбец («Предполагаемая порода»), остальные фиксированы (меняются только руками)
    if (m_leftResWidget && m_leftResWidget->isVisible() && m_resultsTable && m_resultsTable->columnCount() > 0) {
        int targetW = m_resultsTable->viewport()->width();
        int cols = m_resultsTable->columnCount();
        if (targetW > 40) {
            int fixedSum = 0;
            for (int c = 0; c < cols - 1; ++c) {
                fixedSum += m_resultsTable->columnWidth(c);
            }
            int lastColW = qMax(60, targetW - fixedSum);
            if (m_resultsTable->columnWidth(cols - 1) != lastColW) {
                m_resultsTable->setColumnWidth(cols - 1, lastColW);
            }
        }
    }

    // Правая таблица: пропорциональный подгон всех столбцов под ширину правой панели
    if (m_rightResWidget && m_rightResWidget->isVisible() && m_kartashevTable && m_kartashevTable->columnCount() > 0) {
        int targetW = m_kartashevTable->viewport()->width();
        int cols = m_kartashevTable->columnCount();
        if (targetW > 40) {
            int sumCur = 0;
            QVector<int> curWidths(cols);
            for (int c = 0; c < cols; ++c) {
                curWidths[c] = qMax(16, m_kartashevTable->columnWidth(c));
                sumCur += curWidths[c];
            }
            if (sumCur > 0 && qAbs(sumCur - targetW) > 1) {
                int usedW = 0;
                for (int c = 0; c < cols; ++c) {
                    if (c == cols - 1) {
                        m_kartashevTable->setColumnWidth(c, qMax(16, targetW - usedW));
                    } else {
                        int newW = qMax(16, qRound(static_cast<double>(curWidths[c]) * targetW / sumCur));
                        m_kartashevTable->setColumnWidth(c, newW);
                        usedW += newW;
                    }
                }
            }
        }
    }
}




void MainWindow::setBottomConsoleText(const QString &text)
{
    setBottomConsoleSections(text, "", "");
}

void MainWindow::updateBottomConsoleFileStatus(const QString &openedFilePath, const QString &linkedImagePath, bool imageLoaded)
{
    bool isDark = (m_currentTheme == AppTheme::Dark);
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (m_currentTheme == AppTheme::System)
        isDark = (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
#endif
    const QString badgeBg =  isDark ? "#52525B" : "#DCE0E7";//цвет плашки
    const QString badgeFg = isDark ? "#FFFFFF" : "#111111";

    auto badge = [&](const QString &text) -> QString {
        return QString("<span style='background-color: %1; color: %2;'>&nbsp;%3&nbsp;</span>")
                .arg(badgeBg, badgeFg, text.toHtmlEscaped());
    };

    const QString openedName = QFileInfo(openedFilePath).fileName();
    const bool isDirectImage = (openedFilePath == linkedImagePath);

    const QString modeHtml = QString("Режим: %1").arg(badge("Обработка отдельного файла"));
    const QString leftHtml = isDirectImage
            ? QString("%1.&nbsp; Открыт графический файл: %2").arg(modeHtml, badge(openedName))
            : QString("%1.&nbsp; Открыт файл: %2").arg(modeHtml, badge(openedName));

    if (!imageLoaded) {
        setBottomConsoleSections(leftHtml, badge("Графический файл не найден"), "");
        return;
    }

    const QString centerHtml = isDirectImage
            ? ""
            : QString("Графический файл: %1").arg(badge(QFileInfo(linkedImagePath).fileName()));

    const QString rightHtml = (m_imageDpiX > 0.0)
            ? QString("Разрешение графического файла (%1×%2 dpi)")
              .arg(qRound(m_imageDpiX))
              .arg(qRound(m_imageDpiY))
            : "Разрешение графического файла (DPI не задан)";

    setBottomConsoleSections(leftHtml, centerHtml, rightHtml);
}


void MainWindow::updateSampleBadges()
{
    updateSampleContours();
    auto clearBadgeList = [&](QVector<SampleBadgeItem *> &list) {
        for (SampleBadgeItem *b : list) {
            if (b) {
                m_scene->removeItem(b);
                delete b;
            }
        }
        list.clear();
    };
    clearBadgeList(m_wingBadges);
    clearBadgeList(m_probBadges);

    if (!m_pixmapItem || m_samples.isEmpty()) return;

    int wingPts = expectedWingCount();
    bool hasProb = currentSchemeHasProboscis();
    auto wingShapeType = (m_wingBadgeShape == 1) ? SampleBadgeItem::Circle : SampleBadgeItem::Hexagon;
    auto probShapeType = (m_probBadgeShape == 1) ? SampleBadgeItem::Circle : SampleBadgeItem::Hexagon;

    int sampleOffset = (m_batchMode == BatchMode::Merge && m_currentMergedPageIdx >= 0 && m_currentMergedPageIdx < m_mergedPages.size())
            ? m_mergedPages[m_currentMergedPageIdx].startSampleIndex
            : 0;
    for (int s = 0; s < m_samples.size(); ++s) {
        SampleGroup &grp = m_samples[s];
        int sampleIndex = sampleOffset + s + 1;


        bool wingComplete = (grp.activeWingCount() == wingPts && grp.wingMarkers.size() == wingPts);
        bool keepWingBadgeWithProb = (hasProb && grp.activeProbCount() > 0);

        if (wingComplete || keepWingBadgeWithProb) {
            QPointF baseWingPos;
            if (wingComplete && grp.wingMarkers[0] && grp.wingMarkers[1] && grp.wingMarkers[2]) {
                if (wingPts == 3) {
                    // В 3-точечной схеме (P5, P6, P7) восстанавливаем положение центра крыла
                    // по опорному треугольнику P5–P6–P7 (совпадает с серединой P2–P7 в 8-точечной схеме)
                    QPointF p5 = grp.wingMarkers[0]->pos();
                    QPointF p6 = grp.wingMarkers[1]->pos();
                    QPointF p7 = grp.wingMarkers[2]->pos();

                    QPointF v57 = p7 - p5;
                    double len57 = std::hypot(v57.x(), v57.y());
                    if (len57 > 1e-6) {
                        QPointF dir57 = v57 / len57;
                        QPointF norm57(-dir57.y(), dir57.x());
                        // Ориентируем нормаль в сторону, противоположную вершине P6 (вверх крыла)
                        if (QPointF::dotProduct(p6 - p5, norm57) > 0.0) {
                            norm57 = -norm57;
                        }
                        baseWingPos = p7 + dir57 * (len57 * 0.65) + norm57 * (len57 * 0.58);
                    } else {
                        baseWingPos = p7;
                    }
                } else if (wingPts == 7) {
                    baseWingPos = (grp.wingMarkers[1]->pos() + grp.wingMarkers[5]->pos()) * 0.5;
                } else {
                    baseWingPos = (grp.wingMarkers[1]->pos() + grp.wingMarkers[6]->pos()) * 0.5;
                }
                grp.lastWingBadgePos = baseWingPos;
                grp.hasLastWingPos = true;
            } else if (grp.hasLastWingPos) {

                baseWingPos = grp.lastWingBadgePos;
            } else {
                MarkerItem *firstProb = (grp.probMarkers.size() > 0 && grp.probMarkers[0]) ? grp.probMarkers[0]
                                                                                             : ((grp.probMarkers.size() > 1) ? grp.probMarkers[1] : nullptr);
                baseWingPos = firstProb ? (firstProb->pos() - QPointF(0, 40)) : QPointF(0, 0);
            }

            QPointF wingBadgePos = baseWingPos + QPointF(m_wingBadgeOffsetX, m_wingBadgeOffsetY);
            auto *wingBadge = new SampleBadgeItem(sampleIndex, wingShapeType, m_wingBadgeRadius, m_wingBadgeFontSize,
                                                  m_wingBadgeFillColor, m_wingBadgeBorderColor, m_wingBadgeTextColor);
            wingBadge->setOpacity(qBound(0.1, m_wingBadgeOpacity / 100.0, 1.0));
            wingBadge->setPos(wingBadgePos);
            m_scene->addItem(wingBadge);
            m_wingBadges.append(wingBadge);
        } else {
            m_wingBadges.append(nullptr);
        }

        if (hasProb && grp.probMarkers.size() == 2 && grp.probMarkers[0] && grp.probMarkers[1]) {
            QPointF p9 = grp.probMarkers[0]->pos();
            QPointF p10 = grp.probMarkers[1]->pos();
            QPointF v910 = p10 - p9;
            double len910 = std::hypot(v910.x(), v910.y());

            double t = qBound(0.0, m_probPosPercent / 100.0, 1.0);
            QPointF baseProbPos = p9 + v910 * t;

            if (len910 > 20.0 && !m_cachedGrayImage.isNull()) {
                int imgW = m_cachedGrayImage.width();
                int imgH = m_cachedGrayImage.height();
                QPointF perp(-v910.y() / len910, v910.x() / len910);

                int scanHalf = qBound(12, qRound(len910 * 0.08), 45);
                double sumW = 0.0;
                double sumOff = 0.0;

                for (int off = -scanHalf; off <= scanHalf; ++off) {
                    QPointF pt = baseProbPos + perp * off;
                    int ix = qRound(pt.x());
                    int iy = qRound(pt.y());
                    if (ix >= 0 && ix < imgW && iy >= 0 && iy < imgH) {
                        int gray = m_cachedGrayImage.constScanLine(iy)[ix];
                        if (gray < 145) {
                            double w = 145.0 - gray;
                            sumW += w;
                            sumOff += off * w;
                        }
                    }
                }
                if (sumW > 0.0) {
                    baseProbPos += perp * (sumOff / sumW);
                }
            }

            QPointF probBadgePos = baseProbPos + QPointF(m_probBadgeOffsetX, m_probBadgeOffsetY);
            auto *probBadge = new SampleBadgeItem(sampleIndex, probShapeType, m_probBadgeRadius, m_probBadgeFontSize,
                                                  m_probBadgeFillColor, m_probBadgeBorderColor, m_probBadgeTextColor);
            probBadge->setOpacity(qBound(0.1, m_probBadgeOpacity / 100.0, 1.0));
            probBadge->setPos(probBadgePos);
            m_scene->addItem(probBadge);
            m_probBadges.append(probBadge);
        }
    }
}

void MainWindow::onSchemeChanged(int newSchemeIdx)
{
    int oldSchemeIdx = m_prevSchemeIdx;
    m_prevSchemeIdx = newSchemeIdx;
    updateTemplateDialog();
    if (newSchemeIdx < 0 || newSchemeIdx == oldSchemeIdx) {
        updateGroupList();
        return;
    }

    if (m_markers.isEmpty()) {
        updateGroupList();
        if (m_pixmapItem && m_workMode == WorkMode::Mark) {
            updateTopConsoleIdleStatus();
        }
        if (m_pixmapItem && m_autoDetectDpi && m_imageDpiX <= 0.0 && currentSchemeHasProboscis()) {
            promptMissingDpiDialog();
        }
        return;
    }


    auto getSchemeInfo = [](int idx, int &step, int &wingPts, bool &hasProb) {
        switch (idx) {
        case 0: step = 3;  wingPts = 3; hasProb = false; break;
        case 1: step = 5;  wingPts = 3; hasProb = true;  break;
        case 2: step = 7;  wingPts = 7; hasProb = false; break;
        case 3: step = 9;  wingPts = 7; hasProb = true;  break;
        case 4: step = 8;  wingPts = 8; hasProb = false; break;
        case 5: step = 10; wingPts = 8; hasProb = true;  break;
        default: step = 8; wingPts = 8; hasProb = false; break;
        }
    };

    int oldStep = 8, oldWing = 8;
    bool oldProb = false;
    getSchemeInfo(oldSchemeIdx, oldStep, oldWing, oldProb);

    int newStep = 8, newWing = 8;
    bool newProb = false;
    getSchemeInfo(newSchemeIdx, newStep, newWing, newProb);

    if (oldWing == 3 && newWing > 3) {
        QMessageBox::information(
                    this,
                    "Смена схемы меток",
                    "Автоматический переход со схемы на 3 метки к схемам на 7 или 8 меток недоступен.\n\n"
                    "Очистите текущие метки (Ctrl+Del) и выполните разметку в ручном режиме (1) "
                    "или авторасстановкой по 2 опорным точкам (3)."
                    );
        QSignalBlocker blocker(m_schemeCombo);
        m_schemeCombo->setCurrentIndex(oldSchemeIdx);
        m_prevSchemeIdx = oldSchemeIdx;
        updateTemplateDialog();
        return;
    }
    int incompleteSamplesCount = 0;
    for (int s = 0; s < m_samples.size(); ++s) {
        if (isSampleIncomplete(s)) {
            incompleteSamplesCount++;
        }
    }
    if (incompleteSamplesCount > 0) {
        auto ans = QMessageBox::question(
            this,
            "Смена схемы меток",
            QString("На изображении есть неполные образцы (%1 шт.), которые будут удалены при конвертации схемы.\n\n"
                    "Продолжить смену схемы?")
            .arg(incompleteSamplesCount),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );
        if (ans != QMessageBox::Yes) {
            QSignalBlocker blocker(m_schemeCombo);
            m_schemeCombo->setCurrentIndex(oldSchemeIdx);
            m_prevSchemeIdx = oldSchemeIdx;
            updateTemplateDialog();
            return;
        }
    }

    UndoSnapshot beforeSchemeSnap;
    beforeSchemeSnap.schemeIndex = oldSchemeIdx;
    beforeSchemeSnap.samples.reserve(m_samples.size());
    for (const SampleGroup &grp : m_samples) {
        UndoSampleState st;
        st.lastWingBadgePos = grp.lastWingBadgePos;
        st.hasLastWingPos = grp.hasLastWingPos;
        st.wingPts.resize(grp.wingMarkers.size());
        st.hasWingPt.resize(grp.wingMarkers.size(), false);
        for (int i = 0; i < grp.wingMarkers.size(); ++i) {
            if (grp.wingMarkers[i]) {
                st.wingPts[i] = grp.wingMarkers[i]->pos();
                st.hasWingPt[i] = true;
            }
        }
        st.probPts.resize(grp.probMarkers.size());
        st.hasProbPt.resize(grp.probMarkers.size(), false);
        for (int j = 0; j < grp.probMarkers.size(); ++j) {
            if (grp.probMarkers[j]) {
                st.probPts[j] = grp.probMarkers[j]->pos();
                st.hasProbPt[j] = true;
            }
        }
        beforeSchemeSnap.samples.append(st);
    }
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    const double uRef[8] = { 0.0000, 1.0000, 0.4155, 0.2350, 0.4165, 0.5580, 0.6450, 0.4650 };
    const double vRef[8] = { 0.0000, 0.0000, 0.0680, 0.0820, 0.2580, 0.3260, 0.3120, 0.5420 };



    QVector<QPointF> allOldPoints;
    allOldPoints.reserve(m_markers.size());
    for (MarkerItem *m : m_markers) {
        allOldPoints.append(m->pos());
    }

    int fullGroups = allOldPoints.size() / oldStep;
    QVector<QPointF> rebuiltPoints;
    QVector<bool> hasRebuiltProb(fullGroups, false);
    rebuiltPoints.reserve(fullGroups * newStep);

    for (int g = 0; g < fullGroups; ++g) {

        int base = g * oldStep;
        QPointF slot[10];
        bool hasSlot[10] = { false };

        if (oldWing == 3) {
            slot[4] = allOldPoints[base + 0]; hasSlot[4] = true;
            slot[5] = allOldPoints[base + 1]; hasSlot[5] = true;
            slot[6] = allOldPoints[base + 2]; hasSlot[6] = true;
        } else if (oldWing == 7) {
            slot[0] = allOldPoints[base + 0]; hasSlot[0] = true;
            slot[1] = allOldPoints[base + 1]; hasSlot[1] = true;
            slot[2] = allOldPoints[base + 2]; hasSlot[2] = true;
            slot[4] = allOldPoints[base + 3]; hasSlot[4] = true;
            slot[5] = allOldPoints[base + 4]; hasSlot[5] = true;
            slot[6] = allOldPoints[base + 5]; hasSlot[6] = true;
            slot[7] = allOldPoints[base + 6]; hasSlot[7] = true;
        } else {
            for (int k = 0; k < 8; ++k) {
                slot[k] = allOldPoints[base + k];
                hasSlot[k] = true;
            }
        }
        if (oldProb) {
            slot[8] = allOldPoints[base + oldWing + 0]; hasSlot[8] = true;
            slot[9] = allOldPoints[base + oldWing + 1]; hasSlot[9] = true;
        }

        if (newWing == 8 && !hasSlot[3] && hasSlot[0] && hasSlot[2]) {
            QPointF v13 = slot[2] - slot[0];
            double len13 = std::hypot(v13.x(), v13.y());
            QPointF dir13 = (len13 > 1e-6) ? (v13 / len13) : QPointF(1.0, 0.0);
            QPointF norm13(-dir13.y(), dir13.x());
            QPointF estP4 = slot[0] + v13 * 0.44 + norm13 * (len13 * 0.085);
            if (!m_cachedGrayImage.isNull() && len13 > 15.0) {
                int rSearch = qBound(4, qRound(len13 * 0.045), 24);
                int cx = qRound(estP4.x());
                int cy = qRound(estP4.y());
                double bestVal = -1.0;
                QPointF bestPt = estP4;
                for (int dy = -rSearch; dy <= rSearch; ++dy) {
                    int y = cy + dy;
                    if (y < 0 || y >= m_cachedGrayImage.height()) continue;
                    const uchar *line = m_cachedGrayImage.constScanLine(y);
                    for (int dx = -rSearch; dx <= rSearch; ++dx) {
                        int x = cx + dx;
                        if (x < 0 || x >= m_cachedGrayImage.width()) continue;
                        double distSq = dx * dx + dy * dy;
                        if (distSq > rSearch * rSearch) continue;
                        double darkness = 255.0 - line[x];
                        double prox = std::exp(-distSq / (2.0 * rSearch * rSearch * 0.45));
                        double score = darkness * prox;
                        if (score > bestVal) {
                            bestVal = score;
                            bestPt = QPointF(x, y);
                        }
                    }
                }
                estP4 = bestPt;
            }
            slot[3] = estP4;
            hasSlot[3] = true;
        }
        if (newProb && (!hasSlot[8] || !hasSlot[9])) {
            QPointF estP1 = slot[0];
            QPointF estP2 = slot[1];
            if (!hasSlot[0] && hasSlot[4] && hasSlot[5]) {
                QPointF v56 = slot[5] - slot[4];
                double len56 = std::hypot(v56.x(), v56.y());
                double refDist56 = std::hypot(uRef[5] - uRef[4], vRef[5] - vRef[4]);
                double estLen12 = (refDist56 > 1e-6) ? (len56 / refDist56) : 300.0;
                double rot = std::atan2(v56.y(), v56.x()) - std::atan2(vRef[5] - vRef[4], uRef[5] - uRef[4]);
                QPointF ex(std::cos(rot), std::sin(rot));
                QPointF ey(-ex.y(), ex.x());
                estP1 = slot[4] - ex * (estLen12 * uRef[4]) - ey * (estLen12 * vRef[4]);
                estP2 = estP1 + ex * estLen12;
            }
            QPointF rawVec12 = estP2 - estP1;
            double rawLen12 = std::hypot(rawVec12.x(), rawVec12.y());
            QPointF ey = (rawLen12 > 1e-6) ? QPointF(-rawVec12.y() / rawLen12, rawVec12.x() / rawLen12) : QPointF(0.0, 1.0);
            QPointF probStart, probEnd;
            bool probDetected = false;
            if (m_pixmapItem && rawLen12 >= 15.0) {
                QVector<QPointF> estWing8(8);
                QPointF ex = rawVec12 / rawLen12;
                for (int k = 0; k < 8; ++k) {
                    estWing8[k] = estP1 + ex * (rawLen12 * uRef[k]) + ey * (rawLen12 * vRef[k]);
                }
                int foundPx = 0;
                probDetected = detectSingleProboscisForWing(estWing8, probStart, probEnd, foundPx);
            }
            if (probDetected) {
                slot[8] = probStart; hasSlot[8] = true;
                slot[9] = probEnd;   hasSlot[9] = true;
            }
        }
        if (newWing == 3) {
            rebuiltPoints << slot[4] << slot[5] << slot[6];
        } else if (newWing == 7) {
            rebuiltPoints << slot[0] << slot[1] << slot[2]
                             << slot[4] << slot[5] << slot[6] << slot[7];
        } else {
            for (int k = 0; k < 8; ++k) {
                rebuiltPoints << slot[k];
            }
        }
        if (newProb && hasSlot[8] && hasSlot[9]) {
            rebuiltPoints << slot[8] << slot[9];
            hasRebuiltProb[g] = true;
        }
    }


    while (m_markers.size() > rebuiltPoints.size()) {
        MarkerItem *last = m_markers.takeLast();
        m_scene->removeItem(last);
        delete last;
    }
    for (int i = 0; i < m_markers.size(); ++i) {
        m_markers[i]->setPos(rebuiltPoints[i]);
        m_markers[i]->setNumber(i + 1);
    }
    QPointF offset(m_markerOffsetX, m_markerOffsetY);
    for (int i = m_markers.size(); i < rebuiltPoints.size(); ++i) {
        auto *marker = new MarkerItem(i + 1, m_markerRadius, m_markerFontSize, offset);
        marker->setPos(rebuiltPoints[i]);
        m_scene->addItem(marker);
        m_markers.append(marker);
    }

    m_samples.clear();
    int cursor = 0;
    for (int g = 0; g < fullGroups; ++g) {
        SampleGroup grp;
        ensureSampleSlots(grp);
        for (int k = 0; k < newWing; ++k) {
            grp.wingMarkers[k] = m_markers[cursor++];
        }
        if (newProb && hasRebuiltProb[g]) {
            grp.probMarkers[0] = m_markers[cursor++];
            grp.probMarkers[1] = m_markers[cursor++];
        }
        m_samples.append(grp);
    }


    rebuildMarkerNumbers();
    pushUndoSnapshot(beforeSchemeSnap);
    setWorkMode(m_workMode);
    updateGroupList();

    setFileDirty(true);
    hideAnalysisTabs();
    if (m_batchMode == BatchMode::Merge) {
        syncCurrentPageToMergedData();
    } else if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
        syncCurrentInnerPageToSeparateData();
    }

    if (m_markers.isEmpty() && m_pixmapItem && m_workMode == WorkMode::Mark) {

        updateTopConsoleIdleStatus();
    } else {
        setTopConsoleText(QString("Схема изменена на «%1»: образцов %2, всего меток %3")
                          .arg(m_schemeCombo->currentText())
                          .arg(fullGroups)
                          .arg(m_markers.size()));
    }
    updateTopConsoleForSample(-1);
    if (m_pixmapItem && m_autoDetectDpi && m_imageDpiX <= 0.0 && currentSchemeHasProboscis()) {
        promptMissingDpiDialog();
    }

}

void MainWindow::setWorkMode(WorkMode mode)
{
    if (mode != WorkMode::Mark) {
        m_autoModeSuppressed = false;
    }

    int schemeIdx = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;
    bool isThreePointScheme = (schemeIdx == 0 || schemeIdx == 1);
    if (isThreePointScheme && mode == WorkMode::AutoTwoPts) {
        mode = WorkMode::Mark;
        if (m_pixmapItem) {
            setTopConsoleText("Авторасстановка по 2 точкам недоступна для схем на 3 метки. Включён ручной режим.");
        }
    }
    if (mode == WorkMode::AutoTwoPts && m_pixmapItem && m_view && m_view->viewport()) {
        QPoint vpPos = m_view->viewport()->mapFromGlobal(QCursor::pos());
        if (m_view->viewport()->rect().contains(vpPos)) {
            QPointF scenePos = m_view->mapToScene(vpPos);
            for (int s = 0; s < m_samples.size(); ++s) {
                if (isSampleIncomplete(s) &&
                    (m_samples[s].wingContour.containsPoint(scenePos, Qt::OddEvenFill) ||
                     m_samples[s].probContour.containsPoint(scenePos, Qt::OddEvenFill))) {
                    m_hoveredIncompleteSample = s;
                    m_autoModeSuppressed = true;
                    if (m_modeAutoAct) m_modeAutoAct->setEnabled(false);
                    if (m_modeMarkAct) m_modeMarkAct->setChecked(true);
                    mode = WorkMode::Mark;
                    break;
                }
            }
        }
    }

    m_workMode = mode;
    m_hasFirstAnchor = false;
    if (m_anchorPreviewItem) {
        m_anchorPreviewItem->setVisible(false);
    }

    bool canMoveMarkers = (m_workMode == WorkMode::Mark || m_workMode == WorkMode::AutoTwoPts);
    for (MarkerItem *marker : m_markers) {
        marker->setFlag(QGraphicsItem::ItemIsMovable, canMoveMarkers);
        marker->setCursor(Qt::ArrowCursor);
        marker->setAcceptedMouseButtons(canMoveMarkers ? Qt::AllButtons : Qt::RightButton);
    }

    applyCursorStyle(m_cursorStyle);
    if (!m_pixmapItem) {
        setTopConsoleText("");
        return;
    }
    if (m_workMode == WorkMode::Pan) {
        setTopConsoleText("Режим: Перемещение холста (перетаскивайте ЛКМ, Esc — ручная разметка)");
    } else if (m_workMode == WorkMode::AutoTwoPts) {
        setTopConsoleText("Авторасстановка (1/2): кликните 1-ю опорную точку — левый узел P1");
    } else if (m_workMode == WorkMode::CalibrateDpi) {
        setTopConsoleText("Калибровка DPI (1/2): кликните начальную точку эталонного отрезка (например, на шкале линейки)");
    } else {
        if (m_markers.isEmpty()) {
            updateTopConsoleIdleStatus();
        } else {
            setTopConsoleText("Режим: Ручная разметка (ЛКМ — новая метка, ПКМ — удалить, Ctrl+ЛКМ — холст)");
        }
    }
    if (m_traceModeCombo) {
        QSignalBlocker b(m_traceModeCombo);
        if (mode == WorkMode::AutoTwoPts) {
            m_traceModeCombo->setCurrentIndex(1);
        } else if (mode == WorkMode::Mark && m_traceModeCombo->currentIndex() == 1) {
            m_traceModeCombo->setCurrentIndex(0);
        }
        bool isAutoMode = (m_traceModeCombo->currentIndex() == 2);
        if (m_autoConfidenceAct) {
            m_autoConfidenceAct->setVisible(isAutoMode);
        }

        if (m_startAutoTraceAct) {
            m_startAutoTraceAct->setVisible(isAutoMode);
        }

    }

}
bool MainWindow::isPointInsideCompletedPart(const QPointF &scenePos, int *outSampleIdx) const
{
    if (outSampleIdx) *outSampleIdx = -1;
    int wingReq = expectedWingCount();
    bool hasProb = currentSchemeHasProboscis();

    for (int s = 0; s < m_samples.size(); ++s) {
        const SampleGroup &grp = m_samples[s];
        bool wingComplete = (grp.activeWingCount() == wingReq);
        bool probComplete = (hasProb && grp.activeProbCount() == 2);

        if (wingComplete && !grp.wingContour.isEmpty() &&
                grp.wingContour.containsPoint(scenePos, Qt::OddEvenFill)) {
            if (outSampleIdx) *outSampleIdx = s;
            return true;
        }
        if (probComplete && !grp.probContour.isEmpty() &&
                grp.probContour.containsPoint(scenePos, Qt::OddEvenFill)) {
            if (outSampleIdx) *outSampleIdx = s;
            return true;
        }
    }
    return false;
}

void MainWindow::openFilesDialog()
{
    QFileDialog dialog(this, "Открыть файл", m_lastOpenDir);
    dialog.setOption(QFileDialog::DontUseNativeDialog, true);
    dialog.setFileMode(QFileDialog::ExistingFiles);
    dialog.setNameFilter(
                "Все поддерживаемые (*.png *.jpg *.jpeg *.bmp *.webp *.gif *.tif *.tiff *.amp *.aek *.tps);;"
                "Изображения (*.png *.jpg *.jpeg *.bmp *.webp *.gif *.tif *.tiff);;"
                "Файлы разметки AMP (*.amp);;"
                "Файлы AEK (*.aek);;"
                "Файлы TPS (*.tps);;"
                "Все файлы (*)"
                );
    dialog.setLabelText(QFileDialog::LookIn, "Папка:");
    dialog.setLabelText(QFileDialog::FileName, "Имя файла:");
    dialog.setLabelText(QFileDialog::FileType, "Тип файлов:");
    dialog.setLabelText(QFileDialog::Accept, "Открыть");
    dialog.setLabelText(QFileDialog::Reject, "Отмена");

    if (dialog.exec() == QDialog::Accepted) {
        const QStringList files = dialog.selectedFiles();
        if (files.isEmpty()) return;
        handleSelectedFiles(files);
    }

}


void MainWindow::loadImageFromPath(const QString &imagePath)
{
    if (imagePath.isEmpty() || QImageReader::imageFormat(imagePath).isEmpty()) {
        setTopConsoleSections("", "<i><font color='red'>ДАННЫЙ ФАЙЛ НЕ ПОДДЕРЖИВАЕТСЯ!</font></i>", "");
        return;
    }
    QImage image(imagePath);
    if (!image.isNull()) {
        m_currentAmpPath.clear();
        m_currentImagePath = imagePath;
        m_currentOpenedFilePath = imagePath;
        m_tpsPoints.clear();

        clearUndoHistory();
        m_wingBadges.clear();
        m_probBadges.clear();
        m_samples.clear();
        m_markers.clear();
        m_groupList->clear();
        m_scene->clear();

        m_placeholderPixmapItem = nullptr;

        m_hasFirstAnchor = false;
        m_anchorPreviewItem = nullptr;
        m_selectedMarkers.clear();
        m_selectionRectItem = nullptr;
        m_isSelectingRect = false;

        int dpmX = image.dotsPerMeterX();
        int dpmY = image.dotsPerMeterY();
        double rawDpiX = (dpmX > 0) ? (dpmX * 0.0254) : 0.0;
        double rawDpiY = (dpmY > 0) ? (dpmY * 0.0254) : 0.0;

        // 96x96 dpi — это дефолтное экранное разрешение Qt/Windows при отсутствии метаданных DPI в файле
        bool isDefaultScreenDpi = (qRound(rawDpiX) == 96 && qRound(rawDpiY) == 96);
        if (rawDpiX > 0.0 && rawDpiY > 0.0 && !isDefaultScreenDpi) {
            m_fileDetectedDpiX = rawDpiX;
            m_fileDetectedDpiY = rawDpiY;
        } else {
            m_fileDetectedDpiX = 0.0;
            m_fileDetectedDpiY = 0.0;
        }
        applyEffectiveDpi();
        m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

        m_pixmapItem = m_scene->addPixmap(QPixmap::fromImage(image));
        m_cachedGrayImage = image.convertToFormat(QImage::Format_Grayscale8);
        m_originalImage = image;
        resetImageAdjustments(false);
        // Определяем яркость фона листа (90-й перцентиль по сетке всего снимка)
        m_sheetBgGray = 245.0;
        if (!m_cachedGrayImage.isNull()) {
            int w = m_cachedGrayImage.width();
            int h = m_cachedGrayImage.height();
            int stepX = qMax(1, w / 80);
            int stepY = qMax(1, h / 80);
            QVector<int> samples;
            samples.reserve(6500);
            for (int y = 0; y < h; y += stepY) {
                const uchar *line = m_cachedGrayImage.constScanLine(y);
                for (int x = 0; x < w; x += stepX) {
                    samples.append(line[x]);
                }
            }
            if (!samples.isEmpty()) {
                std::sort(samples.begin(), samples.end());
                m_sheetBgGray = samples[qRound((samples.size() - 1) * 0.90)];
            }
        }

        QRectF imgRect = m_pixmapItem->boundingRect();
        m_scene->setSceneRect(imgRect);

        if (m_toggleGroupListAct && m_toggleGroupListAct->isChecked()) {
            m_groupList->setVisible(true);
        }
        setWindowTitle(QString("АМП %1 — %2").arg(kAppVersion, QFileInfo(imagePath).fileName()));

        m_view->setStyleSheet("border: none;");
        resetZoom();
        setWorkMode(m_workMode);
        m_pendingDpiEstimateMode = 0;
        updateBottomConsoleFileStatus(imagePath, imagePath, true);
        updateCanvasNavButtons();
        QTimer::singleShot(0, this, [this]() { updateCanvasNavButtons(); });
        if (m_autoDetectDpi && m_imageDpiX <= 0.0 && !m_suppressDpiPrompt && currentSchemeHasProboscis()) {
            promptMissingDpiDialog();
        }


    }

}




void MainWindow::saveFile()
{
    bool isMergedDoc = (m_batchMode == BatchMode::Merge) ||
                       (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty());
    if (!isMergedDoc && (!m_pixmapItem || m_currentImagePath.isEmpty())) return;
    if (isMergedDoc && m_mergedPages.isEmpty() && m_separateInnerPages.isEmpty()) return;

    if (m_currentAmpPath.isEmpty()) {
        saveFileAs();
        return;
    }
    if (writeAmpToPath(m_currentAmpPath)) {
        setFileDirty(false);
        if (m_batchMode == BatchMode::Merge) {
            m_isSavedMergedFile = true;
            m_currentOpenedFilePath = m_currentAmpPath;
            updateBottomConsoleContext();
        }
        setTopConsoleText("Разметка сохранена в файл: " + QFileInfo(m_currentAmpPath).fileName());
    }
}


void MainWindow::saveFileAs()
{
    bool isMergedDoc = (m_batchMode == BatchMode::Merge) ||
                       (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty());
    if (!isMergedDoc && (!m_pixmapItem || m_currentImagePath.isEmpty())) return;
    if (isMergedDoc && m_mergedPages.isEmpty() && m_separateInnerPages.isEmpty()) return;

    const QVector<MergedPageData> &pagesRef =
            (m_batchMode == BatchMode::Merge) ? m_mergedPages : m_separateInnerPages;

    const QString baseName = isMergedDoc
            ? QString("merged_%1").arg(QFileInfo(pagesRef.first().sourcePath).completeBaseName())
            : QFileInfo(m_currentImagePath).completeBaseName();

    const QString defaultBase = m_currentAmpPath.isEmpty()
            ? (m_lastSaveDir + "/" + baseName + ".amp")
            : m_currentAmpPath;
    QFileDialog dialog(this, "Сохранить файл разметки (.amp)", defaultBase);
    dialog.setOption(QFileDialog::DontUseNativeDialog, true);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix("amp");
    dialog.setNameFilter("Файлы разметки (.amp);;Все файлы (*)");
    dialog.setLabelText(QFileDialog::LookIn, "Папка:");
    dialog.setLabelText(QFileDialog::FileName, "Имя файла:");
    dialog.setLabelText(QFileDialog::FileType, "Тип файлов:");
    dialog.setLabelText(QFileDialog::Accept, "Сохранить");
    dialog.setLabelText(QFileDialog::Reject, "Отмена");
    if (dialog.exec() != QDialog::Accepted) return;
    const QStringList selected = dialog.selectedFiles();
    if (selected.isEmpty()) return;
    QString savePath = selected.first();
    if (!savePath.endsWith(".amp", Qt::CaseInsensitive)) {
        savePath += ".amp";
    }
    if (writeAmpToPath(savePath)) {
        setFileDirty(false);
        m_currentAmpPath = savePath;
        if (m_batchMode == BatchMode::Merge) {
            m_isSavedMergedFile = true;
            m_currentOpenedFilePath = savePath;
        } else if (m_batchMode == BatchMode::Separate) {
            m_currentOpenedFilePath = savePath;
            if (m_currentSeparateIdx >= 0 && m_currentSeparateIdx < m_separateFiles.size()) {
                m_separateFiles[m_currentSeparateIdx] = savePath;
            }
        } else {
            m_currentOpenedFilePath = savePath;
        }
        m_lastSaveDir = QFileInfo(savePath).absolutePath();
        saveSettings();
        updateBottomConsoleContext();
        setTopConsoleText("Разметка сохранена в файл: " + QFileInfo(savePath).fileName());
    }



}

bool MainWindow::writeAmpToPath(const QString &savePath)
{
    bool isMergedDoc = (m_batchMode == BatchMode::Merge) ||
                       (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty());
    if (isMergedDoc) {
        if (m_batchMode == BatchMode::Merge) {
            syncCurrentPageToMergedData();
        } else {
            syncCurrentInnerPageToSeparateData();
        }
        const QVector<MergedPageData> &pagesToSave =
                (m_batchMode == BatchMode::Merge) ? m_mergedPages : m_separateInnerPages;

        QJsonObject root;
        root["version"] = 2;
        root["type"] = "merged";

        QJsonObject styleObj;
        styleObj["radius"] = m_markerRadius;
        styleObj["fontSize"] = m_markerFontSize;
        styleObj["offsetX"] = m_markerOffsetX;
        styleObj["offsetY"] = m_markerOffsetY;
        styleObj["shape"] = m_markerShape;
        styleObj["penWidth"] = m_markerPenWidth;
        styleObj["normalColor"] = m_markerNormalColor.name();
        styleObj["selectedColor"] = m_markerSelectedColor.name();
        styleObj["normalTextColor"] = m_markerNormalTextColor.name();
        styleObj["selectedTextColor"] = m_markerSelectedTextColor.name();
        root["markerStyle"] = styleObj;


        QJsonArray pagesArray;
        for (const MergedPageData &pg : pagesToSave) {
            QJsonObject pObj;
            pObj["sourcePath"] = pg.sourcePath;
            pObj["imagePath"] = pg.imagePath;
            pObj["hasImage"] = pg.hasImage;
            pObj["schemeIndex"] = pg.schemeIndex;
            pObj["dpiX"] = pg.dpiX;
            pObj["dpiY"] = pg.dpiY;
            pObj["scale"] = pg.scale;
            pObj["fitToWindow"] = pg.fitToWindow;
            pObj["hScroll"] = pg.hScroll;
            pObj["vScroll"] = pg.vScroll;
            if (!pg.imgAdj.isDefault()) {
                QJsonObject adjObj;
                adjObj["angleDeg"]   = pg.imgAdj.angleDeg;
                adjObj["flipH"]      = pg.imgAdj.flipH;
                adjObj["flipV"]      = pg.imgAdj.flipV;
                adjObj["brightness"] = pg.imgAdj.brightness;
                adjObj["contrast"]   = pg.imgAdj.contrast;
                adjObj["saturation"] = pg.imgAdj.saturation;
                pObj["imageAdjustments"] = adjObj;
            }

            QJsonArray mArr;

            for (int i = 0; i < pg.points.size(); ++i) {
                QJsonObject mObj;
                mObj["number"] = i + 1;
                mObj["x"] = pg.points[i].x();
                mObj["y"] = pg.points[i].y();
                mArr.append(mObj);
            }
            pObj["markers"] = mArr;
            pagesArray.append(pObj);
        }
        root["pages"] = pagesArray;

        QFile file(savePath);
        if (!file.open(QIODevice::WriteOnly)) {
            QMessageBox::warning(this, "Ошибка сохранения", "Не удалось записать склеенный файл:\n" + savePath);
            return false;
        }
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        file.close();
        return true;
    }

    QJsonObject root;
    root["version"] = 1;
    root["type"] = "single";
    root["imagePath"] = m_currentImagePath;

    root["schemeIndex"] = m_schemeCombo->currentIndex();
    root["schemeName"] = m_schemeCombo->currentText();
    QJsonObject viewObj;
    viewObj["scale"] = m_scale;
    viewObj["fitToWindow"] = m_fitToWindow;
    viewObj["hScroll"] = m_view->horizontalScrollBar()->value();
    viewObj["vScroll"] = m_view->verticalScrollBar()->value();
    root["view"] = viewObj;
    QJsonObject styleObj;
    styleObj["radius"] = m_markerRadius;
    styleObj["fontSize"] = m_markerFontSize;
    styleObj["offsetX"] = m_markerOffsetX;
    styleObj["offsetY"] = m_markerOffsetY;
    styleObj["shape"] = m_markerShape;
    styleObj["penWidth"] = m_markerPenWidth;
    styleObj["normalColor"] = m_markerNormalColor.name();
    styleObj["selectedColor"] = m_markerSelectedColor.name();
    styleObj["normalTextColor"] = m_markerNormalTextColor.name();
    styleObj["selectedTextColor"] = m_markerSelectedTextColor.name();

    root["markerStyle"] = styleObj;

    QJsonArray markersArray;
    for (int i = 0; i < m_markers.size(); ++i) {
        QPointF pos = mapSceneToImage(m_markers.at(i)->pos());
        QJsonObject mObj;
        mObj["number"] = i + 1;
        mObj["x"] = pos.x();
        mObj["y"] = pos.y();
        markersArray.append(mObj);
    }
    root["markers"] = markersArray;

    QJsonArray adjArray;
    for (int s = 0; s < m_samples.size(); ++s) {
        const SampleImageAdjustments &a = m_samples[s].imgAdj;
        if (a.hasCustom && !a.isDefault()) {
            QJsonObject aObj;
            aObj["sampleIndex"] = s;
            aObj["angleDeg"] = a.angleDeg;
            aObj["flipH"] = a.flipH;
            aObj["flipV"] = a.flipV;
            aObj["brightness"] = a.brightness;
            aObj["contrast"] = a.contrast;
            aObj["saturation"] = a.saturation;
            adjArray.append(aObj);
        }
    }
    if (!adjArray.isEmpty()) {
        root["sampleAdjustments"] = adjArray;
    }

    QFile file(savePath);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Ошибка сохранения", "Не удалось записать файл:\n" + savePath);
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

void MainWindow::loadAmpFromPath(const QString &ampPath)
{
    if (ampPath.isEmpty()) return;

    QFile file(ampPath);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка открытия", "Не удалось прочитать файл:\n" + ampPath);
        return;
    }
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        QMessageBox::warning(this, "Ошибка формата", "Файл .amp поврежден или имеет неверный формат.");
        return;
    }
    QJsonObject root = doc.object();
    if (root.value("type").toString() == "merged" || root.contains("pages")) {
        startMergeMode({ ampPath });
        m_isSavedMergedFile = true;
        m_currentAmpPath = ampPath;
        m_currentOpenedFilePath = ampPath;
        updateBottomConsoleContext();
        return;
    }

    QString imagePath = root["imagePath"].toString();
    bool imageFound = (!imagePath.isEmpty() && QFileInfo::exists(imagePath));
    if (!imageFound && !imagePath.isEmpty()) {
        QString fallbackPath = QFileInfo(ampPath).absolutePath() + "/" + QFileInfo(imagePath).fileName();
        if (QFileInfo::exists(fallbackPath)) {
            imagePath = fallbackPath;
            imageFound = true;
        }
    }

    if (!imageFound) {
        int schemeIdx = 4;
        if (root.contains("schemeName")) {
            int foundIdx = m_schemeCombo->findText(root["schemeName"].toString());
            if (foundIdx != -1) schemeIdx = foundIdx;
        } else if (root.contains("schemeIndex")) {
            schemeIdx = root["schemeIndex"].toInt(4);
        }
        int step = 8;
        switch (schemeIdx) {
        case 0: step = 3; break;
        case 1: step = 5; break;
        case 2: step = 7; break;
        case 3: step = 9; break;
        case 4: step = 8; break;
        case 5: step = 10; break;
        default: step = 8; break;
        }
        QVector<QPointF> ampPoints;
        const QJsonArray markersArr = root["markers"].toArray();
        for (const QJsonValue &val : markersArr) {
            QJsonObject mObj = val.toObject();
            ampPoints.append(QPointF(mObj["x"].toDouble(), mObj["y"].toDouble()));
        }
        int samplesCount = (step > 0) ? (ampPoints.size() / step) : 0;

        closeImage();
        m_currentOpenedFilePath = ampPath;
        showPlaceholderImage();

        QSignalBlocker blocker(m_schemeCombo);
        if (schemeIdx >= 0 && schemeIdx < m_schemeCombo->count()) {
            m_schemeCombo->setCurrentIndex(schemeIdx);
        }
        blocker.unblock();
        m_prevSchemeIdx = m_schemeCombo->currentIndex();

        m_tpsPoints = ampPoints;
        m_tpsSchemeIdx = m_prevSchemeIdx;
        m_lastAnalysis = runMorphometricAnalysis(m_tpsPoints, m_tpsSchemeIdx);

        populateReadOnlyGroupList(samplesCount);
        updateGroupListHighlights();
        updateZoomActions();
        updateBottomConsoleFileStatus(ampPath, imagePath, false);
        if (m_loadViewBehavior == 0 && samplesCount > 0) {
            m_isFileLoadSummaryActive = true;
            if (m_groupList) {
                m_groupList->clearSelection();
                m_groupList->setCurrentRow(-1);
            }
            showLoadedFileSummaryInTopConsole();
        } else {
            m_isFileLoadSummaryActive = false;
            updateTopConsoleForSample(-1);
        }
        return;

    }


    m_suppressDpiPrompt = true;
    loadImageFromPath(imagePath);
    m_suppressDpiPrompt = false;
    if (!m_pixmapItem) return;
    m_currentAmpPath = ampPath;
    m_currentOpenedFilePath = ampPath;
    QSignalBlocker comboBlocker(m_schemeCombo);
    if (root.contains("schemeName")) {
        int foundIdx = m_schemeCombo->findText(root["schemeName"].toString());
        if (foundIdx != -1) {
            m_schemeCombo->setCurrentIndex(foundIdx);
        }
    } else if (root.contains("schemeIndex")) {
        int idx = root["schemeIndex"].toInt(4);
        if (idx >= 0 && idx < m_schemeCombo->count()) {
            m_schemeCombo->setCurrentIndex(idx);
        }
    }
    comboBlocker.unblock();
    m_prevSchemeIdx = m_schemeCombo->currentIndex();

    if (root.contains("markerStyle") && root["markerStyle"].isObject()) {
        QJsonObject styleObj = root["markerStyle"].toObject();
        m_markerRadius = styleObj["radius"].toInt(m_markerRadius);
        m_markerFontSize = styleObj["fontSize"].toInt(m_markerFontSize);
        m_markerOffsetX = styleObj["offsetX"].toInt(m_markerOffsetX);
        m_markerOffsetY = styleObj["offsetY"].toInt(m_markerOffsetY);
        m_markerShape = styleObj["shape"].toInt(m_markerShape);
        m_markerPenWidth = styleObj["penWidth"].toDouble(m_markerPenWidth);
        if (styleObj.contains("normalColor")) m_markerNormalColor = QColor(styleObj["normalColor"].toString());
        if (styleObj.contains("selectedColor")) m_markerSelectedColor = QColor(styleObj["selectedColor"].toString());
        if (styleObj.contains("normalTextColor")) m_markerNormalTextColor = QColor(styleObj["normalTextColor"].toString());
        if (styleObj.contains("selectedTextColor")) m_markerSelectedTextColor = QColor(styleObj["selectedTextColor"].toString());
    }

    clearMarkers();
    QJsonArray markersArray = root["markers"].toArray();
    int wingReq = expectedWingCount();
    bool hasProb = currentSchemeHasProboscis();
    int step = wingReq + (hasProb ? 2 : 0);
    QPointF offset(m_markerOffsetX, m_markerOffsetY);

    for (int i = 0; i < markersArray.size(); ++i) {
        QJsonObject mObj = markersArray[i].toObject();
        QPointF pos(mObj["x"].toDouble(), mObj["y"].toDouble());

        int sampleIdx = i / step;
        int slotInSample = i % step;
        while (m_samples.size() <= sampleIdx) {
            SampleGroup newGrp;
            ensureSampleSlots(newGrp);
            m_samples.append(newGrp);
        }

        auto *marker = new MarkerItem(i + 1, m_markerRadius, m_markerFontSize, offset);
        marker->setPos(pos);
        m_scene->addItem(marker);

        if (slotInSample < wingReq) {
            m_samples[sampleIdx].wingMarkers[slotInSample] = marker;
        } else if (hasProb && (slotInSample - wingReq) < 2) {
            m_samples[sampleIdx].probMarkers[slotInSample - wingReq] = marker;
        }
    }

    rebuildMarkerNumbers();
    clearUndoHistory();
    updateGroupList();


    if (root.contains("sampleAdjustments") && root["sampleAdjustments"].isArray()) {
        const QJsonArray adjArr = root["sampleAdjustments"].toArray();
        for (const QJsonValue &val : adjArr) {
            QJsonObject aObj = val.toObject();
            int sIdx = aObj["sampleIndex"].toInt(-1);
            if (sIdx >= 0 && sIdx < m_samples.size()) {
                SampleImageAdjustments a;
                a.angleDeg   = aObj["angleDeg"].toDouble(0.0);
                a.flipH      = aObj["flipH"].toBool(false);
                a.flipV      = aObj["flipV"].toBool(false);
                a.brightness = aObj["brightness"].toInt(0);
                a.contrast   = aObj["contrast"].toInt(0);
                a.saturation = aObj["saturation"].toInt(0);
                a.hasCustom  = !a.isDefault();
                m_samples[sIdx].imgAdj = a;
            }
        }
    }

    bool hasCustomView = false;
    double savedScale = 1.0;
    int savedH = 0, savedV = 0;
    if (root.contains("view") && root["view"].isObject()) {
        QJsonObject viewObj = root["view"].toObject();
        bool fitWin = viewObj["fitToWindow"].toBool(true);
        if (!fitWin) {
            hasCustomView = true;
            savedScale = viewObj["scale"].toDouble(1.0);
            savedH = viewObj["hScroll"].toInt(0);
            savedV = viewObj["vScroll"].toInt(0);
        }
    }

    if (!m_samples.isEmpty() && m_useSampleImageAdjAct && m_useSampleImageAdjAct->isChecked()) {
        int adjIdx = (m_loadViewBehavior == 1) ? 0 : (m_samples.size() - 1);
        const SampleImageAdjustments &targetAdj = m_samples[adjIdx].imgAdj;
        if (!targetAdj.isDefault()) {
            // Применяем геометрию без повторного сдвига маркеров, так как координаты в .amp уже сохранены в исходной системе
            QVector<QPointF> rawPositions;
            rawPositions.reserve(m_markers.size());
            for (MarkerItem *m : m_markers) rawPositions.append(m ? m->pos() : QPointF());
            onSampleSelectedForImageAdj(adjIdx);
            for (int i = 0; i < m_markers.size() && i < rawPositions.size(); ++i) {
                if (m_markers[i]) m_markers[i]->setPos(mapImageToScene(rawPositions[i]));
            }
            updateSampleBadges();
        } else {
            m_activeSampleForImgAdj = adjIdx;
        }
    }

    applyLoadedFileView(hasCustomView, savedScale, savedH, savedV, 0);


    updateBottomConsoleFileStatus(ampPath, imagePath, true);
    if (!m_isFileLoadSummaryActive) {
        updateTopConsoleForSample(-1);
    }
    if (m_autoDetectDpi && m_imageDpiX <= 0.0 && currentSchemeHasProboscis()) {

        promptMissingDpiDialog();
    }
    setFileDirty(false);


}
void MainWindow::loadAekFromPath(const QString &aekPath)
{
    if (aekPath.isEmpty()) return;
    m_lastOpenDir = QFileInfo(aekPath).absolutePath();
    saveSettings();
    QFile file(aekPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка открытия", "Не удалось прочитать файл:\n" + aekPath);
        return;
    }
    QStringList lines;
    QTextStream in(&file);
    while (!in.atEnd()) {
        lines.append(in.readLine().trimmed());
    }
    file.close();
    if (lines.size() < 9) {
        QMessageBox::warning(this, "Ошибка формата AEK", "Файл .aek слишком короткий или повреждён.");
        return;
    }
    QString imagePath = lines[0];
    bool imageFound = (!imagePath.isEmpty() && QFileInfo::exists(imagePath));
    if (!imageFound && !imagePath.isEmpty()) {
        QString fallbackPath = QFileInfo(aekPath).absolutePath() + "/" + QFileInfo(imagePath).fileName();
        if (QFileInfo::exists(fallbackPath)) {
            imagePath = fallbackPath;
            imageFound = true;
        }
    }
    if (!imageFound) {
        int wingPts = lines[4].toInt();
        bool hasProb = (lines[5].toInt() == 1);
        int step = 8;
        int schemeIdx = 4;
        if (wingPts == 3) {
            step = hasProb ? 5 : 3;
            schemeIdx = hasProb ? 1 : 0;
        } else if (wingPts == 7) {
            step = hasProb ? 9 : 7;
            schemeIdx = hasProb ? 3 : 2;
        } else if (wingPts == 8) {
            step = hasProb ? 10 : 8;
            schemeIdx = hasProb ? 5 : 4;
        }

        QVector<QPointF> aekPoints;
        for (int i = 8; i < lines.size(); ++i) {
            if (lines[i].isEmpty()) continue;
            const QStringList parts = lines[i].split(QRegularExpression(R"(\s+)"), Qt::SkipEmptyParts);
            if (parts.size() >= 2) {
                bool okX = false, okY = false;
                double x = parts[0].toDouble(&okX);
                double y = parts[1].toDouble(&okY);
                if (okX && okY) aekPoints.append(QPointF(x, y));
            }
        }
        int samplesCount = (step > 0) ? (aekPoints.size() / step) : 0;

        closeImage();
        m_currentOpenedFilePath = aekPath;
        showPlaceholderImage();

        QSignalBlocker blocker(m_schemeCombo);
        m_schemeCombo->setCurrentIndex(schemeIdx);
        blocker.unblock();
        m_prevSchemeIdx = schemeIdx;

        m_tpsPoints = aekPoints;
        m_tpsSchemeIdx = schemeIdx;
        m_lastAnalysis = runMorphometricAnalysis(m_tpsPoints, schemeIdx);

        populateReadOnlyGroupList(samplesCount);
        updateGroupListHighlights();
        updateZoomActions();
        updateBottomConsoleFileStatus(aekPath, imagePath, false);
        if (m_loadViewBehavior == 0 && samplesCount > 0) {
            m_isFileLoadSummaryActive = true;
            if (m_groupList) {
                m_groupList->clearSelection();
                m_groupList->setCurrentRow(-1);
            }
            showLoadedFileSummaryInTopConsole();
        } else {
            m_isFileLoadSummaryActive = false;
            updateTopConsoleForSample(-1);
        }
        return;

    }


    bool okScale = false;
    double scalePercent = lines[1].toDouble(&okScale);
    bool hasCustomScale = (okScale && scalePercent > 0.0);


    int wingPts = lines[4].toInt();
    bool hasProb = (lines[5].toInt() == 1);
    int schemeIdx = 4;
    if (wingPts == 3) {
        schemeIdx = hasProb ? 1 : 0;
    } else if (wingPts == 7) {
        schemeIdx = hasProb ? 3 : 2;
    } else if (wingPts == 8) {
        schemeIdx = hasProb ? 5 : 4;
    } else {
        QMessageBox::warning(this, "Ошибка формата AEK",
                             QString("Неподдерживаемое количество меток крыла в строке 5: %1").arg(lines[4]));
        return;
    }
    QVector<QPointF> aekPoints;
    for (int i = 8; i < lines.size(); ++i) {
        if (lines[i].isEmpty()) continue;
        const QStringList parts = lines[i].split(QRegularExpression(R"(\s+)"), Qt::SkipEmptyParts);
        if (parts.size() >= 2) {
            bool okX = false, okY = false;
            double x = parts[0].toDouble(&okX);
            double y = parts[1].toDouble(&okY);
            if (okX && okY) {
                aekPoints.append(QPointF(x, y));
            }
        }
    }
    m_suppressDpiPrompt = true;
    loadImageFromPath(imagePath);
    m_suppressDpiPrompt = false;
    if (!m_pixmapItem) return;
    m_currentOpenedFilePath = aekPath;
    QSignalBlocker comboBlocker(m_schemeCombo);
    m_schemeCombo->setCurrentIndex(schemeIdx);
    comboBlocker.unblock();
    m_prevSchemeIdx = schemeIdx;

    clearMarkers();
    int wingReq = expectedWingCount();
    int step = wingReq + (hasProb ? 2 : 0);
    QPointF offset(m_markerOffsetX, m_markerOffsetY);

    for (int i = 0; i < aekPoints.size(); ++i) {
        int sampleIdx = i / step;
        int slotInSample = i % step;
        while (m_samples.size() <= sampleIdx) {
            SampleGroup newGrp;
            ensureSampleSlots(newGrp);
            m_samples.append(newGrp);
        }

        auto *marker = new MarkerItem(i + 1, m_markerRadius, m_markerFontSize, offset);
        marker->setPos(aekPoints[i]);
        m_scene->addItem(marker);

        if (slotInSample < wingReq) {
            m_samples[sampleIdx].wingMarkers[slotInSample] = marker;
        } else if (hasProb && (slotInSample - wingReq) < 2) {
            m_samples[sampleIdx].probMarkers[slotInSample - wingReq] = marker;
        }
    }

    rebuildMarkerNumbers();
    clearUndoHistory();
    setWorkMode(m_workMode);
    updateGroupList();

    applyLoadedFileView(hasCustomScale, hasCustomScale ? (scalePercent / 100.0) : 1.0, 0, 0, 0);
    updateBottomConsoleFileStatus(aekPath, imagePath, true);
    if (!m_isFileLoadSummaryActive) {
        updateTopConsoleForSample(-1);
    }
    if (m_autoDetectDpi && m_imageDpiX <= 0.0 && currentSchemeHasProboscis()) {

        promptMissingDpiDialog();
    }
    setFileDirty(false);



}
void MainWindow::loadTpsFromPath(const QString &tpsPath)
{
    if (tpsPath.isEmpty()) return;
    m_lastOpenDir = QFileInfo(tpsPath).absolutePath();
    saveSettings();
    QFile file(tpsPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка открытия", "Не удалось прочитать файл:\n" + tpsPath);
        return;
    }
    QVector<QPointF> tpsPoints;
    QString linkedImageName;
    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;
        if (line.startsWith("LM=", Qt::CaseInsensitive)) {
            continue;
        } else if (line.startsWith("IMAGE=", Qt::CaseInsensitive)) {
            linkedImageName = line.mid(6).trimmed();
        } else {
            const QStringList parts = line.split(QRegularExpression(R"(\s+)"), Qt::SkipEmptyParts);
            if (parts.size() >= 2) {
                bool okX = false, okY = false;
                double x = parts[0].toDouble(&okX);
                double y = parts[1].toDouble(&okY);
                if (okX && okY) {
                    tpsPoints.append(QPointF(x, -y));
                }
            }
        }
    }
    file.close();
    if (tpsPoints.isEmpty()) {
        QMessageBox::warning(this, "Ошибка формата TPS", "В файле не найдено ни одной координаты меток.");
        return;
    }
    closeImage();
    m_currentOpenedFilePath = tpsPath;
    showPlaceholderImage();

    QSignalBlocker blocker(m_schemeCombo);
    m_schemeCombo->setCurrentIndex(4);
    blocker.unblock();
    m_prevSchemeIdx = m_schemeCombo->currentIndex();
    int samplesCount = tpsPoints.size() / 8;
    populateReadOnlyGroupList(samplesCount);
    updateGroupListHighlights();


    QString infoTitle = QFileInfo(tpsPath).fileName();
    if (!linkedImageName.isEmpty()) {
        infoTitle += " (" + linkedImageName + ")";
    }
    bool isDark = (m_currentTheme == AppTheme::Dark);
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (m_currentTheme == AppTheme::System)
        isDark = (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
#endif
    const QString badgeBg =  isDark ? "#52525B" : "#DCE0E7";//цвет плашки
    const QString badgeFg = isDark ? "#FFFFFF" : "#111111";
    const QString tpsName = QFileInfo(tpsPath).fileName().toHtmlEscaped();

    setBottomConsoleSections(
                QString("Режим: <span style='background-color: %1; color: %2;'>&nbsp;Обработка отдельного файла&nbsp;</span>.&nbsp; "
                        "Открыт файл: <span style='background-color: %1; color: %2;'>&nbsp;%3&nbsp;</span>")
                .arg(badgeBg, badgeFg, tpsName),
                "",
                ""
                );

    m_tpsPoints = tpsPoints;
    m_tpsSchemeIdx = 4;
    m_lastAnalysis = runMorphometricAnalysis(m_tpsPoints, 4);
    updateGroupListHighlights();
    updateZoomActions();

    if (m_tabWidget) {
        m_tabWidget->setCurrentIndex(0);
    }
    if (m_loadViewBehavior == 0 && samplesCount > 0) {
        m_isFileLoadSummaryActive = true;
        if (m_groupList) {
            m_groupList->clearSelection();
            m_groupList->setCurrentRow(-1);
        }
        showLoadedFileSummaryInTopConsole();
    } else {
        m_isFileLoadSummaryActive = false;
        updateTopConsoleForSample(-1);
    }
}


void MainWindow::populateReadOnlyGroupList(int count)
{
    if (!m_groupList) return;
    m_groupList->clear();
    if (count <= 0) {
        m_groupList->setVisible(false);
        return;
    }

    for (int i = 1; i <= count; ++i) {
        auto *item = new QListWidgetItem(QString::number(i));
        item->setTextAlignment(Qt::AlignCenter);
        item->setSizeHint(QSize(44, 20));
        // Делаем элемент неактивным (отключаем клик и выделение)
        item->setFlags(Qt::NoItemFlags);
        m_groupList->addItem(item);
    }

    if (m_toggleGroupListAct && m_toggleGroupListAct->isChecked()) {
        m_groupList->setVisible(true);
    }
    QTimer::singleShot(0, this, [this]() { fitPlaceholderImage(); });
}

void MainWindow::closeImage()
{
    m_groupList->setVisible(false);
    clearUndoHistory();
    m_wingBadges.clear();
    m_probBadges.clear();
    m_samples.clear();

    m_markers.clear();
    m_groupList->clear();
    m_scene->clear();

    m_hasFirstAnchor = false;
    m_autoModeSuppressed = false;
    m_isFileLoadSummaryActive = false;
    m_hoveredIncompleteSample = -1;

    m_anchorPreviewItem = nullptr;
    m_selectedMarkers.clear();
    m_selectionRectItem = nullptr;
    m_isSelectingRect = false;
    m_pixmapItem = nullptr;
    m_placeholderPixmapItem = nullptr;

    m_cachedGrayImage = QImage();
    m_originalImage = QImage();
    resetImageAdjustments(false);


    m_currentImagePath.clear();
    m_currentAmpPath.clear();
    m_currentOpenedFilePath.clear();
    m_tpsPoints.clear();
    m_tpsSchemeIdx = 4;

    m_pendingDpiEstimateMode = 0;
    m_imageDpiX = 0.0;
    m_imageDpiY = 0.0;
    m_pxPerMmX = 0.0;
    m_pxPerMmY = 0.0;
    m_modeMarkAct->setChecked(true);
    setWorkMode(WorkMode::Mark);
    setWindowTitle(QString("АМП %1").arg(kAppVersion));

    m_scene->setSceneRect(QRectF());
    m_view->resetTransform();
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_cursorOverCompleteSample = false;
    m_cursorForbiddenZone = false;
    m_cursorInMarkerZone = false;
    m_cursorOutsideImage = false;
    setDropHighlight(false);
    updateZoomActions();
    setTopConsoleText("");
    setBottomConsoleSections("", "", "");
    m_fileDetectedDpiX = 0.0;
    m_fileDetectedDpiY = 0.0;
    applyEffectiveDpi();
    m_resultsTable->clear();
    m_kartashevTable->clear();
    m_kartashevGauge->setValue(0);
    m_fullscreenResultsTable = 0;
    m_lastAnalysis = AnalysisResult();
    if (m_leftResWidget) m_leftResWidget->setVisible(true);
    if (m_rightResWidget) m_rightResWidget->setVisible(true);
    m_tpsPoints.clear();
    m_separateInnerPages.clear();
    m_currentSeparateInnerIdx = -1;
    updateCanvasNavButtons();
    hideAnalysisTabs();
    setFileDirty(false);
}
void MainWindow::showPlaceholderImage()
{
    if (!m_scene || !m_view || m_pixmapItem) return;

    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    if (!m_placeholderPixmapItem) {
        QPixmap pm(":/Images/5.jpg");
        if (pm.isNull()) return;
        m_placeholderPixmapItem = m_scene->addPixmap(pm);
        m_placeholderPixmapItem->setZValue(-100);
        m_scene->setSceneRect(m_placeholderPixmapItem->boundingRect());
    }
    fitPlaceholderImage();
}
void MainWindow::fitPlaceholderImage()
{
    if (!m_placeholderPixmapItem || !m_view || m_pixmapItem) return;

    QRectF imgRect = m_placeholderPixmapItem->boundingRect();
    QSizeF viewSize = m_view->viewport()->size();
    if (imgRect.isEmpty() || viewSize.isEmpty()) return;

    double scaleX = viewSize.width() / imgRect.width();
    double scaleY = viewSize.height() / imgRect.height();

    m_view->resetTransform();
    m_view->scale(scaleX, scaleY);
    m_view->centerOn(imgRect.center());
}


void MainWindow::updateGroupListHighlights()
{
    if (!m_groupList) return;

    int count = m_groupList->count();
    for (int i = 0; i < count; ++i) {
        QListWidgetItem *item = m_groupList->item(i);
        if (!item) continue;

        bool hasError = false;
        QString reason;

        // 1. Если загружено изображение — проверяем нехватку меток (для всех образцов, кроме последнего)
        if (m_pixmapItem && i < m_samples.size()) {
            bool isLast = (i == m_samples.size() - 1);
            if (!isLast && isSampleIncomplete(i)) {
                hasError = true;
                reason = "На образце не проставлены все необходимые метки";
            }
        }

        // 2. Проверяем флаг низкой достоверности авторазметки (требует визуальной проверки пользователем)
        bool hasWarning = false;
        if (!hasError && m_pixmapItem && i < m_samples.size() && m_samples[i].needsManualReview) {
            hasWarning = true;
            reason = m_samples[i].lowConfidenceHint;
        }

        // 3. Проверяем выход морфометрических индексов за допустимые границы (ошибка расстановки меток)
        if (!hasError && !hasWarning && m_lastAnalysis.valid) {
            int resIdx = m_lastAnalysis.sampleNumbers.indexOf(i + 1);
            if (resIdx >= 0) {
                QString errText = validateSampleMarkers(i, resIdx);
                if (!errText.isEmpty()) {
                    hasError = true;
                    reason = errText;
                }
            }
        }

        if (hasError) {
            item->setBackground(QBrush(QColor("#DC2626")));
            item->setForeground(QBrush(Qt::white));
            item->setToolTip(reason);
        } else if (hasWarning) {
            item->setBackground(QBrush(QColor("#D97706")));
            item->setForeground(QBrush(Qt::white));
            item->setToolTip(reason);
        } else {

            // Сбрасываем индивидуальную заливку, чтобы применялся стандартный стиль QListWidget из applyTheme()
            item->setData(Qt::BackgroundRole, QVariant());
            item->setData(Qt::ForegroundRole, QVariant());
            item->setToolTip(QString("Образец №%1").arg(i + 1));
        }
    }
     m_groupList->viewport()->update();
}

void MainWindow::showAboutDialog()
{
    QDialog dlg(this);
    dlg.setWindowTitle(QString("О программе — АМП %1").arg(kAppVersion));
    dlg.setMinimumSize(650, 480);

    auto *rootLay = new QVBoxLayout(&dlg);
    rootLay->setContentsMargins(16, 16, 16, 14);
    rootLay->setSpacing(12);

    // --- Шапка: логотип + название, автор и версия ---
    auto *headerLay = new QHBoxLayout();
    headerLay->setSpacing(16);

    auto *logoLbl = new QLabel(&dlg);
    QPixmap logoPm(":/Images/3.png");
    if (!logoPm.isNull()) {
        logoLbl->setPixmap(logoPm.scaled(68, 68, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    logoLbl->setFixedSize(72, 72);
    logoLbl->setAlignment(Qt::AlignCenter);

    auto *titleLbl = new QLabel(&dlg);
    titleLbl->setTextFormat(Qt::RichText);
    titleLbl->setOpenExternalLinks(true);
    titleLbl->setText(QString(
        "<div style='font-size: 16pt; font-weight: bold;'>АМП %1</div>"
        "<div style='font-size: 10pt; margin-top: 2px;'>Анализатор Морфометрических Показателей пчёл</div>"
        "<div style='font-size: 9pt; color: #888888; margin-top: 4px;'>"
        "Автор: <b>Корнеев А.Е.</b> • Лицензия: <b>GNU GPL v3.0</b>"
        "</div>"
    ).arg(QString::fromLatin1(kAppVersion).toHtmlEscaped()));


    headerLay->addWidget(logoLbl, 0, Qt::AlignTop);
    headerLay->addWidget(titleLbl, 1, Qt::AlignVCenter);
    rootLay->addLayout(headerLay);

    // --- Вкладки с информацией и лицензиями ---
    auto *tabs = new QTabWidget(&dlg);

    auto setupBrowser = [](QTextBrowser *br, const QString &html) {
        br->setOpenExternalLinks(true);
        br->setFrameShape(QFrame::NoFrame);
        br->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        br->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        br->document()->setDocumentMargin(10);
        br->setHtml(html);
    };

    // Вкладка 1: О программе
    auto *aboutBrowser = new QTextBrowser(tabs);
    setupBrowser(aboutBrowser,
        "<p><b>АМП (Анализатор Морфометрических Показателей пчёл)</b> — кроссплатформенное "
        "настольное приложение для определения породы и чистопородности медоносных пчёл на основе "
        "морфометрических промеров крыльев (кубитальный индекс Ci, дискоидальное смещение DsA, "
        "гантельный индекс Hi) и длины хоботка (Dh).</p>"
        "<p><b>Основные возможности:</b></p>"
        "<ul>"
        "<li>Измерение морфометрических параметров по фотографиям и сканам крыльев и хоботков;</li>"
        "<li>Работа с файлами разметки <code>.amp</code>, <code>.aek</code>, <code>.tps</code> и пакетная обработка;</li>"
        "<li>Автоматический расчёт породных индексов, оценка по методике А. Карташева и построение графиков распределения;</li>"
        "<li>Определение породной принадлежности по настраиваемым эталонам пород.</li>"
        "</ul>"
        "<p><b>Исходный код и условия распространения:</b><br>"
        "Автор: <b>Корнеев А.Е.</b><br>"
        "Официальный репозиторий проекта: <a href='https://github.com/beekeping/AMP'>https://github.com/beekeping/AMP  </a><br>"
        "Программа распространяется бесплатно с открытым исходным кодом на условиях лицензии "
        "<b>GNU General Public License v3.0 (GPLv3)</b>.</p>"
    );
    tabs->addTab(aboutBrowser, "О программе");

    // Вкладка 2: Сторонние компоненты и Qt (требования статической сборки)
    auto *thirdPartyBrowser = new QTextBrowser(tabs);
    setupBrowser(thirdPartyBrowser, QString(
        "<h4>1. Qt Framework (версия %1, Open Source Edition)</h4>"
        "<p>Данное приложение собрано статически с использованием библиотек <b>The Qt Company Ltd</b> "
        "(модули <code>QtCore</code>, <code>QtGui</code>, <code>QtWidgets</code>, <code>QtCharts</code>).</p>"
        "<p>В связи с использованием модуля <b>Qt Charts</b>, доступного в версии с открытым исходным кодом "
        "на условиях <b>GNU General Public License v3.0 (GPLv3)</b>, вся статическая сборка приложения "
        "распространяется на условиях <b>GNU GPL v3.0</b> (базовые модули Qt также доступны под LGPLv3/GPLv3).<br>"
        "Официальный сайт и исходные коды Qt: <a href='https://qt.io'>https://qt.io</a></p>"
        "<h4>2. Встроенные библиотеки и компоненты Qt</h4>"
        "<p>В состав статически скомпонованных библиотек Qt входят следующие открытые компоненты:</p>"
        "<ul>"
        "<li><b>FreeType</b> (FreeType License / GPLv2) — рендеринг шрифтов;</li>"
        "<li><b>HarfBuzz</b> (MIT License) — компоновка текста;</li>"
        "<li><b>libpng</b> (libpng License) и <b>zlib</b> (zlib License) — работа с PNG и сжатием данных;</li>"
        "<li><b>libjpeg-turbo</b> (IJG / BSD-3-Clause) — декодирование изображений JPEG;</li>"
        "<li><b>PCRE2</b> (BSD-3-Clause) — обработка регулярных выражений;</li>"
        "<li><b>Double Conversion</b> (BSD-3-Clause) — преобразование чисел с плавающей точкой.</li>"
        "</ul>"
        "<p>Полные тексты лицензий сторонних компонентов и исходный код программы доступны в каталоге "
        "<code>third-party-licenses/</code> репозитория: "
        "<a href='https://github.com'>https://github.com</a></p>"
    ).arg(QString::fromLatin1(QT_VERSION_STR)));
    tabs->addTab(thirdPartyBrowser, "Компоненты и Qt");

    // Вкладка 3: Текст лицензии GNU GPL v3
    auto *gplBrowser = new QTextBrowser(tabs);
    setupBrowser(gplBrowser,
        "<h3>GNU GENERAL PUBLIC LICENSE</h3>"
        "<p><b>Version 3, 29 June 2007</b></p>"
        "<p>Copyright (C) 2007 Free Software Foundation, Inc. "
        "&lt;<a href='https://fsf.org'>https://fsf.org</a>&gt;</p>"
        "<p>Everyone is permitted to copy and distribute verbatim copies "
        "of this license document, but changing it is not allowed.</p>"
        "<p><b>Основные положения лицензии:</b></p>"
        "<p>Настоящая программа является свободным программным обеспечением: вы можете распространять её "
        "и/или изменять на условиях Стандартной общественной лицензии GNU (GNU General Public License), "
        "опубликованной Фондом свободного программного обеспечения (FSF), версии 3 или (по вашему выбору) "
        "любой более поздней версии.</p>"
        "<p>Программа распространяется в надежде, что она будет полезной, но <b>БЕЗ КАКИХ-ЛИБО ГАРАНТИЙ</b>; "
        "даже без подразумеваемой гарантии ТОВАРНОГО ВИДА или ПРИГОДНОСТИ ДЛЯ ОПРЕДЕЛЁННЫХ ЦЕЛЕЙ. "
        "Подробнее см. файл <code>LICENSE</code> в репозитории проекта "
        "(<a href='https://github.com'>https://github.com</a>) "
        "или на официальном сайте <a href='https://gnu.org'>https://gnu.org</a>.</p>"
    );
    tabs->addTab(gplBrowser, "Лицензия (GPLv3)");

    rootLay->addWidget(tabs, 1);

    // --- Нижняя панель кнопок: "О библиотеке Qt..." и "Закрыть" ---
    auto *btnLay = new QHBoxLayout();
    auto *aboutQtBtn = new QPushButton("О библиотеке Qt...", &dlg);
    aboutQtBtn->setMinimumWidth(165);
    aboutQtBtn->setMinimumHeight(30);
    aboutQtBtn->setCursor(Qt::PointingHandCursor);
    connect(aboutQtBtn, &QPushButton::clicked, this, [this]() {
        QMessageBox::aboutQt(this, "О библиотеке Qt");
    });

    auto *closeBtn = new QPushButton("Закрыть", &dlg);
    closeBtn->setDefault(true);
    closeBtn->setMinimumWidth(115);
    closeBtn->setMinimumHeight(30);
    closeBtn->setCursor(Qt::PointingHandCursor);
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

    btnLay->addWidget(aboutQtBtn);
    btnLay->addStretch();
    btnLay->addWidget(closeBtn);
    rootLay->addLayout(btnLay);

    dlg.resize(660, 500);
    QTimer::singleShot(0, &dlg, [aboutBrowser, thirdPartyBrowser, gplBrowser]() {
        aboutBrowser->document()->setTextWidth(aboutBrowser->viewport()->width());
        thirdPartyBrowser->document()->setTextWidth(thirdPartyBrowser->viewport()->width());
        gplBrowser->document()->setTextWidth(gplBrowser->viewport()->width());
    });

    dlg.exec();
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{


    if (event->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(event);
        if (!m_tabWidget || m_tabWidget->currentIndex() == 0) {
            if (ke->key() == Qt::Key_Left || ke->key() == Qt::Key_Right) {
                int delta = (ke->key() == Qt::Key_Right) ? 1 : -1;
                if (m_batchMode == BatchMode::Merge) {
                    navigateMergedPage(delta);
                    return true;
                }
                if (m_batchMode == BatchMode::Separate) {
                    navigateSeparateFile(delta);
                    return true;
                }
            }
            if (ke->key() == Qt::Key_Up || ke->key() == Qt::Key_Down) {
                int delta = (ke->key() == Qt::Key_Down) ? 1 : -1;
                if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
                    navigateSeparateInnerPage(delta);
                    return true;
                }
            }
        }
    }
if (event->type() == QEvent::MouseButtonDblClick) {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        if (mouseEvent->button() == Qt::LeftButton) {
            if (m_resultsTable && watched == m_resultsTable->viewport()) {
                toggleResultsTableFullscreen(1);
                return true;
            }
            if (m_kartashevTable && watched == m_kartashevTable->viewport()) {
                toggleResultsTableFullscreen(2);
                return true;
            }
        }
    }

    QTableWidget *targetTbl = nullptr;
    if (m_resultsTable && watched == m_resultsTable->viewport()) targetTbl = m_resultsTable;
    else if (m_kartashevTable && watched == m_kartashevTable->viewport()) targetTbl = m_kartashevTable;

    if (targetTbl) {
        const int grabMargin = 5;

        auto findHitEdges = [&](const QPoint &pos, int &outCol, int &outRow) {
            outCol = -1;
            outRow = -1;
            int rAt = targetTbl->rowAt(pos.y());
            int cAt = targetTbl->columnAt(pos.x());

            for (int c = 0; c < targetTbl->columnCount(); ++c) {
                int rightEdge = targetTbl->columnViewportPosition(c) + targetTbl->columnWidth(c);
                if (qAbs(pos.x() - rightEdge) <= grabMargin) {
                    if (rAt >= 0 && c + 1 < targetTbl->columnCount()) {
                        int rootC = c;
                        while (rootC > 0 && targetTbl->columnSpan(rAt, rootC - 1) > (c - (rootC - 1))) {
                            --rootC;
                        }
                        int rootSpan = targetTbl->columnSpan(rAt, rootC);
                        if (rootC + rootSpan - 1 > c) {
                            continue;
                        }
                    }
                    outCol = c;
                    break;
                }
            }

            for (int r = 0; r < targetTbl->rowCount(); ++r) {
                int bottomEdge = targetTbl->rowViewportPosition(r) + targetTbl->rowHeight(r);
                if (qAbs(pos.y() - bottomEdge) <= grabMargin) {
                    if (cAt >= 0 && r + 1 < targetTbl->rowCount()) {
                        int rootR = r;
                        while (rootR > 0 && targetTbl->rowSpan(rootR - 1, cAt) > (r - (rootR - 1))) {
                            --rootR;
                        }
                        int rootSpan = targetTbl->rowSpan(rootR, cAt);
                        if (rootR + rootSpan - 1 > r) {
                            continue;
                        }
                    }
                    outRow = r;
                    break;
                }
            }
        };

        if (event->type() == QEvent::MouseMove) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (m_resizingTable == targetTbl) {
                QPoint delta = me->pos() - m_resizeStartPos;
                if (m_resizingCol >= 0) {
                    int newW = qMax(30, m_resizeStartColW + delta.x());
                    targetTbl->setColumnWidth(m_resizingCol, newW);
                }
                if (m_resizingRow >= 0) {
                    int newH = qMax(18, m_resizeStartRowH + delta.y());
                    targetTbl->setRowHeight(m_resizingRow, newH);
                    if (targetTbl == m_kartashevTable) {
                        int totalTableH = 2;
                        for (int r = 0; r < m_kartashevTable->rowCount(); ++r) {
                            totalTableH += m_kartashevTable->rowHeight(r);
                        }
                        int hScrollH = m_kartashevTable->horizontalScrollBar()
                                ? m_kartashevTable->horizontalScrollBar()->sizeHint().height()
                                : 16;
                        m_kartashevTable->setFixedHeight(totalTableH + hScrollH);
                    }
                }
                return true;
            }

            int hitCol = -1, hitRow = -1;
            findHitEdges(me->pos(), hitCol, hitRow);

            if (hitCol >= 0 && hitRow >= 0) {
                targetTbl->viewport()->setCursor(Qt::SizeFDiagCursor);
            } else if (hitCol >= 0) {
                targetTbl->viewport()->setCursor(Qt::SplitHCursor);
            } else if (hitRow >= 0) {
                targetTbl->viewport()->setCursor(Qt::SplitVCursor);
            } else {
                targetTbl->viewport()->unsetCursor();
            }
        } else if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::RightButton && targetTbl == m_resultsTable) {
                int r = targetTbl->rowAt(me->pos().y());
                int c = targetTbl->columnAt(me->pos().x());
                int maxSampleRow = (m_batchMode == BatchMode::Merge && !m_mergedPages.isEmpty())
                                  ? totalMergedSamplesCount()
                                  : (!m_samples.isEmpty() ? m_samples.size() : m_lastAnalysis.fullGroups);
                if (c == 0 && r >= 1 && r <= maxSampleRow) {
                    int sampleNum = targetTbl->item(r, 0) ? targetTbl->item(r, 0)->text().toInt() : r;
                    int sampleIdx = sampleNum - 1;

                    bool targetHasImage = (m_pixmapItem != nullptr);
                    if (m_batchMode == BatchMode::Merge && !m_mergedPages.isEmpty()) {
                        int pgIdx = findMergedPageForGlobalSample(sampleIdx);
                        targetHasImage = (pgIdx >= 0 && pgIdx < m_mergedPages.size() && m_mergedPages[pgIdx].hasImage);
                    } else if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
                        int running = 0;
                        targetHasImage = false;
                        for (const MergedPageData &pg : m_separateInnerPages) {
                            if (sampleIdx >= running && sampleIdx < running + pg.sampleCount) {
                                targetHasImage = pg.hasImage;
                                break;
                            }
                            running += pg.sampleCount;
                        }
                    }

                    if (!targetHasImage) {
                        QMessageBox::information(
                            this,
                            "Переход невозможен",
                            "Переход к выбранному образцу невозможен ввиду отсутствия файла изображения."
                        );
                        return true;
                    }

                    if (m_tabWidget) m_tabWidget->setCurrentIndex(0);
                    if (m_groupList && sampleIdx >= 0 && sampleIdx < m_groupList->count()) {
                        m_groupList->setCurrentRow(sampleIdx);
                        emit m_groupList->itemClicked(m_groupList->item(sampleIdx));
                    }
                    return true;
                }
            }
            if (me->button() == Qt::LeftButton) {
                int hitCol = -1, hitRow = -1;
                findHitEdges(me->pos(), hitCol, hitRow);

                if (hitCol >= 0 || hitRow >= 0) {
                    m_resizingTable = targetTbl;
                    m_resizingCol = hitCol;
                    m_resizingRow = hitRow;
                    m_resizeStartPos = me->pos();
                    m_resizeStartColW = (hitCol >= 0) ? targetTbl->columnWidth(hitCol) : 0;
                    m_resizeStartRowH = (hitRow >= 0) ? targetTbl->rowHeight(hitRow) : 0;
                    return true;
                }
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton && m_resizingTable == targetTbl) {
                m_resizingTable = nullptr;
                m_resizingCol = -1;
                m_resizingRow = -1;
                targetTbl->viewport()->unsetCursor();
                captureResultsLayoutState();
                return true;
            }
        } else if (event->type() == QEvent::Leave && m_resizingTable != targetTbl) {
            targetTbl->viewport()->unsetCursor();
        }
    }

    if (m_breedsTable && watched == m_breedsTable->viewport() && event->type() == QEvent::Leave) {
        if (m_breedsEditMode == BreedsEditMode::None) {
            updateBreedsHoverHighlight(-1, -1);
        }
    }

    if (m_breedsTable && watched == m_breedsTable && event->type() == QEvent::KeyRelease) {
        auto *ke = static_cast<QKeyEvent *>(event);
        int key = ke->key();
        if (m_breedsValidationAlertActive) {
            if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space || key == Qt::Key_Escape) {
                m_breedsValidationAlertActive = false;
            }
            return true;
        }

        if (m_breedsEditMode == BreedsEditMode::InsertNew && m_breedsActiveRow >= 2) {
            int curCol = m_breedsTable->currentColumn();
            if (key == Qt::Key_Right) {
                if (curCol >= 1 && curCol < 10) {
                    QTableWidgetItem *curItem = m_breedsTable->item(m_breedsActiveRow, curCol);
                    QString curTxt = curItem ? curItem->text().trimmed() : QString();
                    if (!curTxt.isEmpty() && curTxt != ">>") {

                        int nextCol = curCol + 1;
                        for (int c = 1; c <= 10; ++c) {
                            auto *it = m_breedsTable->item(m_breedsActiveRow, c);
                            if (it) it->setFlags(c == nextCol
                                ? (Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable)
                                : Qt::ItemIsEnabled);
                        }
                        m_breedsTable->setCurrentCell(m_breedsActiveRow, nextCol);
                        auto *nextIt = m_breedsTable->item(m_breedsActiveRow, nextCol);
                        if (nextIt && nextIt->text().isEmpty()) {
                            m_breedsIgnoreCellChange = true;
                            nextIt->setText(">>");
                            m_breedsIgnoreCellChange = false;
                        }
                    }
                }
                return true;
            }
            if (key == Qt::Key_Left) {
                if (curCol > 1 && curCol <= 10) {
                    int prevCol = curCol - 1;
                    for (int c = 1; c <= 10; ++c) {
                        auto *it = m_breedsTable->item(m_breedsActiveRow, c);
                        if (it) it->setFlags(c == prevCol
                            ? (Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable)
                            : Qt::ItemIsEnabled);
                    }
                    m_breedsTable->setCurrentCell(m_breedsActiveRow, prevCol);
                }
                return true;
            }
            if (key == Qt::Key_Escape) {
                cancelBreedsOperation();
                return true;
            }
        } else if (m_breedsEditMode == BreedsEditMode::EditRow && m_breedsActiveRow >= 2) {
            if (key == Qt::Key_Return || key == Qt::Key_Enter) {
                if (m_breedsTable->findChild<QLineEdit *>() != nullptr) {
                    return false;
                }
                int breedIdx = m_breedsActiveRow - 2;


                bool hasChanges = false;
                if (breedIdx >= 0 && breedIdx < m_breedStandards.size() && breedIdx < m_breedsBackupList.size()) {
                    const BreedStandard &curB = m_breedStandards[breedIdx];
                    const BreedStandard &oldB = m_breedsBackupList[breedIdx];
                    hasChanges = (curB.name != oldB.name || curB.latinName != oldB.latinName ||
                                  qAbs(curB.ciMin - oldB.ciMin) > 1e-9 || qAbs(curB.ciMax - oldB.ciMax) > 1e-9 ||
                                  qAbs(curB.dsaMin - oldB.dsaMin) > 1e-9 || qAbs(curB.dsaMax - oldB.dsaMax) > 1e-9 ||
                                  qAbs(curB.hiMin - oldB.hiMin) > 1e-9 || qAbs(curB.hiMax - oldB.hiMax) > 1e-9 ||
                                  qAbs(curB.probMin - oldB.probMin) > 1e-9 || qAbs(curB.probMax - oldB.probMax) > 1e-9);
                }

                if (hasChanges) {
                    QMessageBox msgBox(this);
                    msgBox.setWindowTitle("Запрос сохранения изменений");
                    msgBox.setIcon(QMessageBox::Warning);
                    msgBox.setText("<table width=\"100%\"><tr><td width=\"100%\" align=\"justify\">"
                                   "Сохранить сделанные изменения? При выборе пункта ПРИМЕНИТЬ возможно использовать "
                                   "измененные данные только до перезапуска программы!</td></tr></table>");
                    QPushButton *saveBtn  = msgBox.addButton("Сохранить", QMessageBox::AcceptRole);
                    QPushButton *applyBtn = msgBox.addButton("Применить", QMessageBox::DestructiveRole);
                    QPushButton *rejBtn   = msgBox.addButton("Отказаться", QMessageBox::RejectRole);
                    msgBox.exec();

                    QAbstractButton *clicked = msgBox.clickedButton();
                    if (clicked == saveBtn) {
                        saveBreedsToSettings();
                        setTopConsoleText("Изменения эталонов пород сохранены");
                    } else if (clicked == applyBtn) {
                        setTopConsoleText("Изменения эталонов пород применены до перезапуска программы");
                    } else {
                        Q_UNUSED(rejBtn);
                        m_breedStandards = m_breedsBackupList;
                        setTopConsoleText("Изменения эталонов пород отменены");
                    }
                }

                m_breedsEditMode = BreedsEditMode::None;
                m_breedsActiveRow = -1;
                m_breedsBackupList.clear();
                resetBreedsHintText();
                rebuildBreedsTable();
                m_breedsTable->clearFocus();
                return true;
            }
            if (key == Qt::Key_Escape) {
                cancelBreedsOperation();
                return true;
            }
        }
    }

    if (watched == m_view->viewport() && event->type() == QEvent::Resize) {
        updateCanvasNavButtons();
    }

    if (watched == m_view->viewport() && m_pixmapItem) {


        auto isCursorOverImage = [&](const QPoint &vpPos) -> bool {
            QPointF scenePt = m_view->mapToScene(vpPos);
            QPointF itemPt = m_pixmapItem->mapFromScene(scenePt);
            return m_pixmapItem->contains(itemPt);
        };

        if (event->type() == QEvent::Wheel) {
            auto *wheelEvent = static_cast<QWheelEvent *>(event);
            if (wheelEvent->modifiers() & Qt::ControlModifier) {
                if (!isCursorOverImage(wheelEvent->position().toPoint())) {
                    return true;
                }
                if (wheelEvent->angleDelta().y() > 0) {
                    zoomAt(1.25, wheelEvent->position());
                } else if (wheelEvent->angleDelta().y() < 0) {
                    zoomAt(0.8, wheelEvent->position());
                }
                return true;
            }
        }

        if (event->type() == QEvent::MouseButtonPress) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);

            if (mouseEvent->button() == Qt::RightButton) {
                bool hasSelectionRect = (m_selectionRectItem && m_selectionRectItem->isVisible());
                if (!m_selectedMarkers.isEmpty() || hasSelectionRect) {
                    removeSelectedMarkers();
                    return true;
                }
                if ((m_workMode == WorkMode::AutoTwoPts || m_workMode == WorkMode::CalibrateDpi) && m_hasFirstAnchor) {
                    m_hasFirstAnchor = false;
                    if (m_anchorPreviewItem) m_anchorPreviewItem->setVisible(false);
                    setTopConsoleText(m_workMode == WorkMode::CalibrateDpi
                                      ? "Калибровка DPI (1/2): начальная точка отменена. Кликните начальную точку отрезка"
                                      : "Авторасстановка (1/2): выбор P1 отменён. Кликните левый узел P1");
                    return true;
                }

                QPointF scenePos = m_view->mapToScene(mouseEvent->pos());
                QGraphicsItem *clickedItem = m_scene->itemAt(scenePos, m_view->transform());

                MarkerItem *marker = dynamic_cast<MarkerItem *>(clickedItem);
                if (!marker && clickedItem && clickedItem->parentItem()) {
                    marker = dynamic_cast<MarkerItem *>(clickedItem->parentItem());
                }

                if (marker) {
                    removeMarker(marker);
                    return true;
                }
            }

            if (mouseEvent->button() == Qt::LeftButton) {
                if (mouseEvent->modifiers() & Qt::ShiftModifier) {
                    clearMarkerSelection();
                    m_isSelectingRect = true;
                    m_selectStartScenePos = m_view->mapToScene(mouseEvent->pos());
                    if (!m_selectionRectItem) {
                        m_selectionRectItem = m_scene->addRect(
                                    QRectF(m_selectStartScenePos, m_selectStartScenePos),
                                    QPen(QColor("#0078D7"), 1.5, Qt::DashLine),
                                    QBrush(QColor(0, 120, 215, 45))
                                    );
                        m_selectionRectItem->setZValue(950);
                    } else {
                        m_selectionRectItem->setRect(QRectF(m_selectStartScenePos, m_selectStartScenePos));
                    }
                    m_selectionRectItem->setVisible(true);
                    m_view->setCursor(Qt::ArrowCursor);
                    m_view->viewport()->setCursor(Qt::ArrowCursor);
                    return true;
                }

                if (!m_selectedMarkers.isEmpty() || (m_selectionRectItem && m_selectionRectItem->isVisible())) {
                    clearMarkerSelection();
                    setTopConsoleText("Выделение меток снято");
                    return true;
                }

                QPoint clickVpPos = mouseEvent->pos();
                QPointF clickScenePos = m_view->mapToScene(clickVpPos);
                QGraphicsItem *itemUnderCursor = m_scene->itemAt(clickScenePos, m_view->transform());
                MarkerItem *hitMarker = dynamic_cast<MarkerItem *>(itemUnderCursor);
                if (!hitMarker && itemUnderCursor && itemUnderCursor->parentItem()) {
                    hitMarker = dynamic_cast<MarkerItem *>(itemUnderCursor->parentItem());
                }
                if (!hitMarker) {
                    double bestPxDist = qMax(12.0, m_markerRadius + 6.0);
                    for (MarkerItem *m : m_markers) {
                        if (!m) continue;
                        QPoint mVpPos = m_view->mapFromScene(m->pos());
                        double d = std::hypot(clickVpPos.x() - mVpPos.x(), clickVpPos.y() - mVpPos.y());
                        if (d <= bestPxDist) {
                            bestPxDist = d;
                            hitMarker = m;
                        }
                    }
                }

                if (hitMarker && !(mouseEvent->modifiers() & Qt::ControlModifier) &&
                    (m_workMode == WorkMode::Mark || m_workMode == WorkMode::AutoTwoPts)) {
                    m_draggedMarker = hitMarker;
                    m_draggedMarkerStartPos = hitMarker->pos();
                    m_draggedMarkerGrabOffset = clickScenePos - hitMarker->pos();
                    return true;
                }
                m_draggedMarker = nullptr;





                if (!isCursorOverImage(mouseEvent->pos())) {
                return true;
                }
                if ((mouseEvent->modifiers() & Qt::ControlModifier) || m_workMode == WorkMode::Pan) {
                m_isPanning = true;
                m_lastPanPos = mouseEvent->position();
                m_view->viewport()->setCursor(Qt::ClosedHandCursor);
                return true;
                }
                QPointF scenePos = m_view->mapToScene(mouseEvent->pos());
                if (m_workMode == WorkMode::CalibrateDpi) {
                if (!m_pixmapItem->contains(m_pixmapItem->mapFromScene(scenePos))) {
                return true;
                }
                if (!m_hasFirstAnchor) {
                m_hasFirstAnchor = true;
                m_firstAnchorPos = scenePos;
                if (!m_anchorPreviewItem) {
                m_anchorPreviewItem = m_scene->addEllipse(-5, -5, 10, 10,
                QPen(QColor("#0078D7"), 2),
                QBrush(QColor(0, 120, 215, 90)));
                m_anchorPreviewItem->setFlag(QGraphicsItem::ItemIgnoresTransformations);
                m_anchorPreviewItem->setZValue(1000);
                }
                m_anchorPreviewItem->setPos(scenePos);
                m_anchorPreviewItem->setVisible(true);
                setTopConsoleText("Калибровка DPI (2/2): теперь кликните конечную точку эталонного отрезка");
                } else {
                m_hasFirstAnchor = false;
                if (m_anchorPreviewItem) m_anchorPreviewItem->setVisible(false);
                double distPx = std::hypot(scenePos.x() - m_firstAnchorPos.x(),
                scenePos.y() - m_firstAnchorPos.y());
                if (distPx < 5.0) {
                setTopConsoleText("Слишком маленькое расстояние между точками. Повторите калибровку.");
                return true;
                }
                bool okLen = false;
                double realMm = QInputDialog::getDouble(
                this,
                "Длина эталонного отрезка",
                QString("Измеренная длина отрезка на снимке: %1 px.\nВведите реальную длину этого отрезка в миллиметрах:")
                .arg(distPx, 0, 'f', 1),
                10.0, 0.01, 10000.0, 2, &okLen
                );
                if (okLen && realMm > 0.0) {
                double dpi = (distPx / realMm) * 25.4;
                m_imageDpiX = dpi;
                m_imageDpiY = dpi;
                m_pxPerMmX = dpi / 25.4;
                m_pxPerMmY = dpi / 25.4;
                QString activeFile = m_currentOpenedFilePath.isEmpty() ? m_currentImagePath : m_currentOpenedFilePath;
                updateBottomConsoleFileStatus(activeFile, m_currentImagePath, true);
                setTopConsoleText(QString("DPI успешно откалиброван: %1 dpi (%2 px/мм)")
                .arg(qRound(dpi))
                .arg(m_pxPerMmX, 0, 'f', 2));
                } else {
                setTopConsoleText("Калибровка DPI отменена");
                }
                m_modeMarkAct->setChecked(true);
                setWorkMode(WorkMode::Mark);
                }
                return true;
                }
                if (m_workMode == WorkMode::AutoTwoPts) {
                    if (!m_pixmapItem->contains(m_pixmapItem->mapFromScene(scenePos))) {
                        return true;
                    }
                    if (isPointInsideCompletedPart(scenePos)) {
                        setTopConsoleText("На этом образце уже проставлены все метки");
                        return true;
                    }
                    int incompleteAtClick = -1;
                    for (int s = 0; s < m_samples.size(); ++s) {
                        if (isSampleIncomplete(s) &&
                            (m_samples[s].wingContour.containsPoint(scenePos, Qt::OddEvenFill) ||
                             m_samples[s].probContour.containsPoint(scenePos, Qt::OddEvenFill))) {
                            incompleteAtClick = s;
                            break;
                        }
                    }
                    if (incompleteAtClick != -1) {
                        m_hoveredIncompleteSample = incompleteAtClick;
                        m_autoModeSuppressed = true;
                        if (m_modeAutoAct) m_modeAutoAct->setEnabled(false);
                        if (m_modeMarkAct) m_modeMarkAct->setChecked(true);
                        setWorkMode(WorkMode::Mark);
                        addMarkerAt(scenePos);
                        return true;
                    }
                    if (!m_hasFirstAnchor) {

                        m_hasFirstAnchor = true;
                        m_firstAnchorPos = scenePos;
                        double r = m_markerRadius;
                        if (!m_anchorPreviewItem) {
                            m_anchorPreviewItem = m_scene->addEllipse(-r, -r, r * 2.0, r * 2.0,
                                                                      QPen(m_markerSelectedColor, m_markerPenWidth),
                                                                      QBrush(QColor(m_markerSelectedColor.red(),
                                                                                    m_markerSelectedColor.green(),
                                                                                    m_markerSelectedColor.blue(), 60)));
                            m_anchorPreviewItem->setFlag(QGraphicsItem::ItemIgnoresTransformations);
                            m_anchorPreviewItem->setZValue(1000);
                        } else {
                            m_anchorPreviewItem->setRect(-r, -r, r * 2.0, r * 2.0);
                            m_anchorPreviewItem->setPen(QPen(m_markerSelectedColor, m_markerPenWidth));
                        }
                        m_anchorPreviewItem->setPos(scenePos);
                        m_anchorPreviewItem->setVisible(true);
                        setTopConsoleText("Авторасстановка (2/2): теперь кликните 2-ю опорную точку — правый узел P2");
                    } else {
                        m_hasFirstAnchor = false;
                        if (m_anchorPreviewItem) m_anchorPreviewItem->setVisible(false);
                        autoPlaceFromTwoAnchors(m_firstAnchorPos, scenePos);
                    }
                    return true;
                }
                QGraphicsItem *clickedItem = m_scene->itemAt(scenePos, m_view->transform());
                bool isBadgeClick = (dynamic_cast<SampleBadgeItem *>(clickedItem) != nullptr) ||
                                    (clickedItem && dynamic_cast<SampleBadgeItem *>(clickedItem->parentItem()) != nullptr);
                if (clickedItem == m_pixmapItem || isBadgeClick) {
                    if (isPointInsideCompletedPart(scenePos)) {
                        setTopConsoleText("На этом крыле/хоботке уже проставлены все метки");
                        return true;
                    }
                    if (isPointForbiddenOutsideMarkerZone(scenePos)) {
                        setTopConsoleText("Точка за пределами области расположения меток этого крыла");
                        return true;
                    }
                    addMarkerAt(scenePos);
                    return true;
                }

                }

                }
    if (event->type() == QEvent::MouseMove && m_draggedMarker) {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        QPoint vpPos = (watched == m_view)
                ? m_view->viewport()->mapFrom(m_view, mouseEvent->pos())
                : mouseEvent->pos();
        QPointF newScenePos = m_view->mapToScene(vpPos) - m_draggedMarkerGrabOffset;
        if (m_pixmapItem) {
            QRectF bounds = m_pixmapItem->sceneBoundingRect();

            newScenePos.setX(qBound(bounds.left(), newScenePos.x(), bounds.right()));
            newScenePos.setY(qBound(bounds.top(), newScenePos.y(), bounds.bottom()));
        }
        m_draggedMarker->setPos(newScenePos);
        return true;
    }


        if (event->type() == QEvent::MouseButtonRelease && m_draggedMarker) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton) {

                if (m_draggedMarker->pos() != m_draggedMarkerStartPos) {
                    QPointF movedPos = m_draggedMarker->pos();
                    m_draggedMarker->setPos(m_draggedMarkerStartPos);
                    pushUndoSnapshot(captureUndoSnapshot());
                    m_draggedMarker->setPos(movedPos);

                    setFileDirty(true);
                    hideAnalysisTabs();
                    if (m_batchMode == BatchMode::Merge) {
                        syncCurrentPageToMergedData();
                    } else if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
                        syncCurrentInnerPageToSeparateData();
                    }
                }

                MarkerItem *movedMarker = m_draggedMarker;
                m_draggedMarker = nullptr;
                for (SampleGroup &g : m_samples) {
                    if (movedMarker && (g.wingMarkers.contains(movedMarker) || g.probMarkers.contains(movedMarker))) {
                        g.needsManualReview = false;
                        g.autoConfidence = 1.0;
                        g.lowConfidenceHint.clear();
                    }
                    g.predictedWingPts.clear();
                    g.predictedProbPts.clear();
                    g.predictionTried = false;
                }



                sortSamplesSpatially();
                rebuildMarkerNumbers();
                updateSampleBadges();

                runBackgroundAnalysis();
                updateGroupListHighlights();
                updateTopConsoleForSample(-1);
                if (m_view && m_view->viewport()) {
                    QPoint vpPos = m_view->viewport()->mapFromGlobal(QCursor::pos());
                    if (m_view->viewport()->rect().contains(vpPos)) {
                        updateHoverContext(m_view->mapToScene(vpPos));
                    }
                }
                return true;

            }
        }
        if (event->type() == QEvent::MouseMove && m_isSelectingRect) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            QPointF curScenePos = m_view->mapToScene(mouseEvent->pos());
            QRectF selRect = QRectF(m_selectStartScenePos, curScenePos).normalized();
            if (m_selectionRectItem) {
                m_selectionRectItem->setRect(selRect);
            }
            m_selectedMarkers.clear();
            for (MarkerItem *m : m_markers) {
                bool inside = selRect.contains(m->pos());
                m->setSelectedHighlight(inside);
                if (inside) {
                    m_selectedMarkers.append(m);
                }
            }
            setTopConsoleText(QString("Выделено меток: %1 (ПКМ — удалить выделенные, Esc — отмена)")
                              .arg(m_selectedMarkers.size()));
            return true;
        }
        if (event->type() == QEvent::MouseMove && !m_isSelectingRect && !m_isPanning) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            QPointF scenePos = m_view->mapToScene(mouseEvent->pos());
            updateHoverContext(scenePos);
        }
        if (event->type() == QEvent::MouseButtonRelease && m_isSelectingRect) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                m_isSelectingRect = false;
                applyCursorStyle(m_cursorStyle);
                if (m_selectedMarkers.isEmpty() && m_selectionRectItem) {
                    m_selectionRectItem->setVisible(false);
                }
                return true;
            }
        }
        if (event->type() == QEvent::MouseMove && m_isPanning) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (!(mouseEvent->buttons() & Qt::LeftButton)) {
                m_isPanning = false;
                applyCursorStyle(m_cursorStyle);
                return true;
            }
            bool ctrlOrPanActive = (mouseEvent->modifiers() & Qt::ControlModifier) || (m_workMode == WorkMode::Pan);
            if (!ctrlOrPanActive) {
                m_isPanning = false;
                applyCursorStyle(m_cursorStyle);
                updateSampleBadges();
                return true;
            }
            QPoint vpPos = mouseEvent->pos();
            bool insideViewport = m_view->viewport()->rect().contains(vpPos);
            bool insideImage = insideViewport && isCursorOverImage(vpPos);
            if (!insideViewport || !insideImage) {
                m_lastPanPos = mouseEvent->position();
                return true;
            }
            QPointF delta = mouseEvent->position() - m_lastPanPos;
            m_lastPanPos = mouseEvent->position();
            m_fitToWindow = false;
            m_view->horizontalScrollBar()->setValue(
                        m_view->horizontalScrollBar()->value() - qRound(delta.x()));
            m_view->verticalScrollBar()->setValue(
                        m_view->verticalScrollBar()->value() - qRound(delta.y()));
            return true;
        }
        if (event->type() == QEvent::MouseButtonRelease && m_isPanning) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                m_isPanning = false;
                applyCursorStyle(m_cursorStyle);
                updateSampleBadges();
                return true;
            }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}


QString MainWindow::validateSampleMarkers(int sampleIdx, int resIdx) const
{
    if (!m_lastAnalysis.valid || resIdx < 0 || resIdx >= m_lastAnalysis.fullGroups) {
        return QString();
    }

    int wingReq = m_lastAnalysis.wingPointsCount;
    bool hasProb = m_lastAnalysis.hasProboscis;
    int step = wingReq + (hasProb ? 2 : 0);
    int baseNum = sampleIdx * step;

    // Вспомогательная функция перевода логических узлов (1..10) в глобальные номера меток образца
    auto globalNumsForLandmarks = [&](const QVector<int> &landmarks) -> QString {
        QStringList nums;
        for (int lm : landmarks) {
            int localSlot = -1;
            if (wingReq == 3) {
                if (lm == 5) localSlot = 0;
                else if (lm == 6) localSlot = 1;
                else if (lm == 7) localSlot = 2;
            } else if (wingReq == 7) {
                if (lm == 1) localSlot = 0;
                else if (lm == 2) localSlot = 1;
                else if (lm == 3) localSlot = 2;
                else if (lm == 5) localSlot = 3;
                else if (lm == 6) localSlot = 4;
                else if (lm == 7) localSlot = 5;
                else if (lm == 8) localSlot = 6;
            } else {
                if (lm >= 1 && lm <= 8) localSlot = lm - 1;
            }
            if (hasProb && (lm == 9 || lm == 10)) {
                localSlot = wingReq + (lm - 9);
            }
            if (localSlot >= 0) {
                nums << QString("№%1").arg(baseNum + localSlot + 1);
            }
        }
        return nums.join(", ");
    };

    // 1. Проверка кубитального индекса Ci [0.71 .. 18.94]
    double ci = m_lastAnalysis.ciVals[resIdx];
    if (ci < 0.71) {
        return QString("Ошибка расстановки меток: вычисленное значение кубитального индекса Ci = %1 меньше минимального значения первого класса (0.71). Проверьте расположение меток: %2")
                .arg(ci, 0, 'f', 3)
                .arg(globalNumsForLandmarks({5, 6, 7}));
    }
    if (ci > 18.94) {
        return QString("Ошибка расстановки меток: вычисленное значение кубитального индекса Ci = %1 больше максимального значения сорокового класса (18.94). Проверьте расположение меток: %2")
                .arg(ci, 0, 'f', 3)
                .arg(globalNumsForLandmarks({5, 6, 7}));
    }

    // 2. Проверка дискоидального смещения DsA [-21.29 .. 17.28]
    if (m_lastAnalysis.canCalcDsa) {
        double dsa = m_lastAnalysis.dsaVals[resIdx];
        if (dsa < -21.29) {
            return QString("Ошибка расстановки меток: вычисленное значение дискоидального смещения DsA = %1° меньше минимального значения первого класса (-21.29°). Проверьте расположение меток: %2")
                    .arg(dsa, 0, 'f', 2)
                    .arg(globalNumsForLandmarks({1, 2, 3, 8}));
        }
        if (dsa > 17.28) {
            return QString("Ошибка расстановки меток: вычисленное значение дискоидального смещения DsA = %1° больше максимального значения сорокового класса (17.28°). Проверьте расположение меток: %2")
                    .arg(dsa, 0, 'f', 2)
                    .arg(globalNumsForLandmarks({1, 2, 3, 8}));
        }
    }

    // 3. Проверка гантельного индекса Hi [0.523 .. 1.537]
    if (m_lastAnalysis.canCalcHi) {
        double hi = m_lastAnalysis.hiVals[resIdx];
        if (hi < 0.523) {
            return QString("Ошибка расстановки меток: вычисленное значение гантельного индекса Hi = %1 меньше минимального значения первого класса (0.523). Проверьте расположение меток: %2")
                    .arg(hi, 0, 'f', 3)
                    .arg(globalNumsForLandmarks({3, 4, 6, 7}));
        }
        if (hi > 1.537) {
            return QString("Ошибка расстановки меток: вычисленное значение гантельного индекса Hi = %1 больше максимального значения сорокового класса (1.537). Проверьте расположение меток: %2")
                    .arg(hi, 0, 'f', 3)
                    .arg(globalNumsForLandmarks({3, 4, 6, 7}));
        }
    }

    // 4. Проверка длины хоботка Dh [5.5 .. 8.0 мм] (только когда DPI задан и длина в мм)
    if (m_lastAnalysis.hasProboscis && m_lastAnalysis.probInMm) {
        double dh = m_lastAnalysis.probVals[resIdx];
        if (dh < 5.5) {
            return QString("Ошибка расстановки меток: вычисленное значение длины хоботка Dh = %1 мм меньше допустимого минимума (5.5 мм). Проверьте расположение меток: %2")
                    .arg(dh, 0, 'f', 2)
                    .arg(globalNumsForLandmarks({9, 10}));
        }

        if (dh > 8.0) {
            return QString("Ошибка расстановки меток: вычисленное значение длины хоботка Dh = %1 мм более восьми миллиметров. Проверьте расположение меток: %2")
                    .arg(dh, 0, 'f', 2)
                    .arg(globalNumsForLandmarks({9, 10}));
        }
    }

    return QString();
}

void MainWindow::addMarkerAt(const QPointF &scenePos)
{
    pushUndoSnapshot(captureUndoSnapshot());
    QPointF offset(m_markerOffsetX, m_markerOffsetY);

    int targetSample = -1;

    // 1. Проверяем попадание внутрь контура уже размечаемого неполного образца
    for (int s = 0; s < m_samples.size(); ++s) {
        if (isSampleIncomplete(s) &&
                (m_samples[s].wingContour.containsPoint(scenePos, Qt::OddEvenFill) ||
                 m_samples[s].probContour.containsPoint(scenePos, Qt::OddEvenFill))) {
            targetSample = s;
            break;
        }
    }

    // 2. Если контур ещё не сформирован (1–2 точки) или клик у края того же крыла —
    //    ищем ближайший неполный образец в пределах полного размаха крыла
    if (targetSample == -1) {
        double knownWingSpan = 0.0;
        for (const SampleGroup &g : m_samples) {
            QVector<QPointF> wPts;
            for (MarkerItem *m : g.wingMarkers) if (m) wPts.append(m->pos());
            for (int i = 0; i < wPts.size(); ++i) {
                for (int j = i + 1; j < wPts.size(); ++j) {
                    knownWingSpan = qMax(knownWingSpan,
                                         std::hypot(wPts[i].x() - wPts[j].x(), wPts[i].y() - wPts[j].y()));
                }
            }
        }

        bool hasProb = currentSchemeHasProboscis();
        double fallbackRadius = (m_pxPerMmX > 0.0) ? (m_pxPerMmX * 7.5) : 520.0;
        double maxAllowed     = (m_pxPerMmX > 0.0) ? (m_pxPerMmX * 14.0) : 1100.0;

        double bestDist = 1e18;
        for (int s = 0; s < m_samples.size(); ++s) {
            if (!isSampleIncomplete(s)) continue;
            const SampleGroup &candGrp = m_samples[s];

            // Если у образца есть рассчитанные координаты хоботка и клик рядом с ними — привязываем сразу к этому образцу
            if (hasProb && candGrp.activeProbCount() < 2 && candGrp.predictedProbPts.size() == 2) {
                for (const QPointF &pEst : candGrp.predictedProbPts) {
                    double dProb = std::hypot(scenePos.x() - pEst.x(), scenePos.y() - pEst.y());
                    if (dProb < 120.0 && dProb < bestDist) {
                        bestDist = dProb;
                        targetSample = s;
                    }
                }
            }

            bool waitingOnlyForProb = hasProb && (candGrp.activeWingCount() == expectedWingCount()) && (candGrp.activeProbCount() < 2);
            double spanMult = waitingOnlyForProb ? 2.1 : 1.25;
            double effectiveRadius = (knownWingSpan > 20.0)
                    ? qBound(160.0, knownWingSpan * spanMult, maxAllowed)
                    : (waitingOnlyForProb ? fallbackRadius * 1.6 : fallbackRadius);

            double minCandDist = 1e18;
            for (MarkerItem *m : candGrp.wingMarkers) {
                if (!m) continue;
                minCandDist = qMin(minCandDist, std::hypot(scenePos.x() - m->pos().x(), scenePos.y() - m->pos().y()));
            }
            for (MarkerItem *m : candGrp.probMarkers) {
                if (!m) continue;
                minCandDist = qMin(minCandDist, std::hypot(scenePos.x() - m->pos().x(), scenePos.y() - m->pos().y()));
            }

            if (minCandDist < effectiveRadius && minCandDist < bestDist) {
                bestDist = minCandDist;
                targetSample = s;
            }
        }
    }

    // 3. Клик на пустом крыле — создаём новый образец
    if (targetSample == -1) {

        SampleGroup newGrp;
        ensureSampleSlots(newGrp);
        m_samples.append(newGrp);
        targetSample = m_samples.size() - 1;
    }

    SampleGroup &grp = m_samples[targetSample];
    ensureSampleSlots(grp);

    bool placeIntoWing = true;
    int slotIdx = findBestMissingSlot(targetSample, scenePos, placeIntoWing);
    if (slotIdx < 0) {
        placeIntoWing = true;
        slotIdx = 0;
    }

    auto *marker = new MarkerItem(1, m_markerRadius, m_markerFontSize, offset);
    marker->setPos(scenePos);
    m_scene->addItem(marker);

    if (placeIntoWing && slotIdx < grp.wingMarkers.size()) {
        grp.wingMarkers[slotIdx] = marker;
    } else if (!placeIntoWing && slotIdx < grp.probMarkers.size()) {
        grp.probMarkers[slotIdx] = marker;
    }
    grp.needsManualReview = false;
    grp.autoConfidence = 1.0;
    grp.lowConfidenceHint.clear();


    if (m_useSampleImageAdjAct && m_useSampleImageAdjAct->isChecked()) {
        grp.imgAdj = m_currentImgAdj;
        grp.imgAdj.hasCustom = !m_currentImgAdj.isDefault();
    }



    // Сортируем образцы по их положению на снимке (по столбцам слева направо, внутри столбца сверху вниз)
    sortSamplesSpatially();
    rebuildMarkerNumbers();
    updateGroupList();

    // Находим актуальный индекс образца после сортировки и фиксируем его как активный
    for (int s = 0; s < m_samples.size(); ++s) {
        if (m_samples[s].wingMarkers.contains(marker) || m_samples[s].probMarkers.contains(marker)) {
            m_activeSampleForImgAdj = s;
            break;
        }
    }


    int placedNum = m_markers.indexOf(marker) + 1;
    setTopConsoleText(QString("Добавлена метка №%1 (X: %2, Y: %3)")
                      .arg(placedNum)
                      .arg(qRound(scenePos.x()))
                      .arg(qRound(scenePos.y())));

    if (m_view && m_view->viewport()) {
        QPoint vpPos = m_view->viewport()->mapFromGlobal(QCursor::pos());
        if (m_view->viewport()->rect().contains(vpPos)) {
            updateHoverContext(m_view->mapToScene(vpPos));
        }
    }

    setFileDirty(true);
    hideAnalysisTabs();
    if (m_batchMode == BatchMode::Merge) {
        syncCurrentPageToMergedData();
    } else if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
        syncCurrentInnerPageToSeparateData();
    }

    if (m_pendingDpiEstimateMode > 0 && m_imageDpiX <= 0.0) {
        estimateDpiFromFirstWing(m_pendingDpiEstimateMode == 1);
    }
    updateTopConsoleForSample(-1);
}


void MainWindow::removeMarker(MarkerItem *marker)
{
    if (!marker) return;
    m_selectedMarkers.removeAll(marker);
    UndoSnapshot beforeRemove = captureUndoSnapshot();
    for (int s = 0; s < m_samples.size(); ++s) {
        SampleGroup &grp = m_samples[s];
        int wIdx = grp.wingMarkers.indexOf(marker);
        if (wIdx != -1) {
            if (s < m_wingBadges.size() && m_wingBadges[s]) {
                grp.lastWingBadgePos = m_wingBadges[s]->pos() - QPointF(m_wingBadgeOffsetX, m_wingBadgeOffsetY);
                grp.hasLastWingPos = true;
            }
            grp.wingMarkers[wIdx] = nullptr;
            grp.predictedWingPts.clear();
            grp.predictedProbPts.clear();
            grp.predictionTried = false;

            m_scene->removeItem(marker);
            delete marker;
            if (grp.isEmpty()) {
                m_samples.removeAt(s);
            }
            rebuildMarkerNumbers();
            updateGroupList();
            setFileDirty(true);
            hideAnalysisTabs();

            if (m_batchMode == BatchMode::Merge) {
                syncCurrentPageToMergedData();
            } else if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
                syncCurrentInnerPageToSeparateData();
            }

            setTopConsoleText("Метка крыла удалена");

            if (m_markers.isEmpty() && m_pixmapItem && m_workMode == WorkMode::Mark) {
                updateTopConsoleIdleStatus();
            }
            m_cursorOverCompleteSample = false;
            applyCursorStyle(m_cursorStyle);
            if (m_view && m_view->viewport()) {
                QPoint vpPos = m_view->viewport()->mapFromGlobal(QCursor::pos());
                if (m_view->viewport()->rect().contains(vpPos)) {
                    updateHoverContext(m_view->mapToScene(vpPos));
                }
            }
            updateTopConsoleForSample(-1);
            pushUndoSnapshot(beforeRemove);

            return;
        }
        int pIdx = grp.probMarkers.indexOf(marker);
        if (pIdx != -1) {
            grp.probMarkers[pIdx] = nullptr;


            m_scene->removeItem(marker);
            delete marker;
            if (grp.isEmpty()) {
                m_samples.removeAt(s);
            }
            rebuildMarkerNumbers();
            updateGroupList();
            setFileDirty(true);
            hideAnalysisTabs();

            if (m_batchMode == BatchMode::Merge) {
                syncCurrentPageToMergedData();
            } else if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
                syncCurrentInnerPageToSeparateData();
            }
            setTopConsoleText("Метка хоботка удалена");


            if (m_markers.isEmpty() && m_pixmapItem && m_workMode == WorkMode::Mark) {
                updateTopConsoleIdleStatus();
            }
            m_cursorOverCompleteSample = false;
            applyCursorStyle(m_cursorStyle);
            if (m_view && m_view->viewport()) {
                QPoint vpPos = m_view->viewport()->mapFromGlobal(QCursor::pos());
                if (m_view->viewport()->rect().contains(vpPos)) {
                    updateHoverContext(m_view->mapToScene(vpPos));
                }
            }
            updateTopConsoleForSample(-1);
            pushUndoSnapshot(beforeRemove);


            return;
        }


    }
    updateTopConsoleForSample(-1);

}
void MainWindow::clearMarkerSelection()
{
    for (MarkerItem *m : m_selectedMarkers) {
        if (m) {
            m->setSelectedHighlight(false);
        }
    }
    m_selectedMarkers.clear();
    if (m_selectionRectItem) {
        m_selectionRectItem->setVisible(false);
    }
}
void MainWindow::removeSelectedMarkers()
{
    bool anchorRemoved = false;
    if (m_hasFirstAnchor && m_anchorPreviewItem && m_anchorPreviewItem->isVisible() && m_selectionRectItem) {
        if (m_selectionRectItem->rect().contains(m_anchorPreviewItem->pos())) {
            m_hasFirstAnchor = false;
            m_anchorPreviewItem->setVisible(false);
            anchorRemoved = true;
        }
    }
    if (m_selectedMarkers.isEmpty() && !anchorRemoved) return;
    if (!m_selectedMarkers.isEmpty()) {
            pushUndoSnapshot(captureUndoSnapshot());
        }
    int removedCount = 0;
    for (MarkerItem *marker : m_selectedMarkers) {
        if (!marker) continue;
        for (int s = 0; s < m_samples.size(); ++s) {
            SampleGroup &grp = m_samples[s];
            int wIdx = grp.wingMarkers.indexOf(marker);
            if (wIdx != -1) {
                if (s < m_wingBadges.size() && m_wingBadges[s]) {
                    grp.lastWingBadgePos = m_wingBadges[s]->pos() - QPointF(m_wingBadgeOffsetX, m_wingBadgeOffsetY);
                    grp.hasLastWingPos = true;
                }
                grp.wingMarkers[wIdx] = nullptr;
                m_scene->removeItem(marker);
                delete marker;
                removedCount++;
                break;
            }
            int pIdx = grp.probMarkers.indexOf(marker);
            if (pIdx != -1) {
                grp.probMarkers[pIdx] = nullptr;
                m_scene->removeItem(marker);
                delete marker;
                removedCount++;
                break;
            }
        }
    }
    for (int s = m_samples.size() - 1; s >= 0; --s) {
        if (m_samples[s].isEmpty()) {
            m_samples.removeAt(s);
        }
    }
    m_selectedMarkers.clear();
    if (m_selectionRectItem) m_selectionRectItem->setVisible(false);
    rebuildMarkerNumbers();
    updateGroupList();
    setFileDirty(true);
    hideAnalysisTabs();
    if (m_batchMode == BatchMode::Merge) {
        syncCurrentPageToMergedData();
    } else if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
        syncCurrentInnerPageToSeparateData();
    }

    if (anchorRemoved && removedCount == 0) {


        setTopConsoleText("Авторасстановка (1/2): опорная точка P1 удалена. Кликните левый узел P1");
    } else {
        setTopConsoleText(QString("Удалено меток: %1%2 (осталось: %3)")
                          .arg(removedCount)
                          .arg(anchorRemoved ? " + опорная точка P1" : "")
                          .arg(m_markers.size()));
    }
    if (m_view && m_view->viewport()) {
        QPoint vpPos = m_view->viewport()->mapFromGlobal(QCursor::pos());
        if (m_view->viewport()->rect().contains(vpPos)) {
            updateHoverContext(m_view->mapToScene(vpPos));
        }
    }
    updateTopConsoleForSample(-1);
}

void MainWindow::autoPlaceFromTwoAnchors(const QPointF &rawP1, const QPointF &rawP2)
{
    autoPlaceFromTwoAnchorsRefined(rawP1, rawP2);
}
namespace WingGeom {
    constexpr double kBaseMm          = 2.65;   // эталонная длина отрезка P1–P2 крыла, мм
    constexpr double kMinBaseMm       = 0.80;   // минимально допустимый базис, мм
    constexpr double kRefineR         = 0.14;   // радиус окна субпиксельного уточнения узла жилки, мм
    constexpr double kTipSearchMm     = 0.55;   // окно поиска и дотяжки кончика хоботка, мм
    constexpr double kContrastMin     = 6.5;    // минимальный контраст признака (уровни сигнала)
    constexpr double kFallbackPxPerMm = 23.622; // 600 dpi по умолчанию
}

double MainWindow::mmToPx(double mm, double fallbackLen12Px) const
{
    if (m_pxPerMmX > 0.0) return mm * m_pxPerMmX;
    if (fallbackLen12Px > 0.0) {
        return mm * (fallbackLen12Px / WingGeom::kBaseMm);
    }
    return mm * WingGeom::kFallbackPxPerMm;
}

NormPoint MainWindow::normalizeAgainstBase(const QPointF &p,
                                                       const QPointF &p1,
                                                       const QPointF &p2)
{
    NormPoint np;
    const QPointF d = p2 - p1;
    const double len = std::hypot(d.x(), d.y());
    if (len < 1e-9) return np;
    const QPointF ey(-d.y() / len, d.x() / len);
    const QPointF rel = p - p1;
    np.u = (rel.x() * d.x() + rel.y() * d.y()) / (len * len);
    np.v = (rel.x() * ey.x() + rel.y() * ey.y()) / len;
    np.valid = true;
    return np;
}

QPointF MainWindow::denormalizeAgainstBase(const NormPoint &np,
                                           const QPointF &p1,
                                           const QPointF &p2)
{
    const QPointF d = p2 - p1;
    const double len = std::hypot(d.x(), d.y());
    const QPointF ey(-d.y() / len, d.x() / len);
    return p1 + d * np.u + ey * (np.v * len);
}

MainWindow::RefinedPoint MainWindow::refineDarkStructure(const QPointF &imgPos,
                                                         double radiusMm,
                                                         double refLen12Px) const
{
    RefinedPoint out;
    out.imgPos = imgPos;
    out.refined = false;
    out.contrast = 0.0;
    if (m_cachedGrayImage.isNull()) return out;

    const int W = m_cachedGrayImage.width();
    const int H = m_cachedGrayImage.height();

    double r = qBound(3.0, mmToPx(radiusMm, refLen12Px), 45.0);
    QPointF c = imgPos;
    const double r0 = r;
    double lastBg = m_sheetBgGray;

    for (int iter = 0; iter < 3; ++iter) {
        const int ri = qMax(2, qRound(r));
        const int x0 = qMax(0, qRound(c.x()) - ri), x1 = qMin(W - 1, qRound(c.x()) + ri);
        const int y0 = qMax(0, qRound(c.y()) - ri), y1 = qMin(H - 1, qRound(c.y()) + ri);
        if (x1 < x0 || y1 < y0) return out;

        // Локальный фон плёнки ячейки: 75-й перцентиль яркости окна
        int hist[256] = {0};
        long cnt = 0;
        for (int y = y0; y <= y1; ++y) {
            const uchar *line = m_cachedGrayImage.constScanLine(y);
            for (int x = x0; x <= x1; ++x) {
                ++hist[line[x]];
                ++cnt;
            }
        }
        if (cnt <= 0) return out;

        long acc = 0;
        int bgLevel = 255;
        for (int v = 255; v >= 0; --v) {
            acc += hist[v];
            if (acc >= (cnt * 25) / 100) {
                bgLevel = v;
                break;
            }
        }
        const double bg = double(bgLevel);
        lastBg = bg;

        // Определяем масштаб насыщения контраста в окне, чтобы толстая птеростигма
        // не перетягивала центроид с тонких перекрестий жилок
        double maxDrop = 0.0;
        for (int y = y0; y <= y1; ++y) {
            const uchar *line = m_cachedGrayImage.constScanLine(y);
            for (int x = x0; x <= x1; ++x) {
                maxDrop = std::max(maxDrop, bg - double(line[x]));
            }
        }
        if (maxDrop < WingGeom::kContrastMin) return out;

        const double satCap = std::max(WingGeom::kContrastMin, maxDrop * 0.65);
        double sw = 0.0, sx = 0.0, sy = 0.0;
        for (int y = y0; y <= y1; ++y) {
            const uchar *line = m_cachedGrayImage.constScanLine(y);
            for (int x = x0; x <= x1; ++x) {
                double drop = bg - double(line[x]);
                if (drop <= maxDrop * 0.28) continue;
                double wgt = std::min(drop, satCap);
                sw += wgt;
                sx += wgt * x;
                sy += wgt * y;
            }
        }
        if (sw <= 1e-6) return out;

        const QPointF nc(sx / sw, sy / sw);
        const double shift = std::hypot(nc.x() - c.x(), nc.y() - c.y());
        c = nc;
        if (shift < 0.35) break;
        r = std::max(2.5, r * 0.72);
    }

    // Оценка пикового контраста жилки в микро-окрестности уточнённой точки
    const int ri = qMax(2, qRound(r));
    const int x0 = qMax(0, qRound(c.x()) - ri), x1 = qMin(W - 1, qRound(c.x()) + ri);
    const int y0 = qMax(0, qRound(c.y()) - ri), y1 = qMin(H - 1, qRound(c.y()) + ri);
    double peakDark = 0.0;
    for (int y = y0; y <= y1; ++y) {
        const uchar *line = m_cachedGrayImage.constScanLine(y);
        for (int x = x0; x <= x1; ++x) {
            peakDark = std::max(peakDark, lastBg - double(line[x]));
        }
    }
    out.contrast = peakDark;

    const double drift = std::hypot(c.x() - imgPos.x(), c.y() - imgPos.y());
    if (drift <= r0 && out.contrast >= WingGeom::kContrastMin) {
        out.imgPos = c;
        out.refined = true;
    }
    return out;
}

MainWindow::RefinedPoint MainWindow::refineProboscisTipImg(const QPointF &imgTip,
                                                           const QPointF &outwardDir,
                                                           double searchMm,
                                                           double refLen12Px) const
{
    RefinedPoint out;
    out.imgPos = imgTip;
    out.refined = false;
    out.contrast = 0.0;
    if (m_originalImage.isNull() && m_cachedGrayImage.isNull()) return out;

    const QImage &rgb = m_originalImage;
    const bool hasRgb = !rgb.isNull();
    const int W = hasRgb ? rgb.width() : m_cachedGrayImage.width();
    const int H = hasRgb ? rgb.height() : m_cachedGrayImage.height();

    const double searchPx = mmToPx(searchMm, refLen12Px);
    const int ri = qMax(4, qRound(searchPx));
    const int cx = qRound(imgTip.x()), cy = qRound(imgTip.y());
    const int x0 = qMax(0, cx - ri), x1 = qMin(W - 1, cx + ri);
    const int y0 = qMax(0, cy - ri), y1 = qMin(H - 1, cy + ri);
    if (x1 < x0 || y1 < y0) return out;

    QPointF dir = outwardDir;
    const double dl = std::hypot(dir.x(), dir.y());
    if (dl < 1e-9) return out;
    dir /= dl;
    const QPointF perp(-dir.y(), dir.x());

    // Канал поглощения хитина: 0.65*B + 0.35*G (рыжая глосса контрастна, серая тень слабая)
    auto sampleChitin = [&](int x, int y) -> double {
        if (hasRgb) {
            QRgb px = reinterpret_cast<const QRgb *>(rgb.constScanLine(y))[x];
            return 0.65 * qBlue(px) + 0.35 * qGreen(px);
        }
        return double(m_cachedGrayImage.constScanLine(y)[x]);
    };

    // Локальный фон по периметру окна поиска (независим от освещения листа)
    QVector<double> borderVals;
    borderVals.reserve(2 * (x1 - x0 + y1 - y0 + 2));
    for (int x = x0; x <= x1; ++x) {
        borderVals.append(sampleChitin(x, y0));
        borderVals.append(sampleChitin(x, y1));
    }
    for (int y = y0 + 1; y < y1; ++y) {
        borderVals.append(sampleChitin(x0, y));
        borderVals.append(sampleChitin(x1, y));
    }
    double locBg = m_sheetBgGray;
    if (!borderVals.isEmpty()) {
        std::sort(borderVals.begin(), borderVals.end());
        locBg = borderVals[qBound<qsizetype>(0, (borderVals.size() * 75) / 100, borderVals.size() - 1)];
    }

    // Узкий коридор поперёк оси хоботка (±0.28 мм), чтобы не цеплять соседние объекты
    const double maxPerpPx = std::max(3.0, mmToPx(0.28, refLen12Px));

    struct Pxl { int x, y; double w; double proj; };
    QVector<Pxl> dark;
    long total = 0;
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            ++total;
            const double rx = x - imgTip.x();
            const double ry = y - imgTip.y();
            const double pPerp = std::abs(rx * perp.x() + ry * perp.y());
            if (pPerp > maxPerpPx) continue;

            const double wgt = locBg - sampleChitin(x, y);
            if (wgt < 14.0) continue;
            const double proj = rx * dir.x() + ry * dir.y();
            dark.append({x, y, wgt, proj});
        }
    }
    if (dark.isEmpty()) return out;

    // Минимальная площадь кончика в физическом масштабе (мм²)
    const double pxPerMm = mmToPx(1.0, refLen12Px);
    const long minPx = qMax<long>(3, qRound(pxPerMm * pxPerMm * 0.008));
    if (long(dark.size()) < minPx) return out;

    // Верхние 20% тёмных пикселей вдоль наружной оси — это самый кончик
    std::sort(dark.begin(), dark.end(),
              [](const Pxl &a, const Pxl &b) { return a.proj > b.proj; });
    const size_t take = std::max<size_t>(2, dark.size() / 5);

    double sw = 0.0, sx = 0.0, sy = 0.0;
    for (size_t i = 0; i < take; ++i) {
        sw += dark[i].w;
        sx += dark[i].w * dark[i].x;
        sy += dark[i].w * dark[i].y;
    }
    if (sw <= 1e-6) return out;

    out.imgPos = QPointF(sx / sw, sy / sw);
    out.contrast = double(dark.size()) / std::max<long>(1, total);
    const double drift = std::hypot(out.imgPos.x() - imgTip.x(),
                                    out.imgPos.y() - imgTip.y());
    if (drift <= searchPx * 1.15) {
        out.refined = true;
    }
    return out;
}

void MainWindow::autoPlaceFromTwoAnchorsRefined(const QPointF &sceneP1,
                                                const QPointF &sceneP2)
{
    if (!m_pixmapItem) return;

    int schemeIdx = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;
    if (schemeIdx == 0 || schemeIdx == 1) {
        setWorkMode(WorkMode::Mark);
        return;
    }
    // 1. Прогноз и проверки в физической метрике (мм)
    const QPointF rawP1 = mapSceneToImage(sceneP1);
    const QPointF rawP2 = mapSceneToImage(sceneP2);
    const double rawLen12 = std::hypot(rawP2.x() - rawP1.x(), rawP2.y() - rawP1.y());
    if (rawLen12 < mmToPx(WingGeom::kMinBaseMm, rawLen12)) {
        setTopConsoleText("Слишком маленькое расстояние между P1 и P2");
        return;
    }

    QVector<QPointF> predictedP = predictWingFromTwoAnchors(sceneP1, sceneP2);
    if (predictedP.size() < 8) {
        setTopConsoleText("Слишком маленькое расстояние между P1 и P2");
        return;
    }

    pushUndoSnapshot(captureUndoSnapshot());

    // 2. Субпиксельное уточнение узлов крыла в координатах исходного изображения
    //    (опорные P1, P2 уже точно выставлены, уточняем внутренние перекрестия P3..P8)
    QVector<QPointF> imgPts8(8);
    QVector<int> weakSlots;
    int refinedCount = 0;

    for (int k = 0; k < 8; ++k) {
        const QPointF imgPred = mapSceneToImage(predictedP[k]);
        if (k < 2) {
            imgPts8[k] = imgPred;
            ++refinedCount;
        } else {
            const RefinedPoint rp = refineDarkStructure(imgPred, WingGeom::kRefineR, rawLen12);
            imgPts8[k] = rp.imgPos;
            if (rp.refined) {
                ++refinedCount;
            } else {
                weakSlots.append(k);
            }
        }
    }

    // Защита топологии P4 < P3 и P5 < P6 < P7 вдоль оси P1 -> P2 после субпиксельной доводки
    {
        QPointF v12 = imgPts8[1] - imgPts8[0];
        double len12 = std::hypot(v12.x(), v12.y());
        if (len12 > 1e-6) {
            QPointF ex = v12 / len12;
            auto projU = [&](const QPointF &pt) -> double {
                return QPointF::dotProduct(pt - imgPts8[0], ex);
            };
            if (projU(imgPts8[3]) > projU(imgPts8[2])) {
                std::swap(imgPts8[3], imgPts8[2]);
            }
            std::array<QPointF, 3> cub = { imgPts8[4], imgPts8[5], imgPts8[6] };
            std::sort(cub.begin(), cub.end(), [&](const QPointF &a, const QPointF &b) {
                return projU(a) < projU(b);
            });
            imgPts8[4] = cub[0];
            imgPts8[5] = cub[1];
            imgPts8[6] = cub[2];
        }
    }

    QVector<QPointF> scenePts8(8);
    for (int k = 0; k < 8; ++k) {
        scenePts8[k] = mapImageToScene(imgPts8[k]);
    }

    // 3. Оценка достоверности расстановки
    const double wingConf = evaluateWingPlacementConfidence(m_originalImage, imgPts8, weakSlots);

    // 4. Поиск хоботка + субпиксельное уточнение обоих кончиков вдоль оси хоботка
    bool needProboscis = (schemeIdx == 1 || schemeIdx == 3 || schemeIdx == 5);
    QPointF probStart, probEnd;
    int probPixels = 0;
    bool probFound = false;

    if (needProboscis) {
        probFound = detectSingleProboscisForWing(scenePts8, probStart, probEnd, probPixels);
        if (probFound) {
            const QPointF imgA = mapSceneToImage(probStart);
            const QPointF imgB = mapSceneToImage(probEnd);
            const QPointF probAxis = imgB - imgA;
            if (std::hypot(probAxis.x(), probAxis.y()) > 1e-6) {
                const RefinedPoint rA = refineProboscisTipImg(imgA, -probAxis,
                                                              WingGeom::kTipSearchMm, rawLen12);
                const RefinedPoint rB = refineProboscisTipImg(imgB,  probAxis,
                                                              WingGeom::kTipSearchMm, rawLen12);
                if (rA.refined) probStart = mapImageToScene(rA.imgPos);
                if (rB.refined) probEnd   = mapImageToScene(rB.imgPos);
            }
        }

        if (!probFound && !m_suppressNoProboscisWarning) {
            QMessageBox::warning(
                this,
                "Хоботок не обнаружен",
                "На изображении рядом с выбранным крылом не обнаружен хоботок.\n\n"
                "После нажатия «ОК» программа автоматически перейдёт в режим разметки без хоботка "
                "и расставит соответствующие метки."
            );

            int noProbSchemeIdx = (schemeIdx == 1) ? 0 : (schemeIdx == 3) ? 2 : 4;
            if (m_schemeCombo) {
                QSignalBlocker b(m_schemeCombo);
                m_schemeCombo->setCurrentIndex(noProbSchemeIdx);
            }
            m_prevSchemeIdx = noProbSchemeIdx;
            schemeIdx = noProbSchemeIdx;
            needProboscis = false;
            m_pendingDpiEstimateMode = 0;

            if (!m_markers.isEmpty()) {
                int oldWing = (noProbSchemeIdx == 0) ? 3 : (noProbSchemeIdx == 2) ? 7 : 8;
                int oldStep = oldWing + 2;
                QVector<QPointF> trimmedPts;
                int existingGroups = m_markers.size() / oldStep;
                for (int g = 0; g < existingGroups; ++g) {
                    for (int k = 0; k < oldWing; ++k) {
                        trimmedPts.append(m_markers[g * oldStep + k]->pos());
                    }
                }
                while (m_markers.size() > trimmedPts.size()) {
                    MarkerItem *last = m_markers.takeLast();
                    m_scene->removeItem(last);
                    delete last;
                }
                m_samples.clear();
                for (int g = 0; g < existingGroups; ++g) {
                    SampleGroup grp;
                    ensureSampleSlots(grp);
                    for (int k = 0; k < oldWing; ++k) {
                        MarkerItem *m = m_markers[g * oldWing + k];
                        m->setPos(trimmedPts[g * oldWing + k]);
                        grp.wingMarkers[k] = m;
                    }
                    m_samples.append(grp);
                }
            }
        }
        if (!probFound) {
            m_pendingDpiEstimateMode = 0;
        }
    }

    // 5. Подготовка слотов крыла в соответствии со схемой
    QVector<QPointF> wingPoints;
    if (schemeIdx == 2 || schemeIdx == 3) {
        wingPoints << scenePts8[0] << scenePts8[1] << scenePts8[2]
                   << scenePts8[4] << scenePts8[5] << scenePts8[6] << scenePts8[7];
    } else {
        wingPoints = scenePts8;
    }

    int refillSampleIdx = -1;
    for (int s = 0; s < m_samples.size(); ++s) {
        if (m_samples[s].activeWingCount() == 0 && m_samples[s].activeProbCount() > 0) {
            refillSampleIdx = s;
            break;
        }
    }

    QPointF offset(m_markerOffsetX, m_markerOffsetY);
    if (refillSampleIdx != -1) {
        SampleGroup &grp = m_samples[refillSampleIdx];
        ensureSampleSlots(grp);
        for (int i = 0; i < wingPoints.size() && i < grp.wingMarkers.size(); ++i) {
            auto *m = new MarkerItem(1, m_markerRadius, m_markerFontSize, offset);
            m->setPos(wingPoints[i]);
            m_scene->addItem(m);
            grp.wingMarkers[i] = m;
        }
        grp.normPts8.clear();
        for (int k = 0; k < 8; ++k) {
            grp.normPts8.append(normalizeAgainstBase(imgPts8[k], imgPts8[0], imgPts8[1]));
        }
        grp.hasLastWingPos = false;
        setWorkMode(m_workMode);
        rebuildMarkerNumbers();
        updateGroupList();
        setFileDirty(true);
        hideAnalysisTabs();
        if (m_batchMode == BatchMode::Merge) {
            syncCurrentPageToMergedData();
        } else if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
            syncCurrentInnerPageToSeparateData();
        }
        setTopConsoleText(QString("Метки крыла образца №%1 восстановлены (метки хоботка сохранены без дублирования).")
                          .arg(refillSampleIdx + 1));
        return;
    }

    // 6. Создание нового образца
    SampleGroup newGrp;
    ensureSampleSlots(newGrp);
    for (int i = 0; i < wingPoints.size() && i < newGrp.wingMarkers.size(); ++i) {
        auto *m = new MarkerItem(1, m_markerRadius, m_markerFontSize, offset);
        m->setPos(wingPoints[i]);
        m_scene->addItem(m);
        newGrp.wingMarkers[i] = m;
    }
    if (needProboscis && probFound && newGrp.probMarkers.size() == 2) {
        QPointF probPts[2] = { probStart, probEnd };
        for (int j = 0; j < 2; ++j) {
            auto *m = new MarkerItem(1, m_markerRadius, m_markerFontSize, offset);
            m->setPos(probPts[j]);
            m_scene->addItem(m);
            newGrp.probMarkers[j] = m;
        }
    }

    newGrp.autoConfidence = wingConf;
    newGrp.predictedWingPts = wingPoints;
    newGrp.normPts8.reserve(8);
    for (int k = 0; k < 8; ++k) {
        newGrp.normPts8.append(normalizeAgainstBase(imgPts8[k], imgPts8[0], imgPts8[1]));
    }
    newGrp.predictionTried = true;
    if (needProboscis && probFound) {
        newGrp.predictedProbPts = { probStart, probEnd };
    }

    if (m_useSampleImageAdjAct && m_useSampleImageAdjAct->isChecked()) {
        newGrp.imgAdj = m_currentImgAdj;
        newGrp.imgAdj.hasCustom = !m_currentImgAdj.isDefault();
    }

    MarkerItem *firstNewMarker = nullptr;
    for (MarkerItem *m : newGrp.wingMarkers) {
        if (m) {
            firstNewMarker = m;
            break;
        }
    }

    m_samples.append(newGrp);
    setWorkMode(m_workMode);
    sortSamplesSpatially();
    rebuildMarkerNumbers();
    updateGroupList();

    if (firstNewMarker) {
        for (int s = 0; s < m_samples.size(); ++s) {
            if (m_samples[s].wingMarkers.contains(firstNewMarker)) {
                m_activeSampleForImgAdj = s;
                break;
            }
        }
    }
    setFileDirty(true);
    hideAnalysisTabs();
    if (m_batchMode == BatchMode::Merge) {
        syncCurrentPageToMergedData();
    } else if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
        syncCurrentInnerPageToSeparateData();
    }

    if (m_pendingDpiEstimateMode > 0 && m_imageDpiX <= 0.0) {
        estimateDpiFromFirstWing(m_pendingDpiEstimateMode == 1);
    }
    updateTopConsoleForSample(-1);

    QPointF v12 = scenePts8[1] - scenePts8[0];
    double angleDeg = qRadiansToDegrees(std::atan2(v12.y(), v12.x()));
    int totalPlaced = wingPoints.size() + ((needProboscis && probFound) ? 2 : 0);
    QString probInfo = (needProboscis && probFound) ? QString(" | хоботок: %1 px").arg(probPixels) : "";
    setTopConsoleText(QString("Расставлено меток: %1 (угол: %2°, уточнено узлов: %3/8%4). Кликните P1 для следующего образца.")
                      .arg(totalPlaced)
                      .arg(angleDeg, 0, 'f', 1)
                      .arg(refinedCount)
                      .arg(probInfo));
}




QVector<QPointF> MainWindow::predictWingFromTwoAnchors(const QPointF &sceneRawP1, const QPointF &sceneRawP2)
{
    QVector<QPointF> emptyResult;
    if (!m_pixmapItem) return emptyResult;

    QPointF rawP1 = mapSceneToImage(sceneRawP1);
    QPointF rawP2 = mapSceneToImage(sceneRawP2);
    QPointF rawVec12 = rawP2 - rawP1;
    double rawLen12 = std::hypot(rawVec12.x(), rawVec12.y());
    if (rawLen12 < 15.0) return emptyResult;

    double angleDeg = qRadiansToDegrees(std::atan2(rawVec12.y(), rawVec12.x()));

    double padLeft = rawLen12 * 0.90;
    double padRight = rawLen12 * 0.45;
    double padTop = rawLen12 * 0.25;
    double padBottom = rawLen12 * 1.85;

    int w = qRound(padLeft + rawLen12 + padRight);
    int h = qRound(padTop + padBottom);
    if (w < 30 || h < 30) return emptyResult;

    // Если крыло лежит справа налево (rawVec12.x() < 0), отражаем локальную ось Y вниз,
    // чтобы внутри alignedCrop диск крыла ВСЕГДА находился снизу (как у левых крыльев)
    bool flipLocalY = (rawVec12.x() < 0.0);

    QTransform localToScene;
    localToScene.translate(rawP1.x(), rawP1.y());
    localToScene.rotate(angleDeg);
    if (flipLocalY) {
        localToScene.scale(1.0, -1.0);
    }
    localToScene.translate(-padLeft, -padTop);

    bool invertible = false;
    QTransform sceneToLocal = localToScene.inverted(&invertible);
    if (!invertible) return emptyResult;

    QImage alignedCrop(w, h, QImage::Format_Grayscale8);
    alignedCrop.fill(255);
    {
        QPainter painter(&alignedCrop);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        painter.setTransform(sceneToLocal);
        painter.drawPixmap(0, 0, m_pixmapItem->pixmap());
    }


    QVector<double> integral((w + 1) * (h + 1), 0.0);
    for (int y = 0; y < h; ++y) {
        const uchar *line = alignedCrop.constScanLine(y);
        double rowSum = 0.0;
        for (int x = 0; x < w; ++x) {
            rowSum += (255.0 - line[x]);
            integral[(y + 1) * (w + 1) + (x + 1)] = integral[y * (w + 1) + (x + 1)] + rowSum;
        }
    }

    auto boxMean = [&](int x, int y, int r) -> double {
        int x1 = qMax(0, x - r);
        int x2 = qMin(w - 1, x + r);
        int y1 = qMax(0, y - r);
        int y2 = qMin(h - 1, y + r);
        double area = static_cast<double>((x2 - x1 + 1) * (y2 - y1 + 1));
        double sum = integral[(y2 + 1) * (w + 1) + (x2 + 1)]
                - integral[y1 * (w + 1) + (x2 + 1)]
                - integral[(y2 + 1) * (w + 1) + x1]
                + integral[y1 * (w + 1) + x1];
        return sum / area;
    };
    int rSmall = qBound(1, qRound(rawLen12 * 0.005), 8);
    int rLarge = qBound(5, qRound(rawLen12 * 0.042), 55);
    QVector<double>  veinMap(w * h, 0.0);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            double v = boxMean(x, y, rSmall) - boxMean(x, y, rLarge);
            veinMap[y * w + x] = (v > 4.0) ? v : 0.0;
        }
    }
    QVector<double> ix2(w * h, 0.0), iy2(w * h, 0.0), ixy(w * h, 0.0);
    for (int y = 1; y < h - 1; ++y) {
        for (int x = 1; x < w - 1; ++x) {
            double gx = (veinMap[y * w + (x + 1)] - veinMap[y * w + (x - 1)]) * 0.5;
            double gy = (veinMap[(y + 1) * w + x] - veinMap[(y - 1) * w + x]) * 0.5;
            int idx = y * w + x;
            ix2[idx] = gx * gx;
            iy2[idx] = gy * gy;
            ixy[idx] = gx * gy;
        }
    }
    QVector <double> junctionMap(w * h, 0.0);
    int win = qBound(2, qRound(rawLen12 * 0.010), 12);
    for (int y = win + 1; y < h - win - 1; ++y) {
        for (int x = win + 1; x < w - win - 1; ++x) {
            double vCenter = veinMap[y * w + x];
            if (vCenter <= 0.0) continue;
            double sxx = 0.0, syy = 0.0, sxy = 0.0;
            for (int dy = -win; dy <= win; ++dy) {
                for (int dx = -win; dx <= win; ++dx) {
                    int idx = (y + dy) * w + (x + dx);
                    sxx += ix2[idx];
                    syy += iy2[idx];
                    sxy += ixy[idx];
                }
            }
            double det = sxx * syy - sxy * sxy;
            double trace = sxx + syy;
            double r = det - 0.045 * trace * trace;
            if (r > 0.0) {
                junctionMap[y * w + x] = std::sqrt(r) * vCenter;
            }
        }
    }
    QVector <QPointF> occupiedLocal;
    auto snapLocal = [&](const QPointF &estLocal, double radiusFactor, double minSepFactor = 0.025) -> QPointF {
        int cx = qRound(estLocal.x());
        int cy = qRound(estLocal.y());
        int searchR = qBound(5, qRound(rawLen12 * radiusFactor), qMax(28, qRound(rawLen12 * 0.075)));
        double minSep = rawLen12 * minSepFactor;
        int x1 = qMax(1, cx - searchR);
        int x2 = qMin(w - 2, cx + searchR);
        int y1 = qMax(1, cy - searchR);
        int y2 = qMin(h - 2, cy + searchR);
        double bestScore = 0.0;
        int bestX = cx, bestY = cy;
        for (int y = y1; y <= y2; ++y) {
            for (int x = x1; x <= x2; ++x) {
                double distSq = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                if (distSq > searchR * searchR) continue;
                double jVal = junctionMap[y * w + x];
                if (jVal <= 0.0) continue;
                bool tooClose = false;
                for (const QPointF &occ : occupiedLocal) {
                    if (std::hypot(occ.x() - x, occ.y() - y) < minSep) {
                        tooClose = true;
                        break;
                    }
                }
                if (tooClose) continue;
                double prox = std::exp(-distSq / (2.0 * searchR * searchR * 0.40));
                double score = jVal * prox;
                if (score > bestScore) {
                    bestScore = score;
                    bestX = x;
                    bestY = y;
                }
            }
        }
        if (bestScore > 0.0) {
            double sw = 0.0, sx = 0.0, sy = 0.0;
            for (int dy = -2; dy <= 2; ++dy) {
                for (int dx = -2; dx <= 2; ++dx) {
                    int nx = bestX + dx;
                    int ny = bestY + dy;
                    if (nx >= 0 && nx < w && ny >= 0 && ny < h) {
                        double val = junctionMap[ny * w + nx];
                        sw += val;
                        sx += nx * val;
                        sy += ny * val;
                    }
                }
            }
            if (sw > 1e-6) {
                return QPointF(sx / sw, sy / sw);
            }
        }
        return estLocal;
    };
    auto microSnapAnchor = [&](const QPointF &pt) -> QPointF {
        int cx = qRound(pt.x());
        int cy = qRound(pt.y());
        int r = qBound(2, qRound(rawLen12 * 0.006), 5);
        double sw = 0.0, sx = 0.0, sy = 0.0;
        for (int dy = -r; dy <= r; ++dy) {
            int y = cy + dy;
            if (y < 0 || y >= h) continue;
            for (int dx = -r; dx <= r; ++dx) {
                int x = cx + dx;
                if (x < 0 || x >= w) continue;
                if (dx * dx + dy * dy > r * r) continue;
                double v = veinMap[y * w + x];
                if (v > 0.0) {
                    double prox = std::exp(-(dx * dx + dy * dy) / (2.0 * r * r * 0.5));
                    double wgt = v * prox;
                    sw += wgt;
                    sx += x * wgt;
                    sy += y * wgt;
                }
            }
        }
        return (sw > 1e-6) ? QPointF(sx / sw, sy / sw) : pt;
    };

    QPointF initLocP1(padLeft, padTop);
    QPointF initLocP2(padLeft + rawLen12, padTop);
    QPointF locP1 = microSnapAnchor(initLocP1);
    occupiedLocal.append(locP1);
    QPointF locP2 = microSnapAnchor(initLocP2);
    occupiedLocal.append(locP2);

    QPointF v12 = locP2 - locP1;
    double len12 = std::hypot(v12.x(), v12.y());
    QPointF ex(v12.x() / len12, v12.y() / len12);
    QPointF ey(-ex.y(), ex.x());
    if (ey.y() < 0.0) {
        ey = -ey;
    }

    const double uRef[8] = { 0.0000, 1.0000, 0.4109, 0.1389, 0.4057, 0.5372, 0.6224, 0.3877 };
    const double vRef[8] = { 0.0000, 0.0000, 0.0450, 0.0594, 0.2300, 0.2855, 0.2735, 0.4971 };



    auto rawLocalPoint = [&](int idx) -> QPointF {
        return locP1 + ex * (len12 * uRef[idx]) + ey * (len12 * vRef[idx]);
    };
    auto scoreThreeWayJunction = [&](const QPointF &pt, const QVector<double> &rayAnglesRad, double rayLen) -> double {
        double totalBranchStrength = 0.0;
        int steps = qMax(5, qRound(rayLen));
        for (double ang : rayAnglesRad) {
            double dx = std::cos(ang);
            double dy = std::sin(ang);
            double raySum = 0.0;
            int validSteps = 0;
            for (int s = 3; s <= steps; ++s) {
                int sx = qRound(pt.x() + dx * s);
                int sy = qRound(pt.y() + dy * s);
                if (sx >= 1 && sx < w - 1 && sy >= 1 && sy < h - 1) {
                    double v0 = veinMap[sy * w + sx];
                    double v1 = veinMap[(sy + qRound(dx)) * w + (sx - qRound(dy))];
                    double v2 = veinMap[(sy - qRound(dx)) * w + (sx + qRound(dy))];
                    raySum += qMax(v0, qMax(v1, v2));
                    validSteps++;
                }
            }
            if (validSteps > 0) {
                totalBranchStrength += (raySum / validSteps);
            }
        }
        return totalBranchStrength / qMax(1, rayAnglesRad.size());
    };
    QVector <QPointF>locPredicted(8);
    locPredicted[0] = locP1;
    locPredicted[1] = locP2;
    QPointF estP3 = rawLocalPoint(2);
    {
        int cx = qRound(estP3.x());
        int cy = qRound(estP3.y());
        int searchR = qBound(8, qRound(len12 * 0.055), qMax(32, qRound(len12 * 0.075)));
        double rayLen = qBound(10.0, len12 * 0.065, qMax(30.0, len12 * 0.085));
        QVector<double> p3Branches = {
            qDegreesToRadians(-155.0),
            qDegreesToRadians(5.0),
            qDegreesToRadians(62.0)
        };
        int x1 = qMax(2, cx - searchR);
        int x2 = qMin(w - 3, cx + searchR);
        int y1 = qMax(2, cy - searchR);
        int y2 = qMin(h - 3, cy + searchR);
        double bestScore = 0.0;
        int bestX = cx, bestY = cy;
        for (int y = y1; y <= y2; ++y) {
            for (int x = x1; x <= x2; ++x) {
                double distSq = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                if (distSq > searchR * searchR) continue;
                double vCenter = veinMap[y * w + x];
                if (vCenter <= 0.0) continue;
                double branchScore = scoreThreeWayJunction(QPointF(x, y), p3Branches, rayLen);
                double jVal = junctionMap[y * w + x];
                double prox = std::exp(-distSq / (2.0 * searchR * searchR * 0.50));
                double score = vCenter * (jVal + 1.0) * std::pow(branchScore, 1.5) * prox;
                if (score > bestScore) {
                    bestScore = score;
                    bestX = x;
                    bestY = y;
                }
            }
        }
        if (bestScore > 0.0) {
            double sw = 0.0, sx = 0.0, sy = 0.0;
            for (int dy = -2; dy <= 2; ++dy) {
                for (int dx = -2; dx <= 2; ++dx) {
                    int nx = bestX + dx;
                    int ny = bestY + dy;
                    if (nx >= 0 && nx < w && ny >= 0 && ny < h) {
                        double val = veinMap[ny * w + nx];
                        sw += val;
                        sx += nx * val;
                        sy += ny * val;
                    }
                }
            }
            locPredicted[2] = (sw > 1e-6) ? QPointF(sx / sw, sy / sw) : QPointF(bestX, bestY);
        } else {
            locPredicted[2] = snapLocal(estP3, 0.055, 0.03);
        }
    }
    occupiedLocal.append(locPredicted[2]);
    QPointF deltaP3 = locPredicted[2] - estP3;
    QPointF estP5 = rawLocalPoint(4) + deltaP3 * 0.45;
    locPredicted[4] = snapLocal(estP5, 0.050, 0.03);
    occupiedLocal.append(locPredicted[4]);
    QPointF deltaP5 = locPredicted[4] - rawLocalPoint(4);
    {
        QPointF v13 = locPredicted[2] - locP1;
        double len13 = std::hypot(v13.x(), v13.y());
        QPointF dir13 = (len13 > 1e-6) ? (v13 / len13) : ex;
        QPointF norm13(-dir13.y(), dir13.x());
        double ang13 = std::atan2(dir13.y(), dir13.x());
        double tCenter = 0.44;
        double tHalfSpan = 0.13;
        double sagCenter = len13 * 0.085;
        double sagHalfSpan = qBound(10.0, len13 * 0.12, qMax(36.0, len13 * 0.14));
        double rayLen = qBound(12.0, len13 * 0.22, qMax(36.0, len13 * 0.25));
        double bestScore = 0.0;
        QPointF bestPt = locP1 + v13 * tCenter + norm13 * sagCenter;
        double bestFallbackVein = 0.0;
        QPointF bestFallbackPt = bestPt;
        int stepsAlong = qMax(14, qRound(len13 * tHalfSpan * 2.0));
        int stepsPerp = qMax(8, qRound(sagHalfSpan));
        for (int i = -stepsAlong / 2; i <= stepsAlong / 2; ++i) {
            double t = tCenter + (static_cast<double>(i) / qMax(1, stepsAlong / 2)) * tHalfSpan;
            QPointF baseOnLine = locP1 + v13 * t + norm13 * sagCenter;
            for (int j = -stepsPerp; j <= stepsPerp; ++j) {
                QPointF cand = baseOnLine + norm13 * j;
                int x = qRound(cand.x());
                int y = qRound(cand.y());
                if (x < 2 || x >= w - 2 || y < 2 || y >= h - 2) continue;
                double vCenter = veinMap[y * w + x];
                if (vCenter <= 0.0) continue;
                double normJ = static_cast<double>(j) / static_cast<double>(stepsPerp);

                double prox = std::exp(-(normJ * normJ) * 0.45);
                if (vCenter * prox > bestFallbackVein) {
                    bestFallbackVein = vCenter * prox;
                    bestFallbackPt = cand;
                }
                QPointF toP5 = locPredicted[4] - cand;
                double angToP5 = std::atan2(toP5.y(), toP5.x());
                double branchP5 = scoreThreeWayJunction(cand, { angToP5 }, rayLen);
                double branchMain = scoreThreeWayJunction(cand, { ang13 + M_PI, ang13 }, rayLen * 0.85);
                double jVal = junctionMap[y * w + x];
                double score = (jVal * 0.5 + std::sqrt(vCenter)) * branchMain * (branchP5 * branchP5) * prox;
                if (score > bestScore) {
                    bestScore = score;
                    bestPt = cand;
                }
            }
        }
        locPredicted[3] = (bestScore > 0.0) ? bestPt : bestFallbackPt;
        occupiedLocal.append(locPredicted[3]);
    }
    QPointF estP6 = rawLocalPoint(5) + deltaP5 * 0.85;
    {
        int cx = qRound(estP6.x());
        int cy = qRound(estP6.y());
        int searchR = qBound(8, qRound(len12 * 0.055), qMax(30, qRound(len12 * 0.070)));
        double minSep = len12 * 0.022;
        double rayLen = qBound(6.0, len12 * 0.025, 18.0);
        int x1 = qMax(2, cx - searchR);
        int x2 = qMin(w - 3, cx + searchR);
        int y1 = qMax(2, cy - searchR);
        int y2 = qMin(h - 3, cy + searchR);
        double bestScore = 0.0;
        int bestX = cx, bestY = cy;
        for (int y = y1; y <= y2; ++y) {
            for (int x = x1; x <= x2; ++x) {
                double distSq = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                if (distSq > searchR * searchR) continue;
                double uCand = ((x - locP1.x()) * ex.x() + (y - locP1.y()) * ex.y()) / len12;
                if (uCand > 0.592) continue;
                double vCenter = veinMap[y * w + x];
                if (vCenter <= 0.0) continue;
                bool tooClose = false;
                for (const QPointF &occ : occupiedLocal) {
                    if (std::hypot(occ.x() - x, occ.y() - y) < minSep) {
                        tooClose = true;
                        break;
                    }
                }
                if (tooClose) continue;
                QPointF toP5 = locPredicted[4] - QPointF(x, y);
                double angToP5 = std::atan2(toP5.y(), toP5.x());
                QVector<double> p6Branches = {
                    angToP5,
                    qDegreesToRadians(-3.0),
                    qDegreesToRadians(128.0)
                };
                double branchScore = scoreThreeWayJunction(QPointF(x, y), p6Branches, rayLen);
                double jVal = junctionMap[y * w + x];
                double prox = std::exp(-distSq / (2.0 * searchR * searchR * 0.55));
                double score = vCenter * (jVal + 1.0) * std::pow(branchScore, 1.8) * prox;
                if (score > bestScore) {
                    bestScore = score;
                    bestX = x;
                    bestY = y;
                }
            }
        }
        if (bestScore > 0.0) {
            double sw = 0.0, sx = 0.0, sy = 0.0;
            for (int dy = -2; dy <= 2; ++dy) {
                for (int dx = -2; dx <= 2; ++dx) {
                    int nx = bestX + dx;
                    int ny = bestY + dy;
                    if (nx >= 0 && nx < w && ny >= 0 && ny < h) {
                        double val = veinMap[ny * w + nx];
                        sw += val;
                        sx += nx * val;
                        sy += ny * val;
                    }
                }
            }
            locPredicted[5] = (sw > 1e-6) ? QPointF(sx / sw, sy / sw) : QPointF(bestX, bestY);
        } else {
            locPredicted[5] = snapLocal(estP6, 0.055, 0.022);
        }
    }
    occupiedLocal.append(locPredicted[5]);
    QPointF deltaP6 = locPredicted[5] - rawLocalPoint(5);
    locPredicted[6] = snapLocal(rawLocalPoint(6) + deltaP6 * 0.90, 0.038, 0.018);
    occupiedLocal.append(locPredicted[6]);
    QPointF v56 = locPredicted[5] - locPredicted[4];
    double len56 = std::hypot(v56.x(), v56.y());
    QPointF estP8From6 = locPredicted[5]
            - ex * qMax(len56 * 0.55, len12 * 0.080)
            + ey * qMax(len56 * 1.25, len12 * 0.215);
    QPointF estP8Global = rawLocalPoint(7) + deltaP6 * 0.85;
    QPointF estP8 = estP8From6 * 0.70 + estP8Global * 0.30;
    {
        int cx = qRound(estP8.x());
        int cy = qRound(estP8.y());
        int searchR = qBound(10, qRound(len12 * 0.085), qMax(40, qRound(len12 * 0.11)));
        double minSep = len12 * 0.04;
        double rayLen = qBound(8.0, len12 * 0.055, 28.0);
        QVector <double> p8Branches = {
            qDegreesToRadians(-72.0),
            qDegreesToRadians(175.0),
            qDegreesToRadians(22.0)
        };
        int x1 = qMax(2, cx - searchR);
        int x2 = qMin(w - 3, cx + searchR);
        int y1 = qMax(2, cy - searchR);
        int y2 = qMin(h - 3, cy + searchR);
        double bestScore = 0.0;
        int bestX = cx, bestY = cy;
        for (int y = y1; y <= y2; ++y) {
            for (int x = x1; x <= x2; ++x) {
                double distSq = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                if (distSq > searchR * searchR) continue;
                double vCenter = veinMap[y * w + x];
                if (vCenter <= 0.0) continue;
                bool tooClose = false;
                for (const QPointF &occ : occupiedLocal) {
                    if (std::hypot(occ.x() - x, occ.y() - y) < minSep) {
                        tooClose = true;
                        break;
                    }
                }
                if (tooClose) continue;
                double branchScore = scoreThreeWayJunction(QPointF(x, y), p8Branches, rayLen);
                double jVal = junctionMap[y * w + x];
                double prox = std::exp(-distSq / (2.0 * searchR * searchR * 0.55));
                double score = (jVal + 1.0) * std::pow(branchScore, 1.5) * prox;
                if (score > bestScore) {
                    bestScore = score;
                    bestX = x;
                    bestY = y;
                }
            }
        }
        if (bestScore > 0.0) {
            double sw = 0.0, sx = 0.0, sy = 0.0;
            for (int dy = -2; dy <= 2; ++dy) {
                for (int dx = -2; dx <= 2; ++dx) {
                    int nx = bestX + dx;
                    int ny = bestY + dy;
                    if (nx >= 0 && nx < w && ny >= 0 && ny < h) {
                        double val = veinMap[ny * w + nx] + junctionMap[ny * w + nx];
                        sw += val;
                        sx += nx * val;
                        sy += ny * val;
                    }
                }
            }
            locPredicted[7] = (sw > 1e-6) ? QPointF(sx / sw, sy / sw) : QPointF(bestX, bestY);
        } else {
            locPredicted[7] = snapLocal(estP8, 0.065, 0.03);
        }
        occupiedLocal.append(locPredicted[7]);
    }

    // Топологическая проверка и упорядочивание индексов P3..P8 относительно базиса P1 -> P2
    auto projU = [&](const QPointF &pt) -> double {
        return QPointF::dotProduct(pt - locP1, ex);
    };
    auto projV = [&](const QPointF &pt) -> double {
        return QPointF::dotProduct(pt - locP1, ey);
    };

    // 1. P4 (индекс 3) всегда левее (ближе к P1), чем P3 (индекс 2)
    if (projU(locPredicted[3]) > projU(locPredicted[2])) {
        std::swap(locPredicted[3], locPredicted[2]);
    }

    // 2. Нижние кубитальные узлы P5 (4), P6 (5), P7 (6) всегда идут строго слева направо: P5 < P6 < P7
    std::array<QPointF, 3> cubPts = { locPredicted[4], locPredicted[5], locPredicted[6] };
    std::sort(cubPts.begin(), cubPts.end(), [&](const QPointF &a, const QPointF &b) {
        return projU(a) < projU(b);
    });
    locPredicted[4] = cubPts[0];
    locPredicted[5] = cubPts[1];
    locPredicted[6] = cubPts[2];

    // 3. Проверка P8 (дискоидальная точка, индекс 7): она всегда глубже по ey, чем P5, P6 и P7
    for (int k = 4; k <= 6; ++k) {
        if (projV(locPredicted[k]) > projV(locPredicted[7]) + len12 * 0.06) {
            std::swap(locPredicted[k], locPredicted[7]);
            // После обмена повторно выстраиваем P5 < P6 < P7 по оси ex
            cubPts = { locPredicted[4], locPredicted[5], locPredicted[6] };
            std::sort(cubPts.begin(), cubPts.end(), [&](const QPointF &a, const QPointF &b) {
                return projU(a) < projU(b);
            });
            locPredicted[4] = cubPts[0];
            locPredicted[5] = cubPts[1];
            locPredicted[6] = cubPts[2];
            break;
        }
    }

    // 4. Верхний ряд (P4, P3) всегда выше по оси ey, чем нижний кубитальный ряд (P5, P6, P7)
    if (projV(locPredicted[3]) > projV(locPredicted[4]) && projU(locPredicted[3]) > projU(locPredicted[4]) - len12 * 0.05) {
        std::swap(locPredicted[3], locPredicted[4]);
    }
    if (projV(locPredicted[2]) > projV(locPredicted[5]) && std::abs(projU(locPredicted[2]) - projU(locPredicted[5])) < len12 * 0.12) {
        std::swap(locPredicted[2], locPredicted[5]);
    }

    QVector<QPointF> predictedP(8);
    for (int i = 0; i < 8; ++i) {
        predictedP[i] = mapImageToScene(localToScene.map(locPredicted[i]));
    }
    return predictedP;
}


void MainWindow::updateSampleContours()
{
    int wingPts = expectedWingCount();
    for (SampleGroup &grp : m_samples) {
        QVector<QPointF> aliveWingPts;
        for (MarkerItem *m : grp.wingMarkers) {
            if (m) aliveWingPts.append(m->pos());
        }

        // Если стоят P1 и P2 и крыло ещё не заполнено — рассчитываем точные координаты всех узлов по жилкам
        bool hasP1P2 = (wingPts >= 7 && grp.wingMarkers.size() >= 2 && grp.wingMarkers[0] && grp.wingMarkers[1]);
        bool hasProb = currentSchemeHasProboscis();
        bool needPrediction = m_highlightMarkerZone && hasP1P2 &&
                              (aliveWingPts.size() < wingPts || (hasProb && grp.activeProbCount() < 2));

        if (!hasP1P2 || !m_highlightMarkerZone) {
            grp.predictedWingPts.clear();
            grp.predictedProbPts.clear();
            grp.predictionTried = false;
        } else if (needPrediction && !grp.predictionTried) {
            QTimer::singleShot(15, this, &MainWindow::computePendingPredictions);
        }



        if (aliveWingPts.size() >= 3) {
            if (hasP1P2) {

                QPointF p1 = grp.wingMarkers[0]->pos();
                QPointF p2 = grp.wingMarkers[1]->pos();
                MarkerItem *m8 = grp.wingMarkers.last();
                QPointF v12 = p2 - p1;
                double len12 = std::hypot(v12.x(), v12.y());
                if (len12 > 5.0) {
                    QPointF ex = v12 / len12;
                    QPointF ey(-ex.y(), ex.x());
                    if (m8 && QPointF::dotProduct(m8->pos() - p1, ey) < 0.0) {
                        ey = -ey;
                    }
                    QPolygonF wingPoly;
                    wingPoly << (p1 - ex * (len12 * 0.35) - ey * (len12 * 0.12))
                             << (p1 + ex * (len12 * 0.45) - ey * (len12 * 0.18))
                             << (p2 + ex * (len12 * 0.35) - ey * (len12 * 0.10))
                             << (p2 + ex * (len12 * 0.25) + ey * (len12 * 0.42))
                             << (p1 + ex * (len12 * 0.50) + ey * (len12 * 0.72))
                             << (p1 - ex * (len12 * 0.30) + ey * (len12 * 0.35));
                    grp.wingContour = wingPoly;
                }
            } else {
                QPointF c(0, 0);
                for (const QPointF &pt : aliveWingPts) c += pt;
                c /= aliveWingPts.size();
                std::sort(aliveWingPts.begin(), aliveWingPts.end(), [&](const QPointF &a, const QPointF &b) {
                    return std::atan2(a.y() - c.y(), a.x() - c.x()) <
                            std::atan2(b.y() - c.y(), b.x() - c.x());
                });
                QPolygonF poly;
                for (const QPointF &pt : aliveWingPts) {
                    QPointF dir = pt - c;
                    double d = std::hypot(dir.x(), dir.y());
                    QPointF pad = (d > 1e-3) ? (dir / d) * qMax(45.0, d * 1.4) : QPointF(45.0, 0.0);
                    poly << (pt + pad);
                }
                grp.wingContour = poly;
            }
        } else {
            grp.wingContour.clear();
        }

        MarkerItem *p9Item = (grp.probMarkers.size() > 0) ? grp.probMarkers[0] : nullptr;
        MarkerItem *p10Item = (grp.probMarkers.size() > 1) ? grp.probMarkers[1] : nullptr;
        if (p9Item && p10Item) {
            QPointF p9 = p9Item->pos();
            QPointF p10 = p10Item->pos();
            QPointF v = p10 - p9;
            double len = std::hypot(v.x(), v.y());
            if (len > 5.0) {
                QPointF dir = v / len;
                QPointF norm(-dir.y(), dir.x());
                double padLong = len * 0.08;
                double halfWidth = qBound(14.0, len * 0.13, 65.0);
                QPolygonF probPoly;
                probPoly << (p9  - dir * padLong - norm * halfWidth)
                         << (p10 + dir * padLong - norm * halfWidth)
                         << (p10 + dir * padLong + norm * halfWidth)
                         << (p9  - dir * padLong + norm * halfWidth);
                grp.probContour = probPoly;
            }
        } else if (p9Item || p10Item) {
            QPointF pt = p9Item ? p9Item->pos() : p10Item->pos();
            QPolygonF probPoly;
            probPoly << (pt + QPointF(-90, -45))
                     << (pt + QPointF(90, -45))
                     << (pt + QPointF(90, 45))
                     << (pt + QPointF(-90, 45));
            grp.probContour = probPoly;
        } else {
            grp.probContour.clear();
        }
    }
}
void MainWindow::clearMarkers()
{
    bool hadMarkers = !m_markers.isEmpty() || !m_samples.isEmpty(); // <-- этой строки сейчас нет!
    if (hadMarkers && !m_isRestoringUndo) {
           pushUndoSnapshot(captureUndoSnapshot());
       }
    clearMarkerSelection();
    m_samples.clear();
    for (MarkerItem *marker : m_markers) {
        m_scene->removeItem(marker);
        delete marker;
    }
    m_markers.clear();

    if (hadMarkers) {
        setFileDirty(true);
        hideAnalysisTabs();
        if (m_batchMode == BatchMode::Merge) {
            syncCurrentPageToMergedData();
        } else if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
            syncCurrentInnerPageToSeparateData();
        }
    }
    updateGroupList();


    if (m_pixmapItem && m_workMode == WorkMode::Mark) {
        updateTopConsoleIdleStatus();
    } else {
        setTopConsoleText("Все метки удалены");
    }
    updateTopConsoleForSample(-1);
    m_cursorOverCompleteSample = false;
    m_cursorForbiddenZone = false;
}
void MainWindow::calculateMorphometrics()
{
    if (m_batchMode == BatchMode::Merge) {
        syncCurrentPageToMergedData();
        auto stepForScheme = [](int idx) -> int {
            switch (idx) {
            case 0: return 3;
            case 1: return 5;
            case 2: return 7;
            case 3: return 9;
            case 4: return 8;
            case 5: return 10;
            default: return 8;
            }
        };

        QVector<QPointF> allPoints;
        QVector<int> allSampleNumbers;
        int mainScheme = 4;
        bool hasScheme = false;

        for (int p = 0; p < m_mergedPages.size(); ++p) {
            const MergedPageData &pg = m_mergedPages[p];
            if (!hasScheme && pg.sampleCount > 0) {
                mainScheme = pg.schemeIndex;
                hasScheme = true;
            }
            if (p == m_currentMergedPageIdx && m_pixmapItem) {
                int wingReq = expectedWingCount();
                bool hasProb = currentSchemeHasProboscis();
                for (int s = 0; s < m_samples.size(); ++s) {
                    const SampleGroup &grp = m_samples[s];
                    if (grp.activeWingCount() == wingReq && (!hasProb || grp.activeProbCount() == 2)) {
                        for (MarkerItem *m : grp.wingMarkers) if (m) allPoints.append(m->pos());
                        if (hasProb) {
                            for (MarkerItem *m : grp.probMarkers) if (m) allPoints.append(m->pos());
                        }
                        allSampleNumbers.append(pg.startSampleIndex + s + 1);
                    }
                }
            } else {
                int st = stepForScheme(pg.schemeIndex);
                int fullOnPage = pg.points.size() / st;
                for (int g = 0; g < fullOnPage; ++g) {
                    for (int k = 0; k < st; ++k) {
                        allPoints.append(pg.points[g * st + k]);
                    }
                    allSampleNumbers.append(pg.startSampleIndex + g + 1);
                }
            }
        }

        m_lastAnalysis = AnalysisResult();
        calculateAndShowIndices(allPoints, mainScheme, "Склеенный файл", allSampleNumbers);
        return;
    }

    if (!m_pixmapItem && !m_tpsPoints.isEmpty()) {
        calculateAndShowIndices(m_tpsPoints, m_tpsSchemeIdx, QFileInfo(m_currentOpenedFilePath).fileName());
        return;
    }

    if (m_samples.isEmpty()) {
        QMessageBox::information(this, "Расчет индексов", "На изображении нет расставленных меток.");
        return;
    }

    int wingReq = expectedWingCount();
    bool hasProb = currentSchemeHasProboscis();
    QVector<QPointF> points;
    QVector<int> sampleNumbers;
    int incompleteCount = 0;
    int unverifiedCount = 0;
    for (int s = 0; s < m_samples.size(); ++s) {
        const SampleGroup &grp = m_samples[s];
        if (grp.needsManualReview) {
            unverifiedCount++;
            continue;
        }
        if (grp.activeWingCount() == wingReq && (!hasProb || grp.activeProbCount() == 2)) {
            for (MarkerItem *m : grp.wingMarkers) if (m) points.append(m->pos());
            if (hasProb) {
                for (MarkerItem *m : grp.probMarkers) if (m) points.append(m->pos());
            }
            sampleNumbers.append(s + 1);
        } else {
            incompleteCount++;
        }
    }

    m_lastAnalysis = AnalysisResult();
    calculateAndShowIndices(points, m_schemeCombo->currentIndex(), m_schemeCombo->currentText(), sampleNumbers);
    if ((incompleteCount > 0 || unverifiedCount > 0) && !sampleNumbers.isEmpty()) {
        setTopConsoleText(QString("Рассчитано образцов: %1 (исключено: неполных — %2, требующих проверки достоверности — %3)")
                          .arg(sampleNumbers.size())
                          .arg(incompleteCount)
                          .arg(unverifiedCount));
    }

}

void MainWindow::runBackgroundAnalysis()
{
    if (m_batchMode == BatchMode::Merge) {
        auto stepForScheme = [](int idx) -> int {
            switch (idx) {
            case 0: return 3;
            case 1: return 5;
            case 2: return 7;
            case 3: return 9;
            case 4: return 8;
            case 5: return 10;
            default: return 8;
            }
        };
        QVector<QPointF> allPoints;
        QVector<int> allSampleNumbers;
        int mainScheme = 4;
        bool hasScheme = false;

        for (int p = 0; p < m_mergedPages.size(); ++p) {
            const MergedPageData &pg = m_mergedPages[p];
            if (!hasScheme && pg.sampleCount > 0) {
                mainScheme = pg.schemeIndex;
                hasScheme = true;
            }
            if (p == m_currentMergedPageIdx && m_pixmapItem) {
                int wingReq = expectedWingCount();
                bool hasProb = currentSchemeHasProboscis();
                for (int s = 0; s < m_samples.size(); ++s) {
                    const SampleGroup &grp = m_samples[s];
                    if (grp.needsManualReview) continue;
                    if (grp.activeWingCount() == wingReq && (!hasProb || grp.activeProbCount() == 2)) {

                        for (MarkerItem *m : grp.wingMarkers) if (m) allPoints.append(m->pos());
                        if (hasProb) {
                            for (MarkerItem *m : grp.probMarkers) if (m) allPoints.append(m->pos());
                        }
                        allSampleNumbers.append(pg.startSampleIndex + s + 1);
                    }
                }
            } else {
                int st = stepForScheme(pg.schemeIndex);
                int fullOnPage = pg.points.size() / st;
                for (int g = 0; g < fullOnPage; ++g) {
                    for (int k = 0; k < st; ++k) {
                        allPoints.append(pg.points[g * st + k]);
                    }
                    allSampleNumbers.append(pg.startSampleIndex + g + 1);
                }
            }
        }
        m_lastAnalysis = runMorphometricAnalysis(allPoints, mainScheme, allSampleNumbers);
        return;
    }
    if (!m_pixmapItem && !m_tpsPoints.isEmpty()) {
        m_lastAnalysis = runMorphometricAnalysis(m_tpsPoints, m_tpsSchemeIdx);
        return;
    }

    int wingReq = expectedWingCount();
    bool hasProb = currentSchemeHasProboscis();
    QVector<QPointF> points;
    QVector<int> sampleNumbers;

    for (int s = 0; s < m_samples.size(); ++s) {
        const SampleGroup &grp = m_samples[s];
        if (grp.activeWingCount() == wingReq && (!hasProb || grp.activeProbCount() == 2)) {
            for (MarkerItem *m : grp.wingMarkers) if (m) points.append(m->pos());
            if (hasProb) {
                for (MarkerItem *m : grp.probMarkers) if (m) points.append(m->pos());
            }
            sampleNumbers.append(s + 1);
        }
    }

    int schemeIdx = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;
    m_lastAnalysis = runMorphometricAnalysis(points, schemeIdx, sampleNumbers);
    if (!m_lastAnalysis.valid || m_lastAnalysis.fullGroups < 2) {
        if (m_resultsTable) {
            m_resultsTable->reset();
            m_resultsTable->clearSpans();
            m_resultsTable->clear();
            m_resultsTable->setRowCount(0);
            m_resultsTable->setColumnCount(0);
        }
        if (m_kartashevTable) {
            m_kartashevTable->reset();
            m_kartashevTable->clearSpans();
            m_kartashevTable->clear();
            m_kartashevTable->setRowCount(0);
            m_kartashevTable->setColumnCount(0);
        }
        if (m_kartashevGauge) {
            m_kartashevGauge->setValue(0);
        }
    }


}


AnalysisResult MainWindow::runMorphometricAnalysis(const QVector<QPointF> &points, int schemeIdx,
                                                   const QVector<int> &sampleNumbers) const
{
    AnalysisResult res;
    res.schemeIdx = schemeIdx;

    int step = 8;
    int wingPointsCount = 8;
    bool hasProboscis = false;
    switch (schemeIdx) {
    case 0: step = 3;  wingPointsCount = 3; hasProboscis = false; break;
    case 1: step = 5;  wingPointsCount = 3; hasProboscis = true;  break;
    case 2: step = 7;  wingPointsCount = 7; hasProboscis = false; break;
    case 3: step = 9;  wingPointsCount = 7; hasProboscis = true;  break;
    case 4: step = 8;  wingPointsCount = 8; hasProboscis = false; break;
    case 5: step = 10; wingPointsCount = 8; hasProboscis = true;  break;
    default: break;
    }

    int fullGroups = points.size() / step;
    if (fullGroups == 0) {
        res.valid = false;
        res.errorMessage = QString("Для выбранной схемы требуется минимум %1 меток на один образец.\nСейчас доступно: %2.")
                .arg(step)
                .arg(points.size());
        return res;
    }

    res.valid = true;
    res.fullGroups = fullGroups;
    res.wingPointsCount = wingPointsCount;
    res.canCalcDsa = (wingPointsCount >= 7);
    res.canCalcHi  = (wingPointsCount == 8);
    res.hasProboscis = hasProboscis;

    auto dist = [](const QPointF &a, const QPointF &b) -> double {
        return std::hypot(a.x() - b.x(), a.y() - b.y());
    };

    res.sampleNumbers.resize(fullGroups);
    res.ciVals.resize(fullGroups);
    res.dsaVals.resize(fullGroups);
    res.hiVals.resize(fullGroups);
    res.probVals.resize(fullGroups);
    res.probPxVals.resize(fullGroups);
    res.sampleBreedIndices.resize(fullGroups);
    res.sampleBreedLabels.resize(fullGroups);

    for (int g = 0; g < fullGroups; ++g) {
        int base = g * step;
        double ci = 0.0;
        double hi = 0.0;
        double dsaDeg = 0.0;

        if (wingPointsCount == 3) {
            QPointF p5 = points.at(base + 0);
            QPointF p6 = points.at(base + 1);
            QPointF p7 = points.at(base + 2);
            double d67 = dist(p6, p7);
            ci = (d67 > 1e-9) ? (dist(p5, p6) / d67) : 0.0;
        } else {
            int shift = (wingPointsCount == 8) ? 1 : 0;
            QPointF p1 = points.at(base + 0);
            QPointF p2 = points.at(base + 1);
            QPointF p3 = points.at(base + 2);
            QPointF p5 = points.at(base + 3 + shift);
            QPointF p6 = points.at(base + 4 + shift);
            QPointF p7 = points.at(base + 5 + shift);
            QPointF p8 = points.at(base + 6 + shift);

            double d67 = dist(p6, p7);
            ci = (d67 > 1e-9) ? (dist(p5, p6) / d67) : 0.0;

            if (res.canCalcHi) {
                QPointF p4 = points.at(base + 3);
                double d34 = dist(p3, p4);
                hi = (d34 > 1e-9) ? (dist(p5, p7) / d34) : 0.0;
            }

            if (res.canCalcDsa) {
                double dx12 = p2.x() - p1.x();
                double dy12 = p2.y() - p1.y();
                double len12Sq = dx12 * dx12 + dy12 * dy12;
                if (len12Sq > 1e-9) {
                    double t = ((p3.x() - p1.x()) * dx12 + (p3.y() - p1.y()) * dy12) / len12Sq;
                    QPointF projH(p1.x() + t * dx12, p1.y() + t * dy12);
                    double nx = -dy12;
                    double ny = dx12;
                    double vx = p8.x() - projH.x();
                    double vy = p8.y() - projH.y();
                    double dot = nx * vx + ny * vy;
                    double cross = nx * vy - ny * vx;
                    if (dot < 0.0) {
                        // Крыло снято с обратной стороны (зеркально отражено):
                        // направляем нормаль в сторону диска крыла (P8) и учитываем зеркальность
                        dot = -dot;
                        cross = -cross;
                    }
                    dsaDeg = -qRadiansToDegrees(std::atan2(cross, dot));
                }
            }

        }

        res.sampleNumbers[g] = (g < sampleNumbers.size()) ? sampleNumbers[g] : (g + 1);
        res.ciVals[g] = ci;
        res.dsaVals[g] = dsaDeg;
        res.hiVals[g] = hi;

        if (hasProboscis) {
            QPointF prob1 = points.at(base + wingPointsCount);
            QPointF prob2 = points.at(base + wingPointsCount + 1);
            double dxChord = prob2.x() - prob1.x();
            double dyChord = prob2.y() - prob1.y();
            double chordPx = std::hypot(dxChord, dyChord);

            double curvedPx = chordPx;
            double curvedMm = (m_pxPerMmX > 0.0 && m_pxPerMmY > 0.0)
                    ? std::hypot(dxChord / m_pxPerMmX, dyChord / m_pxPerMmY)
                    : chordPx;

            if (!m_cachedGrayImage.isNull() && chordPx >= 25.0) {
                QPointF pStartImg = mapSceneToImage(prob1);
                QPointF pEndImg   = mapSceneToImage(prob2);
                QPointF vImg = pEndImg - pStartImg;
                double imgChord = std::hypot(vImg.x(), vImg.y());

                if (imgChord >= 25.0) {
                    QPointF dir = vImg / imgChord;
                    QPointF norm(-dir.y(), dir.x());
                    int imgW = m_cachedGrayImage.width();
                    int imgH = m_cachedGrayImage.height();

                    const int numSegs = 16;
                    int maxSearchOff = qBound(8, qRound(imgChord * 0.16), 75);
                    QVector<QPointF> spinePts;
                    spinePts.reserve(numSegs + 1);
                    spinePts.append(pStartImg);

                    for (int s = 1; s < numSegs; ++s) {
                        double t = double(s) / numSegs;
                        QPointF basePt = pStartImg + vImg * t;
                        double sumW = 0.0;
                        double sumOff = 0.0;
                        int hits = 0;

                        for (int off = -maxSearchOff; off <= maxSearchOff; ++off) {
                            QPointF probe = basePt + norm * off;
                            int ix = qRound(probe.x());
                            int iy = qRound(probe.y());
                            if (ix >= 0 && ix < imgW && iy >= 0 && iy < imgH) {
                                double dark = m_sheetBgGray - m_cachedGrayImage.constScanLine(iy)[ix];
                                if (dark > 22.0) {
                                    double wgt = dark * std::exp(-(off * off) / (2.0 * maxSearchOff * maxSearchOff * 0.65));
                                    sumW += wgt;
                                    sumOff += off * wgt;
                                    hits++;
                                }
                            }
                        }

                        if (hits >= 2 && sumW > 0.0) {
                            spinePts.append(basePt + norm * (sumOff / sumW));
                        } else {
                            spinePts.append(basePt);
                        }
                    }
                    spinePts.append(pEndImg);

                    double accPx = 0.0;
                    double accMm = 0.0;
                    for (int i = 0; i + 1 < spinePts.size(); ++i) {
                        double sdx = spinePts[i + 1].x() - spinePts[i].x();
                        double sdy = spinePts[i + 1].y() - spinePts[i].y();
                        accPx += std::hypot(sdx, sdy);
                        if (m_pxPerMmX > 0.0 && m_pxPerMmY > 0.0) {
                            accMm += std::hypot(sdx / m_pxPerMmX, sdy / m_pxPerMmY);
                        }
                    }

                    if (accPx >= chordPx && accPx <= chordPx * 1.18) {
                        curvedPx = accPx;
                        if (m_pxPerMmX > 0.0 && m_pxPerMmY > 0.0) {
                            curvedMm = accMm;
                        }
                    }
                }
            }

            res.probPxVals[g] = curvedPx;
            if (m_pxPerMmX > 0.0 && m_pxPerMmY > 0.0) {
                res.probInMm = true;
                res.probVals[g] = curvedMm;
            } else {
                res.probInMm = false;
                res.probVals[g] = curvedPx;
            }
        }

}
    auto calcColumnStats = [](const QVector<double> &values) -> ColumnStats {
        ColumnStats st;
        int n = values.size();
        if (n == 0) return st;
        double sum = 0.0;
        for (double v : values) sum += v;
        st.mean = sum / n;
        double sqDiffSum = 0.0;
        for (double v : values) {
            double diff = v - st.mean;
            sqDiffSum += diff * diff;
        }
        st.stdDev = std::sqrt(sqDiffSum / n);
        st.cv = (qAbs(st.mean) > 1e-12) ? (st.stdDev / qAbs(st.mean)) * 100.0 : 0.0;
        double margin = (n > 1) ? (1.96 * st.stdDev) : 0.0;
        st.ciMin = st.mean - margin;
        st.ciMax = st.mean + margin;
        return st;
    };

    res.statCi = calcColumnStats(res.ciVals);
    if (res.canCalcDsa) res.statDsa = calcColumnStats(res.dsaVals);
    if (res.canCalcHi)  res.statHi  = calcColumnStats(res.hiVals);
    if (hasProboscis)   res.statProb = calcColumnStats(res.probVals);

    auto laplaceIntervalProb = [](double minV, double maxV, double mean, double stdDev) -> double {
        if (maxV < minV) std::swap(minV, maxV);
        if (stdDev <= 1e-12) {
            return (mean >= minV && mean <= maxV) ? 1.0 : 0.0;
        }
        double denom = stdDev * std::sqrt(2.0);
        double p = 0.5 * std::erf((maxV - mean) / denom) - 0.5 * std::erf((minV - mean) / denom);
        return qBound(0.0, p, 1.0);
    };

    int bCount = m_breedStandards.size();
    res.kartashevPct = QVector<double>(bCount, 0.0);

    if (fullGroups > 1) {
        for (int i = 0; i < bCount; ++i) {
            const BreedStandard &b = m_breedStandards[i];
            double p = laplaceIntervalProb(b.ciMin, b.ciMax, res.statCi.mean, res.statCi.stdDev);
            if (res.canCalcDsa) p *= laplaceIntervalProb(b.dsaMin, b.dsaMax, res.statDsa.mean, res.statDsa.stdDev);
            if (res.canCalcHi)  p *= laplaceIntervalProb(b.hiMin,  b.hiMax,  res.statHi.mean,  res.statHi.stdDev);
            if (hasProboscis && res.probInMm) {
                p *= laplaceIntervalProb(b.probMin, b.probMax, res.statProb.mean, res.statProb.stdDev);
            }
            res.kartashevPct[i] = std::floor(p * 10000.0) / 100.0;
        }
    }

    auto inRange = [](double val, double minV, double maxV) -> bool {
        if (maxV < minV) std::swap(minV, maxV);
        const double eps = 1e-9;
        return (val >= minV - eps && val <= maxV + eps);
    };
    res.breedCounts = QVector<int>(bCount, 0);
    res.hybridCount = 0;

    for (int g = 0; g < fullGroups; ++g) {
        double ciVal = res.ciVals[g];
        double dsaVal = res.dsaVals[g];
        double hiVal = res.hiVals[g];
        double probMmVal = (hasProboscis && res.probInMm) ? res.probVals[g] : 0.0;
        bool useProbForBreed = (hasProboscis && res.probInMm);

        QVector<int> matchedIndices;
        for (int bIdx = 0; bIdx < bCount; ++bIdx) {
            const BreedStandard &b = m_breedStandards[bIdx];
            if (!inRange(ciVal, b.ciMin, b.ciMax)) continue;
            if (res.canCalcDsa && !inRange(dsaVal, b.dsaMin, b.dsaMax)) continue;
            if (res.canCalcHi  && !inRange(hiVal,  b.hiMin,  b.hiMax))  continue;
            if (useProbForBreed && !inRange(probMmVal, b.probMin, b.probMax)) continue;
            matchedIndices.append(bIdx);
        }

        if (matchedIndices.isEmpty()) {
            res.hybridCount++;
            res.sampleBreedIndices[g] = -1;
            res.sampleBreedLabels[g] = "Помесь";
        } else if (matchedIndices.size() == 1) {
            int bestIdx = matchedIndices.first();
            res.breedCounts[bestIdx]++;
            res.sampleBreedIndices[g] = bestIdx;
            res.sampleBreedLabels[g] = m_breedStandards[bestIdx].name;
        } else {
            int bestIdx = matchedIndices.first();
            for (int idx : matchedIndices) {
                if (res.kartashevPct[idx] > res.kartashevPct[bestIdx]) {
                    bestIdx = idx;
                }
            }
            res.breedCounts[bestIdx]++;
            res.sampleBreedIndices[g] = bestIdx;
            res.sampleBreedLabels[g] = QString("%1 (%2 %)").arg(m_breedStandards[bestIdx].name).arg(res.kartashevPct[bestIdx], 0, 'f', 2);
        }
    }
    res.hybridPct = (fullGroups > 0) ? (std::floor(10.0 * (100.0 * res.hybridCount / fullGroups)) / 10.0) : 0.0;


    res.scoreHybrid = static_cast<int>(std::floor(-res.hybridPct / 5.0));
    int prevailingIdx = 0;
    for (int i = 1; i < bCount; ++i) {
        if (res.kartashevPct[i] > res.kartashevPct[prevailingIdx]) {
            prevailingIdx = i;
        }
    }
    res.prevailingBreedIdx = (bCount > 0) ? prevailingIdx : -1;
    res.prevailingPct = (bCount > 0) ? res.kartashevPct[prevailingIdx] : 0.0;
    if (res.prevailingPct >= 100.0) res.scorePrevailing = 5;
    else if (res.prevailingPct >= 90.0) res.scorePrevailing = 4;
    else if (res.prevailingPct >= 80.0) res.scorePrevailing = 3;
    else if (res.prevailingPct >= 70.0) res.scorePrevailing = 2;
    else if (res.prevailingPct >= 60.0) res.scorePrevailing = 1;
    else if (res.prevailingPct >= 50.0) res.scorePrevailing = 0;
    else if (res.prevailingPct >= 40.0) res.scorePrevailing = -1;
    else if (res.prevailingPct >= 30.0) res.scorePrevailing = -2;
    else if (res.prevailingPct >= 20.0) res.scorePrevailing = -3;
    else if (res.prevailingPct >= 10.0) res.scorePrevailing = -4;
    else res.scorePrevailing = -5;
    // Целостность семьи по кубитальному индексу
    double cvCi = (qAbs(res.statCi.mean) > 1e-12) ? (100.0 * res.statCi.stdDev / res.statCi.mean) : 0.0;
    double cvCiFloor = std::floor(100.0 * cvCi) / 100.0;
    if (cvCi < 12.5) {
        res.statusCiIntegrity = 1;
        res.textCiIntegrity = QString("идеальная\nCv = %1 %").arg(cvCiFloor, 0, 'f', 2);
        res.scoreCiIntegrity = 2;
    } else if (cvCi < 20.0) {
        res.statusCiIntegrity = 3;
        res.textCiIntegrity = QString("нормальная\nCv = %1 %").arg(cvCiFloor, 0, 'f', 2);
        res.scoreCiIntegrity = 1;
    } else {
        res.statusCiIntegrity = 4;
        res.textCiIntegrity = QString("не обеспечена\nCv = %1 %").arg(cvCiFloor, 0, 'f', 2);
        res.scoreCiIntegrity = 0;
    }
    // Целостность семьи по гантельному индексу
    if (res.canCalcHi) {
        double cvHi = (qAbs(res.statHi.mean) > 1e-12) ? (100.0 * res.statHi.stdDev / res.statHi.mean) : 0.0;
        double cvHiFloor = std::floor(100.0 * cvHi) / 100.0;
        if (cvHi < 6.5) {
            res.statusHiIntegrity = 1;
            res.textHiIntegrity = QString("идеальная\nCv = %1 %").arg(cvHiFloor, 0, 'f', 2);
            res.scoreHiIntegrity = 2;
        } else if (cvHi < 7.5) {
            res.statusHiIntegrity = 3;
            res.textHiIntegrity = QString("нормальная\nCv = %1 %").arg(cvHiFloor, 0, 'f', 2);
            res.scoreHiIntegrity = 1;
        } else {
            res.statusHiIntegrity = 4;
            res.textHiIntegrity = QString("не обеспечена\nCv = %1 %").arg(cvHiFloor, 0, 'f', 2);
            res.scoreHiIntegrity = 0;
        }
    } else {
        res.textHiIntegrity = "не рассчитывается";
        res.scoreHiIntegrity = 0;
    }
    // Деление на 40 биометрических классов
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
    auto classifyAndScore = [&](const QVector<double> &vals,
            const double cMin[40], const double cMax[40],
            double stdLow, double stdHigh,
            QVector<int> &outHist, QString &outText, int &outStatus) -> int {
        outHist = QVector<int>(40, 0);

        if (bCount == 0 || vals.isEmpty()) {
            outText = "—";
            outStatus = 0;
            return 0;
        }
        if (stdHigh < stdLow) std::swap(stdLow, stdHigh);
        for (double v : vals) {
            if (v < cMin[0]) {
                outHist[0]++;
            } else if (v > cMax[39]) {
                outHist[39]++;
            } else {
                for (int i = 0; i < 40; ++i) {
                    if (v > cMin[i] && v <= cMax[i]) {
                        outHist[i]++;
                        break;
                    }
                }
            }
        }
        int idxLow = 0;
        int idxHigh = 39;
        if (stdLow <= cMin[0]) {
            idxLow = 0;
        } else {
            for (int i = 0; i < 40; ++i) {
                if (stdLow > cMin[i] && stdLow <= cMax[i]) {
                    idxLow = i;
                    break;
                }
            }
        }
        if (stdHigh > cMax[39]) {
            idxHigh = 39;
        } else {
            for (int i = 0; i < 40; ++i) {
                if (stdHigh > cMin[i] && stdHigh <= cMax[i]) {
                    idxHigh = i;
                    break;
                }
            }
        }
        int critRank1 = 0;
        int critRank2 = 0;
        int stepLeft = 0;
        for (int i = idxLow - 1; i >= 0; --i) {
            stepLeft++;
            if (stepLeft <= 3) critRank1 += outHist[i];
            else critRank2 += outHist[i];
        }
        int stepRight = 0;
        for (int i = idxHigh + 1; i < 40; ++i) {
            stepRight++;
            if (stepRight <= 3) critRank1 += outHist[i];
            else critRank2 += outHist[i];
        }
        double pct1 = (100.0 * critRank1) / fullGroups;
        double pct2 = (100.0 * critRank2) / fullGroups;
        if (critRank1 == 0 && critRank2 == 0) {
            outText = "отсутствует";
            outStatus = 1;
            return 3;
        } else if (pct1 < 7.50 && pct2 < 1.00) {
            outText = "несущественная";
            outStatus = 2;
            return 2;
        } else if (pct1 < 15.00 && pct2 < 2.00) {
            outText = "в допустимых\nпределах";
            outStatus = 3;
            return 1;
        } else {
            outText = "гибрид";
            outStatus = 4;
            return 0;
        }
    };
    const BreedStandard &pb = (bCount > 0) ? m_breedStandards[prevailingIdx] : BreedStandard();
    res.scoreHybCi = classifyAndScore(res.ciVals, vecCi_min, vecCi_max, pb.ciMin, pb.ciMax,
                                      res.histCi, res.textHybCi, res.statusHybCi);
    if (res.canCalcDsa) {
        res.scoreHybDsa = classifyAndScore(res.dsaVals, vecDsA_min, vecDsA_max, pb.dsaMin, pb.dsaMax,
                                           res.histDsA, res.textHybDsa, res.statusHybDsa);
    } else {
        res.textHybDsa = "не рассчитывается";
        res.statusHybDsa = 0;
        res.scoreHybDsa = 0;
    }
    if (res.canCalcHi) {
        res.scoreHybHi = classifyAndScore(res.hiVals, vecHi_min, vecHi_max, pb.hiMin, pb.hiMax,
                                          res.histHi, res.textHybHi, res.statusHybHi);
    } else {
        res.textHybHi = "не рассчитывается";
        res.statusHybHi = 0;
        res.scoreHybHi = 0;
    }
    res.totalScore = res.scoreHybrid + res.scorePrevailing + res.scoreCiIntegrity + res.scoreHiIntegrity
            + res.scoreHybCi + res.scoreHybDsa + res.scoreHybHi;
    return res;
}
void MainWindow::populateResultsTables(const AnalysisResult &res)
{

    if (m_fullscreenResultsTable != 0) {
        m_fullscreenResultsTable = 0;
        if (m_leftResWidget) m_leftResWidget->setVisible(true);
        if (m_rightResWidget) m_rightResWidget->setVisible(true);
        if (!m_savedSplitterState.isEmpty() && m_resultsSplitter) {
            m_resultsSplitter->restoreState(m_savedSplitterState);
        }
    }
    int fullGroups = res.fullGroups;

    bool hasSampleList = (m_batchMode == BatchMode::Merge && !m_mergedPages.isEmpty())
            || (m_pixmapItem != nullptr && !m_samples.isEmpty());
    int displayRowsCount = (m_batchMode == BatchMode::Merge && !m_mergedPages.isEmpty())
            ? totalMergedSamplesCount()
            : ((m_pixmapItem != nullptr && !m_samples.isEmpty()) ? m_samples.size() : fullGroups);

    QStringList headers;
    headers << "Номер\nобразца" << "Кубитальный\nиндекс";
    int colDsa = -1, colHi = -1, colProb = -1;
    if (res.canCalcDsa) {
        colDsa = headers.size();
        headers << "Дискоидальное\nсмещение";
    }
    if (res.canCalcHi) {
        colHi = headers.size();
        headers << "Гантельный\nиндекс";
    }
    if (res.hasProboscis) {
        colProb = headers.size();
        headers << (res.probInMm ? "Длина\nхоботка, мм" : "Длина хоботка\n(пикселей)");
    }
    if (m_resultsTitleLabel) {
        if (res.hasProboscis && !res.probInMm) {
            m_resultsTitleLabel->setText(
                "Результаты морфометрии<br>"
                "<span style='font-size: 9pt; color: #EF4444; font-weight: normal;'>"
                "разрешение графического файла не определено - длина хоботка выводится в пикселях"
                "</span>"
            );
        } else {
            m_resultsTitleLabel->setText("Результаты морфометрии");
        }
    }


    int colBreed = headers.size();
    headers << "Предполагаемая\nпорода";
    int rowMean    = displayRowsCount + 1;
    int rowStd     = displayRowsCount + 2;
    int rowCv      = displayRowsCount + 3;
    int rowCiTitle = displayRowsCount + 4;
    int rowCiMin   = displayRowsCount + 5;
    int rowCiMax   = displayRowsCount + 6;
    int totalRows  = displayRowsCount + 7;
    int totalCols  = headers.size();
    m_resultsTable->reset();
    m_resultsTable->clearSpans();
    m_resultsTable->clear();
    m_resultsTable->setRowCount(totalRows);
    m_resultsTable->setColumnCount(totalCols);

    m_resultsTable->horizontalHeader()->setVisible(false);
    m_resultsTable->verticalHeader()->setVisible(false);
    m_resultsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_resultsTable->verticalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_resultsTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_resultsTable->setFocusPolicy(Qt::NoFocus);
    m_resultsTable->setWordWrap(true);
    m_resultsTable->setShowGrid(true);
    m_resultsTable->setGridStyle(Qt::SolidLine);
    bool isDark = (m_currentTheme == AppTheme::Dark);
   #if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
       if (m_currentTheme == AppTheme::System)
           isDark = (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
   #endif
    const QColor tblBaseBg = isDark ? QColor(30, 30, 32)   : QColor(255, 255, 255);
    const QColor tblTextFg = isDark ? QColor(235, 235, 235) : QColor(20, 20, 20);
    const QString gridCol  = isDark ? "#55555A" : "#888888";
    m_resultsTable->setStyleSheet(QString(
                                      "QTableWidget {"
                                      "  background-color: %1;"
                                      "  color: %2;"
                                      "  gridline-color: %3;"
                                      "  border: 1px solid %3;"
                                      "}"
                                      ).arg(tblBaseBg.name(), tblTextFg.name(), gridCol));


    class FullGridDelegate : public QStyledItemDelegate {
      public:
          explicit FullGridDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}
          void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
              QVariant bgVar = index.data(Qt::BackgroundRole);
              if (bgVar.isValid() && bgVar.canConvert<QBrush>()) {
                  painter->fillRect(option.rect, bgVar.value<QBrush>());
              }

              QStyleOptionViewItem opt = option;
              initStyleOption(&opt, index);
              // Отключаем заливку стандартного фона поверх нашей кисти
              opt.backgroundBrush = Qt::NoBrush;
              QStyledItemDelegate::paint(painter, opt, index);

              painter->save();
              painter->setPen(QPen(QColor("#888888"), 1));
              if (index.row() == 0) {
                  painter->drawLine(option.rect.topLeft(), option.rect.topRight());
              }
              if (index.column() == 0) {
                  painter->drawLine(option.rect.topLeft(), option.rect.bottomLeft());
              }
              painter->restore();
          }
      };if (!m_resultsTable->property("hasCustomGrid").toBool()) {
        m_resultsTable->setItemDelegate(new FullGridDelegate(m_resultsTable));
        m_resultsTable->setProperty("hasCustomGrid", true);
    }
    if (m_persistedLeftColWidths.contains(totalCols) && m_persistedLeftColWidths[totalCols].size() == totalCols) {
        const QVector<int> &savedW = m_persistedLeftColWidths[totalCols];

        for (int c = 0; c < totalCols; ++c) {
            m_resultsTable->setColumnWidth(c, savedW[c]);
        }
    } else {
        m_resultsTable->setColumnWidth(0, 85);
        for (int c = 1; c < colBreed; ++c) {
            m_resultsTable->setColumnWidth(c, 115);
        }
        m_resultsTable->setColumnWidth(colBreed, 285);
    }
    m_resultsTable->horizontalHeader()->setStretchLastSection(false);
    m_resultsTable->setRowHeight(0, m_persistedLeftHeaderH);
    for (int r = 1; r <= displayRowsCount; ++r) {
        m_resultsTable->setRowHeight(r, 26);
    }

    if (m_persistedLeftFooterH.size() == 6) {
        m_resultsTable->setRowHeight(rowMean,    m_persistedLeftFooterH[0]);
        m_resultsTable->setRowHeight(rowStd,     m_persistedLeftFooterH[1]);
        m_resultsTable->setRowHeight(rowCv,      m_persistedLeftFooterH[2]);
        m_resultsTable->setRowHeight(rowCiTitle, m_persistedLeftFooterH[3]);
        m_resultsTable->setRowHeight(rowCiMin,   m_persistedLeftFooterH[4]);
        m_resultsTable->setRowHeight(rowCiMax,   m_persistedLeftFooterH[5]);
    }

    QColor headerBg = isDark ? QColor(30, 30, 32) : QColor(255, 255, 255);
    auto setCell = [&](int row, int col, const QString &text, bool isHeader = false) {
        auto *item = new QTableWidgetItem(text);
        item->setTextAlignment(Qt::AlignCenter);
        if (isHeader) {
            item->setBackground(headerBg);
        }
        m_resultsTable->setItem(row, col, item);
    };
    for (int c = 0; c < totalCols; ++c) {
        setCell(0, c, headers[c], true);
    }
    m_resultsTable->setSpan(rowCiTitle, 0, 1, totalCols);
    for (int c = 0; c < totalCols; ++c) {
        setCell(rowCiTitle, c, c == 0 ? "Доверительный интервал 95%" : "", true);
    }
    setCell(rowMean,  0, "Среднее\nзначение", true);
    setCell(rowStd,   0, "Среднее\nквадратичное\nотклонение", true);
    setCell(rowCv,    0, "Коэффициент\nвариации, %", true);
    setCell(rowCiMin, 0, "Минимальное\nзначение", true);
    setCell(rowCiMax, 0, "Максимальное\nзначение", true);
    setCell(rowMean,  colBreed, "х");
    setCell(rowStd,   colBreed, "х");
    setCell(rowCv,    colBreed, "х");
    setCell(rowCiMin, colBreed, "х");
    setCell(rowCiMax, colBreed, "х");
    auto fillStatsCells = [&](int col, const ColumnStats &st, const QString &unitSuffix = QString()) {
        if (col < 0) return;
        auto fmt = [&](double val) -> QString {
            return unitSuffix.isEmpty()
                    ? QString::number(val, 'f', 6)
                    : QString("%1 %2").arg(val, 0, 'f', 6).arg(unitSuffix);
        };
        setCell(rowMean,  col, fmt(st.mean));
        setCell(rowStd,   col, fmt(st.stdDev));
        setCell(rowCv,    col, QString::number(st.cv, 'f', 6));
        setCell(rowCiMin, col, fmt(st.ciMin));
        setCell(rowCiMax, col, fmt(st.ciMax));
    };
    QColor errBg = isDark ? QColor("#5C1D24") : QColor("#FEE2E2");
    QColor errFg = isDark ? QColor("#FCA5A5") : QColor("#991B1B");

    for (int idx = 0; idx < displayRowsCount; ++idx) {
        int row = idx + 1;
        int sampleNum =hasSampleList  ? (idx + 1) : res.sampleNumbers[idx];
        int g = hasSampleList ? res.sampleNumbers.indexOf(sampleNum) : idx;

        setCell(row, 0, QString::number(sampleNum), true);

        if (g < 0) {
            // Образец с недостающими метками: объединяем ячейки со 2-го столбца до конца строки
            if (totalCols > 2) {
                m_resultsTable->setSpan(row, 1, 1, totalCols - 1);
            }
            bool isReviewSample = (m_pixmapItem != nullptr && idx < m_samples.size() && m_samples[idx].needsManualReview);
            QString skipRowMsg = isReviewSample
                    ? QString("Исключён из расчёта: требуется проверка меток (достоверность %1%)")
                      .arg(qRound(m_samples[idx].autoConfidence * 100.0))
                    : QString("На образце проставлены не все метки");
            QString skipRowTip = isReviewSample ? m_samples[idx].lowConfidenceHint : skipRowMsg;

            for (int c = 1; c < totalCols; ++c) {
                setCell(row, c, c == 1 ? skipRowMsg : "");
                if (auto *cell = m_resultsTable->item(row, c)) {
                    cell->setData(Qt::UserRole, isReviewSample ? 3 : 4);
                    cell->setBackground(isReviewSample ? (isDark ? QColor("#452E10") : QColor("#FEF3C7")) : errBg);
                    cell->setForeground(isReviewSample ? (isDark ? QColor("#FDE047") : QColor("#92400E")) : errFg);
                    cell->setToolTip(skipRowTip);
                    QFont f = cell->font();
                    f.setBold(true);
                    cell->setFont(f);
                }
            }

            continue;
        }

        setCell(row, 1, QString::number(res.ciVals[g], 'f', 6));
        if (colDsa != -1) setCell(row, colDsa, QString::number(res.dsaVals[g], 'f', 6));
        if (colHi != -1)  setCell(row, colHi,  QString::number(res.hiVals[g], 'f', 6));
        if (colProb != -1) {
            setCell(row, colProb, QString::number(res.probVals[g], 'f', 6));
        }

        setCell(row, colBreed, res.sampleBreedLabels[g]);
        int badCol = -1;
        double ci = res.ciVals[g];
        if (ci < 0.71 || ci > 18.94) {
            badCol = 1;
        } else if (res.canCalcDsa && (res.dsaVals[g] < -21.29 || res.dsaVals[g] > 17.28)) {
            badCol = colDsa;
        } else if (res.canCalcHi && (res.hiVals[g] < 0.523 || res.hiVals[g] > 1.537)) {
            badCol = colHi;
        } else if (res.hasProboscis && res.probInMm && (res.probVals[g] < 5.5 || res.probVals[g] > 8.0)) {
            badCol = colProb;
        }



        QString errText = validateSampleMarkers(sampleNum - 1, g);
        if (badCol != -1 || !errText.isEmpty()) {
            QString tip = errText.isEmpty() ? "Значение выходит за допустимые пределы" : errText;
            if (badCol != -1) {
                if (auto *valCell = m_resultsTable->item(row, badCol)) {
                    valCell->setData(Qt::UserRole, 4);
                    valCell->setBackground(errBg);
                    valCell->setForeground(errFg);
                    valCell->setToolTip(tip);
                    QFont f = valCell->font();
                    f.setBold(true);
                    valCell->setFont(f);
                }
            }
            if (auto *breedCell = m_resultsTable->item(row, colBreed)) {
                breedCell->setText("Ошибка меток!");
                breedCell->setToolTip(tip);
                breedCell->setData(Qt::UserRole, 4);
                breedCell->setBackground(errBg);
                breedCell->setForeground(errFg);
                QFont f = breedCell->font();
                f.setBold(true);
                breedCell->setFont(f);
            }
        }
    }



    fillStatsCells(1, res.statCi);
    if (colDsa != -1) fillStatsCells(colDsa, res.statDsa);
    if (colHi != -1)  fillStatsCells(colHi,  res.statHi);
    if (colProb != -1) fillStatsCells(colProb, res.statProb);

        if (m_kartashevTable) {
            m_kartashevTable->reset();
            m_kartashevTable->clearSpans();
            m_kartashevTable->clear();

        QStringList list;
        list << "Показатель"
             << "Количество исследованных образцов"
             << "Количество неидентифицированных (помесных) образцов"
             << "Превалирующая порода"
             << "Вероятностная оценка соответствия исследуемой семьи признакам превалирующей породы"
             << "Целостность семьи по кубитальному индексу"
             << "Целостность семьи по гантельному индексу"
             << "Степень гибридизации по кубитальному индексу"
             << "Степень гибридизации по дискоидальному смещению"
             << "Степень гибридизации по гантельному индексу"
             << "Итоговая сумма набранных баллов";
        m_kartashevTable->setRowCount(list.size());
        m_kartashevTable->setColumnCount(3);
        m_kartashevTable->horizontalHeader()->setVisible(false);
        m_kartashevTable->verticalHeader()->setVisible(false);
        m_kartashevTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
        m_kartashevTable->verticalHeader()->setSectionResizeMode(QHeaderView::Interactive);
        m_kartashevTable->horizontalHeader()->setStretchLastSection(false);
        m_kartashevTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_kartashevTable->setSelectionMode(QAbstractItemView::NoSelection);
        m_kartashevTable->setFocusPolicy(Qt::NoFocus);
        m_kartashevTable->setWordWrap(true);
        m_kartashevTable->setShowGrid(true);
        m_kartashevTable->setGridStyle(Qt::SolidLine);
        m_kartashevTable->setStyleSheet(QString(
                                            "QTableWidget {"
                                            "  background-color: %1;"
                                            "  color: %2;"
                                            "  gridline-color: %3;"
                                            "  border: 1px solid %3;"
                                            "}"
                                            ).arg(tblBaseBg.name(), tblTextFg.name(), gridCol));

        if (!m_kartashevTable->itemDelegate()) {
            m_kartashevTable->setItemDelegate(new FullGridDelegate(m_kartashevTable));
        }
        m_kartashevTable->setSpan(3, 1, 1, 2);
        for (int c = 0; c < 3; ++c) {
            m_kartashevTable->setColumnWidth(c, (c < m_persistedRightColWidths.size()) ? m_persistedRightColWidths[c] : 150);
        }
        for (int r = 0; r < 11; ++r) {
            m_kartashevTable->setRowHeight(r, (r < m_persistedRightRowHeights.size()) ? m_persistedRightRowHeights[r] : 34);
        }
        auto makeKItem = [&](int r, int c, const QString &text, Qt::Alignment align = Qt::AlignCenter, int fontSize = 10, bool isHdr = false) -> QTableWidgetItem * {
            auto *it = new QTableWidgetItem(text);
            it->setFont(QFont("", fontSize));
            it->setTextAlignment(align);
            it->setFlags(Qt::ItemIsEnabled);
            if (isHdr) it->setBackground(headerBg);
            m_kartashevTable->setItem(r, c, it);
            return it;
        };
        auto setCellStatus = [&](QTableWidgetItem *it, int level) {
            if (!it || level <= 0) return;
            it->setData(Qt::UserRole, level);
            QColor bg, fg;
            if (level == 1) {
                bg = isDark ? QColor("#163826") : QColor("#DCFCE7");
                fg = isDark ? QColor("#86EFAC") : QColor("#14532D");
            } else if (level == 2) {
                bg = isDark ? QColor("#253A1B") : QColor("#ECFCCB");
                fg = isDark ? QColor("#BEF264") : QColor("#365314");
            } else if (level == 3) {
                bg = isDark ? QColor("#3F2E14") : QColor("#FEF3C7");
                fg = isDark ? QColor("#FDE047") : QColor("#78350F");
            } else if (level == 4) {
                bg = isDark ? QColor("#451A1E") : QColor("#FEE2E2");
                fg = isDark ? QColor("#FCA5A5") : QColor("#7F1D1D");
            }
            it->setBackground(bg);
            it->setForeground(fg);
        };
        for (int i = 0; i < list.size(); ++i) {
            makeKItem(i, 0, list[i], i == 0 ? Qt::AlignCenter : (Qt::AlignVCenter | Qt::AlignLeft), i == 0 ? 11 : 10, i == 0);
        }
        makeKItem(0, 1, "Значение", Qt::AlignCenter, 11, true);
        makeKItem(0, 2, "Баллы", Qt::AlignCenter, 11, true);
        makeKItem(1, 1, QString::number(res.fullGroups));
        makeKItem(1, 2, "");
        makeKItem(2, 1, QString("%1 (%2 %)").arg(res.hybridCount).arg(res.hybridPct, 0, 'f', 1));
        makeKItem(2, 2, QString::number(res.scoreHybrid));
        if (res.prevailingBreedIdx < 0) {
            makeKItem(3, 1, QString("Помесь (%1 %)").arg(res.hybridPct, 0, 'f', 1));
        } else {
            const BreedStandard &pb = m_breedStandards[res.prevailingBreedIdx];
            makeKItem(3, 1, QString("%1\n%2 %3 %").arg(pb.name, pb.latinName).arg(res.prevailingPct, 0, 'f', 2));
        }

        makeKItem(4, 1, QString::number(res.prevailingPct, 'f', 2) + " %");
        makeKItem(4, 2, QString::number(res.scorePrevailing));
        auto *itCiInt = makeKItem(5, 1, res.textCiIntegrity);
        setCellStatus(itCiInt, res.statusCiIntegrity);
        makeKItem(5, 2, QString::number(res.scoreCiIntegrity));
        auto *itHiInt = makeKItem(6, 1, res.textHiIntegrity);
        if (res.canCalcHi) setCellStatus(itHiInt, res.statusHiIntegrity);
        makeKItem(6, 2, QString::number(res.scoreHiIntegrity));
        auto *itHybCi = makeKItem(7, 1, res.textHybCi);
        setCellStatus(itHybCi, res.statusHybCi);
        makeKItem(7, 2, QString::number(res.scoreHybCi));
        auto *itHybDsa = makeKItem(8, 1, res.textHybDsa);
        setCellStatus(itHybDsa, res.statusHybDsa);
        makeKItem(8, 2, QString::number(res.scoreHybDsa));
        auto *itHybHi = makeKItem(9, 1, res.textHybHi);
        setCellStatus(itHybHi, res.statusHybHi);
        makeKItem(9, 2, QString::number(res.scoreHybHi));
        makeKItem(10, 1, "");
        makeKItem(10, 2, QString::number(res.totalScore));
        if (m_kartashevGauge) {
            m_kartashevGauge->setValue(res.totalScore);
        }
        int totalTableH = 2;
        for (int r = 0; r < m_kartashevTable->rowCount(); ++r) {
            totalTableH += m_kartashevTable->rowHeight(r);
        }
        int hScrollH = m_kartashevTable->horizontalScrollBar()
                ? m_kartashevTable->horizontalScrollBar()->sizeHint().height()
                : 16;
        m_kartashevTable->setFixedHeight(totalTableH + hScrollH);
        m_kartashevTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }

        m_resultsTable->viewport()->update();
        if (m_kartashevTable) m_kartashevTable->viewport()->update();

        if (m_tabWidget) {
            m_tabWidget->setTabVisible(2, true);
            m_tabWidget->setTabVisible(3, true);
            m_tabWidget->setCurrentIndex(2);
            QTimer::singleShot(0, this, [this]() { fitResultsTablesToSplitter(); });
        }

        if (m_chartsWidget) {
            m_chartsWidget->updateData(res, m_breedStandards, m_samplePlotColor, isDark);

        }

        updateResultsBottomConsole();
    }


void MainWindow::calculateAndShowIndices(const QVector<QPointF> &points, int schemeIdx,
                                         const QString &sourceTitle, const QVector<int> &sampleNumbers)
{
    Q_UNUSED(sourceTitle);
    m_lastAnalysis = runMorphometricAnalysis(points, schemeIdx, sampleNumbers);
    if (!m_lastAnalysis.valid) {
        if (m_resultsTable) {
            m_resultsTable->clearSpans();
            m_resultsTable->clear();
            m_resultsTable->setRowCount(0);
        }
        if (m_kartashevTable) {
            m_kartashevTable->clearSpans();
            m_kartashevTable->clear();
            m_kartashevTable->setRowCount(0);
        }
        if (m_kartashevGauge) {
            m_kartashevGauge->setValue(0);
        }
        QMessageBox::warning(this, "Недостаточно меток", m_lastAnalysis.errorMessage);
        return;
    }
    populateResultsTables(m_lastAnalysis);
}


void MainWindow::resetZoom()
{
    if (!m_pixmapItem || !m_view) return;
    m_fitToWindow = true;
    QRectF imgRect = m_pixmapItem->sceneBoundingRect();

    QSizeF viewSize = m_view->viewport()->size();
    if (imgRect.isEmpty() || viewSize.isEmpty()) return;

    double scaleX = viewSize.width() / imgRect.width();
    double scaleY = viewSize.height() / imgRect.height();
    m_scale = qMin(scaleX, scaleY);

    m_scene->setSceneRect(imgRect);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_view->setAlignment(Qt::AlignCenter);
    m_view->setTransformationAnchor(QGraphicsView::NoAnchor);

    QTransform t;
    t.scale(m_scale, m_scale);
    m_view->setTransform(t);
    m_view->centerOn(imgRect.center());

    updateZoomActions();
    syncZoomComboText();
}
void MainWindow::applyTransform()
{
    if (!m_pixmapItem || !m_view) return;
    QRectF imgRect = m_pixmapItem->sceneBoundingRect();


    QPointF prevCenter = m_view->mapToScene(m_view->viewport()->rect().center());

    m_scene->setSceneRect(imgRect);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_view->setAlignment(Qt::AlignCenter);
    m_view->setTransformationAnchor(QGraphicsView::NoAnchor);

    QTransform t;
    t.scale(m_scale, m_scale);
    m_view->setTransform(t);
    m_view->centerOn(prevCenter);

    syncZoomComboText();
}
void MainWindow::zoomAt(double factor, const QPointF &viewPos)
{
    if (!m_pixmapItem || !m_view) return;

    QRectF imgRect = m_pixmapItem->sceneBoundingRect();
    QSizeF vpSize = m_view->viewport()->size();

    if (imgRect.isEmpty() || vpSize.isEmpty()) return;

    double fitScale = qMin(vpSize.width() / imgRect.width(), vpSize.height() / imgRect.height());
    double minScale = qMin(fitScale, 1.0);

    double newScale = m_scale * factor;
    if (newScale > 15.0) return;
    if (factor < 1.0 && newScale < minScale) {
        if (qAbs(m_scale - minScale) < 1e-4) return;
        newScale = minScale;
    }

    QPointF scenePos = m_view->mapToScene(viewPos.toPoint()) +
                       (viewPos - QPointF(viewPos.toPoint())) / m_scale;

    m_fitToWindow = (qAbs(newScale - fitScale) < 1e-4 && factor < 1.0);
    m_scale = newScale;

    if (m_keepZoomPointAtEdges) {
        // Режим 1: Удерживать точку под курсором при уменьшении (разрешены поля вокруг снимка)
        double padX = vpSize.width() / m_scale;
        double padY = vpSize.height() / m_scale;
        m_scene->setSceneRect(imgRect.adjusted(-padX, -padY, padX, padY));

        m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_view->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        m_view->setTransformationAnchor(QGraphicsView::NoAnchor);

        QTransform t;
        t.scale(m_scale, m_scale);
        m_view->setTransform(t);

        auto alignPointToCursor = [this, scenePos, viewPos]() {
            if (!m_pixmapItem || !m_view) return;
            int targetH = qRound(scenePos.x() * m_scale - viewPos.x());
            int targetV = qRound(scenePos.y() * m_scale - viewPos.y());
            m_view->horizontalScrollBar()->setValue(targetH);
            m_view->verticalScrollBar()->setValue(targetV);
        };

        alignPointToCursor();
        QTimer::singleShot(0, this, alignPointToCursor);
    } else {
        // Режим 2: Без пустых полей по краям (при уменьшении у краёв изображение прижимается к границе окна)
        m_scene->setSceneRect(imgRect);
        m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_view->setAlignment(Qt::AlignCenter);
        m_view->setTransformationAnchor(QGraphicsView::NoAnchor);

        QTransform t;
        t.scale(m_scale, m_scale);
        m_view->setTransform(t);

        auto alignNoMargins = [this, scenePos, viewPos]() {
            if (!m_pixmapItem || !m_view) return;
            QRectF ir = m_pixmapItem->sceneBoundingRect();

            QSizeF vs = m_view->viewport()->size();
            if (ir.width() * m_scale > vs.width()) {
                m_view->horizontalScrollBar()->setValue(qRound(scenePos.x() * m_scale - viewPos.x()));
            }
            if (ir.height() * m_scale > vs.height()) {
                m_view->verticalScrollBar()->setValue(qRound(scenePos.y() * m_scale - viewPos.y()));
            }
        };

        alignNoMargins();
        QTimer::singleShot(0, this, alignNoMargins);
    }

    updateZoomActions();
    syncZoomComboText();
}
void MainWindow::centerOnClamped(const QPointF &scenePos)
{
    if (!m_pixmapItem || !m_view) return;
    // Так как m_scene->setSceneRect(imgRect) и AlignCenter,
    // QGraphicsView::centerOn() сам удерживает края картинки в границах окна без пустых полей
    m_view->centerOn(scenePos);
}
void MainWindow::zoomIn()
{
    zoomAt(1.25, QRectF(m_view->viewport()->rect()).center());
}
void MainWindow::zoomOut()
{
    zoomAt(0.8, QRectF(m_view->viewport()->rect()).center());
}


void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (!event->mimeData()->hasUrls()) {
        event->ignore();
        return;
    }

    for (const QUrl &url : event->mimeData()->urls()) {
        const QString filePath = url.toLocalFile();
        if (filePath.isEmpty()) continue;

        bool isImage = !QImageReader::imageFormat(filePath).isEmpty();
        bool isAmp = filePath.endsWith(".amp", Qt::CaseInsensitive);
        bool isAek = filePath.endsWith(".aek", Qt::CaseInsensitive);
        bool isTps = filePath.endsWith(".tps", Qt::CaseInsensitive);

        if (isImage || isAmp || isAek || isTps) {
            setDropHighlight(true);
            event->acceptProposedAction();
            return;
        }
    }

    setTopConsoleSections("", "<i><font color='red'>ДАННЫЙ ФАЙЛ НЕ ПОДДЕРЖИВАЕТСЯ!</font></i>", "");
    event->ignore();
}
void MainWindow::dragLeaveEvent(QDragLeaveEvent *event)
{
    Q_UNUSED(event);
    setDropHighlight(false);
}
void MainWindow::dropEvent(QDropEvent *event)
{
    setDropHighlight(false);
    const QList<QUrl> urls = event->mimeData()->urls();
    if (urls.isEmpty()) {
        event->ignore();
        return;
    }

    QStringList validFiles;
    for (const QUrl &url : urls) {
        const QString filePath = url.toLocalFile();
        if (filePath.isEmpty()) continue;

        bool isSupported = filePath.endsWith(".tps", Qt::CaseInsensitive)
                || filePath.endsWith(".aek", Qt::CaseInsensitive)
                || filePath.endsWith(".amp", Qt::CaseInsensitive)
                || !QImageReader::imageFormat(filePath).isEmpty();
        if (isSupported) {
            validFiles.append(filePath);
        }
    }

    if (validFiles.isEmpty()) {
        setTopConsoleSections("", "<i><font color='red'>ДАННЫЙ ФАЙЛ НЕ ПОДДЕРЖИВАЕТСЯ!</font></i>", "");
        event->ignore();
        return;
    }

    handleSelectedFiles(validFiles);
    event->acceptProposedAction();
}
void MainWindow::hideAnalysisTabs()
{
    if (!m_tabWidget) return;
    if (m_tabWidget->currentIndex() == 2 || m_tabWidget->currentIndex() == 3) {
        m_tabWidget->setCurrentIndex(0);
    }
    m_tabWidget->setTabVisible(2, false);
    m_tabWidget->setTabVisible(3, false);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (m_pixmapItem && m_fitToWindow) {
        resetZoom();
    } else if (!m_pixmapItem && m_placeholderPixmapItem) {
        fitPlaceholderImage();
    }
    if (m_tabWidget && m_tabWidget->currentIndex() == 2) {
        fitResultsTablesToSplitter();
    }
    updateCanvasNavButtons();
    updateBottomConsoleContext();
}

void MainWindow::updateZoomActions()
{

    if (menuBar()) {
        for (QAction *topAct : menuBar()->actions()) {
            if (!topAct) continue;
            topAct->setVisible(true);
            if (QMenu *m = topAct->menu()) {
                m->menuAction()->setVisible(true);
                for (QAction *subAct : m->actions()) {
                    if (!subAct) continue;
                    subAct->setVisible(true);
                    if (QMenu *subMenu = subAct->menu()) {
                        subMenu->menuAction()->setVisible(true);
                        for (QAction *leafAct : subMenu->actions()) {
                            if (leafAct) leafAct->setVisible(true);
                        }
                    }
                }
            }
        }
    }
    int tabIdx = m_tabWidget ? m_tabWidget->currentIndex() : 0;
    bool onMainTab    = (tabIdx == 0);
    bool onBreedsTab  = (tabIdx == 1);
    bool onResultsTab = (tabIdx == 2);
    bool onChartsTab  = (tabIdx == 3);

    bool hasImage = (m_pixmapItem != nullptr);
    bool canEditCanvas = onMainTab && hasImage;

    // 1. Меню «Файл»
    if (m_openAct) m_openAct->setEnabled(onMainTab);

    bool canSave = onMainTab && (hasImage
            || (m_batchMode == BatchMode::Merge && !m_mergedPages.isEmpty())
            || (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()));
    if (m_saveAct)   m_saveAct->setEnabled(canSave);
    if (m_saveAsAct) m_saveAsAct->setEnabled(canSave);
    bool canExportPdf = m_lastAnalysis.valid && m_lastAnalysis.fullGroups >= 2;
    if (m_exportPdfAct) m_exportPdfAct->setEnabled(canExportPdf);
    if (m_exportPdfBtn) m_exportPdfBtn->setEnabled(canExportPdf);
    if (m_exitAct)   m_exitAct->setEnabled(true);


    // 2. Меню «Правка»
    if (m_undoAct) m_undoAct->setEnabled(canEditCanvas && !m_undoStack.isEmpty());
    if (m_redoAct) m_redoAct->setEnabled(canEditCanvas && !m_redoStack.isEmpty());

    // 3. Меню «Инструменты»
    double minScale = 0.05;
    if (canEditCanvas && m_view) {
        QRectF imgRect = m_pixmapItem->sceneBoundingRect();
        QSizeF vpSize = m_view->viewport()->size();

        if (!imgRect.isEmpty() && !vpSize.isEmpty()) {
            double fitScale = qMin(vpSize.width() / imgRect.width(), vpSize.height() / imgRect.height());
            minScale = qMin(fitScale, 1.0);
        }
    }

    if (m_zoomMenu)     m_zoomMenu->setEnabled(canEditCanvas);
    if (m_zoomInAct)    m_zoomInAct->setEnabled(canEditCanvas && m_scale < 15.0);
    if (m_zoomOutAct)   m_zoomOutAct->setEnabled(canEditCanvas && m_scale > minScale + 1e-4);
    if (m_resetZoomAct) m_resetZoomAct->setEnabled(canEditCanvas);
    if (m_zoomCombo)    m_zoomCombo->setEnabled(canEditCanvas);

    if (m_radiusMenu)   m_radiusMenu->setEnabled(canEditCanvas);
    if (m_radiusDecAct) m_radiusDecAct->setEnabled(canEditCanvas);
    if (m_radiusIncAct) m_radiusIncAct->setEnabled(canEditCanvas);

    if (m_fontMenu)     m_fontMenu->setEnabled(canEditCanvas);
    if (m_fontDecAct)   m_fontDecAct->setEnabled(canEditCanvas);
    if (m_fontIncAct)   m_fontIncAct->setEnabled(canEditCanvas);



    if (m_badgeSettingsAct) m_badgeSettingsAct->setEnabled(canEditCanvas);
    if (m_calibrateDpiAct)  m_calibrateDpiAct->setEnabled(canEditCanvas);

    // 4. Меню «Режим»
    if (m_schemeCombo) m_schemeCombo->setEnabled(canEditCanvas);
    if (m_traceModeCombo) {
        m_traceModeCombo->setEnabled(canEditCanvas);
        // Пункт «По двум точкам» (индекс 1) недоступен для схем на 3 метки
        if (auto *model = qobject_cast<QStandardItemModel *>(m_traceModeCombo->model())) {
            if (auto *item2Pts = model->item(1)) {
                bool allow2Pts = canEditCanvas && m_schemeCombo && m_schemeCombo->currentIndex() > 1;
                item2Pts->setEnabled(allow2Pts);
            }
        }
    }
    bool isAutoTrace = (m_traceModeCombo && m_traceModeCombo->currentIndex() == 2);
    if (m_autoConfidenceAct) {
        m_autoConfidenceAct->setVisible(isAutoTrace);
        m_autoConfidenceAct->setEnabled(canEditCanvas && isAutoTrace);
    }
    if (m_autoConfidenceCombo) {
        m_autoConfidenceCombo->setEnabled(canEditCanvas && isAutoTrace);
    }

    if (m_startAutoTraceAct) {
        m_startAutoTraceAct->setVisible(isAutoTrace);
        m_startAutoTraceAct->setEnabled(canEditCanvas && isAutoTrace);
    }


    if (m_modeMarkAct) m_modeMarkAct->setEnabled(canEditCanvas);
    if (m_modePanAct)  m_modePanAct->setEnabled(canEditCanvas);
    if (m_modeAutoAct) m_modeAutoAct->setEnabled(canEditCanvas && m_schemeCombo && m_schemeCombo->currentIndex() > 1);
    if (m_autoScanSheetAct) m_autoScanSheetAct->setEnabled(canEditCanvas && m_schemeCombo && m_schemeCombo->currentIndex() > 1);


    if (m_showTemplateAct) m_showTemplateAct->setEnabled(onMainTab);
    if (m_showBreedsAct)   m_showBreedsAct->setEnabled(!onBreedsTab);
    if (m_clearMarkersAct) m_clearMarkersAct->setEnabled(canEditCanvas && (!m_markers.isEmpty() || !m_samples.isEmpty()));

    int completeSamples = 0;
    if (onMainTab) {
        if (m_batchMode == BatchMode::Merge) {
            completeSamples = m_lastAnalysis.valid ? m_lastAnalysis.fullGroups : 0;
        } else if (hasImage) {
            int wingReq = expectedWingCount();
            bool hasProb = currentSchemeHasProboscis();
            for (const SampleGroup &grp : m_samples) {
                if (grp.activeWingCount() == wingReq && (!hasProb || grp.activeProbCount() == 2)) {
                    completeSamples++;
                }
            }
        } else if (!m_tpsPoints.isEmpty()) {
            int step = 8;
            switch (m_tpsSchemeIdx) {
            case 0: step = 3; break;
            case 1: step = 5; break;
            case 2: step = 7; break;
            case 3: step = 9; break;
            case 4: step = 8; break;
            case 5: step = 10; break;
            default: step = 8; break;
            }
            completeSamples = m_tpsPoints.size() / step;
        }
    }
    if (m_calcIndicesAct) m_calcIndicesAct->setEnabled(onMainTab && completeSamples >= 2);

    // 5. Меню «Вид»
    if (m_themeLightAct)  m_themeLightAct->setEnabled(true);
    if (m_themeDarkAct)   m_themeDarkAct->setEnabled(true);
    if (m_themeSystemAct) m_themeSystemAct->setEnabled(true);
    if (m_imageAdjustAct)       m_imageAdjustAct->setEnabled(canEditCanvas);
    if (m_useSampleImageAdjAct) m_useSampleImageAdjAct->setEnabled(canEditCanvas);


    if (m_cursorMenu) {
        m_cursorMenu->setEnabled(canEditCanvas);
        for (QCheckBox *chk : m_cursorCheckBoxes) {
            if (chk) chk->setEnabled(canEditCanvas);
        }
    }

    if (m_disableAutoHoverAct) m_disableAutoHoverAct->setEnabled(canEditCanvas);
    if (m_toggleGroupListAct)  m_toggleGroupListAct->setEnabled(onMainTab && (hasImage || (m_groupList && m_groupList->count() > 0)));
    if (m_toggleToolBarAct)    m_toggleToolBarAct->setEnabled(onMainTab);

    // 6. Меню «Справка»
    if (m_helpAct)         m_helpAct->setEnabled(true);
    if (m_checkUpdatesAct) m_checkUpdatesAct->setEnabled(true);
    if (m_aboutAct)        m_aboutAct->setEnabled(true);

    Q_UNUSED(onResultsTab);
    Q_UNUSED(onChartsTab);

}

void MainWindow::setDropHighlight(bool active)
{
    if (!m_view) return;
    if (active) {
        m_view->setStyleSheet("QGraphicsView { border: 2px dashed #0078D7; background-color: rgba(0, 120, 215, 0.08); }");
    } else {
        m_view->setStyleSheet("border: none;");
    }
}
void MainWindow::openSettingsDialog()
{
    struct SettingsSnapshot {
        int markerRadius, markerFontSize, markerOffsetX, markerOffsetY, markerShape;
        double markerPenWidth;
        QColor markerNormalColor, markerSelectedColor, markerNormalTextColor, markerSelectedTextColor;

        int wingShape, wingRadius, wingFontSize, wingOpacity, wingOffsetX, wingOffsetY;
        QColor wingFillColor, wingBorderColor, wingTextColor;

        int probShape, probRadius, probFontSize, probOpacity, probPosPercent, probOffsetX, probOffsetY;
        QColor probFillColor, probBorderColor, probTextColor;
        bool keepZoomPointAtEdges;
        bool highlightMarkerZone;
        int loadViewBehavior;
        bool autoDetectDpi;
        double manualDpiX, manualDpiY;
        int autosaveIntervalSec;
        bool autosaveDisabled;

    };

    SettingsSnapshot backup = {
        m_markerRadius, m_markerFontSize, m_markerOffsetX, m_markerOffsetY, m_markerShape,
        m_markerPenWidth,
        m_markerNormalColor, m_markerSelectedColor, m_markerNormalTextColor, m_markerSelectedTextColor,

        m_wingBadgeShape, m_wingBadgeRadius, m_wingBadgeFontSize, m_wingBadgeOpacity, m_wingBadgeOffsetX, m_wingBadgeOffsetY,
        m_wingBadgeFillColor, m_wingBadgeBorderColor, m_wingBadgeTextColor,

        m_probBadgeShape, m_probBadgeRadius, m_probBadgeFontSize, m_probBadgeOpacity, m_probPosPercent, m_probBadgeOffsetX, m_probBadgeOffsetY,
        m_probBadgeFillColor, m_probBadgeBorderColor, m_probBadgeTextColor, m_keepZoomPointAtEdges, m_highlightMarkerZone, m_loadViewBehavior,

        m_autoDetectDpi, m_manualDpiX, m_manualDpiY,
        m_autosaveIntervalSec, m_autosaveDisabled
    };


    QDialog dlg(this);
    dlg.setWindowTitle("Настройки");
    dlg.setMinimumWidth(760);

    auto *rootLayout = new QVBoxLayout(&dlg);
    rootLayout->setSpacing(12);
    rootLayout->setContentsMargins(14, 14, 14, 14);

    auto *topGrid = new QGridLayout();
    topGrid->setSpacing(12);

    auto makeColorBtn = [&](QColor &targetColor, const QString &title) -> QPushButton * {
        auto *btn = new QPushButton(&dlg);
        btn->setMinimumSize(70, 24);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setToolTip(title + " (нажмите ЛКМ для выбора цвета)");
        auto refresh = [btn](const QColor &c) {
            btn->setText("");
            btn->setStyleSheet(QString(
                                   "QPushButton { background-color: %1; border: 1px solid #777777; border-radius: 3px; }"
                                   "QPushButton:hover { border: 1px solid #0078D7; }"
                                   ).arg(c.name()));
        };
        refresh(targetColor);
        connect(btn, &QPushButton::clicked, &dlg, [&, title, refresh]() {
            QColor c = QColorDialog::getColor(targetColor, &dlg, title);
            if (c.isValid()) {
                targetColor = c;
                refresh(c);
                applyMarkerSettings();
                updateSampleBadges();
            }
        });
        return btn;
    };


    // 1. Группа: Настройки вида и положения меток
    auto *markerGroup = new QGroupBox("Настройки вида и положения меток", &dlg);
    auto *markerGrid = new QGridLayout(markerGroup);
    markerGrid->setSpacing(8);

    auto *mShapeCombo = new QComboBox(markerGroup);
    mShapeCombo->addItem("Окружность");
    mShapeCombo->addItem("Круг");
    mShapeCombo->setCurrentIndex(m_markerShape);

    auto *mPenWidthSpin = new QDoubleSpinBox(markerGroup);
    mPenWidthSpin->setRange(0.5, 15.0);
    mPenWidthSpin->setSingleStep(0.5);
    mPenWidthSpin->setDecimals(1);
    mPenWidthSpin->setSuffix(" px");
    mPenWidthSpin->setValue(m_markerPenWidth);
    mPenWidthSpin->setEnabled(m_markerShape == 0);

    auto *mRadiusSpin = new QSpinBox(markerGroup);
    mRadiusSpin->setRange(2, 100);
    mRadiusSpin->setSuffix(" px");
    mRadiusSpin->setValue(m_markerRadius);

    auto *mFontSpin = new QSpinBox(markerGroup);
    mFontSpin->setRange(6, 72);
    mFontSpin->setSuffix(" pt");
    mFontSpin->setValue(m_markerFontSize);

    auto *mOffXSpin = new QSpinBox(markerGroup);
    mOffXSpin->setRange(-200, 200);
    mOffXSpin->setSuffix(" px");
    mOffXSpin->setValue(m_markerOffsetX);

    auto *mOffYSpin = new QSpinBox(markerGroup);
    mOffYSpin->setRange(-200, 200);
    mOffYSpin->setSuffix(" px");
    mOffYSpin->setValue(m_markerOffsetY);

    auto *mNormColorBtn = makeColorBtn(m_markerNormalColor, "Цвет метки (обычная)");
    auto *mSelColorBtn  = makeColorBtn(m_markerSelectedColor, "Цвет метки (выделенная)");
    auto *mNormTxtBtn   = makeColorBtn(m_markerNormalTextColor, "Цвет цифры метки (обычная)");
    auto *mSelTxtBtn    = makeColorBtn(m_markerSelectedTextColor, "Цвет цифры метки (выделенная)");

    int r = 0;
    markerGrid->addWidget(new QLabel("Вид метки:", markerGroup), r, 0);
    markerGrid->addWidget(mShapeCombo, r, 1);
    markerGrid->addWidget(new QLabel("Толщина окружности:", markerGroup), r, 2);
    markerGrid->addWidget(mPenWidthSpin, r++, 3);

    markerGrid->addWidget(new QLabel("Размер метки (радиус):", markerGroup), r, 0);
    markerGrid->addWidget(mRadiusSpin, r, 1);
    markerGrid->addWidget(new QLabel("Размер цифры метки:", markerGroup), r, 2);
    markerGrid->addWidget(mFontSpin, r++, 3);

    markerGrid->addWidget(new QLabel("Смещение цифры по X:", markerGroup), r, 0);
    markerGrid->addWidget(mOffXSpin, r, 1);
    markerGrid->addWidget(new QLabel("Смещение цифры по Y:", markerGroup), r, 2);
    markerGrid->addWidget(mOffYSpin, r++, 3);

    markerGrid->addWidget(new QLabel("Цвет метки (обычная):", markerGroup), r, 0);
    markerGrid->addWidget(mNormColorBtn, r, 1);
    markerGrid->addWidget(new QLabel("Цвет метки (выделенная):", markerGroup), r, 2);
    markerGrid->addWidget(mSelColorBtn, r++, 3);

    markerGrid->addWidget(new QLabel("Цвет цифры (обычная):", markerGroup), r, 0);
    markerGrid->addWidget(mNormTxtBtn, r, 1);
    markerGrid->addWidget(new QLabel("Цвет цифры (выделенная):", markerGroup), r, 2);
    markerGrid->addWidget(mSelTxtBtn, r++, 3);

    topGrid->addWidget(markerGroup, 0, 0, 1, 2);

    // 2. Группа: Настройки нумерации крыльев
    auto *wingGroup = new QGroupBox("Настройки нумерации крыльев", &dlg);
    auto *wingGrid = new QGridLayout(wingGroup);
    wingGrid->setSpacing(8);

    auto *wShapeCombo = new QComboBox(wingGroup);
    wShapeCombo->addItem("Правильный шестиугольник");
    wShapeCombo->addItem("Круг");
    wShapeCombo->setCurrentIndex(m_wingBadgeShape);

    auto *wRadiusSpin = new QSpinBox(wingGroup);
    wRadiusSpin->setRange(8, 60);
    wRadiusSpin->setSuffix(" px");
    wRadiusSpin->setValue(m_wingBadgeRadius);

    auto *wFontSpin = new QSpinBox(wingGroup);
    wFontSpin->setRange(6, 48);
    wFontSpin->setSuffix(" pt");
    wFontSpin->setValue(m_wingBadgeFontSize);

    auto *wOpacitySpin = new QSpinBox(wingGroup);
    wOpacitySpin->setRange(10, 100);
    wOpacitySpin->setSuffix(" %");
    wOpacitySpin->setValue(m_wingBadgeOpacity);

    auto *wOffXSpin = new QSpinBox(wingGroup);
    wOffXSpin->setRange(-300, 300);
    wOffXSpin->setSuffix(" px");
    wOffXSpin->setValue(m_wingBadgeOffsetX);

    auto *wOffYSpin = new QSpinBox(wingGroup);
    wOffYSpin->setRange(-300, 300);
    wOffYSpin->setSuffix(" px");
    wOffYSpin->setValue(m_wingBadgeOffsetY);

    auto *wFillBtn   = makeColorBtn(m_wingBadgeFillColor, "Крыло: цвет заливки");
    auto *wBorderBtn = makeColorBtn(m_wingBadgeBorderColor, "Крыло: цвет рамки");
    auto *wTextBtn   = makeColorBtn(m_wingBadgeTextColor, "Крыло: цвет цифры");

    r = 0;
    wingGrid->addWidget(new QLabel("Форма значка:", wingGroup), r, 0);
    wingGrid->addWidget(wShapeCombo, r++, 1);
    wingGrid->addWidget(new QLabel("Размер (радиус):", wingGroup), r, 0);
    wingGrid->addWidget(wRadiusSpin, r++, 1);
    wingGrid->addWidget(new QLabel("Размер цифры:", wingGroup), r, 0);
    wingGrid->addWidget(wFontSpin, r++, 1);
    wingGrid->addWidget(new QLabel("Непрозрачность:", wingGroup), r, 0);
    wingGrid->addWidget(wOpacitySpin, r++, 1);
    wingGrid->addWidget(new QLabel("Цвет заливки:", wingGroup), r, 0);
    wingGrid->addWidget(wFillBtn, r++, 1);
    wingGrid->addWidget(new QLabel("Цвет рамки:", wingGroup), r, 0);
    wingGrid->addWidget(wBorderBtn, r++, 1);
    wingGrid->addWidget(new QLabel("Цвет цифры:", wingGroup), r, 0);
    wingGrid->addWidget(wTextBtn, r++, 1);
    wingGrid->addWidget(new QLabel("Смещение по X:", wingGroup), r, 0);
    wingGrid->addWidget(wOffXSpin, r++, 1);
    wingGrid->addWidget(new QLabel("Смещение по Y:", wingGroup), r, 0);
    wingGrid->addWidget(wOffYSpin, r++, 1);
    wingGrid->setRowStretch(r, 1);

    topGrid->addWidget(wingGroup, 1, 0);

    // 3. Группа: Настройки нумерации хоботков
    auto *probGroup = new QGroupBox("Настройки нумерации хоботков", &dlg);
    auto *probGrid = new QGridLayout(probGroup);
    probGrid->setSpacing(8);

    auto *pShapeCombo = new QComboBox(probGroup);
    pShapeCombo->addItem("Правильный шестиугольник");
    pShapeCombo->addItem("Круг");
    pShapeCombo->setCurrentIndex(m_probBadgeShape);

    auto *pRadiusSpin = new QSpinBox(probGroup);
    pRadiusSpin->setRange(8, 60);
    pRadiusSpin->setSuffix(" px");
    pRadiusSpin->setValue(m_probBadgeRadius);

    auto *pFontSpin = new QSpinBox(probGroup);
    pFontSpin->setRange(6, 48);
    pFontSpin->setSuffix(" pt");
    pFontSpin->setValue(m_probBadgeFontSize);

    auto *pOpacitySpin = new QSpinBox(probGroup);
    pOpacitySpin->setRange(10, 100);
    pOpacitySpin->setSuffix(" %");
    pOpacitySpin->setValue(m_probBadgeOpacity);

    auto *pPosSpin = new QSpinBox(probGroup);
    pPosSpin->setRange(0, 100);
    pPosSpin->setSuffix(" %");
    pPosSpin->setValue(m_probPosPercent);

    auto *pOffXSpin = new QSpinBox(probGroup);
    pOffXSpin->setRange(-300, 300);
    pOffXSpin->setSuffix(" px");
    pOffXSpin->setValue(m_probBadgeOffsetX);

    auto *pOffYSpin = new QSpinBox(probGroup);
    pOffYSpin->setRange(-300, 300);
    pOffYSpin->setSuffix(" px");
    pOffYSpin->setValue(m_probBadgeOffsetY);

    auto *pFillBtn   = makeColorBtn(m_probBadgeFillColor, "Хоботок: цвет заливки");
    auto *pBorderBtn = makeColorBtn(m_probBadgeBorderColor, "Хоботок: цвет рамки");
    auto *pTextBtn   = makeColorBtn(m_probBadgeTextColor, "Хоботок: цвет цифры");
    r = 0;
    probGrid->addWidget(new QLabel("Форма значка:", probGroup), r, 0);
    probGrid->addWidget(pShapeCombo, r++, 1);
    probGrid->addWidget(new QLabel("Размер (радиус):", probGroup), r, 0);
    probGrid->addWidget(pRadiusSpin, r++, 1);
    probGrid->addWidget(new QLabel("Размер цифры:", probGroup), r, 0);
    probGrid->addWidget(pFontSpin, r++, 1);
    probGrid->addWidget(new QLabel("Непрозрачность:", probGroup), r, 0);
    probGrid->addWidget(pOpacitySpin, r++, 1);
    probGrid->addWidget(new QLabel("Цвет заливки:", probGroup), r, 0);
    probGrid->addWidget(pFillBtn, r++, 1);
    probGrid->addWidget(new QLabel("Цвет рамки:", probGroup), r, 0);
    probGrid->addWidget(pBorderBtn, r++, 1);
    probGrid->addWidget(new QLabel("Цвет цифры:", probGroup), r, 0);
    probGrid->addWidget(pTextBtn, r++, 1);
    probGrid->addWidget(new QLabel("Положение от т.9:", probGroup), r, 0);
    probGrid->addWidget(pPosSpin, r++, 1);
    probGrid->addWidget(new QLabel("Смещение по X:", probGroup), r, 0);
    probGrid->addWidget(pOffXSpin, r++, 1);
    probGrid->addWidget(new QLabel("Смещение по Y:", probGroup), r, 0);
    probGrid->addWidget(pOffYSpin, r++, 1);
    topGrid->addWidget(probGroup, 1, 1);
    // 4. Группа: Разрешение сканера
    auto *dpiGroup = new QGroupBox("Разрешение сканера", &dlg);
    auto *dpiLayout = new QHBoxLayout(dpiGroup);
    dpiLayout->setSpacing(12);
    auto *autoDpiCheck = new QCheckBox("Автоопределение разрешения", dpiGroup);
    autoDpiCheck->setChecked(m_autoDetectDpi);
    auto *dpiXSpin = new QDoubleSpinBox(dpiGroup);
    dpiXSpin->setRange(10.0, 50000.0);
    dpiXSpin->setDecimals(1);
    dpiXSpin->setSuffix(" dpi");
    dpiXSpin->setValue(m_manualDpiX);
    dpiXSpin->setEnabled(!m_autoDetectDpi);
    auto *dpiYSpin = new QDoubleSpinBox(dpiGroup);
    dpiYSpin->setRange(10.0, 50000.0);
    dpiYSpin->setDecimals(1);
    dpiYSpin->setSuffix(" dpi");
    dpiYSpin->setValue(m_manualDpiY);
    dpiYSpin->setEnabled(!m_autoDetectDpi
                         );
    auto *lblDpiX = new QLabel("По X:", dpiGroup);
    auto *lblDpiY = new QLabel("По Y:", dpiGroup);
    lblDpiX->setEnabled(!m_autoDetectDpi);
    lblDpiY->setEnabled(!m_autoDetectDpi);
    dpiLayout->addWidget(autoDpiCheck);
    dpiLayout->addStretch();
    dpiLayout->addWidget(lblDpiX);
    dpiLayout->addWidget(dpiXSpin);
    dpiLayout->addWidget(lblDpiY);
    dpiLayout->addWidget(dpiYSpin);
    topGrid->addWidget(dpiGroup, 2, 0, 1, 2);
    // 5. Группа: Поведение масштабирования
        auto *zoomGroup = new QGroupBox("Поведение масштабирования", &dlg);
        auto *zoomLayout = new QVBoxLayout(zoomGroup);
        auto *keepZoomPtCheck = new QCheckBox("Удерживать точку под курсором при уменьшении масштаба (допускаются поля по краям)", zoomGroup);
        keepZoomPtCheck->setChecked(m_keepZoomPointAtEdges);
        zoomLayout->addWidget(keepZoomPtCheck);
        auto *highlightZoneCheck = new QCheckBox("Обозначить зону метки", zoomGroup);
        highlightZoneCheck->setChecked(m_highlightMarkerZone);
        zoomLayout->addWidget(highlightZoneCheck);
        topGrid->addWidget(zoomGroup, 3, 0, 1, 2);

    // 6. Группа: Поведение при загрузке сохраненного файла
        auto *loadViewGroup = new QGroupBox("Поведение при загрузке сохраненного файла", &dlg);
        auto *loadViewLayout = new QHBoxLayout(loadViewGroup);
        loadViewLayout->setSpacing(12);
        auto *loadViewCombo = new QComboBox(loadViewGroup);
        loadViewCombo->addItem("Весь лист", 0);
        loadViewCombo->addItem("Первый образец", 1);
        loadViewCombo->addItem("Последний образец", 2);
        loadViewCombo->setCurrentIndex(qBound(0, m_loadViewBehavior, 2));
        loadViewLayout->addWidget(new QLabel("Показать:", loadViewGroup));
        loadViewLayout->addWidget(loadViewCombo);
        loadViewLayout->addStretch();
        topGrid->addWidget(loadViewGroup, 4, 0, 1, 2);

    // 7. Группа: Интервал автосохранения, секунд
        auto *autosaveGroup = new QGroupBox("Интервал автосохранения, секунд", &dlg);
        auto *autosaveLayout = new QHBoxLayout(autosaveGroup);
        autosaveLayout->setSpacing(12);

        auto *autosaveSpin = new QSpinBox(autosaveGroup);
        autosaveSpin->setRange(5, 3600);
        autosaveSpin->setSuffix(" сек");
        autosaveSpin->setValue(m_autosaveIntervalSec);
        autosaveSpin->setEnabled(!m_autosaveDisabled);

        auto *disableAutosaveCheck = new QCheckBox("Отключить автосохранение", autosaveGroup);
        disableAutosaveCheck->setChecked(m_autosaveDisabled);

        autosaveLayout->addWidget(new QLabel("Интервал:", autosaveGroup));
        autosaveLayout->addWidget(autosaveSpin);
        autosaveLayout->addStretch();
        autosaveLayout->addWidget(disableAutosaveCheck);
        topGrid->addWidget(autosaveGroup, 5, 0, 1, 2);


    rootLayout->addLayout(topGrid);
    auto syncAndPreview = [&]() {
        m_markerShape = mShapeCombo->currentIndex();
        mPenWidthSpin->setEnabled(m_markerShape == 0);
        m_markerPenWidth = mPenWidthSpin->value();
        m_markerRadius = mRadiusSpin->value();
        m_markerFontSize = mFontSpin->value();
        m_markerOffsetX = mOffXSpin->value();
        m_markerOffsetY = mOffYSpin->value();
        m_wingBadgeShape = wShapeCombo->currentIndex();
        m_wingBadgeRadius = wRadiusSpin->value();
        m_wingBadgeFontSize = wFontSpin->value();
        m_wingBadgeOpacity = wOpacitySpin->value();
        m_wingBadgeOffsetX = wOffXSpin->value();
        m_wingBadgeOffsetY = wOffYSpin->value();
        m_probBadgeShape = pShapeCombo->currentIndex();
        m_probBadgeRadius = pRadiusSpin->value();
        m_probBadgeFontSize = pFontSpin->value();
        m_probBadgeOpacity = pOpacitySpin->value();
        m_probPosPercent = pPosSpin->value();
        m_probBadgeOffsetX = pOffXSpin->value();
        m_probBadgeOffsetY = pOffYSpin->value();
        m_autoDetectDpi = autoDpiCheck->isChecked();
        bool manualEnabled = !m_autoDetectDpi;
        lblDpiX->setEnabled(manualEnabled);
        dpiXSpin->setEnabled(manualEnabled);
        lblDpiY->setEnabled(manualEnabled);
        dpiYSpin->setEnabled(manualEnabled);
        m_manualDpiX = dpiXSpin->value();
        m_manualDpiY = dpiYSpin->value();
        m_keepZoomPointAtEdges = keepZoomPtCheck->isChecked();
        m_highlightMarkerZone  = highlightZoneCheck->isChecked();
        m_loadViewBehavior     = loadViewCombo->currentIndex();
        applyMarkerSettings();

        updateSampleBadges();
        applyEffectiveDpi();
        m_autosaveDisabled = disableAutosaveCheck->isChecked();
        autosaveSpin->setEnabled(!m_autosaveDisabled);
        m_autosaveIntervalSec = autosaveSpin->value();
        updateAutosaveTimer();
        if (!m_autosaveDisabled && m_currentFileDirty && m_autosaveTimer) {
            m_autosaveTimer->start(qMax(5, m_autosaveIntervalSec) * 1000);
        }

    };
    connect(keepZoomPtCheck, &QCheckBox::toggled, &dlg, syncAndPreview);
    connect(mShapeCombo, &QComboBox::currentIndexChanged, &dlg, syncAndPreview);
    connect(mPenWidthSpin, &QDoubleSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(mRadiusSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(mFontSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(mOffXSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(mOffYSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(wShapeCombo, &QComboBox::currentIndexChanged, &dlg, syncAndPreview);
    connect(wRadiusSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(wFontSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(wOpacitySpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(wOffXSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(wOffYSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(pShapeCombo, &QComboBox::currentIndexChanged, &dlg, syncAndPreview);
    connect(pRadiusSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(pFontSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(pOpacitySpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(pPosSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(pOffXSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(pOffYSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(autoDpiCheck, &QCheckBox::toggled, &dlg, syncAndPreview);
    connect(dpiXSpin, &QDoubleSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(dpiYSpin, &QDoubleSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(disableAutosaveCheck, &QCheckBox::toggled, &dlg, syncAndPreview);
    connect(autosaveSpin, &QSpinBox::valueChanged, &dlg, syncAndPreview);
    connect(highlightZoneCheck, &QCheckBox::toggled, &dlg, syncAndPreview);
    connect(loadViewCombo, &QComboBox::currentIndexChanged, &dlg, syncAndPreview);



    auto *btnLayout = new QHBoxLayout();
    auto *resetBtn  = new QPushButton("Сброс", &dlg);
    auto *saveBtn   = new QPushButton("Сохранить", &dlg);
    auto *cancelBtn = new QPushButton("Отменить", &dlg);
    saveBtn->setDefault(true);
    btnLayout->addWidget(resetBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(saveBtn);
    btnLayout->addWidget(cancelBtn);
    rootLayout->addLayout(btnLayout);
    auto refreshColorButtonStyle = [](QPushButton *b, const QColor &c) {
        b->setText("");
        b->setStyleSheet(QString(
                             "QPushButton { background-color: %1; border: 1px solid #777777; border-radius: 3px; }"
                             "QPushButton:hover { border: 1px solid #0078D7; }"
                             ).arg(c.name()));
    };

    connect(resetBtn, &QPushButton::clicked, &dlg, [&]() {
        auto ans = QMessageBox::question(
                    &dlg,
                    "Сброс настроек",
                    "Вы действительно хотите сбросить все настройки меток, нумерации и разрешения сканера на значения по умолчанию?",
                    QMessageBox::Yes | QMessageBox::No,
                    QMessageBox::No
                    );
        if (ans != QMessageBox::Yes) return;
        mShapeCombo->setCurrentIndex(1);
        mPenWidthSpin->setValue(1.5);
        mRadiusSpin->setValue(2);
        mFontSpin->setValue(11);
        mOffXSpin->setValue(8);
        mOffYSpin->setValue(7);
        m_markerNormalColor = QColor("#192191");
        m_markerSelectedColor = QColor("#20f919");
        m_markerNormalTextColor = QColor("#192191");
        m_markerSelectedTextColor = QColor("#192191");
        refreshColorButtonStyle(mNormColorBtn, m_markerNormalColor);
        refreshColorButtonStyle(mSelColorBtn, m_markerSelectedColor);
        refreshColorButtonStyle(mNormTxtBtn, m_markerNormalTextColor);
        refreshColorButtonStyle(mSelTxtBtn, m_markerSelectedTextColor);
        wShapeCombo->setCurrentIndex(0);
        wRadiusSpin->setValue(16);
        wFontSpin->setValue(16);
        wOpacitySpin->setValue(100);
        wOffXSpin->setValue(0);
        wOffYSpin->setValue(0);
        m_wingBadgeFillColor = QColor("#ff7800");
        m_wingBadgeBorderColor = QColor("#222222");
        m_wingBadgeTextColor = QColor("#111111");
        refreshColorButtonStyle(wFillBtn, m_wingBadgeFillColor);
        refreshColorButtonStyle(wBorderBtn, m_wingBadgeBorderColor);
        refreshColorButtonStyle(wTextBtn, m_wingBadgeTextColor);
        pShapeCombo->setCurrentIndex(0);
        pRadiusSpin->setValue(16);
        pFontSpin->setValue(12);
        pOpacitySpin->setValue(100);
        pPosSpin->setValue(75);
        pOffXSpin->setValue(0);
        pOffYSpin->setValue(0);
        m_probBadgeFillColor = QColor("#ffd54f");
        m_probBadgeBorderColor = QColor("#222222");
        m_probBadgeTextColor = QColor("#111111");
        refreshColorButtonStyle(pFillBtn, m_probBadgeFillColor);
        refreshColorButtonStyle(pBorderBtn, m_probBadgeBorderColor);
        refreshColorButtonStyle(pTextBtn, m_probBadgeTextColor);
        autoDpiCheck->setChecked(true);
        dpiXSpin->setValue(600.0);
        dpiYSpin->setValue(600.0);

        keepZoomPtCheck->setChecked(true);
        highlightZoneCheck->setChecked(true);
        loadViewCombo->setCurrentIndex(0);
        disableAutosaveCheck->setChecked(false);
        autosaveSpin->setValue(10);


        syncAndPreview();
    });
    connect(saveBtn, &QPushButton::clicked, &dlg, [&]() {
        syncAndPreview();
        saveSettings();
        dlg.accept();
    });
    connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);
    if (dlg.exec() != QDialog::Accepted) {
        m_autosaveIntervalSec = backup.autosaveIntervalSec;
        m_autosaveDisabled = backup.autosaveDisabled;
        updateAutosaveTimer();
        if (!m_autosaveDisabled && m_currentFileDirty && m_autosaveTimer) {
            m_autosaveTimer->start(qMax(5, m_autosaveIntervalSec) * 1000);
        }

        m_markerRadius = backup.markerRadius;
        m_markerFontSize = backup.markerFontSize;
        m_markerOffsetX = backup.markerOffsetX;
        m_markerOffsetY = backup.markerOffsetY;
        m_markerShape = backup.markerShape;
        m_markerPenWidth = backup.markerPenWidth;
        m_markerNormalColor = backup.markerNormalColor;
        m_markerSelectedColor = backup.markerSelectedColor;
        m_markerNormalTextColor = backup.markerNormalTextColor;
        m_markerSelectedTextColor = backup.markerSelectedTextColor;
        m_wingBadgeShape = backup.wingShape;
        m_wingBadgeRadius = backup.wingRadius;
        m_wingBadgeFontSize = backup.wingFontSize;
        m_wingBadgeOpacity = backup.wingOpacity;
        m_wingBadgeOffsetX = backup.wingOffsetX;
        m_wingBadgeOffsetY = backup.wingOffsetY;
        m_wingBadgeFillColor = backup.wingFillColor;
        m_wingBadgeBorderColor = backup.wingBorderColor;
        m_wingBadgeTextColor = backup.wingTextColor;
        m_probBadgeShape = backup.probShape;
        m_probBadgeRadius = backup.probRadius;
        m_probBadgeFontSize = backup.probFontSize;
        m_probBadgeOpacity = backup.probOpacity;
        m_probPosPercent = backup.probPosPercent;
        m_probBadgeOffsetX = backup.probOffsetX;
        m_probBadgeOffsetY = backup.probOffsetY;
        m_probBadgeFillColor = backup.probFillColor;
        m_probBadgeBorderColor = backup.probBorderColor;
        m_probBadgeTextColor = backup.probTextColor;
        m_autoDetectDpi = backup.autoDetectDpi;
        m_manualDpiX = backup.manualDpiX;
        m_manualDpiY = backup.manualDpiY;
        m_keepZoomPointAtEdges = backup.keepZoomPointAtEdges;
        m_highlightMarkerZone  = backup.highlightMarkerZone;
        m_loadViewBehavior     = backup.loadViewBehavior;
        applyMarkerSettings();

        updateSampleBadges();
        applyEffectiveDpi();

    }

}
int MainWindow::expectedWingCount() const
{
    int idx = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;
    if (idx == 0 || idx == 1) return 3;
    if (idx == 2 || idx == 3) return 7;
    return 8;
}
bool MainWindow::currentSchemeHasProboscis() const
{
    int idx = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;
    return (idx == 1 || idx == 3 || idx == 5);
}
void MainWindow::sortSamplesSpatially()
{
    if (m_samples.size() < 2) return;
    auto sampleAnchor = [](const SampleGroup &grp) -> QPointF {
        QPointF sum(0.0, 0.0);
        int cnt = 0;
        for (MarkerItem *m : grp.wingMarkers) {
            if (m) { sum += m->pos(); ++cnt; }
        }
        if (cnt > 0) return sum / cnt;
        for (MarkerItem *m : grp.probMarkers) {
            if (m) { sum += m->pos(); ++cnt; }
        }
        if (cnt > 0) return sum / cnt;
        if (grp.hasLastWingPos) return grp.lastWingBadgePos;
        return QPointF(0.0, 0.0);
    };
    double avgSpanX = 0.0;
    int spanSamples = 0;
    for (const SampleGroup &grp : m_samples) {
        double minX = 1e18, maxX = -1e18;
        int c = 0;
        for (MarkerItem *m : grp.wingMarkers) {
            if (m) {
                minX = qMin(minX, m->pos().x());
                maxX = qMax(maxX, m->pos().x());
                ++c;
            }
        }
        if (c >= 2 && (maxX - minX) > 20.0) {
            avgSpanX += (maxX - minX);
            ++spanSamples;
        }
    }
    double colThresholdX = (spanSamples > 0) ? qMax(180.0, (avgSpanX / spanSamples) * 1.4) : 350.0;
    std::stable_sort(m_samples.begin(), m_samples.end(), [&](const SampleGroup &a, const SampleGroup &b) {
        QPointF pa = sampleAnchor(a);
        QPointF pb = sampleAnchor(b);
        if (qAbs(pa.x() - pb.x()) > colThresholdX) {
            return pa.x() < pb.x();
        }
        return pa.y() < pb.y();
    });
    updateSampleContours();
}
void MainWindow::rebuildMarkerNumbers()
{
    m_markers.clear();
    int wingReq = expectedWingCount();
    bool hasProb = currentSchemeHasProboscis();
    int step = wingReq + (hasProb ? 2 : 0);
    int sampleOffset = (m_batchMode == BatchMode::Merge && m_currentMergedPageIdx >= 0 && m_currentMergedPageIdx < m_mergedPages.size())
            ? m_mergedPages[m_currentMergedPageIdx].startSampleIndex
            : 0;
    for (int s = 0; s < m_samples.size(); ++s) {
        SampleGroup &grp = m_samples[s];
        ensureSampleSlots(grp);
        int baseNum = (sampleOffset + s) * step;

        for (int i = 0; i < grp.wingMarkers.size(); ++i) {
            MarkerItem *m = grp.wingMarkers[i];
            if (m) {
                m->setNumber(baseNum + i + 1);
                m_markers.append(m);
            }
        }
        for (int j = 0; j < grp.probMarkers.size(); ++j) {
            MarkerItem *m = grp.probMarkers[j];
            if (m) {
                m->setNumber(baseNum + wingReq + j + 1);
                m_markers.append(m);
            }
        }
    }
    applyMarkerSettings();
}
bool MainWindow::isSampleIncomplete(int sampleIdx) const
{
    if (sampleIdx < 0 || sampleIdx >= m_samples.size()) return false;
    const SampleGroup &grp = m_samples[sampleIdx];
    int wingReq = expectedWingCount();
    bool hasProb = currentSchemeHasProboscis();
    int activeW = grp.activeWingCount();
    int activeP = grp.activeProbCount();
    bool partialWing = (activeW > 0 && activeW < wingReq);
    bool partialProb = hasProb && (activeP < 2) && (activeW > 0 || activeP > 0);
    return partialWing || partialProb;
}

void MainWindow::ensureSampleSlots(SampleGroup &grp) const
{
    int wingReq = expectedWingCount();
    bool hasProb = currentSchemeHasProboscis();
    if (grp.wingMarkers.size() != wingReq) {
        grp.wingMarkers.resize(wingReq, nullptr);
    }
    int probReq = hasProb ? 2 : 0;
    if (grp.probMarkers.size() != probReq) {
        grp.probMarkers.resize(probReq, nullptr);
    }
}
int MainWindow::findBestMissingSlot(int sampleIdx, const QPointF &scenePos, bool &outIsWing) const
{
    outIsWing = true;
    if (sampleIdx < 0 || sampleIdx >= m_samples.size()) return -1;
    const SampleGroup &grp = m_samples[sampleIdx];
    int wingReq = expectedWingCount();
    bool hasProb = currentSchemeHasProboscis();

    QVector<int> missingWing;
    for (int i = 0; i < grp.wingMarkers.size(); ++i) {
        if (!grp.wingMarkers[i]) missingWing.append(i);
    }
    QVector<int> missingProb;
    if (hasProb) {
        for (int j = 0; j < grp.probMarkers.size(); ++j) {
            if (!grp.probMarkers[j]) missingProb.append(j);
        }
    }

    if (missingWing.isEmpty() && missingProb.isEmpty()) return -1;

    // 1. Выбор слота на крыле
    if (!missingWing.isEmpty()) {
        outIsWing = true;
        if (missingWing.size() == 1) {
            return missingWing.first();
        }

        // Приоритет: точные координаты узлов, распознанные по жилкам (совпадают с подсветкой прицела)
        if (grp.predictedWingPts.size() == wingReq) {
            int bestSlot = missingWing.first();
            double bestDist = 1e18;
            for (int slotIdx : missingWing) {
                const QPointF &est = grp.predictedWingPts[slotIdx];
                double d = std::hypot(scenePos.x() - est.x(), scenePos.y() - est.y());
                if (d < bestDist) {
                    bestDist = d;
                    bestSlot = slotIdx;
                }
            }
            return bestSlot;
        }

        static const double uAll[8] = { 0.0000, 1.0000, 0.4155, 0.3400, 0.4165, 0.5615, 0.6475, 0.4850 };

        static const double vAll[8] = { 0.0000, 0.0000, 0.0725, 0.0850, 0.2585, 0.3285, 0.3125, 0.5450 };

        auto refUV = [&](int slotIdx) -> QPointF {
            if (wingReq == 3) {
                int map3[3] = { 4, 5, 6 };
                return QPointF(uAll[map3[slotIdx]], vAll[map3[slotIdx]]);
            } else if (wingReq == 7) {
                int map7[7] = { 0, 1, 2, 4, 5, 6, 7 };
                return QPointF(uAll[map7[slotIdx]], vAll[map7[slotIdx]]);
            }
            return QPointF(uAll[slotIdx], vAll[slotIdx]);
        };

        QVector<QPointF> knownScene;
        QVector<QPointF> knownRef;
        for (int i = 0; i < grp.wingMarkers.size(); ++i) {
            if (grp.wingMarkers[i]) {
                knownScene.append(grp.wingMarkers[i]->pos());
                knownRef.append(refUV(i));
            }
        }

        // Если уже есть >= 2 точек на крыле — определяем геометрию крыла и выбираем ближайший свободный узел
        if (knownScene.size() >= 2) {
            int bestA = 0, bestB = 1;
            double maxRefDist = -1.0;
            for (int a = 0; a < knownRef.size(); ++a) {
                for (int b = a + 1; b < knownRef.size(); ++b) {
                    double d = std::hypot(knownRef[b].x() - knownRef[a].x(), knownRef[b].y() - knownRef[a].y());
                    if (d > maxRefDist) {
                        maxRefDist = d;
                        bestA = a;
                        bestB = b;
                    }
                }
            }
            if (maxRefDist > 1e-6) {
                QPointF dRef = knownRef[bestB] - knownRef[bestA];
                QPointF dScn = knownScene[bestB] - knownScene[bestA];
                double scale = std::hypot(dScn.x(), dScn.y()) / maxRefDist;
                double rot = std::atan2(dScn.y(), dScn.x()) - std::atan2(dRef.y(), dRef.x());
                double cosR = std::cos(rot);
                double sinR = std::sin(rot);

                auto predictSlotPos = [&](int slotIdx) -> QPointF {
                    QPointF rel = (refUV(slotIdx) - knownRef[bestA]) * scale;
                    return knownScene[bestA] + QPointF(rel.x() * cosR - rel.y() * sinR,
                                                       rel.x() * sinR + rel.y() * cosR);
                };

                int bestSlot = missingWing.first();
                double bestDist = 1e18;
                for (int slotIdx : missingWing) {
                    QPointF est = predictSlotPos(slotIdx);
                    double d = std::hypot(scenePos.x() - est.x(), scenePos.y() - est.y());
                    if (d < bestDist) {
                        bestDist = d;
                        bestSlot = slotIdx;
                    }
                }
                return bestSlot;
            }
        }

        // Пока поставлено 0 или 1 точка — берём первый свободный слот по порядку (1, затем 2)
        return missingWing.first();
    }

    // 2. Выбор слота на хоботке (P9 / P10)
    outIsWing = false;
    if (missingProb.size() == 1) {
        return missingProb.first();
    }
    if (grp.predictedProbPts.size() == 2) {
        double d0 = std::hypot(scenePos.x() - grp.predictedProbPts[0].x(), scenePos.y() - grp.predictedProbPts[0].y());
        double d1 = std::hypot(scenePos.x() - grp.predictedProbPts[1].x(), scenePos.y() - grp.predictedProbPts[1].y());
        return (d0 <= d1) ? 0 : 1;
    }
    if (wingReq >= 7 && grp.wingMarkers.size() >= 2 && grp.wingMarkers[0] && grp.wingMarkers[1]) {

        QPointF p1 = grp.wingMarkers[0]->pos();
        QPointF p2 = grp.wingMarkers[1]->pos();
        QPointF v12 = p2 - p1;
        double len12 = std::hypot(v12.x(), v12.y());
        if (len12 > 5.0) {
            double proj = QPointF::dotProduct(scenePos - p1, v12 / len12);
            return (proj < len12 * 0.5) ? 0 : 1;
        }
    }
    return missingProb.first();
}


void MainWindow::updateHoverContext(const QPointF &scenePos)
{
    if (!m_pixmapItem) return;
    int hoveredSample = -1;
    for (int s = 0; s < m_samples.size(); ++s) {
        const SampleGroup &grp = m_samples[s];
        if ((!grp.wingContour.isEmpty() && grp.wingContour.containsPoint(scenePos, Qt::OddEvenFill)) ||
                (!grp.probContour.isEmpty() && grp.probContour.containsPoint(scenePos, Qt::OddEvenFill))) {
            hoveredSample = s;
            break;
        }
    }
    if (hoveredSample == -1) {
        double knownWingSpan = 0.0;
        for (const SampleGroup &g : m_samples) {
            QVector<QPointF> wPts;
            for (MarkerItem *m : g.wingMarkers) if (m) wPts.append(m->pos());
            for (int i = 0; i < wPts.size(); ++i) {
                for (int j = i + 1; j < wPts.size(); ++j) {
                    knownWingSpan = qMax(knownWingSpan,
                                         std::hypot(wPts[i].x() - wPts[j].x(), wPts[i].y() - wPts[j].y()));
                }
            }
        }
        bool hasProb = currentSchemeHasProboscis();
        double fallbackRadius = (m_pxPerMmX > 0.0) ? (m_pxPerMmX * 7.5) : 520.0;
        double maxAllowed     = (m_pxPerMmX > 0.0) ? (m_pxPerMmX * 14.0) : 1100.0;

        double bestDist = 1e18;
        for (int s = 0; s < m_samples.size(); ++s) {
            if (!isSampleIncomplete(s)) continue;
            const SampleGroup &grp = m_samples[s];

            if (hasProb && grp.activeProbCount() < 2 && grp.predictedProbPts.size() == 2) {
                for (const QPointF &pEst : grp.predictedProbPts) {
                    double dProb = std::hypot(scenePos.x() - pEst.x(), scenePos.y() - pEst.y());
                    if (dProb < 120.0 && dProb < bestDist) {
                        bestDist = dProb;
                        hoveredSample = s;
                    }
                }
            }

            bool waitingOnlyForProb = hasProb && (grp.activeWingCount() == expectedWingCount()) && (grp.activeProbCount() < 2);
            double spanMult = waitingOnlyForProb ? 2.1 : 1.25;
            double effectiveRadius = (knownWingSpan > 20.0)
                    ? qBound(160.0, knownWingSpan * spanMult, maxAllowed)
                    : (waitingOnlyForProb ? fallbackRadius * 1.6 : fallbackRadius);

            for (MarkerItem *m : grp.wingMarkers) {
                if (!m) continue;
                double d = std::hypot(scenePos.x() - m->pos().x(), scenePos.y() - m->pos().y());
                if (d < effectiveRadius && d < bestDist) {
                    bestDist = d;
                    hoveredSample = s;
                }
            }
            for (MarkerItem *m : grp.probMarkers) {
                if (!m) continue;
                double d = std::hypot(scenePos.x() - m->pos().x(), scenePos.y() - m->pos().y());
                if (d < effectiveRadius && d < bestDist) {
                    bestDist = d;
                    hoveredSample = s;
                }
            }
        }

    }

    int sampleOffset = (m_batchMode == BatchMode::Merge && m_currentMergedPageIdx >= 0 && m_currentMergedPageIdx < m_mergedPages.size())
            ? m_mergedPages[m_currentMergedPageIdx].startSampleIndex
            : 0;

    if (hoveredSample == -1) {
        const QList<QGraphicsItem *> itemsAtCursor =
                m_scene->items(scenePos, Qt::IntersectsItemShape, Qt::DescendingOrder, m_view->transform());
        for (QGraphicsItem *item : itemsAtCursor) {
            auto *badge = dynamic_cast<SampleBadgeItem *>(item);
            if (!badge && item->parentItem()) {
                badge = dynamic_cast<SampleBadgeItem *>(item->parentItem());
            }
            if (badge) {
                int localIdx = (badge->number() - 1) - sampleOffset;
                if (localIdx >= 0 && localIdx < m_samples.size()) {
                    hoveredSample = localIdx;
                }
                break;
            }
        }
    }
    int globalHoveredRow = (hoveredSample >= 0) ? (sampleOffset + hoveredSample) : -1;
    if (!m_isFileLoadSummaryActive && globalHoveredRow >= 0 && globalHoveredRow < m_groupList->count()) {
        if (m_groupList->currentRow() != globalHoveredRow) {
            m_groupList->setCurrentRow(globalHoveredRow);
            m_groupList->scrollToItem(m_groupList->item(globalHoveredRow));
        }
    }

    int schemeIdx = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;
    bool autoAllowedByScheme = (m_pixmapItem != nullptr && schemeIdx > 1);
    bool insideIncomplete = (hoveredSample != -1 && isSampleIncomplete(hoveredSample));
    if (insideIncomplete) {
        m_hoveredIncompleteSample = hoveredSample;
        if (m_modeAutoAct) {
            m_modeAutoAct->setEnabled(false);
        }
        if (m_workMode == WorkMode::AutoTwoPts) {
            m_autoModeSuppressed = true;
            m_modeMarkAct->setChecked(true);
            setWorkMode(WorkMode::Mark);
        }
        if (m_workMode == WorkMode::Mark && !m_isFileLoadSummaryActive) {
            updateTopConsoleForSample(hoveredSample);
        }
    } else {
        bool wasInsideIncomplete = (m_hoveredIncompleteSample != -1);
        m_hoveredIncompleteSample = -1;
        if (m_modeAutoAct) {
            m_modeAutoAct->setEnabled(autoAllowedByScheme);
        }
        bool allowAutoRestore = !(m_disableAutoHoverAct && m_disableAutoHoverAct->isChecked());
        if (m_autoModeSuppressed && autoAllowedByScheme && allowAutoRestore) {
            m_autoModeSuppressed = false;
            m_modeAutoAct->setChecked(true);
            setWorkMode(WorkMode::AutoTwoPts);
        } else if (m_workMode == WorkMode::Mark && !m_isFileLoadSummaryActive) {
            if (hoveredSample != -1) {
                updateTopConsoleForSample(hoveredSample);
            } else if (wasInsideIncomplete) {
                updateTopConsoleForSample(-1);
            }
        }
    }

    bool overMarker = false;
    if (m_scene && m_view) {
        QGraphicsItem *itemAtCursor = m_scene->itemAt(scenePos, m_view->transform());
        MarkerItem *hoveredMarker = dynamic_cast<MarkerItem *>(itemAtCursor);
        if (!hoveredMarker && itemAtCursor && itemAtCursor->parentItem()) {
            hoveredMarker = dynamic_cast<MarkerItem *>(itemAtCursor->parentItem());
        }
        overMarker = (hoveredMarker != nullptr);
    }

    bool overImage = m_pixmapItem->contains(m_pixmapItem->mapFromScene(scenePos));
    bool outsideImage = !overImage;
    bool overComplete = overImage && isPointInsideCompletedPart(scenePos);
    bool forbiddenZone = overImage && !overComplete && isPointForbiddenOutsideMarkerZone(scenePos);
    bool inMarkerZone = overImage && !overComplete && !forbiddenZone && !overMarker && isPointNearMissingLandmark(scenePos);


    bool shouldInvert = false;

    if (overImage && !overComplete && !forbiddenZone && !m_cachedGrayImage.isNull()) {
        QPointF imgPt = mapSceneToImage(scenePos);
        int cx = qRound(imgPt.x());
        int cy = qRound(imgPt.y());

        int sumGray = 0;
        int count = 0;
        for (int dy = -3; dy <= 3; ++dy) {
            int y = cy + dy;
            if (y < 0 || y >= m_cachedGrayImage.height()) continue;
            const uchar *line = m_cachedGrayImage.constScanLine(y);
            for (int dx = -3; dx <= 3; ++dx) {
                int x = cx + dx;
                if (x < 0 || x >= m_cachedGrayImage.width()) continue;
                sumGray += line[x];
                ++count;
            }
        }
        if (count > 0) {
            double avgGray = static_cast<double>(sumGray) / count;
            shouldInvert = m_cursorInverted ? (avgGray < 130.0) : (avgGray < 110.0);
        }
    }

    m_cursorOverMarker = overMarker;
    m_cursorOverCompleteSample = overComplete;
    m_cursorOutsideImage = outsideImage;
    m_cursorForbiddenZone = forbiddenZone;
    m_cursorInMarkerZone = inMarkerZone;
    m_cursorInverted = shouldInvert;
    applyCursorStyle(m_cursorStyle);

}



void MainWindow::promptMissingDpiDialog()
{
    if (!m_pixmapItem) return;
    QDialog dlg(this);
    dlg.setWindowTitle("Разрешение (DPI) не указано в файле");
    dlg.resize(540, 390);
    auto *mainLayout = new QVBoxLayout(&dlg);
    auto *introLabel = new QLabel(
                "В метаданных открытого изображения отсутствует информация о разрешении (DPI).\n"
                "DPI необходим для перевода длины хоботка из пикселей в миллиметры.\n"
                "Выберите один из способов определения DPI:",
                &dlg
                );
    introLabel->setWordWrap(true);
    mainLayout->addWidget(introLabel);
    auto *radioCalib = new QRadioButton("1. Калибровка по эталонному отрезку на снимке (рекомендуется, точный)", &dlg);
    auto *descCalib = new QLabel(
                "   Вы ставите 2 точки на делениях линейки или шкалы на изображении и вводите\n"
                "   реальную длину отрезка в миллиметрах. Программа вычислит точный DPI.",
                &dlg
                );
    descCalib->setStyleSheet("color: #888888; margin-bottom: 6px;");
    auto *radioScanner = new QRadioButton("2. Автоопределение стандартного DPI сканера (300 / 600 / 1200 / 2400 / 4800 dpi)", &dlg);
    auto *descScanner = new QLabel(
                "   Подходит для планшетных сканеров. По размеру первого размеченного крыла\n"
                "   (между точками P1 и P2) программа оценит масштаб и выберет ближайший шаг сканера.",
                &dlg
                );
    descScanner->setStyleSheet("color: #888888; margin-bottom: 6px;");
    auto *radioWing = new QRadioButton("3. Приблизительная оценка по среднему размеру крыла пчелы (~2.65 мм)", &dlg);
    auto *descWing = new QLabel(
                "   Расчёт выполняется автоматически по отрезку P1–P2 первого размеченного крыла.\n"
                "   Возможна погрешность ±5–10% из-за индивидуальных и породных различий размера крыла.",
                &dlg
                );
    descWing->setStyleSheet("color: #888888; margin-bottom: 8px;");
    radioCalib->setChecked(true);
    mainLayout->addWidget(radioCalib);
    mainLayout->addWidget(descCalib);
    mainLayout->addWidget(radioScanner);
    mainLayout->addWidget(descScanner);
    mainLayout->addWidget(radioWing);
    mainLayout->addWidget(descWing);
    mainLayout->addStretch();
    auto *btnLayout = new QHBoxLayout();
    auto *applyBtn = new QPushButton("Применить выбранный метод", &dlg);
    auto *skipBtn = new QPushButton("Пропустить (оставить без DPI)", &dlg);
    btnLayout->addStretch();
    btnLayout->addWidget(applyBtn);
    btnLayout->addWidget(skipBtn);
    mainLayout->addLayout(btnLayout);
    connect(applyBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(skipBtn, &QPushButton::clicked, &dlg, &QDialog::reject);
    if (dlg.exec() != QDialog::Accepted) {
        m_pendingDpiEstimateMode = 0;
        return;
    }
    if (radioCalib->isChecked()) {
        m_pendingDpiEstimateMode = 0;
        setWorkMode(WorkMode::CalibrateDpi);
    } else if (radioScanner->isChecked()) {
        m_pendingDpiEstimateMode = 1;
        estimateDpiFromFirstWing(true);
    } else if (radioWing->isChecked()) {
        m_pendingDpiEstimateMode = 2;
        estimateDpiFromFirstWing(false);
    }
}
void MainWindow::estimateDpiFromFirstWing(bool snapToScannerGrid)
{
    if (!m_pixmapItem || m_imageDpiX > 0.0) return;
    int wingReq = expectedWingCount();
    if (wingReq < 7) {
        setTopConsoleText("Оценка DPI по размеру крыла доступна только для схем на 7 или 8 меток (где есть точки P1 и P2).");
        return;
    }
    double distP1P2 = 0.0;
    for (const SampleGroup &grp : m_samples) {
        if (grp.wingMarkers.size() >= 2 && grp.wingMarkers[0] && grp.wingMarkers[1]) {
            QPointF p1 = grp.wingMarkers[0]->pos();
            QPointF p2 = grp.wingMarkers[1]->pos();
            double d = std::hypot(p2.x() - p1.x(), p2.y() - p1.y());
            if (d > 10.0) {
                distP1P2 = d;
                break;
            }
        }
    }
    if (distP1P2 <= 0.0) {
        setTopConsoleText("Разметьте первое крыло (точки P1 и P2) — DPI будет рассчитан автоматически.");
        return;
    }
    const double avgP1P2Mm = 2.65;
    double rawDpi = (distP1P2 / avgP1P2Mm) * 25.4;
    double finalDpi = rawDpi;
    if (snapToScannerGrid) {
        static const double stdDpis[] = { 150.0, 200.0, 300.0, 600.0, 1200.0, 1600.0, 2400.0, 3200.0, 4800.0, 6400.0 };
        double bestDiff = 1e18;
        for (double cand : stdDpis) {
            double diff = qAbs(rawDpi - cand);
            if (diff < bestDiff) {
                bestDiff = diff;
                finalDpi = cand;
            }
        }
    }
    m_imageDpiX = finalDpi;
    m_imageDpiY = finalDpi;
    m_pxPerMmX = finalDpi / 25.4;
    m_pxPerMmY = finalDpi / 25.4;
    m_pendingDpiEstimateMode = 0;
    QString activeFile = m_currentOpenedFilePath.isEmpty() ? m_currentImagePath : m_currentOpenedFilePath;
    updateBottomConsoleFileStatus(activeFile, m_currentImagePath, true);
    setTopConsoleText(QString("DPI определён (%1): %2 dpi (%3 px/мм)")
                      .arg(snapToScannerGrid ? "сетка сканера" : "оценка по крылу")
                      .arg(qRound(finalDpi))
                      .arg(m_pxPerMmX, 0, 'f', 2));
}

//************ таблица эталонов*******************

void MainWindow::initDefaultBreeds()
{
    m_samplePlotColor = QColor("#0000ff");
    m_breedStandards = {
        { "Европейская темная (среднерусская)", "Apis mellifera mellifera", 0.76, 2.16, -15.31,  0.00, 0.616, 0.923, 6.0, 6.4, QColor("#ff0000") },
        { "Серая горная кавказская",            "Apis mellifera caucasica", 1.73, 2.75,  -2.88,  2.88, 0.704, 1.027, 6.7, 7.2, QColor("#00ff00") },
        { "Краинская",                          "Apis mellifera carnica",   2.16, 5.67,   0.00, 12.39, 0.923, 1.420, 6.4, 6.8, QColor("#ff00ff") },
        { "Итальянская",                        "Apis mellifera ligustica", 2.00, 3.29,   0.00,  4.81, 0.923, 1.206, 6.5, 6.7, QColor("#ffff00") }
    };
}

void MainWindow::loadBreedsFromSettings()
{
    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    const QString iniPath = configDir + "/settings.ini";
    QSettings settings(iniPath, QSettings::IniFormat);

    m_samplePlotColor = QColor(settings.value("BreedsMeta/SamplePlotColor", "#0000ff").toString().trimmed());
    if (!m_samplePlotColor.isValid()) {
        m_samplePlotColor = QColor("#0000ff");
    }

    int count = settings.beginReadArray("BreedStandards");
    if (count <= 0) {
        settings.endArray();
        initDefaultBreeds();
        saveBreedsToSettings();
        return;
    }

    static const char *fallbackColors[4] = { "#ff0000", "#00ff00", "#ff00ff", "#ffff00" };
    m_breedStandards.clear();
    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        BreedStandard b;
        b.name      = settings.value("Name").toString();
        b.latinName = settings.value("LatinName").toString();
        b.ciMin     = settings.value("CiMin").toDouble();
        b.ciMax     = settings.value("CiMax").toDouble();
        b.dsaMin    = settings.value("DsaMin").toDouble();
        b.dsaMax    = settings.value("DsaMax").toDouble();
        b.hiMin     = settings.value("HiMin").toDouble();
        b.hiMax     = settings.value("HiMax").toDouble();
        b.probMin   = settings.value("ProbMin").toDouble();
        b.probMax   = settings.value("ProbMax").toDouble();

        QString defCol = (i < 4) ? fallbackColors[i] : "#00bcd4";
        QString rawCol = settings.value("Color", defCol).toString().trimmed();
        b.color = QColor(rawCol);
        if (!b.color.isValid()) {
            b.color = QColor(defCol);
        }
        m_breedStandards.append(b);
    }
    settings.endArray();

}

void MainWindow::saveBreedsToSettings()
{
    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(configDir);
    const QString iniPath = configDir + "/settings.ini";
    QSettings settings(iniPath, QSettings::IniFormat);

    settings.setValue("BreedsMeta/SamplePlotColor", m_samplePlotColor.name());

    settings.remove("BreedStandards");
    settings.beginWriteArray("BreedStandards");
    for (int i = 0; i < m_breedStandards.size(); ++i) {
        settings.setArrayIndex(i);
        const BreedStandard &b = m_breedStandards[i];
        settings.setValue("Name", b.name);
        settings.setValue("LatinName", b.latinName);
        settings.setValue("CiMin", b.ciMin);
        settings.setValue("CiMax", b.ciMax);
        settings.setValue("DsaMin", b.dsaMin);
        settings.setValue("DsaMax", b.dsaMax);
        settings.setValue("HiMin", b.hiMin);
        settings.setValue("HiMax", b.hiMax);
        settings.setValue("ProbMin", b.probMin);
        settings.setValue("ProbMax", b.probMax);
        settings.setValue("Color", b.color.name());
    }
    settings.endArray();
}
void MainWindow::resetBreedsHintText()
{
    if (!m_breedsHintLabel) return;
    m_breedsHintLabel->setText(
        "<table width=\"100%\"><tr><td width=\"100%\" align=\"justify\">"
        "Для внесения изменений в таблицу эталонов пород, а также для добавления новых пород в таблицу, "
        "вызовите контекстное меню щелкнув правой кнопкой мышки на ячейке с порядковым номером породы."
        "</td></tr></table>"
    );
}

void MainWindow::highlightBreedsRow(int row, const QColor &bg, const QColor &fg)
{
    if (!m_breedsTable || row < 2 || row >= m_breedsTable->rowCount()) return;
    m_breedsIgnoreCellChange = true;
    for (int c = 0; c < m_breedsTable->columnCount(); ++c) {
        if (auto *it = m_breedsTable->item(row, c)) {
            it->setBackground(QBrush(bg));
            it->setForeground(QBrush(fg));
        }
    }
    m_breedsIgnoreCellChange = false;
}

void MainWindow::clearBreedsRowHighlight(int row)
{
    if (!m_breedsTable || row < 2 || row >= m_breedsTable->rowCount()) return;
    bool isDark = (m_currentTheme == AppTheme::Dark);
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (m_currentTheme == AppTheme::System)
        isDark = (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
#endif
    QColor defaultBg = isDark ? QColor(30, 30, 32) : QColor(255, 255, 255);
    QColor defaultFg = isDark ? QColor(235, 235, 235) : QColor(20, 20, 20);
    highlightBreedsRow(row, defaultBg, defaultFg);
}

void MainWindow::cancelBreedsOperation()
{
    if (m_breedsEditMode == BreedsEditMode::None) return;
    if (!m_breedsBackupList.isEmpty()) {
        m_breedStandards = m_breedsBackupList;
    }
    m_breedsEditMode = BreedsEditMode::None;
    m_breedsActiveRow = -1;
    m_breedsBackupList.clear();
    resetBreedsHintText();
    rebuildBreedsTable();
    if (m_breedsTable) m_breedsTable->clearFocus();
}

bool MainWindow::validateBreedCell(int row, int col, const QString &rawText, double &outVal, QString &outError) const
{
    outVal = 0.0;
    QString text = rawText.trimmed();
    if (text.isEmpty() || text == ">>") {
        outError = "Ячейка не может быть пустой!";
        return false;
    }

    // Столбец 1: только кириллица
    if (col == 1) {
        static const QRegularExpression cyrRx(R"(^[А-Яа-яЁё\s\-\(\)]+$)");
        static const QRegularExpression hasLetterRx(R"([А-Яа-яЁё])");
        if (!cyrRx.match(text).hasMatch() || !hasLetterRx.match(text).hasMatch()) {
            outError = "В ячейку с названием породы допускается ввод только текста кириллицей (без латинских букв и цифр)!";
            return false;
        }
        return true;
    }

    // Столбец 2: только латинский текст
    if (col == 2) {
        static const QRegularExpression latRx(R"(^[A-Za-z\s\-\.\(\)]+$)");
        static const QRegularExpression hasLatRx(R"([A-Za-z])");
        if (!latRx.match(text).hasMatch() || !hasLatRx.match(text).hasMatch()) {
            outError = "В ячейку с латинским названием допускается ввод только латинских букв (без кириллицы и цифр)!";
            return false;
        }
        return true;
    }

    // Столбцы 3..10: числовые значения в пределах 1-го .. 40-го классов
    QString numStr = text;
    numStr.replace(',', '.');
    bool ok = false;
    double val = numStr.toDouble(&ok);
    if (!ok || !std::isfinite(val)) {
        outError = "В данную ячейку допускается ввод только числовых значений!";
        return false;
    }

    double classMin = 0.0;
    double classMax = 0.0;
    QString paramName;

    if (col == 3 || col == 4) {
        classMin = 0.71;
        classMax = 18.94;
        paramName = "Кубитальный индекс";
    } else if (col == 5 || col == 6) {
        classMin = -21.29;
        classMax = 17.28;
        paramName = "Дискоидальное смещение";
    } else if (col == 7 || col == 8) {
        classMin = 0.523;
        classMax = 1.537;
        paramName = "Гантельный индекс";
    } else if (col == 9 || col == 10) {
        classMin = 5.5;
        classMax = 8.0;
        paramName = "Длина хоботка";
    } else {
        outError = "Неизвестный столбец.";
        return false;
    }

    if (val < classMin || val > classMax) {
        if (col == 9 || col == 10) {
            outError = QString("Значение длины хоботка должно находиться в пределах от %1 до %2 мм!")
                    .arg(classMin, 0, 'f', 1)
                    .arg(classMax, 0, 'f', 1);
        } else {
            outError = QString("Параметр «%1»: значение не должно быть меньше значения 1-го класса (%2) и больше значения 40-го класса (%3)!")
                    .arg(paramName)
                    .arg(classMin)
                    .arg(classMax);
        }
        return false;
    }

    bool isMinCol = (col % 2 == 1); // 3, 5, 7, 9 — столбцы min; 4, 6, 8, 10 — столбцы max
    int pairCol = isMinCol ? (col + 1) : (col - 1);
    if (m_breedsTable && m_breedsTable->item(row, pairCol)) {
        QString pairStr = m_breedsTable->item(row, pairCol)->text().trimmed().replace(',', '.');
        bool pairOk = false;
        double pairVal = pairStr.toDouble(&pairOk);
        if (pairOk && std::isfinite(pairVal)) {
            if (isMinCol && val >= pairVal) {
                outError = QString("Значение в ячейке min (%1) не должно быть больше или равно значению в ячейке max (%2)!")
                        .arg(val).arg(pairVal);
                return false;
            }
            if (!isMinCol && val <= pairVal) {
                outError = QString("Значение в ячейке max (%1) не должно быть меньше или равно значению в ячейке min (%2)!")
                        .arg(val).arg(pairVal);
                return false;
            }
        }
    }

    outVal = val;
    return true;
}

void MainWindow::finishInsertNewBreed(int row)
{
    int breedIdx = row - 2;
    if (breedIdx < 0 || breedIdx >= m_breedStandards.size()) return;

    auto isAchromaticColor = [](const QColor &c) -> bool {
        int maxC = qMax(c.red(), qMax(c.green(), c.blue()));
        int minC = qMin(c.red(), qMin(c.green(), c.blue()));
        return (maxC - minC) < 42;
    };
    while (true) {
        QColor chosenColor = QColorDialog::getColor(m_breedStandards[breedIdx].color, this, "Выберите цвет новой породы на графиках");
        if (!chosenColor.isValid()) {
            break;
        }
        if (isAchromaticColor(chosenColor)) {
            QMessageBox::warning(
                this,
                "Недопустимый цвет",
                "Белый, чёрный и оттенки серого зарезервированы для оформления сетки, осей "
                "и границ доверительного интервала (95%).\n\nПожалуйста, выберите цветной оттенок."
            );
            continue;
        }
        m_breedStandards[breedIdx].color = chosenColor;
        break;
    }


    QMessageBox msgBox(this);
    msgBox.setWindowTitle("Запрос сохранения новой породы");
    msgBox.setIcon(QMessageBox::Warning);
    msgBox.setText("<table width=\"100%\"><tr><td width=\"100%\" align=\"justify\">"
                   "Сохранить добавленную породу в файл настроек? При выборе пункта ПРИМЕНИТЬ новая порода "
                   "будет использоваться только до перезапуска программы!</td></tr></table>");
    QPushButton *saveBtn  = msgBox.addButton("Сохранить", QMessageBox::AcceptRole);
    QPushButton *applyBtn = msgBox.addButton("Применить", QMessageBox::DestructiveRole);
    QPushButton *rejBtn   = msgBox.addButton("Отказаться", QMessageBox::RejectRole);
    msgBox.exec();

    QAbstractButton *clicked = msgBox.clickedButton();
    if (clicked == saveBtn) {
        saveBreedsToSettings();
        setTopConsoleText("Новая порода сохранена в таблицу эталонов");
    } else if (clicked == applyBtn) {
        setTopConsoleText("Новая порода применена до перезапуска программы");
    } else {
        Q_UNUSED(rejBtn);
        m_breedStandards = m_breedsBackupList;
        setTopConsoleText("Добавление новой породы отменено");
    }

    m_breedsEditMode = BreedsEditMode::None;
    m_breedsActiveRow = -1;
    m_breedsBackupList.clear();
    resetBreedsHintText();
    rebuildBreedsTable();
    if (m_breedsTable) m_breedsTable->clearFocus();
}

void MainWindow::onBreedsCellChanged(int row, int col)
{
    if (m_breedsIgnoreCellChange || !m_breedsTable) return;
    if (m_breedsEditMode == BreedsEditMode::None) return;
    if (row != m_breedsActiveRow || col < 1 || col > 10) return;

    QTableWidgetItem *item = m_breedsTable->item(row, col);
    if (!item) return;

    QString rawText = item->text();
    if (rawText.trimmed() == ">>") return;

    double numVal = 0.0;
    QString errMsg;
    int breedIdx = row - 2;
    if (breedIdx < 0 || breedIdx >= m_breedStandards.size()) return;

    if (!validateBreedCell(row, col, rawText, numVal, errMsg)) {
        m_breedsValidationAlertActive = true;
        QMessageBox::warning(this, "Некорректные данные", errMsg);

        {
            QSignalBlocker blocker(m_breedsTable);
            if (m_breedsEditMode == BreedsEditMode::InsertNew) {
                item->setText(">>");
            } else {
                const BreedStandard &curB = m_breedStandards[breedIdx];
                QString restoreText;
                switch (col) {
                case 1:  restoreText = curB.name; break;
                case 2:  restoreText = curB.latinName; break;
                case 3:  restoreText = QString::number(curB.ciMin, 'g', 10); break;
                case 4:  restoreText = QString::number(curB.ciMax, 'g', 10); break;
                case 5:  restoreText = QString::number(curB.dsaMin, 'g', 10); break;
                case 6:  restoreText = QString::number(curB.dsaMax, 'g', 10); break;
                case 7:  restoreText = QString::number(curB.hiMin, 'g', 10); break;
                case 8:  restoreText = QString::number(curB.hiMax, 'g', 10); break;
                case 9:  restoreText = QString::number(curB.probMin, 'g', 10); break;
                case 10: restoreText = QString::number(curB.probMax, 'g', 10); break;
                default: break;
                }
                item->setText(restoreText);
            }
        }

        QTimer::singleShot(80, this, [this, row, col]() {
            m_breedsValidationAlertActive = false;
            if (!m_breedsTable || m_breedsEditMode == BreedsEditMode::None) return;
            m_breedsTable->activateWindow();
            m_breedsTable->setFocus(Qt::OtherFocusReason);
            m_breedsTable->setCurrentCell(row, col);
            if (auto *it = m_breedsTable->item(row, col)) {
                it->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable);
                m_breedsTable->editItem(it);
                if (auto *editor = m_breedsTable->findChild<QLineEdit *>()) {
                    editor->selectAll();
                }
            }
        });

        return;
    }


    QString cleanText = (col <= 2) ? rawText.trimmed() : QString::number(numVal, 'g', 10);
    m_breedsIgnoreCellChange = true;
    item->setText(cleanText);
    m_breedsIgnoreCellChange = false;

    BreedStandard &b = m_breedStandards[breedIdx];
    switch (col) {
    case 1:  b.name      = cleanText; break;
    case 2:  b.latinName = cleanText; break;
    case 3:  b.ciMin     = numVal;    break;
    case 4:  b.ciMax     = numVal;    break;
    case 5:  b.dsaMin    = numVal;    break;
    case 6:  b.dsaMax    = numVal;    break;
    case 7:  b.hiMin     = numVal;    break;
    case 8:  b.hiMax     = numVal;    break;
    case 9:  b.probMin   = numVal;    break;
    case 10: b.probMax   = numVal;    break;
    default: break;
    }

    if (m_breedsEditMode == BreedsEditMode::EditRow) {
        m_breedsCellBackupText = cleanText;
        return;
    }

    // Режим InsertNew: пошаговый переход к следующей ячейке
    if (col < 10) {
        int nextCol = col + 1;
        m_breedsIgnoreCellChange = true;
        for (int c = 1; c <= 10; ++c) {
            if (auto *it = m_breedsTable->item(row, c)) {
                it->setFlags(c == nextCol
                    ? (Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable)
                    : Qt::ItemIsEnabled);
            }
        }
        auto *nextIt = m_breedsTable->item(row, nextCol);
        if (nextIt && nextIt->text().isEmpty()) {
            nextIt->setText(">>");
        }
        m_breedsIgnoreCellChange = false;
        m_breedsTable->setCurrentCell(row, nextCol);
        } else {
        // Введена последняя (10-я) ячейка — проверяем, что все 10 заполнены, и запрашиваем цвет
        bool allFilled = true;
        for (int c = 1; c <= 10; ++c) {
        QString t = m_breedsTable->item(row, c) ? m_breedsTable->item(row, c)->text().trimmed() : QString();
        if (t.isEmpty() || t == ">>") {
        allFilled = false;
        break;
        }
        }
        if (allFilled) {
        finishInsertNewBreed(row);
        }
        }
        }
        void MainWindow::updateBreedsHoverHighlight(int hoverRow, int hoverCol)
        {
        if (!m_breedsTable) return;
        if (m_breedsEditMode != BreedsEditMode::None) return;
        int targetRow = (hoverCol == 0 && hoverRow >= 1) ? hoverRow : -1;
        if (m_hoveredBreedRow == targetRow) return;
        m_hoveredBreedRow = targetRow;
        bool isDark = (m_currentTheme == AppTheme::Dark);
        #if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        if (m_currentTheme == AppTheme::System)
        isDark = (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
        #endif
        QColor defaultBg = isDark ? QColor(30, 30, 32) : QColor(255, 255, 255);
        QColor defaultFg = isDark ? QColor(235, 235, 235) : QColor(20, 20, 20);
        m_breedsIgnoreCellChange = true;
        // 1. Ячейка «Помесь» (row = 1, col = 0)
        if (auto *hybridItem = m_breedsTable->item(1, 0)) {
        if (targetRow == 1) {
        hybridItem->setBackground(QBrush(m_samplePlotColor));
        hybridItem->setForeground(QBrush(Qt::white));
        } else {
        hybridItem->setBackground(QBrush(defaultBg));
        hybridItem->setForeground(QBrush(defaultFg));
        }
        }
        // 2. Ячейки порядковых номеров пород (row = 2..N, col = 0)
        for (int i = 0; i < m_breedStandards.size(); ++i) {
        int r = i + 2;
        if (auto *numItem = m_breedsTable->item(r, 0)) {
        if (targetRow == r) {
        const QColor &c = m_breedStandards[i].color;
        numItem->setBackground(QBrush(c));
        numItem->setForeground(QBrush(c.lightness() < 128 ? Qt::white : Qt::black));
        } else {
        numItem->setBackground(QBrush(defaultBg));
        numItem->setForeground(QBrush(defaultFg));
        }
        }
        }
        m_breedsIgnoreCellChange = false;
        }
        void MainWindow::rebuildBreedsTable()
        {
        if (!m_breedsTable) return;
        m_breedsIgnoreCellChange = true;
        m_breedsTable->clear();
        m_breedsTable->clearSpans();
        int dataCount = m_breedStandards.size();
        m_breedsTable->setRowCount(2 + dataCount);
        m_breedsTable->setColumnCount(11);
        m_breedsTable->setColumnWidth(0, 76);
        m_breedsTable->setColumnWidth(1, 300);
        m_breedsTable->setColumnWidth(2, 185);
        for (int c = 3; c < 11; ++c) {
        m_breedsTable->setColumnWidth(c, 82);
        }
        m_breedsTable->horizontalHeader()->setStretchLastSection(true);
        m_breedsTable->setRowHeight(0, 42);
        m_breedsTable->setRowHeight(1, 28);
        QColor headerBg = m_breedsTable->palette().color(QPalette::Base);
        auto makeItem = [&](int row, int col, const QString &text, bool isHeader, bool editable = false) {
        auto *item = new QTableWidgetItem(text);
        item->setTextAlignment(Qt::AlignCenter);
        if (isHeader) {
        item->setBackground(headerBg);
        item->setFlags(Qt::ItemIsEnabled);
        } else if (editable) {
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable);
        } else {
        item->setFlags(Qt::ItemIsEnabled);
        }
        m_breedsTable->setItem(row, col, item);
        };
        // Шапка (строки 0 и 1)
        for (int r = 0; r < 2; ++r) {
        for (int c = 0; c < 11; ++c) {
        makeItem(r, c, "", true);
        }
        }
        m_breedsTable->setSpan(0, 1, 1, 2);
        m_breedsTable->setSpan(0, 3, 1, 2);
        m_breedsTable->setSpan(0, 5, 1, 2);
        m_breedsTable->setSpan(0, 7, 1, 2);
        m_breedsTable->setSpan(0, 9, 1, 2);
        m_breedsTable->item(0, 1)->setText("Порода пчел");
        m_breedsTable->item(0, 3)->setText("Кубитальный\nиндекс");
        m_breedsTable->item(0, 5)->setText("Дискоидальное\nсмещение");
        m_breedsTable->item(0, 7)->setText("Гантельный\nиндекс");
        m_breedsTable->item(0, 9)->setText("Длина\nхоботка");
        m_breedsTable->item(1, 1)->setText("Название породы");
        m_breedsTable->item(1, 2)->setText("Латинское название");
        m_breedsTable->item(1, 3)->setText("min");
        m_breedsTable->item(1, 4)->setText("max");
        m_breedsTable->item(1, 5)->setText("min");
        m_breedsTable->item(1, 6)->setText("max");
        m_breedsTable->item(1, 7)->setText("min");
        m_breedsTable->item(1, 8)->setText("max");
        m_breedsTable->item(1, 9)->setText("min");
        m_breedsTable->item(1, 10)->setText("max");
        if (auto *hybridItem = m_breedsTable->item(1, 0)) {
        hybridItem->setText("Помесь");
        hybridItem->setToolTip("Цвет помесных образцов на графиках: " + m_samplePlotColor.name());
        }
        auto fmtNum = [](double v) -> QString {
        return QString::number(v, 'g', 10);
        };
        for (int i = 0; i < dataCount; ++i) {
        int r = i + 2;
        m_breedsTable->setRowHeight(r, 28);
        const BreedStandard &b = m_breedStandards[i];
        bool rowEditable = (m_breedsEditMode == BreedsEditMode::EditRow && r == m_breedsActiveRow);
        makeItem(r, 0, QString::number(i + 1), true, false);
        if (auto *numItem = m_breedsTable->item(r, 0)) {
        numItem->setToolTip("Цвет на графиках: " + b.color.name());
        }
        makeItem(r, 1, b.name, false, rowEditable);
        makeItem(r, 2, b.latinName, false, rowEditable);
        makeItem(r, 3, fmtNum(b.ciMin), false, rowEditable);
        makeItem(r, 4, fmtNum(b.ciMax), false, rowEditable);
        makeItem(r, 5, fmtNum(b.dsaMin), false, rowEditable);
        makeItem(r, 6, fmtNum(b.dsaMax), false, rowEditable);
        makeItem(r, 7, fmtNum(b.hiMin), false, rowEditable);
        makeItem(r, 8, fmtNum(b.hiMax), false, rowEditable);
        makeItem(r, 9, fmtNum(b.probMin), false, rowEditable);
        makeItem(r, 10, fmtNum(b.probMax), false, rowEditable);
        }
        bool isEditingBreeds = (m_breedsEditMode != BreedsEditMode::None);
        m_breedsTable->setEditTriggers(isEditingBreeds
            ? (QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed | QAbstractItemView::AnyKeyPressed)
            : QAbstractItemView::NoEditTriggers);
        m_breedsTable->setSelectionMode(isEditingBreeds
            ? QAbstractItemView::SingleSelection
            : QAbstractItemView::NoSelection);
        m_breedsTable->setFocusPolicy(isEditingBreeds ? Qt::StrongFocus : Qt::NoFocus);
        if (!isEditingBreeds) {
            m_breedsTable->clearSelection();
            m_breedsTable->setCurrentCell(-1, -1);
        }
        m_breedsIgnoreCellChange = false;
        m_hoveredBreedRow = -1;
        updateBreedsHoverHighlight(-1, -1);

        if (m_pixmapItem || !m_tpsPoints.isEmpty() || !m_mergedPages.isEmpty()) {
            runBackgroundAnalysis();
            updateGroupListHighlights();
            updateTopConsoleForSample(-1);
        }
        }

        void MainWindow::onBreedsTableContextMenu(const QPoint &pos)
        {
            if (!m_breedsTable) return;
            if (m_breedsEditMode != BreedsEditMode::None) return;

            QTableWidgetItem *clickedItem = m_breedsTable->itemAt(pos);
            if (!clickedItem) return;

            int row = clickedItem->row();
            int col = clickedItem->column();
            if (col != 0 || row < 1) return;
            auto isAchromaticColor = [](const QColor &c) -> bool {
                int maxC = qMax(c.red(), qMax(c.green(), c.blue()));
                int minC = qMin(c.red(), qMin(c.green(), c.blue()));
                return (maxC - minC) < 42;
            };

            // Ячейка «Помесь» (row == 1)
            if (row == 1) {
                QMenu hybridMenu(this);
                QAction *colorAct = hybridMenu.addAction(QIcon(":/Images/21.png"), "Изменить цвет");
                if (hybridMenu.exec(m_breedsTable->viewport()->mapToGlobal(pos)) != colorAct) return;

                QColor color;
                while (true) {
                    color = QColorDialog::getColor(m_samplePlotColor, this, "Цвет «Помесь» на графиках");
                    if (!color.isValid()) return;
                    if (isAchromaticColor(color)) {
                        QMessageBox::warning(
                            this,
                            "Недопустимый цвет",
                            "Белый, чёрный и оттенки серого зарезервированы для оформления сетки, осей "
                            "и границ доверительного интервала (95%).\n\nПожалуйста, выберите цветной оттенок."
                        );
                        continue;
                    }
                    break;
                }



                QMessageBox msgBox(this);
                msgBox.setWindowTitle("Запрос сохранения изменений");
                msgBox.setIcon(QMessageBox::Warning);
                msgBox.setText("<table width=\"100%\"><tr><td width=\"100%\" align=\"justify\">"
                               "Сохранить изменения цвета? При выборе пункта ПРИМЕНИТЬ возможно использовать "
                               "измененные цвета только до перезапуска программы!</td></tr></table>");
                QPushButton *saveBtn  = msgBox.addButton("Сохранить", QMessageBox::AcceptRole);
                QPushButton *applyBtn = msgBox.addButton("Применить", QMessageBox::DestructiveRole);
                QPushButton *rejBtn   = msgBox.addButton("Отказаться", QMessageBox::RejectRole);
                msgBox.exec();

                QAbstractButton *clicked = msgBox.clickedButton();
                if (clicked == saveBtn) {
                    m_samplePlotColor = color;
                    saveBreedsToSettings();
                    rebuildBreedsTable();
                    setTopConsoleText("Цвет «Помесь» сохранён");
                } else if (clicked == applyBtn) {
                    m_samplePlotColor = color;
                    rebuildBreedsTable();
                    setTopConsoleText("Цвет «Помесь» применён до перезапуска программы");
                } else {
                    Q_UNUSED(rejBtn);
                }
                return;
            }

            // Ячейки порядковых номеров пород (row >= 2)
            int breedIdx = row - 2;
            if (breedIdx < 0 || breedIdx >= m_breedStandards.size()) return;////////

            QMenu menu(this);
            QAction *colorAct       = menu.addAction(QIcon(":/Images/21.png"), "Изменить цвет");
            QAction *insertBelowAct = menu.addAction(QIcon(":/Images/19.png"), "Добавить строку ниже выделенной");
            QAction *insertAboveAct = menu.addAction(QIcon(":/Images/20.png"), "Добавить строку выше выделенной");
            QAction *editRowAct     = menu.addAction(QIcon(":/Images/18.png"), "Редактировать строку таблицы");
            QAction *removeRowAct   = menu.addAction(QIcon(":/Images/12.png"), "Удалить строку");
            menu.addSeparator();
            QAction *resetDefAct    = menu.addAction(QIcon(":/Images/22.png"), "Сброс на настройки по умолчанию");


            QAction *chosen = menu.exec(m_breedsTable->viewport()->mapToGlobal(pos));
            if (!chosen) return;

            // 1. Изменить цвет породы (сохранить / применить / отказаться)
            if (chosen == colorAct) {
                QColor color;
                while (true) {
                    color = QColorDialog::getColor(m_breedStandards[breedIdx].color, this, "Цвет породы на графиках");
                    if (!color.isValid()) return;
                    if (isAchromaticColor(color)) {
                        QMessageBox::warning(
                            this,
                            "Недопустимый цвет",
                            "Белый, чёрный и оттенки серого зарезервированы для оформления сетки, осей "
                            "и границ доверительного интервала (95%).\n\nПожалуйста, выберите цветной оттенок."
                        );
                        continue;
                    }
                    break;
                }



                QMessageBox msgBox(this);
                msgBox.setWindowTitle("Запрос сохранения изменений");
                msgBox.setIcon(QMessageBox::Warning);
                msgBox.setText("<table width=\"100%\"><tr><td width=\"100%\" align=\"justify\">"
                               "Сохранить изменения цвета? При выборе пункта ПРИМЕНИТЬ возможно использовать "
                               "измененные цвета только до перезапуска программы!</td></tr></table>");
                QPushButton *saveBtn  = msgBox.addButton("Сохранить", QMessageBox::AcceptRole);
                QPushButton *applyBtn = msgBox.addButton("Применить", QMessageBox::DestructiveRole);
                QPushButton *rejBtn   = msgBox.addButton("Отказаться", QMessageBox::RejectRole);
                msgBox.exec();

                QAbstractButton *clicked = msgBox.clickedButton();
                if (clicked == saveBtn) {
                    m_breedStandards[breedIdx].color = color;
                    saveBreedsToSettings();
                    rebuildBreedsTable();
                    setTopConsoleText("Цвет породы сохранён");
                } else if (clicked == applyBtn) {
                    m_breedStandards[breedIdx].color = color;
                    rebuildBreedsTable();
                    setTopConsoleText("Цвет породы применён до перезапуска программы");
                } else {
                    Q_UNUSED(rejBtn);
                }
                return;
            }

            // 2. Добавить строку ниже или выше выделенной
            if (chosen == insertBelowAct || chosen == insertAboveAct) {
                m_breedsBackupList = m_breedStandards;
                int insertBreedPos = (chosen == insertBelowAct) ? (breedIdx + 1) : breedIdx;
                int insertTableRow = insertBreedPos + 2;

                BreedStandard emptyBreed;
                emptyBreed.color = QColor("#00bcd4");
                m_breedStandards.insert(insertBreedPos, emptyBreed);

                m_breedsEditMode = BreedsEditMode::InsertNew;
                m_breedsActiveRow = insertTableRow;
                rebuildBreedsTable();

                m_breedsIgnoreCellChange = true;
                for (int c = 1; c <= 10; ++c) {
                    if (auto *it = m_breedsTable->item(insertTableRow, c)) {
                        it->setText(c == 1 ? ">>" : "");
                        it->setFlags(c == 1
                            ? (Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable)
                            : Qt::ItemIsEnabled);
                    }
                }
                m_breedsIgnoreCellChange = false;

                m_breedsTable->setFocus();
                m_breedsTable->setCurrentCell(insertTableRow, 1);
                if (auto *firstIt = m_breedsTable->item(insertTableRow, 1)) {
                    m_breedsTable->editItem(firstIt);
                    if (auto *editor = m_breedsTable->findChild<QLineEdit *>()) {
                        editor->selectAll();
                    }
                }


                if (m_breedsHintLabel) {
                    m_breedsHintLabel->setText(
                        "<table width=\"100%\">"
                        "<tr><td width=\"100%\" align=\"left\">Режим: &nbsp;&nbsp;<u>Ввод данных новой породы пчел.</u></td></tr>"
                        "<tr><td width=\"100%\" align=\"left\">1. Начинайте ввод данных в выделенную ячейку. По завершении ввода данных в ячейку нажмите кнопку Enter на клавиатуре компьютера.</td></tr>"
                        "<tr><td width=\"100%\" align=\"left\">2. Для перехода к следующей ячейке нажмите кнопку &#9658; или Enter на клавиатуре компьютера. Переход на следующую пустую ячейку вправо возможен только после корректного заполнения текущей.</td></tr>"
                        "<tr><td width=\"100%\" align=\"left\">3. Для возврата к предыдущей ячейке нажмите кнопку &#9668; на клавиатуре компьютера.</td></tr>"
                        "<tr><td width=\"100%\" align=\"left\">4. После ввода данных в последнюю ячейку таблицы выберите цвет, которым добавленная порода будет отображаться на графиках.</td></tr>"
                        "<tr><td width=\"100%\" align=\"left\"><font color=\"red\">5. Для корректной работы программы все ячейки должны быть заполнены! Не полностью заполненная строка удалится автоматически при нажатии Esc или переходе на другую вкладку!</font></td></tr>"
                        "</table>"
                    );
                }
                return;
            }

            // 3. Редактировать строку таблицы
            if (chosen == editRowAct) {
                m_breedsBackupList = m_breedStandards;
                m_breedsEditMode = BreedsEditMode::EditRow;
                m_breedsActiveRow = row;
                rebuildBreedsTable();
                highlightBreedsRow(row, QColor("#0078D7"), Qt::white);

                m_breedsTable->setFocus();
                m_breedsTable->setCurrentCell(row, 1);
                if (auto *it = m_breedsTable->item(row, 1)) {
                    m_breedsCellBackupText = it->text();
                }

                if (m_breedsHintLabel) {
                    m_breedsHintLabel->setText(
                        "<table width=\"100%\">"
                        "<tr><td width=\"100%\" align=\"left\">Режим: &nbsp;&nbsp;<u>Редактирование выделенной строки.</u></td></tr>"
                        "<tr><td width=\"100%\" align=\"left\">1. Выберите ячейку таблицы для редактирования и дважды щелкните по ней левой кнопкой мышки (или нажмите F2).</td></tr>"
                        "<tr><td width=\"100%\" align=\"left\">2. Введите корректные данные в ячейку и подтвердите ввод клавишей Enter.</td></tr>"
                        "<tr><td width=\"100%\" align=\"left\">3. Для завершения редактирования строки нажмите кнопку Enter вне режима ввода ячейки — откроется запрос сохранения или применения изменений.</td></tr>"
                        "<tr><td width=\"100%\" align=\"left\"><font color=\"red\">4. При нажатии Esc или переходе с данной вкладки на другую все несохраненные данные сбрасываются автоматически.</font></td></tr>"
                        "</table>"
                    );
                }
                return;
            }

            // 4. Удалить строку (с подсветкой красным и запретом удаления последней строки)
            if (chosen == removeRowAct) {
                highlightBreedsRow(row, QColor("#DC2626"), Qt::white);

                if (m_breedStandards.size() <= 1) {
                    QMessageBox::critical(
                        this,
                        "Попытка удаления последней строки с данными!",
                        "<table width=\"100%\"><tr><td width=\"100%\" align=\"justify\"><font color=\"red\">"
                        "Вы пытаетесь удалить последнюю строку с эталонными значениями пород! "
                        "Без эталонных значений работа программы невозможна!</font></td></tr></table>"
                    );
                    clearBreedsRowHighlight(row);
                    m_breedsTable->clearFocus();
                    return;
                }

                QMessageBox msgBox(this);
                msgBox.setWindowTitle("Запрос подтверждения удаления строки");
                msgBox.setIcon(QMessageBox::Warning);
                msgBox.setText("<table width=\"100%\"><tr><td width=\"100%\" align=\"justify\">"
                               "Вы действительно хотите удалить выбранную строку?</td></tr></table>");
                QPushButton *yesBtn = msgBox.addButton("Да", QMessageBox::AcceptRole);
                QPushButton *noBtn  = msgBox.addButton("Нет", QMessageBox::RejectRole);
                msgBox.setDefaultButton(noBtn);
                msgBox.exec();

                if (msgBox.clickedButton() == yesBtn) {
                    m_breedStandards.removeAt(breedIdx);
                    saveBreedsToSettings();
                    rebuildBreedsTable();
                    setTopConsoleText("Порода удалена из таблицы эталонов");
                } else {
                    clearBreedsRowHighlight(row);
                }
                m_breedsTable->clearFocus();
                return;
            }

            // 5. Сброс на настройки по умолчанию
            if (chosen == resetDefAct) {
                QMessageBox msgBox(this);
                msgBox.setWindowTitle("Запрос сброса таблицы на заводские настройки");
                msgBox.setIcon(QMessageBox::Warning);
                msgBox.setText("<table width=\"100%\"><tr><td width=\"100%\" align=\"justify\">"
                               "Вы действительно хотите загрузить значения таблицы по умолчанию? "
                               "Все сделанные Вами изменения за все время будут утеряны! Продолжить?</td></tr></table>");
                QPushButton *yesBtn = msgBox.addButton("Да", QMessageBox::AcceptRole);
                QPushButton *noBtn  = msgBox.addButton("Нет", QMessageBox::RejectRole);
                msgBox.setDefaultButton(noBtn);
                msgBox.exec();

                if (msgBox.clickedButton() == yesBtn) {
                    initDefaultBreeds();
                    saveBreedsToSettings();
                    rebuildBreedsTable();
                    setTopConsoleText("Восстановлены стандартные эталоны пород");
                }
                m_breedsTable->clearFocus();
            }
        }



void MainWindow::applyMarkerSettings()
{
    if (m_anchorPreviewItem) {
        double r = m_markerRadius;
        m_anchorPreviewItem->setRect(-r, -r, r * 2.0, r * 2.0);
        m_anchorPreviewItem->setPen(QPen(m_markerSelectedColor, m_markerPenWidth));
    }

    QPointF offset(m_markerOffsetX, m_markerOffsetY);
    auto shapeEnum = (m_markerShape == 1) ? MarkerItem::Filled : MarkerItem::Ring;
    for (MarkerItem *marker : m_markers) {
        if (!marker) continue;
        marker->setRadius(m_markerRadius);
        marker->setFontSize(m_markerFontSize);
        marker->setTextOffset(offset);
        marker->setAppearance(shapeEnum, m_markerPenWidth,
                              m_markerNormalColor, m_markerSelectedColor,
                              m_markerNormalTextColor, m_markerSelectedTextColor);
    }
}

void MainWindow::applyEffectiveDpi()
{
    if (m_autoDetectDpi) {
        if (m_fileDetectedDpiX > 0.0 && m_fileDetectedDpiY > 0.0) {
            m_imageDpiX = m_fileDetectedDpiX;
            m_imageDpiY = m_fileDetectedDpiY;
            m_pxPerMmX = m_imageDpiX / 25.4;
            m_pxPerMmY = m_imageDpiY / 25.4;
        } else {
            m_imageDpiX = 0.0;
            m_imageDpiY = 0.0;
            m_pxPerMmX = 0.0;
            m_pxPerMmY = 0.0;
        }
    } else {
        m_imageDpiX = m_manualDpiX;
        m_imageDpiY = m_manualDpiY;
        m_pxPerMmX = m_manualDpiX / 25.4;
        m_pxPerMmY = m_manualDpiY / 25.4;
    }

    if (!m_currentOpenedFilePath.isEmpty()) {
        updateBottomConsoleFileStatus(m_currentOpenedFilePath,
                                      m_currentImagePath.isEmpty() ? m_currentOpenedFilePath : m_currentImagePath,
                                      m_pixmapItem != nullptr);
    }
    if (!m_samples.isEmpty()) {
        runBackgroundAnalysis();
        updateGroupListHighlights();

    }
}

void MainWindow::updateTopConsoleForSample(int sampleIdx)
{
    if (!m_topConsoleLabel) return;

    bool isDark = (m_currentTheme == AppTheme::Dark);
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (m_currentTheme == AppTheme::System)
        isDark = (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
#endif
    const QString badgeBg = isDark ? "#52525B" : "#DCE0E7";
    const QString badgeFg = isDark ? "#FFFFFF" : "#111111";

    auto badge = [&](const QString &text) -> QString {
        return QString("<span style='background-color: %1; color: %2;'>&nbsp;%3&nbsp;</span>")
                .arg(badgeBg, badgeFg, text.toHtmlEscaped());
    };

    // Случай 1: Изображение не загружено (например, открыт .tps или .amp/.aek без картинки)
    if (!m_pixmapItem || m_currentImagePath.isEmpty()) {
        if (m_lastAnalysis.valid && m_lastAnalysis.fullGroups > 0) {
            int resIdx = sampleIdx;
            if (resIdx < 0 || resIdx >= m_lastAnalysis.fullGroups) {
                resIdx = m_lastAnalysis.fullGroups - 1; // Последний обработанный образец
            }
            int sampleNum = m_lastAnalysis.sampleNumbers[resIdx];
            const QString leftHtml = QString("Образец: %1").arg(badge(QString("№%1").arg(sampleNum)));
            QString errText = validateSampleMarkers(sampleNum - 1, resIdx);
            if (!errText.isEmpty()) {
                setTopConsoleSections(
                            leftHtml,
                            QString("<u><b><font color='#EF4444'>%1</font></b></u>").arg(errText.toHtmlEscaped()),
                            ""
                            );
                return;
            }

            QStringList metrics;
            metrics << QString("Ci = %1").arg(badge(QString::number(m_lastAnalysis.ciVals[resIdx], 'f', 3)));
            if (m_lastAnalysis.canCalcDsa) {
                metrics << QString("DsA = %1°").arg(badge(QString::number(m_lastAnalysis.dsaVals[resIdx], 'f', 2)));
            }
            if (m_lastAnalysis.canCalcHi) {
                metrics << QString("Hi = %1").arg(badge(QString::number(m_lastAnalysis.hiVals[resIdx], 'f', 3)));
            }
            if (m_lastAnalysis.hasProboscis) {
                const QString dhStr = m_lastAnalysis.probInMm
                        ? QString("%1 мм").arg(m_lastAnalysis.probVals[resIdx], 0, 'f', 2)
                        : QString("%1 px").arg(m_lastAnalysis.probPxVals[resIdx], 0, 'f', 1);
                metrics << QString("Dh = %1").arg(badge(dhStr));
            }
            const QString centerHtml = "Промеры:&nbsp;&nbsp;" + metrics.join("&nbsp;&nbsp;&nbsp;");
            const QString rightHtml = QString("Порода: %1").arg(badge(m_lastAnalysis.sampleBreedLabels[resIdx]));
            setTopConsoleSections(leftHtml, centerHtml, rightHtml);
        } else {
            setTopConsoleText("");
        }
        return;
    }

    // Если меток нет вообще — выводим статус открытого файла
    if (m_samples.isEmpty() || m_markers.isEmpty()) {
        const QString schemeText = m_schemeCombo ? m_schemeCombo->currentText() : QString();
        const QString fileName = QFileInfo(m_currentImagePath).fileName();
        setTopConsoleSections(
                    QString("Режим: %1").arg(badge(schemeText)),
                    QString("Открыт файл: %1").arg(badge(fileName)),
                    "Нет установленных меток"
                    );
        return;
    }

    // Определяем индекс образца (если не передан — берём текущий в боковой панели или последний)
    int sampleOffset = (m_batchMode == BatchMode::Merge && m_currentMergedPageIdx >= 0 && m_currentMergedPageIdx < m_mergedPages.size())
            ? m_mergedPages[m_currentMergedPageIdx].startSampleIndex
            : 0;

    // Определяем локальный индекс образца на текущем листе
    int q = sampleIdx;
    if (q < 0 || q >= m_samples.size()) {
        if (m_groupList && m_groupList->currentRow() >= 0) {
            int localFromRow = m_groupList->currentRow() - sampleOffset;
            if (localFromRow >= 0 && localFromRow < m_samples.size()) {
                q = localFromRow;
            } else {
                q = m_samples.size() - 1;
            }
        } else {
            q = m_samples.size() - 1;
        }
    }

    int globalSampleIdx = sampleOffset + q;
    int globalSampleNum = globalSampleIdx + 1;

    const SampleGroup &grp = m_samples[q];
    int wingReq = expectedWingCount();
    bool hasProb = currentSchemeHasProboscis();
    int step = wingReq + (hasProb ? 2 : 0);
    int baseNum = globalSampleIdx * step;

    // Собираем номера отсутствующих меток образца
    QStringList missingNums;
    for (int i = 0; i < wingReq; ++i) {
        if (i >= grp.wingMarkers.size() || !grp.wingMarkers[i]) {
            missingNums << QString("№%1").arg(baseNum + i + 1);
        }
    }
    if (hasProb) {
        for (int j = 0; j < 2; ++j) {
            if (j >= grp.probMarkers.size() || !grp.probMarkers[j]) {
                missingNums << QString("№%1").arg(baseNum + wingReq + j + 1);
            }
        }
    }

    const QString leftHtml = QString("Образец: %1").arg(badge(QString("№%1").arg(globalSampleNum)));

    if (grp.needsManualReview && missingNums.isEmpty()) {
        setTopConsoleSections(
                    leftHtml,
                    QString("<b><font color='#F59E0B'>%1</font></b>").arg(grp.lowConfidenceHint.toHtmlEscaped()),
                    "Подвиньте метку ЛКМ для подтверждения"
                    );
        return;
    }

    // Если на образце не хватает меток для расчёта
    if (!missingNums.isEmpty()) {
        const QString prefix = (missingNums.size() > 1)
                ? "На образце не проставлены необходимые для расчёта метки. Отсутствуют метки: "
                : "На образце не проставлена необходимая для расчёта метка. Отсутствует метка: ";
        setTopConsoleSections(leftHtml, prefix + badge(missingNums.join(", ")), "");
        return;
    }

    // Образец полный — ищем его расчётные данные в m_lastAnalysis по сквозному номеру
    int resIdx = m_lastAnalysis.valid ? m_lastAnalysis.sampleNumbers.indexOf(globalSampleNum) : -1;
    if (resIdx < 0) {
        const_cast<MainWindow *>(this)->runBackgroundAnalysis();
        resIdx = m_lastAnalysis.valid ? m_lastAnalysis.sampleNumbers.indexOf(globalSampleNum) : -1;
    }

    if (resIdx >= 0) {
        QString errText = validateSampleMarkers(q, resIdx);
        if (!errText.isEmpty()) {
            setTopConsoleSections(
                        leftHtml,
                        QString("<u><b><font color='#EF4444'>%1</font></b></u>").arg(errText.toHtmlEscaped()),
                        ""
                        );
            return;
        }

        QStringList metrics;
        metrics << QString("Ci = %1").arg(badge(QString::number(m_lastAnalysis.ciVals[resIdx], 'f', 3)));
        if (m_lastAnalysis.canCalcDsa) {
            metrics << QString("DsA = %1°").arg(badge(QString::number(m_lastAnalysis.dsaVals[resIdx], 'f', 2)));
        }
        if (m_lastAnalysis.canCalcHi) {
            metrics << QString("Hi = %1").arg(badge(QString::number(m_lastAnalysis.hiVals[resIdx], 'f', 3)));
        }
        if (m_lastAnalysis.hasProboscis) {
            const QString dhStr = m_lastAnalysis.probInMm
                    ? QString("%1 мм").arg(m_lastAnalysis.probVals[resIdx], 0, 'f', 2)
                    : QString("%1 px").arg(m_lastAnalysis.probPxVals[resIdx], 0, 'f', 1);
            metrics << QString("Dh = %1").arg(badge(dhStr));
        }

        const QString centerHtml = "Промеры:&nbsp;&nbsp;" + metrics.join("&nbsp;&nbsp;&nbsp;");
        const QString rightHtml = QString("Порода: %1").arg(badge(m_lastAnalysis.sampleBreedLabels[resIdx]));
        setTopConsoleSections(leftHtml, centerHtml, rightHtml);
    } else {
        setTopConsoleSections(leftHtml, "Образец размечен полностью", "");
    }
}

void MainWindow::showLoadedFileSummaryInTopConsole()
{
    if (!m_topConsoleLabel) return;

    bool isDark = (m_currentTheme == AppTheme::Dark);
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (m_currentTheme == AppTheme::System)
        isDark = (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
#endif
    const QString badgeBg = isDark ? "#52525B" : "#DCE0E7";
    const QString badgeFg = isDark ? "#FFFFFF" : "#111111";

    auto badge = [&](const QString &text) -> QString {
        return QString("<span style='background-color: %1; color: %2;'>&nbsp;%3&nbsp;</span>")
                .arg(badgeBg, badgeFg, text.toHtmlEscaped());
    };

    const QString filePath = m_currentOpenedFilePath.isEmpty() ? m_currentImagePath : m_currentOpenedFilePath;
    const QString fileName = QFileInfo(filePath).fileName();

    if (!m_lastAnalysis.valid && (!m_samples.isEmpty() || !m_tpsPoints.isEmpty() || !m_mergedPages.isEmpty())) {
        runBackgroundAnalysis();
    }

    int totalSamples = 0;
    QStringList badSampleNums;

    if (m_batchMode == BatchMode::Merge && !m_mergedPages.isEmpty()) {
        totalSamples = totalMergedSamplesCount();
        for (int g = 0; g < totalSamples; ++g) {
            int sampleNum = g + 1;
            int resIdx = m_lastAnalysis.valid ? m_lastAnalysis.sampleNumbers.indexOf(sampleNum) : -1;
            if (resIdx < 0 || !validateSampleMarkers(g, resIdx).isEmpty()) {
                badSampleNums << QString("№%1").arg(sampleNum);
            }
        }
    } else if (m_pixmapItem && !m_samples.isEmpty()) {
        totalSamples = m_samples.size();
        for (int s = 0; s < totalSamples; ++s) {
            int sampleNum = s + 1;
            if (isSampleIncomplete(s) || m_samples[s].needsManualReview) {
                badSampleNums << QString("№%1").arg(sampleNum);
                continue;
            }
            int resIdx = m_lastAnalysis.valid ? m_lastAnalysis.sampleNumbers.indexOf(sampleNum) : -1;
            if (resIdx < 0 || !validateSampleMarkers(s, resIdx).isEmpty()) {
                badSampleNums << QString("№%1").arg(sampleNum);
            }
        }
    } else if (m_lastAnalysis.valid) {
        totalSamples = m_lastAnalysis.fullGroups;
        for (int i = 0; i < totalSamples; ++i) {
            int sampleNum = m_lastAnalysis.sampleNumbers[i];
            if (!validateSampleMarkers(sampleNum - 1, i).isEmpty()) {
                badSampleNums << QString("№%1").arg(sampleNum);
            }
        }
    }
    int mod100 = totalSamples % 100;
    int mod10  = totalSamples % 10;
    QString verbWord   = "Обработано";
    QString sampleWord = "образцов";
    if (mod100 < 11 || mod100 > 19) {
        if (mod10 == 1) {
            verbWord   = "Обработан";
            sampleWord = "образец";
        } else if (mod10 >= 2 && mod10 <= 4) {
            sampleWord = "образца";
        }
    }

    const QString leftHtml = QString("Загружен файл %1.&nbsp;&nbsp;%2 %3 %4.")
            .arg(badge(fileName), verbWord, badge(QString::number(totalSamples)), sampleWord);

    QString rightHtml;
    if (totalSamples == 0) {
        rightHtml = "Нет размеченных образцов";
    } else if (badSampleNums.isEmpty()) {
        rightHtml = "Выхода образцов за пределы 1-40 классов не обнаружено";
    } else {
        const QString checkWord = (badSampleNums.size() == 1) ? "образца" : "образцов";
        rightHtml = QString("<u><b><font color='#EF4444'>Необходима проверка %1 %2</font></b></u>")
                .arg(checkWord, badSampleNums.join(", ").toHtmlEscaped());
    }



    setTopConsoleSections(leftHtml, "", rightHtml);
}



void MainWindow::updateBottomConsoleContext()
{
    if (!m_bottomConsoleLabel) return;

    bool isDark = (m_currentTheme == AppTheme::Dark);
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (m_currentTheme == AppTheme::System)
        isDark = (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
#endif
    const QString badgeBg = isDark ? "#52525B" : "#DCE0E7";
    const QString badgeFg = isDark ? "#FFFFFF" : "#111111";

    auto badge = [&](const QString &text) -> QString {
        return QString("<span style='background-color: %1; color: %2;'>&nbsp;%3&nbsp;</span>")
                .arg(badgeBg, badgeFg, text.toHtmlEscaped());
    };

    int tabIdx = m_tabWidget ? m_tabWidget->currentIndex() : 0;

    // Вкладка 2: Эталоны пород
    if (tabIdx == 1) {
        m_bottomConsoleLabel->clear();
        m_bottomConsoleLabel->setVisible(false);
        return;
    }
    if (!m_bottomConsoleLabel->isVisible()) {
        m_bottomConsoleLabel->setVisible(true);
    }

    // Вкладка 3: Результаты
    if (tabIdx == 2) {

        const QString leftHtml = (m_fullscreenResultsTable != 0)
                ? QString("Режим: %1.").arg(badge("Полноэкранный просмотр таблицы"))
                : QString("Режим: %1.").arg(badge("Предварительный просмотр результатов"));
        const QString rightHtml = (m_fullscreenResultsTable != 0)
                ? "Двойной клик ЛКМ по таблице вернёт предпросмотр"
                : "Двойной клик по таблице развернёт её во весь экран";

        QVector<ConsoleSegment> segs;
        segs.append({ leftHtml, Qt::AlignLeft });
        if (m_pixmapItem != nullptr && m_fullscreenResultsTable != 2) {
            segs.append({ "ПКМ по номеру образца — переход к нему", Qt::AlignHCenter });
        }
        segs.append({ rightHtml, Qt::AlignRight });
        renderBottomConsoleFlow(segs);
        return;
    }


    // Вкладка 4: Графики
    // Вкладка 4: Графики
    if (tabIdx == 3) {
        const QString leftMsg = m_chartsHintLeft.isEmpty()
                ? "Предварительный просмотр распределений и диаграмм"
                : m_chartsHintLeft;
        const QString rightMsg = m_chartsHintRight.isEmpty()
                ? "Двойной клик на любом распределении развернет его на весь экран и выведет дополнительную информацию"
                : m_chartsHintRight;

        QString leftHtml = QString("Режим: %1.").arg(badge(leftMsg));
        QString rightHtml = rightMsg;
        rightHtml.replace("\n", "<br>");

        QString html = QString(
            "<table width='100%' border='0' cellspacing='0' cellpadding='0'>"
            "<tr>"
            "<td align='left' valign='top' style='padding-right: 12px;'>%1</td>"
            "<td align='right' valign='top' style='padding-left: 12px;'>%2</td>"
            "</tr>"
        ).arg(leftHtml, rightHtml);

        if (!m_chartsHintSecondCenter.isEmpty()) {
            html += QString(
                "<tr><td colspan='2' align='center' valign='middle' style='padding-top: 2px;'>%1</td></tr>"
            ).arg(m_chartsHintSecondCenter.toHtmlEscaped());
        }
        html += "</table>";

        m_bottomConsoleLabel->setText(html);
        return;
    }

    if (m_batchMode == BatchMode::Merge && !m_mergedPages.isEmpty()) {
        int imgPagesTotal = 0;
        int imgPagePos = 0;
        for (int i = 0; i < m_mergedPages.size(); ++i) {
            if (m_mergedPages[i].hasImage) {
                imgPagesTotal++;
                if (i == m_currentMergedPageIdx) imgPagePos = imgPagesTotal;
            }
        }

        const int totalFilesCount = m_mergedPages.size();
        const QString imgFileName = (m_currentMergedPageIdx >= 0 && m_currentMergedPageIdx < m_mergedPages.size())
                ? QFileInfo(m_mergedPages[m_currentMergedPageIdx].imagePath).fileName()
                : QFileInfo(m_currentImagePath).fileName();

        const QString dpiText = (m_imageDpiX > 0.0)
                ? QString("Разрешение (%1×%2 dpi)").arg(qRound(m_imageDpiX)).arg(qRound(m_imageDpiY))
                : "DPI не задан";

        const QString pageCounterHtml = (imgPagesTotal > 0)
                ? QString("&nbsp;(%1 из %2)").arg(imgPagePos).arg(imgPagesTotal)
                : "";

        QVector<ConsoleSegment> segs;
        if (m_isSavedMergedFile) {
            const QString mergedAmpName = QFileInfo(m_currentAmpPath.isEmpty() ? m_currentOpenedFilePath : m_currentAmpPath).fileName();
            segs.append({ QString("Режим: %1 (%2, файлов: %3)").arg(badge("Обработка склеенного файла"), badge(mergedAmpName)).arg(totalFilesCount), Qt::AlignLeft });
            segs.append({ QString("Изображение: %1%2").arg(badge(imgFileName), pageCounterHtml), Qt::AlignHCenter });
            segs.append({ "Навигация: &#9668; / &#9658;", Qt::AlignHCenter });
            segs.append({ dpiText, Qt::AlignRight });
        } else {
            segs.append({ QString("Режим: %1 (файлов: %2)").arg(badge("Склейка")).arg(totalFilesCount), Qt::AlignLeft });
            segs.append({ QString("Изображение: %1%2").arg(badge(imgFileName), pageCounterHtml), Qt::AlignHCenter });
            segs.append({ "Навигация: &#9668; / &#9658;", Qt::AlignHCenter });
            segs.append({ dpiText, Qt::AlignRight });
        }
        renderBottomConsoleFlow(segs);
        return;
    }


    if (m_batchMode == BatchMode::Separate && !m_separateFiles.isEmpty()) {
        const QString fName = QFileInfo(m_currentOpenedFilePath).fileName();
        QString leftHtml = QString("Режим: %1.&nbsp; Файл %2 из %3: %4")
                .arg(badge("Раздельная обработка"))
                .arg(m_currentSeparateIdx + 1)
                .arg(m_separateFiles.size())
                .arg(badge(fName));

        QString navHint = "Файлы: &#9668; / &#9658;";

        if (!m_separateInnerPages.isEmpty()) {
            int totalSheets = m_separateInnerPages.size();
            int innerImgTotal = 0;
            int innerImgPos = 0;
            for (int i = 0; i < totalSheets; ++i) {
                if (m_separateInnerPages[i].hasImage) {
                    innerImgTotal++;
                    if (i == m_currentSeparateInnerIdx) innerImgPos = innerImgTotal;
                }
            }

            leftHtml += QString(".&nbsp; Состоит из %1 листов").arg(totalSheets);

            if (innerImgTotal > 0) {
                leftHtml += QString(", на экране лист %1 из %2")
                        .arg(innerImgPos)
                        .arg(innerImgTotal);
            }
            navHint += "&nbsp;|&nbsp;Листы: ▲ / ▼";
        }


        QVector<ConsoleSegment> segs;
        segs.append({ leftHtml, Qt::AlignLeft });
        segs.append({ navHint, Qt::AlignHCenter });
        if (m_imageDpiX > 0.0) {
            segs.append({ QString("Разрешение (%1×%2 dpi)").arg(qRound(m_imageDpiX)).arg(qRound(m_imageDpiY)), Qt::AlignRight });
        }
        renderBottomConsoleFlow(segs);
        return;
    }



    // Вкладки 1 и 2: Главное окно / Эталоны пород

    // Вкладки 1 и 2: Главное окно / Эталоны пород
    if (m_currentOpenedFilePath.isEmpty()) {
        setBottomConsoleSections("", "", "");
        return;
    }

    if (m_currentOpenedFilePath.endsWith(".tps", Qt::CaseInsensitive)) {
        const QString tpsName = QFileInfo(m_currentOpenedFilePath).fileName();
        setBottomConsoleSections(
                    QString("Режим: %1.&nbsp;&nbsp;Открыт файл: %2").arg(badge("Обработка отдельного файла"), badge(tpsName)),
                    "",
                    ""
                    );
        return;
    }

    updateBottomConsoleFileStatus(m_currentOpenedFilePath, m_currentImagePath, m_pixmapItem != nullptr);
}

void MainWindow::handleSelectedFiles(const QStringList &filePaths)
{
    if (filePaths.isEmpty()) return;
    if (!confirmSaveIfDirty()) return;
    clearSessionLock();

    m_lastOpenDir = QFileInfo(filePaths.first()).absolutePath();
    saveSettings();

    if (filePaths.size() == 1) {
        m_batchMode = BatchMode::Single;
        m_isSavedMergedFile = false;
        m_mergedPages.clear();
        m_currentMergedPageIdx = -1;
        m_separateFiles.clear();
        m_separateViewStates.clear();
        m_currentSeparateIdx = -1;
        m_separateInnerPages.clear();
        m_currentSeparateInnerIdx = -1;
        setFileDirty(false);

        const QString &filePath = filePaths.first();
        if (filePath.endsWith(".tps", Qt::CaseInsensitive)) {
            loadTpsFromPath(filePath);
        } else if (filePath.endsWith(".aek", Qt::CaseInsensitive)) {
            loadAekFromPath(filePath);
        } else if (filePath.endsWith(".amp", Qt::CaseInsensitive)) {
            loadAmpFromPath(filePath);
        } else if (!QImageReader::imageFormat(filePath).isEmpty()) {
            loadImageFromPath(filePath);
        } else {
            setTopConsoleSections("", "<i><font color='red'>ДАННЫЙ ФАЙЛ НЕ ПОДДЕРЖИВАЕТСЯ!</font></i>", "");
        }
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Запрос режима обработки файлов");
    dlg.setMinimumWidth(560);

    auto *rootLay = new QVBoxLayout(&dlg);
    rootLay->setContentsMargins(16, 16, 16, 14);
    rootLay->setSpacing(14);

    auto *topRow = new QHBoxLayout();
    topRow->setSpacing(12);

    auto *iconLbl = new QLabel(&dlg);
    iconLbl->setPixmap(style()->standardIcon(QStyle::SP_MessageBoxWarning).pixmap(36, 36));
    iconLbl->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

    auto *descLbl = new QLabel(
        "<div style='text-align: justify;'>"
        "Вы выбрали для открытия несколько файлов.<br><br>"
        "• <b>Склеить файлы</b> — объединяет все выбранные файлы в единую сводную выборку с общим расчётом.<br>"
        "• <b>Пакетная обработка → Ручная</b> — последовательная ручная обработка каждого изображения "
        "(навигация клавишами <b>←</b> / <b>→</b>, между листами — <b>↑</b> / <b>↓</b>).<br>"
        "• <b>Пакетная обработка → Авто</b> — автоматическая расстановка меток на всех изображениях списка "
        "с сохранением готовых файлов <code>.amp</code> в новую папку."
        "</div>",
        &dlg
    );
    descLbl->setWordWrap(true);
    descLbl->setTextFormat(Qt::RichText);

    topRow->addWidget(iconLbl, 0);
    topRow->addWidget(descLbl, 1);
    rootLay->addLayout(topRow);

    auto *bottomRow = new QHBoxLayout();
    bottomRow->setSpacing(10);

    auto *mergeBtn = new QPushButton("Склеить файлы", &dlg);
    mergeBtn->setMinimumHeight(32);
    mergeBtn->setCursor(Qt::PointingHandCursor);

    auto *batchGroup = new QGroupBox("Пакетная обработка", &dlg);
    auto *batchLay = new QHBoxLayout(batchGroup);
    batchLay->setContentsMargins(10, 6, 10, 8);
    batchLay->setSpacing(8);

    auto *manualBtn = new QPushButton("Ручная", batchGroup);
    manualBtn->setMinimumWidth(90);
    manualBtn->setMinimumHeight(28);
    manualBtn->setCursor(Qt::PointingHandCursor);

    auto *autoBtn = new QPushButton("Авто", batchGroup);
    autoBtn->setMinimumWidth(90);
    autoBtn->setMinimumHeight(28);
    autoBtn->setCursor(Qt::PointingHandCursor);

    batchLay->addWidget(manualBtn);
    batchLay->addWidget(autoBtn);

    auto *cancelBtn = new QPushButton("Отмена", &dlg);
    cancelBtn->setMinimumHeight(32);
    cancelBtn->setCursor(Qt::PointingHandCursor);

    bottomRow->addWidget(mergeBtn, 0, Qt::AlignBottom);
    bottomRow->addWidget(batchGroup, 0, Qt::AlignBottom);
    bottomRow->addStretch(1);
    bottomRow->addWidget(cancelBtn, 0, Qt::AlignBottom);
    rootLay->addLayout(bottomRow);

    int chosenMode = 0; // 0 = отмена, 1 = склейка, 2 = ручная пакетная, 3 = авто пакетная
    connect(mergeBtn,  &QPushButton::clicked, &dlg, [&]() { chosenMode = 1; dlg.accept(); });
    connect(manualBtn, &QPushButton::clicked, &dlg, [&]() { chosenMode = 2; dlg.accept(); });
    connect(autoBtn,   &QPushButton::clicked, &dlg, [&]() { chosenMode = 3; dlg.accept(); });
    connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted || chosenMode == 0) {
        return;
    }

    if (chosenMode == 1) {
        startMergeMode(filePaths);
    } else if (chosenMode == 2) {
        startSeparateMode(filePaths);
    } else if (chosenMode == 3) {
        startBatchAutoMode(filePaths);
    }
}


bool MainWindow::parseFileForMerge(const QString &filePath, MergedPageData &outPage) const
    {
        outPage = MergedPageData();
        outPage.sourcePath = filePath;
        outPage.schemeIndex = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;

        auto stepForScheme = [](int idx) -> int {
            switch (idx) {
            case 0: return 3;
            case 1: return 5;
            case 2: return 7;
            case 3: return 9;
            case 4: return 8;
            case 5: return 10;
            default: return 8;
            }
        };

        if (filePath.endsWith(".amp", Qt::CaseInsensitive)) {
            QFile f(filePath);
            if (!f.open(QIODevice::ReadOnly)) return false;
            QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
            f.close();
            if (!doc.isObject()) return false;
            QJsonObject root = doc.object();

            QString imgPath = root["imagePath"].toString();
            if (!imgPath.isEmpty() && !QFileInfo::exists(imgPath)) {
                QString fb = QFileInfo(filePath).absolutePath() + "/" + QFileInfo(imgPath).fileName();
                if (QFileInfo::exists(fb)) imgPath = fb;
            }
            outPage.imagePath = imgPath;
            outPage.hasImage = (!imgPath.isEmpty() && QFileInfo::exists(imgPath) && !QImageReader::imageFormat(imgPath).isEmpty());
            if (root.contains("schemeName") && m_schemeCombo) {
                int foundIdx = m_schemeCombo->findText(root["schemeName"].toString());
                if (foundIdx != -1) outPage.schemeIndex = foundIdx;
            } else if (root.contains("schemeIndex")) {
                outPage.schemeIndex = root["schemeIndex"].toInt(4);
            }

            if (outPage.hasImage) {
                QImage img(imgPath);
                if (!img.isNull() && img.dotsPerMeterX() > 0 && img.dotsPerMeterY() > 0) {
                    double dx = img.dotsPerMeterX() * 0.0254;
                    double dy = img.dotsPerMeterY() * 0.0254;
                    if (!(qRound(dx) == 96 && qRound(dy) == 96)) {
                        outPage.dpiX = dx;
                        outPage.dpiY = dy;
                    }
                }
            }

            if (root.contains("dpiX")) outPage.dpiX = root["dpiX"].toDouble(outPage.dpiX);
            if (root.contains("dpiY")) outPage.dpiY = root["dpiY"].toDouble(outPage.dpiY);

            QJsonArray arr = root["markers"].toArray();
            for (const QJsonValue &v : arr) {
                QJsonObject o = v.toObject();
                outPage.points.append(QPointF(o["x"].toDouble(), o["y"].toDouble()));
            }
            if (root.contains("view") && root["view"].isObject()) {
                QJsonObject vo = root["view"].toObject();
                outPage.scale = vo["scale"].toDouble(1.0);
                outPage.fitToWindow = vo["fitToWindow"].toBool(true);
                outPage.hScroll = vo["hScroll"].toInt(0);
                outPage.vScroll = vo["vScroll"].toInt(0);
            }
            int st = stepForScheme(outPage.schemeIndex);
            outPage.sampleCount = (outPage.points.size() + st - 1) / st;
            return true;
        }

        if (filePath.endsWith(".aek", Qt::CaseInsensitive)) {
            QFile f(filePath);
            if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return false;
            QStringList lines;
            QTextStream in(&f);
            while (!in.atEnd()) lines.append(in.readLine().trimmed());
            f.close();
            if (lines.size() < 9) return false;

            QString imgPath = lines[0];
            if (!imgPath.isEmpty() && !QFileInfo::exists(imgPath)) {
                QString fb = QFileInfo(filePath).absolutePath() + "/" + QFileInfo(imgPath).fileName();
                if (QFileInfo::exists(fb)) imgPath = fb;
            }
            outPage.imagePath = imgPath;
            outPage.hasImage = (!imgPath.isEmpty() && QFileInfo::exists(imgPath) && !QImageReader::imageFormat(imgPath).isEmpty());
            double sc = lines[1].toDouble();
            if (sc > 0.0) {
                outPage.scale = sc / 100.0;
                outPage.fitToWindow = false;
            }
            int wingPts = lines[4].toInt();
            bool hasProb = (lines[5].toInt() == 1);
            if (wingPts == 3) outPage.schemeIndex = hasProb ? 1 : 0;
            else if (wingPts == 7) outPage.schemeIndex = hasProb ? 3 : 2;
            else outPage.schemeIndex = hasProb ? 5 : 4;

            if (outPage.hasImage) {
                QImage img(imgPath);
                if (!img.isNull() && img.dotsPerMeterX() > 0 && img.dotsPerMeterY() > 0) {
                    outPage.dpiX = img.dotsPerMeterX() * 0.0254;
                    outPage.dpiY = img.dotsPerMeterY() * 0.0254;
                }
            }
            for (int i = 8; i < lines.size(); ++i) {
                if (lines[i].isEmpty()) continue;
                const QStringList parts = lines[i].split(QRegularExpression(R"(\s+)"), Qt::SkipEmptyParts);
                if (parts.size() >= 2) {
                    bool okX = false, okY = false;
                    double x = parts[0].toDouble(&okX);
                    double y = parts[1].toDouble(&okY);
                    if (okX && okY) outPage.points.append(QPointF(x, y));
                }
            }
            int st = stepForScheme(outPage.schemeIndex);
            outPage.sampleCount = (outPage.points.size() + st - 1) / st;
            return true;
        }

        if (filePath.endsWith(".tps", Qt::CaseInsensitive)) {
            QFile f(filePath);
            if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return false;
            QTextStream in(&f);
            while (!in.atEnd()) {
                QString line = in.readLine().trimmed();
                if (line.isEmpty() || line.startsWith("LM=", Qt::CaseInsensitive) || line.startsWith("IMAGE=", Qt::CaseInsensitive)) {
                    continue;
                }
                const QStringList parts = line.split(QRegularExpression(R"(\s+)"), Qt::SkipEmptyParts);
                if (parts.size() >= 2) {
                    bool okX = false, okY = false;
                    double x = parts[0].toDouble(&okX);
                    double y = parts[1].toDouble(&okY);
                    if (okX && okY) outPage.points.append(QPointF(x, -y));
                }
            }
            f.close();
            outPage.hasImage = false;
            outPage.schemeIndex = 4;
            outPage.sampleCount = outPage.points.size() / 8;
            return !outPage.points.isEmpty();
        }

        if (!QImageReader::imageFormat(filePath).isEmpty()) {
            outPage.imagePath = filePath;
            outPage.hasImage = true;
            QImage img(filePath);
            if (!img.isNull() && img.dotsPerMeterX() > 0 && img.dotsPerMeterY() > 0) {
                outPage.dpiX = img.dotsPerMeterX() * 0.0254;
                outPage.dpiY = img.dotsPerMeterY() * 0.0254;
            }
            outPage.sampleCount = 0;
            return true;
        }

        return false;
    }

    void MainWindow::startMergeMode(const QStringList &filePaths)
    {
        QVector<MergedPageData> withImagesAndMarkers;
        QVector<MergedPageData> withImagesEmpty;
        QVector<MergedPageData> withoutImages;

        auto classifyPage = [&](const MergedPageData &pg) {
            if (pg.hasImage) {
                if (!pg.points.isEmpty()) {
                    withImagesAndMarkers.append(pg);
                } else {
                    withImagesEmpty.append(pg);
                }
            } else {
                withoutImages.append(pg);
            }
        };

        for (const QString &path : filePaths) {
            if (path.endsWith(".amp", Qt::CaseInsensitive)) {
                QFile f(path);
                if (f.open(QIODevice::ReadOnly)) {
                    QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
                    f.close();
                    if (doc.isObject() && (doc.object().value("type").toString() == "merged" || doc.object().contains("pages"))) {
                        QJsonArray pagesArr = doc.object().value("pages").toArray();
                        for (const QJsonValue &pv : pagesArr) {
                            QJsonObject po = pv.toObject();
                            MergedPageData pg;
                            pg.sourcePath = po["sourcePath"].toString(path);
                            pg.imagePath = po["imagePath"].toString();
                            if (!pg.imagePath.isEmpty() && !QFileInfo::exists(pg.imagePath)) {
                                QString fb = QFileInfo(path).absolutePath() + "/" + QFileInfo(pg.imagePath).fileName();
                                if (QFileInfo::exists(fb)) pg.imagePath = fb;
                            }
                            pg.hasImage = (!pg.imagePath.isEmpty() && QFileInfo::exists(pg.imagePath) && !QImageReader::imageFormat(pg.imagePath).isEmpty());
                            pg.schemeIndex = po["schemeIndex"].toInt(4);
                            pg.dpiX = po["dpiX"].toDouble(0.0);
                            pg.dpiY = po["dpiY"].toDouble(0.0);
                            pg.scale = po["scale"].toDouble(1.0);
                            pg.fitToWindow = po["fitToWindow"].toBool(true);
                            pg.hScroll = po["hScroll"].toInt(0);
                            pg.vScroll = po["vScroll"].toInt(0);
                            if (po.contains("imageAdjustments") && po["imageAdjustments"].isObject()) {
                                QJsonObject ao = po["imageAdjustments"].toObject();
                                pg.imgAdj.angleDeg   = ao["angleDeg"].toDouble(0.0);
                                pg.imgAdj.flipH      = ao["flipH"].toBool(false);
                                pg.imgAdj.flipV      = ao["flipV"].toBool(false);
                                pg.imgAdj.brightness = ao["brightness"].toInt(0);
                                pg.imgAdj.contrast   = ao["contrast"].toInt(0);
                                pg.imgAdj.saturation = ao["saturation"].toInt(0);
                                pg.imgAdj.hasCustom  = !pg.imgAdj.isDefault();
                            }
                            for (const QJsonValue &mv : po["markers"].toArray()) {

                                QJsonObject mo = mv.toObject();
                                pg.points.append(QPointF(mo["x"].toDouble(), mo["y"].toDouble()));
                            }
                            classifyPage(pg);
                        }
                        continue;
                    }
                }
            }

            MergedPageData pg;
            if (parseFileForMerge(path, pg)) {
                classifyPage(pg);
            }
        }

        QVector<MergedPageData> allPages = withImagesAndMarkers + withImagesEmpty + withoutImages;

        if (allPages.isEmpty()) {
            QMessageBox::warning(this, "Ошибка склейки", "Не удалось прочитать ни один из выбранных файлов.");
            return;
        }

        closeImage();
        m_separateFiles.clear();
        m_separateViewStates.clear();
        m_currentSeparateIdx = -1;
        m_separateInnerPages.clear();
        m_currentSeparateInnerIdx = -1;
        m_batchMode = BatchMode::Merge;
        m_isSavedMergedFile = false;
        m_mergedPages = allPages;
        m_currentMergedPageIdx = -1;
        setFileDirty(false);

        recalculateMergedRanges();
        int firstImgIdx = -1;
        int firstDigitizedImgIdx = -1;
        int lastDigitizedImgIdx = -1;
        for (int i = 0; i < m_mergedPages.size(); ++i) {
            if (m_mergedPages[i].hasImage) {
                if (firstImgIdx < 0) firstImgIdx = i;
                if (m_mergedPages[i].sampleCount > 0) {
                    if (firstDigitizedImgIdx < 0) firstDigitizedImgIdx = i;
                    lastDigitizedImgIdx = i;
                }
            }
        }

        int targetPageIdx = firstImgIdx;
        int focusGlobalSample = -1;
        if (m_loadViewBehavior == 1 && firstDigitizedImgIdx >= 0) {
            targetPageIdx = firstDigitizedImgIdx;
            focusGlobalSample = m_mergedPages[firstDigitizedImgIdx].startSampleIndex;
        } else if (m_loadViewBehavior == 2 && lastDigitizedImgIdx >= 0) {
            targetPageIdx = lastDigitizedImgIdx;
            focusGlobalSample = m_mergedPages[lastDigitizedImgIdx].startSampleIndex
                              + m_mergedPages[lastDigitizedImgIdx].sampleCount - 1;
        }

        if (targetPageIdx >= 0) {
            loadMergedPage(targetPageIdx, focusGlobalSample);
        }else {
            m_currentOpenedFilePath = m_mergedPages.first().sourcePath;
            showPlaceholderImage();
            populateReadOnlyGroupList(totalMergedSamplesCount());
            runBackgroundAnalysis();
            updateGroupListHighlights();
            updateZoomActions();
            updateBottomConsoleContext();
            updateTopConsoleForSample(-1);
            updateCanvasNavButtons();
            QTimer::singleShot(0, this, [this]() { updateCanvasNavButtons(); });
        }
    }

    void MainWindow::recalculateMergedRanges()
    {
        auto stepForScheme = [](int idx) -> int {
            switch (idx) {
            case 0: return 3;
            case 1: return 5;
            case 2: return 7;
            case 3: return 9;
            case 4: return 8;
            case 5: return 10;
            default: return 8;
            }
        };

        int runningSample = 0;
        for (int i = 0; i < m_mergedPages.size(); ++i) {
            MergedPageData &pg = m_mergedPages[i];
            pg.startSampleIndex = runningSample;
            if (i == m_currentMergedPageIdx && m_pixmapItem) {
                pg.sampleCount = m_samples.size();
            } else {
                int st = stepForScheme(pg.schemeIndex);
                pg.sampleCount = (pg.points.size() + st - 1) / st;
            }
            runningSample += pg.sampleCount;
        }
    }

    int MainWindow::totalMergedSamplesCount() const
    {
        int sum = 0;
        for (const MergedPageData &pg : m_mergedPages) {
            sum += pg.sampleCount;
        }
        return sum;
    }

    int MainWindow::findMergedPageForGlobalSample(int globalSampleIdx) const
    {
        for (int i = 0; i < m_mergedPages.size(); ++i) {
            const MergedPageData &pg = m_mergedPages[i];
            if (globalSampleIdx >= pg.startSampleIndex && globalSampleIdx < pg.startSampleIndex + pg.sampleCount) {
                return i;
            }
        }
        return -1;
    }

    void MainWindow::syncCurrentPageToMergedData()
    {
        if (m_batchMode != BatchMode::Merge) return;
        if (m_currentMergedPageIdx < 0 || m_currentMergedPageIdx >= m_mergedPages.size()) return;
        if (!m_pixmapItem) return;

        MergedPageData &pg = m_mergedPages[m_currentMergedPageIdx];
        pg.schemeIndex = m_schemeCombo ? m_schemeCombo->currentIndex() : pg.schemeIndex;
        pg.dpiX = m_imageDpiX;
        pg.dpiY = m_imageDpiY;
        pg.points.clear();
        for (MarkerItem *m : m_markers) {
            if (m) pg.points.append(mapSceneToImage(m->pos()));
        }
        pg.sampleCount = m_samples.size();
        pg.scale = m_scale;
        pg.fitToWindow = m_fitToWindow;
        pg.imgAdj = m_currentImgAdj;
        if (m_view) {

            pg.hScroll = m_view->horizontalScrollBar()->value();
            pg.vScroll = m_view->verticalScrollBar()->value();
        }
        recalculateMergedRanges();
    }

    void MainWindow::loadMergedPage(int pageIdx, int focusGlobalSampleIdx)
    {
        if (pageIdx < 0 || pageIdx >= m_mergedPages.size()) return;
        if (!m_mergedPages[pageIdx].hasImage) return;

        if (m_currentMergedPageIdx >= 0 && m_currentMergedPageIdx != pageIdx) {
            syncCurrentPageToMergedData();
        }

        QString savedAmp = m_currentAmpPath;
        const MergedPageData &pg = m_mergedPages[pageIdx];
        const double targetScale = pg.scale;
        const bool targetFit     = pg.fitToWindow;
        const int targetH        = pg.hScroll;
        const int targetV        = pg.vScroll;

        m_currentMergedPageIdx = -1;

        m_suppressDpiPrompt = true;
        loadImageFromPath(pg.imagePath);
        m_suppressDpiPrompt = false;
        if (!m_pixmapItem) return;

        m_currentAmpPath = savedAmp;
        m_currentOpenedFilePath = pg.sourcePath;

        if (pg.dpiX > 0.0 && pg.dpiY > 0.0) {
            m_fileDetectedDpiX = pg.dpiX;
            m_fileDetectedDpiY = pg.dpiY;
            applyEffectiveDpi();
        }

        QSignalBlocker comboBlocker(m_schemeCombo);
        if (pg.schemeIndex >= 0 && pg.schemeIndex < m_schemeCombo->count()) {
            m_schemeCombo->setCurrentIndex(pg.schemeIndex);
        }
        comboBlocker.unblock();
        m_prevSchemeIdx = m_schemeCombo->currentIndex();

        clearMarkers();
        int wingReq = expectedWingCount();
        bool hasProb = currentSchemeHasProboscis();
        int step = wingReq + (hasProb ? 2 : 0);
        QPointF offset(m_markerOffsetX, m_markerOffsetY);

        for (int i = 0; i < pg.points.size(); ++i) {
            int sampleIdx = i / step;
            int slotInSample = i % step;
            while (m_samples.size() <= sampleIdx) {
                SampleGroup newGrp;
                ensureSampleSlots(newGrp);
                m_samples.append(newGrp);
            }

            auto *marker = new MarkerItem(i + 1, m_markerRadius, m_markerFontSize, offset);
            marker->setPos(pg.points[i]);
            m_scene->addItem(marker);

            if (slotInSample < wingReq) {
                m_samples[sampleIdx].wingMarkers[slotInSample] = marker;
            } else if (hasProb && (slotInSample - wingReq) < 2) {
                m_samples[sampleIdx].probMarkers[slotInSample - wingReq] = marker;
            }
        }

        clearUndoHistory();

        if (!pg.imgAdj.isDefault()) {
            QVector<QPointF> rawPositions;
            rawPositions.reserve(m_markers.size());
            for (MarkerItem *m : m_markers) rawPositions.append(m ? m->pos() : QPointF());

            applyImageAdjustments(pg.imgAdj, false);

            for (int i = 0; i < m_markers.size() && i < rawPositions.size(); ++i) {
                if (m_markers[i]) m_markers[i]->setPos(mapImageToScene(rawPositions[i]));
            }
            updateSampleBadges();
        }
        m_currentMergedPageIdx = pageIdx;


        recalculateMergedRanges();
        rebuildMarkerNumbers();
        updateGroupList();

        if (focusGlobalSampleIdx >= 0 && focusGlobalSampleIdx < m_groupList->count()) {

            m_groupList->setCurrentRow(focusGlobalSampleIdx);
            m_groupList->scrollToItem(m_groupList->item(focusGlobalSampleIdx));

            int localIdx = focusGlobalSampleIdx - m_mergedPages[pageIdx].startSampleIndex;
            if (!targetFit && targetScale > 0.0) {
                m_fitToWindow = false;
                m_scale = targetScale;
                applyTransform();
                updateZoomActions();

                QPointF focusPt;
                bool hasPt = false;
                if (localIdx >= 0 && localIdx < m_samples.size()) {
                    const SampleGroup &grp = m_samples[localIdx];
                    int p6Slot = (grp.wingMarkers.size() == 3) ? 1 : (grp.wingMarkers.size() == 7) ? 4 : 5;
                    if (p6Slot < grp.wingMarkers.size() && grp.wingMarkers[p6Slot]) {
                        focusPt = grp.wingMarkers[p6Slot]->pos();
                        hasPt = true;
                    } else {
                        for (MarkerItem *m : grp.wingMarkers) if (m) { focusPt = m->pos(); hasPt = true; break; }
                        if (!hasPt) for (MarkerItem *m : grp.probMarkers) if (m) { focusPt = m->pos(); hasPt = true; break; }
                    }
                }
                if (hasPt) {
                    centerOnClamped(focusPt);
                    QTimer::singleShot(0, this, [this, focusPt]() {
                        if (m_pixmapItem && m_view) centerOnClamped(focusPt);
                        updateCanvasNavButtons();
                    });
                }
            } else {
                resetZoom();
                if (localIdx >= 0 && localIdx < m_samples.size()) {
                    QTimer::singleShot(0, this, [this, localIdx]() {
                        if (m_pixmapItem && localIdx >= 0 && localIdx < m_samples.size()) {
                            focusOnSample(localIdx);
                            updateTopConsoleForSample(localIdx);
                        }
                        updateCanvasNavButtons();
                    });
                }
            }
        } else {
            applyLoadedFileView(!targetFit && targetScale > 0.0, targetScale, targetH, targetV, m_mergedPages[pageIdx].startSampleIndex);
        }



        syncCurrentPageToMergedData();

        if (m_view) m_view->setFocus();
            updateBottomConsoleContext();
            if (!m_isFileLoadSummaryActive) {
                updateTopConsoleForSample(focusGlobalSampleIdx >= 0 ? (focusGlobalSampleIdx - m_mergedPages[pageIdx].startSampleIndex) : -1);
            }
        updateCanvasNavButtons();
        QTimer::singleShot(0, this, [this]() { updateCanvasNavButtons(); });
    }


    void MainWindow::navigateMergedPage(int delta)
    {
        if (m_batchMode != BatchMode::Merge || m_mergedPages.isEmpty()) return;
        int idx = m_currentMergedPageIdx;
        while (true) {
            idx += delta;
            if (idx < 0 || idx >= m_mergedPages.size()) return;
            if (m_mergedPages[idx].hasImage) {
                loadMergedPage(idx);
                return;
            }
        }
    }

    void MainWindow::startSeparateMode(const QStringList &filePaths)
    {
        QStringList validFiles;
        QStringList skippedNames;

        auto hasValidImageFile = [](const QString &baseDir, QString imgPath) -> bool {
            if (imgPath.isEmpty()) return false;
            if (!QFileInfo::exists(imgPath)) {
                QString fb = baseDir + "/" + QFileInfo(imgPath).fileName();
                if (QFileInfo::exists(fb)) imgPath = fb;
            }
            return QFileInfo::exists(imgPath) && !QImageReader::imageFormat(imgPath).isEmpty();
        };

        for (const QString &path : filePaths) {
            const QString fileName = QFileInfo(path).fileName();
            const QString baseDir  = QFileInfo(path).absolutePath();

            if (path.endsWith(".tps", Qt::CaseInsensitive)) {
                skippedNames.append(fileName + " (формат TPS не содержит изображения)");
                continue;
            }

            if (path.endsWith(".amp", Qt::CaseInsensitive)) {
                QFile f(path);
                bool ok = false;
                if (f.open(QIODevice::ReadOnly)) {
                    QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
                    f.close();
                    if (doc.isObject()) {
                        QJsonObject root = doc.object();
                        if (root.value("type").toString() == "merged" || root.contains("pages")) {
                            QJsonArray pagesArr = root.value("pages").toArray();
                            for (const QJsonValue &pv : pagesArr) {
                                if (hasValidImageFile(baseDir, pv.toObject().value("imagePath").toString())) {
                                    ok = true;
                                    break;
                                }
                            }
                        } else {
                            ok = hasValidImageFile(baseDir, root.value("imagePath").toString());
                        }
                    }
                }
                if (!ok) {
                    skippedNames.append(fileName + " (отсутствует файл изображения)");
                    continue;
                }
                validFiles.append(path);
                continue;
            }

            if (path.endsWith(".aek", Qt::CaseInsensitive)) {
                QFile f(path);
                bool ok = false;
                if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
                    QTextStream in(&f);
                    if (!in.atEnd()) {
                        QString imgPath = in.readLine().trimmed();
                        ok = hasValidImageFile(baseDir, imgPath);
                    }
                    f.close();
                }
                if (!ok) {
                    skippedNames.append(fileName + " (отсутствует файл изображения)");
                    continue;
                }
                validFiles.append(path);
                continue;
            }

            if (!QImageReader::imageFormat(path).isEmpty()) {
                validFiles.append(path);
            } else {
                skippedNames.append(fileName + " (неподдерживаемый формат)");
            }
        }

        if (!skippedNames.isEmpty()) {
            QMessageBox::warning(
                this,
                "Исключение файлов без изображения",
                QString("В режиме раздельной пакетной обработки следующие файлы не могут быть обработаны, "
                        "так как для них отсутствует графический файл, и были удалены из списка:\n\n• %1")
                .arg(skippedNames.join("\n• "))
            );
        }

        if (validFiles.isEmpty()) {
            return;
        }

        m_batchMode = BatchMode::Separate;
        m_mergedPages.clear();
        m_currentMergedPageIdx = -1;
        m_separateInnerPages.clear();
        m_currentSeparateInnerIdx = -1;
        m_separateFiles = validFiles;
        m_separateViewStates = QVector<SeparateViewState>(validFiles.size());
        m_currentSeparateIdx = -1;
        setFileDirty(false);
        m_isSavedMergedFile = false;
        loadSeparateFile(0);
    }


    void MainWindow::syncCurrentInnerPageToSeparateData()
    {
        if (m_batchMode != BatchMode::Separate || m_separateInnerPages.isEmpty()) return;
        if (m_currentSeparateInnerIdx < 0 || m_currentSeparateInnerIdx >= m_separateInnerPages.size()) return;
        if (!m_pixmapItem) return;

        MergedPageData &pg = m_separateInnerPages[m_currentSeparateInnerIdx];
        pg.schemeIndex = m_schemeCombo ? m_schemeCombo->currentIndex() : pg.schemeIndex;
        pg.dpiX = m_imageDpiX;
        pg.dpiY = m_imageDpiY;
        pg.points.clear();
        for (MarkerItem *m : m_markers) {
            if (m) pg.points.append(mapSceneToImage(m->pos()));
        }
        pg.sampleCount = m_samples.size();
        pg.scale = m_scale;
        pg.fitToWindow = m_fitToWindow;
        pg.imgAdj = m_currentImgAdj;
        if (m_view) {

            pg.hScroll = m_view->horizontalScrollBar()->value();
            pg.vScroll = m_view->verticalScrollBar()->value();
        }

        auto stepForScheme = [](int idx) -> int {
            switch (idx) {
            case 0: return 3;
            case 1: return 5;
            case 2: return 7;
            case 3: return 9;
            case 4: return 8;
            case 5: return 10;
            default: return 8;
            }
        };

        int runningSample = 0;
        for (int i = 0; i < m_separateInnerPages.size(); ++i) {
            MergedPageData &curPg = m_separateInnerPages[i];
            curPg.startSampleIndex = runningSample;
            if (i == m_currentSeparateInnerIdx) {
                curPg.sampleCount = m_samples.size();
            } else {
                int st = stepForScheme(curPg.schemeIndex);
                curPg.sampleCount = (curPg.points.size() + st - 1) / st;
            }
            runningSample += curPg.sampleCount;
        }
    }

        void MainWindow::loadSeparateInnerPage(int pageIdx)
        {
        if (pageIdx < 0 || pageIdx >= m_separateInnerPages.size()) return;
        if (!m_separateInnerPages[pageIdx].hasImage) return;
        if (m_currentSeparateInnerIdx >= 0 && m_currentSeparateInnerIdx != pageIdx) {
        syncCurrentInnerPageToSeparateData();
        }
        QString savedAmp = m_currentAmpPath;
        const MergedPageData &pg = m_separateInnerPages[pageIdx];
        const double targetScale = pg.scale;
        const bool targetFit     = pg.fitToWindow;
        const int targetH        = pg.hScroll;
        const int targetV        = pg.vScroll;
        m_currentSeparateInnerIdx = -1;
        m_suppressDpiPrompt = true;
        loadImageFromPath(pg.imagePath);
        m_suppressDpiPrompt = false;
        if (!m_pixmapItem) return;
        m_currentAmpPath = savedAmp;
        m_currentOpenedFilePath = m_separateFiles[m_currentSeparateIdx];
        if (pg.dpiX > 0.0 && pg.dpiY > 0.0) {
        m_fileDetectedDpiX = pg.dpiX;
        m_fileDetectedDpiY = pg.dpiY;
        applyEffectiveDpi();
        }
        QSignalBlocker comboBlocker(m_schemeCombo);
        if (pg.schemeIndex >= 0 && pg.schemeIndex < m_schemeCombo->count()) {
        m_schemeCombo->setCurrentIndex(pg.schemeIndex);
        }
        comboBlocker.unblock();
        m_prevSchemeIdx = m_schemeCombo->currentIndex();
        clearMarkers();
        int wingReq = expectedWingCount();
        bool hasProb = currentSchemeHasProboscis();
        int step = wingReq + (hasProb ? 2 : 0);
        QPointF offset(m_markerOffsetX, m_markerOffsetY);

        for (int i = 0; i < pg.points.size(); ++i) {
            int sampleIdx = i / step;
            int slotInSample = i % step;
            while (m_samples.size() <= sampleIdx) {
                SampleGroup newGrp;
                ensureSampleSlots(newGrp);
                m_samples.append(newGrp);
            }

            auto *marker = new MarkerItem(i + 1, m_markerRadius, m_markerFontSize, offset);
            marker->setPos(pg.points[i]);
            m_scene->addItem(marker);

            if (slotInSample < wingReq) {
                m_samples[sampleIdx].wingMarkers[slotInSample] = marker;
            } else if (hasProb && (slotInSample - wingReq) < 2) {
                m_samples[sampleIdx].probMarkers[slotInSample - wingReq] = marker;
            }
        }
        clearUndoHistory();

        if (!pg.imgAdj.isDefault()) {
            QVector<QPointF> rawPositions;
            rawPositions.reserve(m_markers.size());
            for (MarkerItem *m : m_markers) rawPositions.append(m ? m->pos() : QPointF());

            applyImageAdjustments(pg.imgAdj, false);

            for (int i = 0; i < m_markers.size() && i < rawPositions.size(); ++i) {
                if (m_markers[i]) m_markers[i]->setPos(mapImageToScene(rawPositions[i]));
            }
            updateSampleBadges();
        }
        m_currentSeparateInnerIdx = pageIdx;


        rebuildMarkerNumbers();
        updateGroupList();
        applyLoadedFileView(!targetFit && targetScale > 0.0, targetScale, targetH, targetV, 0);


        if (m_view) m_view->setFocus();
               updateBottomConsoleContext();
               if (!m_isFileLoadSummaryActive) {
                   updateTopConsoleForSample(-1);
               }
        updateCanvasNavButtons();
        QTimer::singleShot(0, this, [this]() { updateCanvasNavButtons(); });
        }
        void MainWindow::navigateSeparateInnerPage(int delta)
        {
        if (m_batchMode != BatchMode::Separate || m_separateInnerPages.isEmpty()) return;
        int idx = m_currentSeparateInnerIdx;
        while (true) {
        idx += delta;
        if (idx < 0 || idx >= m_separateInnerPages.size()) return;
        if (m_separateInnerPages[idx].hasImage) {
        loadSeparateInnerPage(idx);
        return;
        }
        }
        }
        void MainWindow::loadSeparateFile(int idx)
        {
        if (idx < 0 || idx >= m_separateFiles.size()) return;
        if (m_currentSeparateIdx >= 0 && m_currentSeparateIdx < m_separateViewStates.size() && m_pixmapItem && m_view) {
            SeparateViewState &st = m_separateViewStates[m_currentSeparateIdx];
            st.scale = m_scale;
            st.fitToWindow = m_fitToWindow;
            st.hScroll = m_view->horizontalScrollBar()->value();
            st.vScroll = m_view->verticalScrollBar()->value();
            st.valid = true;
        }
        if (m_currentSeparateIdx >= 0 && !m_separateInnerPages.isEmpty()) {
            syncCurrentInnerPageToSeparateData();
        }
        if (m_currentSeparateIdx >= 0 && m_currentFileDirty && m_pixmapItem && (!m_currentImagePath.isEmpty() || !m_separateInnerPages.isEmpty())) {
            auto ans = QMessageBox::question(
                this,
                "Сохранение изменений",
                QString("Сохранить изменения для файла «%1» перед переходом к следующему?")
                .arg(QFileInfo(m_separateFiles[m_currentSeparateIdx]).fileName()),
                QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
                QMessageBox::Yes
            );
            if (ans == QMessageBox::Cancel) return;
            if (ans == QMessageBox::Yes) {
                saveFile();
                if (m_currentFileDirty) return; // Если пользователь отменил окно «Сохранить как...»
            } else {
                setFileDirty(false);
            }
        }


        m_currentSeparateIdx = idx;
        setFileDirty(false);
        m_separateInnerPages.clear();
        m_currentSeparateInnerIdx = -1;
        const QString &filePath = m_separateFiles[idx];
        if (filePath.endsWith(".amp", Qt::CaseInsensitive)) {
        QFile f(filePath);
        if (f.open(QIODevice::ReadOnly)) {
        QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        f.close();
        if (doc.isObject() && (doc.object().value("type").toString() == "merged" || doc.object().contains("pages"))) {
        QJsonArray pagesArr = doc.object().value("pages").toArray();
        for (const QJsonValue &pv : pagesArr) {
        QJsonObject po = pv.toObject();
        MergedPageData pg;
        pg.sourcePath = po["sourcePath"].toString(filePath);
        pg.imagePath = po["imagePath"].toString();
        if (!pg.imagePath.isEmpty() && !QFileInfo::exists(pg.imagePath)) {
        QString fb = QFileInfo(filePath).absolutePath() + "/" + QFileInfo(pg.imagePath).fileName();
        if (QFileInfo::exists(fb)) pg.imagePath = fb;
        }
        pg.hasImage = (!pg.imagePath.isEmpty() && QFileInfo::exists(pg.imagePath) && !QImageReader::imageFormat(pg.imagePath).isEmpty());
        pg.schemeIndex = po["schemeIndex"].toInt(4);
        pg.dpiX = po["dpiX"].toDouble(0.0);
        pg.dpiY = po["dpiY"].toDouble(0.0);
        pg.scale = po["scale"].toDouble(1.0);
        pg.fitToWindow = po["fitToWindow"].toBool(true);
        pg.hScroll = po["hScroll"].toInt(0);
        pg.vScroll = po["vScroll"].toInt(0);
        if (po.contains("imageAdjustments") && po["imageAdjustments"].isObject()) {
            QJsonObject ao = po["imageAdjustments"].toObject();
            pg.imgAdj.angleDeg   = ao["angleDeg"].toDouble(0.0);
            pg.imgAdj.flipH      = ao["flipH"].toBool(false);
            pg.imgAdj.flipV      = ao["flipV"].toBool(false);
            pg.imgAdj.brightness = ao["brightness"].toInt(0);
            pg.imgAdj.contrast   = ao["contrast"].toInt(0);
            pg.imgAdj.saturation = ao["saturation"].toInt(0);
            pg.imgAdj.hasCustom  = !pg.imgAdj.isDefault();
        }
        for (const QJsonValue &mv : po["markers"].toArray()) {

        QJsonObject mo = mv.toObject();
        pg.points.append(QPointF(mo["x"].toDouble(), mo["y"].toDouble()));
        }
        m_separateInnerPages.append(pg);
        }
        m_currentAmpPath = filePath;
        m_currentOpenedFilePath = filePath;
        int firstImg = -1;
        for (int i = 0; i < m_separateInnerPages.size(); ++i) {
        if (m_separateInnerPages[i].hasImage) {
        firstImg = i;
        break;
        }
        }
        if (firstImg >= 0) {
        loadSeparateInnerPage(firstImg);
        } else {
        closeImage();
        m_currentOpenedFilePath = filePath;
        showPlaceholderImage();
        updateBottomConsoleContext();
        updateCanvasNavButtons();
        }
        return;
        }
        }
        }
        if (filePath.endsWith(".tps", Qt::CaseInsensitive)) {
        loadTpsFromPath(filePath);
        } else if (filePath.endsWith(".aek", Qt::CaseInsensitive)) {
        loadAekFromPath(filePath);
        } else if (filePath.endsWith(".amp", Qt::CaseInsensitive)) {
        loadAmpFromPath(filePath);
        } else if (!QImageReader::imageFormat(filePath).isEmpty()) {
        loadImageFromPath(filePath);
        }
        if (idx >= 0 && idx < m_separateViewStates.size() && m_separateViewStates[idx].valid && m_pixmapItem && m_view) {
            const SeparateViewState st = m_separateViewStates[idx];
            QTimer::singleShot(0, this, [this, st]() {
                if (!m_pixmapItem || !m_view) return;
                if (!st.fitToWindow && st.scale > 0.0) {
                    m_fitToWindow = false;
                    m_scale = st.scale;
                    applyTransform();
                    updateZoomActions();
                    m_view->horizontalScrollBar()->setValue(st.hScroll);
                    m_view->verticalScrollBar()->setValue(st.vScroll);
                } else {
                    applyLoadedFileView(false, 1.0, 0, 0, 0);
                }
            });
        }


        if (m_view) m_view->setFocus();
        updateBottomConsoleContext();
        updateCanvasNavButtons();
        QTimer::singleShot(0, this, [this]() { updateCanvasNavButtons(); });

        }
        void MainWindow::navigateSeparateFile(int delta)
        {
        if (m_batchMode != BatchMode::Separate || m_separateFiles.isEmpty()) return;
        int nextIdx = m_currentSeparateIdx + delta;
        if (nextIdx < 0 || nextIdx >= m_separateFiles.size()) return;
        loadSeparateFile(nextIdx);
        }
        bool MainWindow::canNavigateMerged(int delta) const
        {
        if (m_batchMode != BatchMode::Merge || m_mergedPages.isEmpty()) return false;
        int idx = m_currentMergedPageIdx;
        while (true) {
        idx += delta;
        if (idx < 0 || idx >= m_mergedPages.size()) return false;
        if (m_mergedPages[idx].hasImage) return true;
        }
        }
        bool MainWindow::canNavigateSeparate(int delta) const
        {
        if (m_batchMode != BatchMode::Separate || m_separateFiles.isEmpty()) return false;
        int nextIdx = m_currentSeparateIdx + delta;
        return (nextIdx >= 0 && nextIdx < m_separateFiles.size());
        }
        bool MainWindow::canNavigateSeparateInner(int delta) const
        {
        if (m_batchMode != BatchMode::Separate || m_separateInnerPages.isEmpty()) return false;
        int idx = m_currentSeparateInnerIdx;
        while (true) {
        idx += delta;
        if (idx < 0 || idx >= m_separateInnerPages.size()) return false;
        if (m_separateInnerPages[idx].hasImage) return true;
        }
        }
        void MainWindow::setupCanvasNavButtons()
        {
        if (!m_view || !m_view->viewport()) return;
        class StylishNavArrowButton : public QToolButton {
        public:
        enum Direction { Left, Right, Up, Down };
        StylishNavArrowButton(Direction dir, QWidget *parent)
        : QToolButton(parent), m_dir(dir)
        {
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::NoFocus);
        setAttribute(Qt::WA_TranslucentBackground);
        setMouseTracking(true);
        if (m_dir == Left || m_dir == Right) {
        setFixedSize(40, 72);
        } else {
        setFixedSize(72, 40);
        }
        hide();
        }
        protected:
        void enterEvent(QEnterEvent *e) override {
        m_hovered = true;
        update();
        QToolButton::enterEvent(e);
        }
        void leaveEvent(QEvent *e) override {
        m_hovered = false;
        m_pressed = false;
        update();
        QToolButton::leaveEvent(e);
        }
        void mousePressEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton) {
        m_pressed = true;
        update();
        }
        QToolButton::mousePressEvent(e);
        }
        void mouseReleaseEvent(QMouseEvent *e) override {
        m_pressed = false;
        update();
        QToolButton::mouseReleaseEvent(e);
        }
        void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        QRectF r = rect().adjusted(3, 3, -3, -3);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, m_hovered ? 75 : 45));
        p.drawRoundedRect(r.translated(0, 2), 14, 14);
        QColor bg = m_pressed ? QColor(0, 120, 215, 225)
        : m_hovered ? QColor(32, 34, 40, 205)
        : QColor(32, 34, 40, 130);
        QColor border = m_hovered ? QColor(255, 255, 255, 190)
        : QColor(255, 255, 255, 95);
        p.setPen(QPen(border, 1.4));
        p.setBrush(bg);
        p.drawRoundedRect(r, 14, 14);
        QPen arrowPen(QColor(255, 255, 255, m_hovered ? 255 : 220), 2.6,
        Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(arrowPen);
        p.setBrush(Qt::NoBrush);
        QPointF c = r.center();
        const double sz = 8.0;
        QPainterPath path;
        if (m_dir == Left) {
        path.moveTo(c.x() + sz * 0.45, c.y() - sz);
        path.lineTo(c.x() - sz * 0.55, c.y());
        path.lineTo(c.x() + sz * 0.45, c.y() + sz);
        } else if (m_dir == Right) {
        path.moveTo(c.x() - sz * 0.45, c.y() - sz);
        path.lineTo(c.x() + sz * 0.55, c.y());
        path.lineTo(c.x() - sz * 0.45, c.y() + sz);
        } else if (m_dir == Up) {
        path.moveTo(c.x() - sz, c.y() + sz * 0.45);
        path.lineTo(c.x(),      c.y() - sz * 0.55);
        path.lineTo(c.x() + sz, c.y() + sz * 0.45);
        } else {
        path.moveTo(c.x() - sz, c.y() - sz * 0.45);
        path.lineTo(c.x(),      c.y() + sz * 0.55);
        path.lineTo(c.x() + sz, c.y() - sz * 0.45);
        }
        p.drawPath(path);
        }
        private:
        Direction m_dir;
        bool m_hovered = false;
        bool m_pressed = false;
        };
        m_navLeftBtn  = new StylishNavArrowButton(StylishNavArrowButton::Left,  m_view);
        m_navRightBtn = new StylishNavArrowButton(StylishNavArrowButton::Right, m_view);
        m_navUpBtn    = new StylishNavArrowButton(StylishNavArrowButton::Up,    m_view);
        m_navDownBtn  = new StylishNavArrowButton(StylishNavArrowButton::Down,  m_view);

        connect(m_navLeftBtn, &QToolButton::clicked, this, [this]() {
            if (m_batchMode == BatchMode::Merge) navigateMergedPage(-1);
            else if (m_batchMode == BatchMode::Separate) navigateSeparateFile(-1);
        });
        connect(m_navRightBtn, &QToolButton::clicked, this, [this]() {
            if (m_batchMode == BatchMode::Merge) navigateMergedPage(1);
            else if (m_batchMode == BatchMode::Separate) navigateSeparateFile(1);
        });
        connect(m_navUpBtn, &QToolButton::clicked, this, [this]() {
            if (m_batchMode == BatchMode::Separate) navigateSeparateInnerPage(-1);
        });
        connect(m_navDownBtn, &QToolButton::clicked, this, [this]() {
            if (m_batchMode == BatchMode::Separate) navigateSeparateInnerPage(1);
        });

        }
        void MainWindow::updateCanvasNavButtons()
        {
        if (!m_navLeftBtn || !m_navRightBtn || !m_navUpBtn || !m_navDownBtn || !m_view || !m_view->viewport()) {
        return;
        }
        bool showLeft = false;
        bool showRight = false;
        bool showUp = false;
        bool showDown = false;
        if (m_batchMode == BatchMode::Merge) {
        showLeft  = canNavigateMerged(-1);
        showRight = canNavigateMerged(1);
        } else if (m_batchMode == BatchMode::Separate) {
        showLeft  = canNavigateSeparate(-1);
        showRight = canNavigateSeparate(1);
        showUp    = canNavigateSeparateInner(-1);
        showDown  = canNavigateSeparateInner(1);
        }

        const QRect vpRect = m_view->viewport()->geometry();
        const int margin = 14;
        m_navLeftBtn->move(vpRect.left() + margin,
                           vpRect.top() + (vpRect.height() - m_navLeftBtn->height()) / 2);
        m_navRightBtn->move(vpRect.right() - m_navRightBtn->width() - margin + 1,
                            vpRect.top() + (vpRect.height() - m_navRightBtn->height()) / 2);
        m_navUpBtn->move(vpRect.left() + (vpRect.width() - m_navUpBtn->width()) / 2,
                         vpRect.top() + margin);
        m_navDownBtn->move(vpRect.left() + (vpRect.width() - m_navDownBtn->width()) / 2,
                           vpRect.bottom() - m_navDownBtn->height() - margin + 1);
        m_navLeftBtn->setVisible(showLeft);
        m_navRightBtn->setVisible(showRight);
        m_navUpBtn->setVisible(showUp);
        m_navDownBtn->setVisible(showDown);
        if (showLeft)  m_navLeftBtn->raise();
        if (showRight) m_navRightBtn->raise();
        if (showUp)    m_navUpBtn->raise();
        if (showDown)  m_navDownBtn->raise();
        }

        void MainWindow::renderBottomConsoleFlow(const QVector<ConsoleSegment> &segments)
        {
            if (!m_bottomConsoleLabel) return;

            QVector<ConsoleSegment> items;
            for (const ConsoleSegment &seg : segments) {
                if (!seg.html.trimmed().isEmpty()) {
                    items.append(seg);
                }
            }
            if (items.isEmpty()) {
                m_bottomConsoleLabel->clear();
                return;
            }

            int availW = m_bottomConsoleLabel->width() - 20;
            if (availW <= 100) {
                availW = qMax(400, width() - 24);
            }

            QFontMetrics fm(m_bottomConsoleLabel->font());
            const int gapPx = 22;

            auto measureHtmlWidth = [&](const QString &rawHtml) -> int {
                QString plain = rawHtml;
                plain.replace(QRegularExpression("<br\\s*/?>", QRegularExpression::CaseInsensitiveOption), "\n");
                plain.replace("&nbsp;", " ");
                plain.replace("&#9668;", "◄");
                plain.replace("&#9658;", "►");
                plain.remove(QRegularExpression("<[^>]*>"));
                int maxW = 0;
                for (const QString &line : plain.split('\n')) {
                    maxW = qMax(maxW, fm.horizontalAdvance(line));
                }
                return maxW + 10; // запас на внутренние отступы плашек
            };

            QVector<int> itemWidths(items.size());
            for (int i = 0; i < items.size(); ++i) {
                itemWidths[i] = measureHtmlWidth(items[i].html);
            }

            // Разбиваем элементы по строкам так, чтобы в каждой строке умещалось максимум блоков
            QVector<QVector<int>> rows;
            QVector<int> curRow;
            int curRowW = 0;

            for (int i = 0; i < items.size(); ++i) {
                int needed = itemWidths[i] + (curRow.isEmpty() ? 0 : gapPx);
                if (!curRow.isEmpty() && curRowW + needed > availW) {
                    rows.append(curRow);
                    curRow.clear();
                    curRowW = 0;
                    needed = itemWidths[i];
                }
                curRow.append(i);
                curRowW += needed;
            }
            if (!curRow.isEmpty()) {
                rows.append(curRow);
            }

            QString fullHtml;
            for (int r = 0; r < rows.size(); ++r) {
                const QVector<int> &rowIdx = rows[r];
                int count = rowIdx.size();

                int sumW = 0;
                for (int idx : rowIdx) sumW += qMax(20, itemWidths[idx]);

                QVector<int> pcts(count, 100);
                if (count > 1 && sumW > 0) {
                    int usedPct = 0;
                    for (int k = 0; k < count; ++k) {
                        if (k == count - 1) {
                            pcts[k] = qMax(5, 100 - usedPct);
                        } else {
                            pcts[k] = qMax(5, qRound(100.0 * itemWidths[rowIdx[k]] / sumW));
                            usedPct += pcts[k];
                        }
                    }
                }

                QString cells;
                for (int k = 0; k < count; ++k) {
                    int idx = rowIdx[k];
                    QString alignStr = "left";
                    if (count == 1) {
                        alignStr = (items[idx].align == Qt::AlignRight) ? "right"
                                 : (items[idx].align == Qt::AlignHCenter) ? "center" : "left";
                    } else if (k == count - 1) {
                        alignStr = "right";
                    } else if (k > 0) {
                        alignStr = "center";
                    }

                    QString padStyle;
                    if (count > 1) {
                        if (k == 0) padStyle = "padding-right: 10px;";
                        else if (k == count - 1) padStyle = "padding-left: 10px;";
                        else padStyle = "padding: 0 10px;";
                    }

                    QString cellHtml = items[idx].html;
                    cellHtml.replace("\n", "<br>");

                    cells += QString("<td width='%1%' align='%2' valign='middle' style='%3'>%4</td>")
                            .arg(pcts[k])
                            .arg(alignStr, padStyle, cellHtml);
                }

                QString topMargin = (r > 0) ? " style='margin-top: 2px;'" : "";
                fullHtml += QString("<table width='100%' border='0' cellspacing='0' cellpadding='0'%1><tr>%2</tr></table>")
                        .arg(topMargin, cells);
            }

            m_bottomConsoleLabel->setText(fullHtml);
        }

        void MainWindow::setBottomConsoleSections(const QString &left, const QString &center, const QString &right)
        {
            renderBottomConsoleFlow({
                { left,   Qt::AlignLeft },
                { center, Qt::AlignHCenter },
                { right,  Qt::AlignRight }
            });
        }

        QString MainWindow::autosaveFilePath() const
        {
            const QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
            QDir().mkpath(configDir);
            return configDir + "/autosave_recovery.amp";
        }

        QString MainWindow::sessionLockFilePath() const
        {
            const QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
            QDir().mkpath(configDir);
            return configDir + "/session.lock";
        }

        void MainWindow::updateAutosaveTimer()
        {
            if (!m_autosaveTimer) return;
            if (m_autosaveDisabled || !m_currentFileDirty) {
                m_autosaveTimer->stop();
            } else if (!m_autosaveTimer->isActive()) {
                m_autosaveTimer->start(qMax(5, m_autosaveIntervalSec) * 1000);
            }
        }
        void MainWindow::setFileDirty(bool dirty)
        {
            m_currentFileDirty = dirty;
            if (dirty) {
                m_isFileLoadSummaryActive = false;
                updateAutosaveTimer();

            } else {
                if (m_autosaveTimer) m_autosaveTimer->stop();
                clearSessionLock();
            }
        }

        void MainWindow::clearSessionLock()
        {
            QFile::remove(sessionLockFilePath());
            QFile::remove(autosaveFilePath());
        }

        void MainWindow::performAutosave()
        {
            if (m_autosaveDisabled || !m_currentFileDirty) {
                if (m_autosaveTimer) m_autosaveTimer->stop();
                return;
            }

            bool hasWork = (!m_markers.isEmpty() || !m_samples.isEmpty())
                    || (m_batchMode == BatchMode::Merge && !m_mergedPages.isEmpty())
                    || (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty());
            if (!hasWork) return;

            if (writeAmpToPath(autosaveFilePath())) {
                QFile lockFile(sessionLockFilePath());
                if (lockFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
                    lockFile.write("active");
                    lockFile.close();
                }
            }
        }

        void MainWindow::checkAndRestoreCrashSession()
        {
            const QString lockPath = sessionLockFilePath();
            const QString recoveryPath = autosaveFilePath();

            if (!QFileInfo::exists(lockPath) || !QFileInfo::exists(recoveryPath)) {
                clearSessionLock();
                return;
            }

            auto ans = QMessageBox::question(
                this,
                "Восстановление сеанса",
                "Предыдущий сеанс был закончен не корректно. Восстановить предыдущий сеанс из резервной копии?",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::Yes
            );

            if (ans == QMessageBox::Yes) {
                loadAmpFromPath(recoveryPath);
                m_currentAmpPath.clear();
                m_isSavedMergedFile = false;
                if (!m_currentImagePath.isEmpty()) {
                    m_currentOpenedFilePath = m_currentImagePath;
                } else if (m_batchMode == BatchMode::Merge && !m_mergedPages.isEmpty()) {
                    m_currentOpenedFilePath = m_mergedPages.first().sourcePath;
                }
                updateBottomConsoleContext();
                setFileDirty(true);
                setTopConsoleText("Предыдущий сеанс восстановлен из резервной копии. Сохраните файл (Ctrl+S).");
            }


            QFile::remove(lockPath);
        }

        UndoSnapshot MainWindow::captureUndoSnapshot() const
        {
            UndoSnapshot snap;
            snap.schemeIndex = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;
            snap.samples.reserve(m_samples.size());

            for (const SampleGroup &grp : m_samples) {
                UndoSampleState st;
                st.lastWingBadgePos = grp.lastWingBadgePos;
                st.hasLastWingPos = grp.hasLastWingPos;
                st.imgAdj = grp.imgAdj;
                st.autoConfidence = grp.autoConfidence;
                st.needsManualReview = grp.needsManualReview;
                st.lowConfidenceHint = grp.lowConfidenceHint;


                st.wingPts.resize(grp.wingMarkers.size());
                st.hasWingPt.resize(grp.wingMarkers.size(), false);
                for (int i = 0; i < grp.wingMarkers.size(); ++i) {
                    if (grp.wingMarkers[i]) {
                        st.wingPts[i] = grp.wingMarkers[i]->pos();
                        st.hasWingPt[i] = true;
                    }
                }

                st.probPts.resize(grp.probMarkers.size());
                st.hasProbPt.resize(grp.probMarkers.size(), false);
                for (int j = 0; j < grp.probMarkers.size(); ++j) {
                    if (grp.probMarkers[j]) {
                        st.probPts[j] = grp.probMarkers[j]->pos();
                        st.hasProbPt[j] = true;
                    }
                }

                snap.samples.append(st);
            }
            return snap;
        }

        void MainWindow::pushUndoSnapshot(const UndoSnapshot &snap)
        {
            if (m_isRestoringUndo || !m_pixmapItem) return;
            m_undoStack.append(snap);
            if (m_undoStack.size() > kMaxUndoSteps) {
                m_undoStack.removeFirst();
            }
            m_redoStack.clear();
            updateUndoRedoActions();
        }

        void MainWindow::restoreUndoSnapshot(const UndoSnapshot &snap)
        {
            if (!m_pixmapItem) return;
            m_isRestoringUndo = true;

            clearMarkerSelection();
            m_hasFirstAnchor = false;
            if (m_anchorPreviewItem) m_anchorPreviewItem->setVisible(false);

            for (MarkerItem *m : m_markers) {
                if (m) {
                    m_scene->removeItem(m);
                    delete m;
                }
            }
            m_markers.clear();
            m_samples.clear();

            if (m_schemeCombo && snap.schemeIndex >= 0 && snap.schemeIndex < m_schemeCombo->count()) {
                QSignalBlocker b(m_schemeCombo);
                m_schemeCombo->setCurrentIndex(snap.schemeIndex);
                m_prevSchemeIdx = snap.schemeIndex;
            }

            QPointF offset(m_markerOffsetX, m_markerOffsetY);
            for (const UndoSampleState &st : snap.samples) {
                SampleGroup grp;
                ensureSampleSlots(grp);
                grp.lastWingBadgePos = st.lastWingBadgePos;
                grp.hasLastWingPos = st.hasLastWingPos;
                grp.imgAdj = st.imgAdj;
                grp.autoConfidence = st.autoConfidence;
                grp.needsManualReview = st.needsManualReview;
                grp.lowConfidenceHint = st.lowConfidenceHint;


                int wLim = qMin(grp.wingMarkers.size(), st.wingPts.size());
                for (int i = 0; i < wLim; ++i) {
                    if (i < st.hasWingPt.size() && st.hasWingPt[i]) {
                        auto *m = new MarkerItem(1, m_markerRadius, m_markerFontSize, offset);
                        m->setPos(st.wingPts[i]);
                        m_scene->addItem(m);
                        grp.wingMarkers[i] = m;
                    }
                }

                int pLim = qMin(grp.probMarkers.size(), st.probPts.size());
                for (int j = 0; j < pLim; ++j) {
                    if (j < st.hasProbPt.size() && st.hasProbPt[j]) {
                        auto *m = new MarkerItem(1, m_markerRadius, m_markerFontSize, offset);
                        m->setPos(st.probPts[j]);
                        m_scene->addItem(m);
                        grp.probMarkers[j] = m;
                    }
                }

                if (!grp.isEmpty()) {
                    m_samples.append(grp);
                }
            }

            rebuildMarkerNumbers();
            setWorkMode(m_workMode);
            updateGroupList();
            setFileDirty(true);
            hideAnalysisTabs();
            if (m_batchMode == BatchMode::Merge) {
                syncCurrentPageToMergedData();
            } else if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
                syncCurrentInnerPageToSeparateData();
            }
            updateTopConsoleForSample(-1);
            updateUndoRedoActions();

            m_isRestoringUndo = false;
        }

        void MainWindow::undo()
        {
            if (!m_pixmapItem || m_undoStack.isEmpty()) return;
            if (m_tabWidget && m_tabWidget->currentIndex() != 0) return;

            UndoSnapshot current = captureUndoSnapshot();
            m_redoStack.append(current);
            if (m_redoStack.size() > kMaxUndoSteps) {
                m_redoStack.removeFirst();
            }

            UndoSnapshot prev = m_undoStack.takeLast();
            restoreUndoSnapshot(prev);
        }

        void MainWindow::redo()
        {
            if (!m_pixmapItem || m_redoStack.isEmpty()) return;
            if (m_tabWidget && m_tabWidget->currentIndex() != 0) return;

            UndoSnapshot current = captureUndoSnapshot();
            m_undoStack.append(current);
            if (m_redoStack.size() > kMaxUndoSteps) {
                m_redoStack.removeFirst();
            }

            UndoSnapshot next = m_redoStack.takeLast();
            restoreUndoSnapshot(next);
        }


        void MainWindow::clearUndoHistory()
        {
            m_undoStack.clear();
            m_redoStack.clear();
            updateUndoRedoActions();
        }

        void MainWindow::updateUndoRedoActions()
        {
            bool canAct = (m_pixmapItem != nullptr);
            if (m_undoAct) m_undoAct->setEnabled(canAct && !m_undoStack.isEmpty());
            if (m_redoAct) m_redoAct->setEnabled(canAct && !m_redoStack.isEmpty());
        }
        void MainWindow::setupChartsMenuButtons()
        {
            if (m_chartsToolBar) return;

            m_chartsToolBar = addToolBar("Панель графиков");
            m_chartsToolBar->setMovable(false);
            m_chartsToolBar->setIconSize(QSize(24, 24));
            m_chartsToolBar->setVisible(false);

            auto makeToolBarBtn = [&](const QString &iconPath, const QString &tip, bool checkable) -> QToolButton * {
                auto *btn = new QToolButton(m_chartsToolBar);
                btn->setCheckable(checkable);
                btn->setAutoRaise(true);
                btn->setIcon(QIcon(iconPath));
                btn->setIconSize(QSize(24, 24));
                btn->setToolTip(tip);
                btn->setCursor(Qt::PointingHandCursor);
                m_chartsToolBar->addWidget(btn);
                return btn;
            };

            // 1. Вид диаграммы (не нажата: круговая 65.ico; нажата: столбчатая 66.ico)
            m_chartDiagramStyleBtn = makeToolBarBtn(":/Images/65.ico", "Столбчатая диаграмма", true);
            connect(m_chartDiagramStyleBtn, &QToolButton::clicked, this, [this](bool checked) {
                if (m_chartsWidget) {
                    if (m_chartsWidget->bottomViewMode() == AnalysisChartsWidget::BottomViewMode::Scatter) {
                        m_chartsWidget->setBottomViewMode(AnalysisChartsWidget::BottomViewMode::Composition);
                    } else {
                        m_chartsWidget->setDiagramStyle(checked
                                                            ? AnalysisChartsWidget::DiagramStyle::Bar
                                                            : AnalysisChartsWidget::DiagramStyle::Pie);
                    }
                }
                updateChartsMenuButtons();
            });

            // 2. Вид линий графика (не нажата: сплайн 68.ico; нажата: ломаная 69.ico)
            m_chartCurveStyleBtn = makeToolBarBtn(":/Images/68.ico", "Ломаная линия", true);
            connect(m_chartCurveStyleBtn, &QToolButton::toggled, this, [this](bool checked) {
                if (m_chartsWidget) {
                    m_chartsWidget->setCurveStyle(checked
                                                      ? AnalysisChartsWidget::CurveStyle::Polyline
                                                      : AnalysisChartsWidget::CurveStyle::MonotoneSpline);
                }
                updateChartsMenuButtons();
            });

            // 3. Обычная кнопка: выводит вниз диаграммы рассеяния и становится неактивной
            m_chartBottomModeBtn = makeToolBarBtn(":/Images/101.png", "Показать распределение", false);
            connect(m_chartBottomModeBtn, &QToolButton::clicked, this, [this]() {
                if (m_chartsWidget) {
                    m_chartsWidget->setBottomViewMode(AnalysisChartsWidget::BottomViewMode::Scatter);
                }
                updateChartsMenuButtons();
            });

            // 4. Распределения с хоботками (70.ico / 71.ico)
            m_chartProboscisSplitBtn = makeToolBarBtn(":/Images/70.ico", "Показать распределения с хоботками", true);
            connect(m_chartProboscisSplitBtn, &QToolButton::toggled, this, [this](bool checked) {
                if (m_chartsWidget) {
                    m_chartsWidget->setProboscisSplitView(checked);
                }
                updateChartsMenuButtons();
            });
        }

        void MainWindow::updateChartsMenuButtons()
        {
            bool onChartsTab = (m_tabWidget && m_tabWidget->currentIndex() == 3);
            bool isChartsFull = (onChartsTab && m_chartsWidget && m_chartsWidget->isFullscreen());

            if (m_toolBar) {
                int idx = m_tabWidget ? m_tabWidget->currentIndex() : 0;
                m_toolBar->setVisible(idx == 0 && (!m_toggleToolBarAct || m_toggleToolBarAct->isChecked()));
            }
            if (m_chartsToolBar) {
                m_chartsToolBar->setVisible(onChartsTab && !isChartsFull);
            }

            if (!onChartsTab || !m_chartsWidget) return;

            bool isScatterBottom = (m_chartsWidget->bottomViewMode() == AnalysisChartsWidget::BottomViewMode::Scatter);

            {
                QSignalBlocker b(m_chartDiagramStyleBtn);
                bool isBar = (m_chartsWidget->diagramStyle() == AnalysisChartsWidget::DiagramStyle::Bar);
                m_chartDiagramStyleBtn->setChecked(!isScatterBottom && isBar);
                m_chartDiagramStyleBtn->setIcon(QIcon(isBar ? ":/Images/66.ico" : ":/Images/65.ico"));
                if (isScatterBottom) {
                    m_chartDiagramStyleBtn->setToolTip(isBar ? "Показать столбчатую диаграмму" : "Показать круговую диаграмму");
                } else {
                    m_chartDiagramStyleBtn->setToolTip(isBar ? "Круговая диаграмма" : "Столбчатая диаграмма");
                }
                m_chartDiagramStyleBtn->setEnabled(m_chartsWidget->canToggleDiagramStyle());
            }

            {
                QSignalBlocker b(m_chartCurveStyleBtn);
                bool isPoly = (m_chartsWidget->curveStyle() == AnalysisChartsWidget::CurveStyle::Polyline);
                m_chartCurveStyleBtn->setChecked(isPoly);
                m_chartCurveStyleBtn->setIcon(QIcon(isPoly ? ":/Images/69.ico" : ":/Images/68.ico"));
                m_chartCurveStyleBtn->setToolTip(isPoly ? "Монотонный сплайн (PCHIP)" : "Ломаная линия");
                m_chartCurveStyleBtn->setEnabled(m_chartsWidget->canToggleCurveStyle());
            }

            {
                QSignalBlocker b(m_chartBottomModeBtn);
                m_chartBottomModeBtn->setIcon(QIcon(":/Images/101.png"));
                m_chartBottomModeBtn->setToolTip("Показать распределение");
                m_chartBottomModeBtn->setEnabled(m_chartsWidget->canShowScatterBottom());
            }

            {
                QSignalBlocker b(m_chartProboscisSplitBtn);
                bool isSplit = m_chartsWidget->isProboscisSplitView();
                m_chartProboscisSplitBtn->setChecked(isSplit);
                m_chartProboscisSplitBtn->setIcon(QIcon(isSplit ? ":/Images/71.ico" : ":/Images/70.ico"));
                m_chartProboscisSplitBtn->setToolTip(isSplit
                                                         ? "Убрать распределения с хоботками"
                                                         : "Показать распределения с хоботками");
                m_chartProboscisSplitBtn->setEnabled(m_chartsWidget->canToggleProboscisSplit());
            }
        }
        void MainWindow::showHelpDialog()
        {
            if (m_helpDialog) {
                m_helpDialog->show();
                m_helpDialog->raise();
                m_helpDialog->activateWindow();
                return;
            }

            m_helpDialog = new QDialog(this);
            m_helpDialog->setWindowTitle(QString("Справка — АМП %1").arg(kAppVersion));

            m_helpDialog->resize(880, 620);
            m_helpDialog->setMinimumSize(720, 480);

            auto *rootLay = new QVBoxLayout(m_helpDialog);
            rootLay->setContentsMargins(12, 12, 12, 12);
            rootLay->setSpacing(10);

            // Верхняя панель поиска по всей справке
            auto *searchLay = new QHBoxLayout();
            searchLay->setSpacing(8);
            auto *searchLbl = new QLabel("Поиск по справке:", m_helpDialog);
            auto *searchEdit = new QLineEdit(m_helpDialog);
            searchEdit->setPlaceholderText("Введите слово или клавишу (например: P1, DPI, Ctrl, Карташев)...");
            searchEdit->setClearButtonEnabled(true);
            auto *findNextBtn = new QPushButton("Найти далее", m_helpDialog);
            findNextBtn->setDefault(true);
            findNextBtn->setAutoDefault(true);
            findNextBtn->setCursor(Qt::PointingHandCursor);

            searchLay->addWidget(searchLbl);
            searchLay->addWidget(searchEdit, 1);
            searchLay->addWidget(findNextBtn);
            rootLay->addLayout(searchLay);


            // Основная рабочая область: оглавление слева + текст справа
            auto *splitter = new QSplitter(Qt::Horizontal, m_helpDialog);

            auto *tocList = new QListWidget(splitter);
            tocList->setMinimumWidth(210);
            tocList->setMaximumWidth(270);
            tocList->setSpacing(2);
            tocList->addItems({
                "1. Быстрый старт и файлы",
                "2. Расстановка меток",
                "3. Масштаб и DPI",
                "4. Эталоны пород и анализ",
                "5. Графики и диаграммы",
                "6. Горячие клавиши и мышь"
            });

            auto *browser = new QTextBrowser(splitter);
            browser->setOpenExternalLinks(true);
            browser->setFrameShape(QFrame::StyledPanel);
            browser->document()->setDocumentMargin(14);

            splitter->addWidget(tocList);
            splitter->addWidget(browser);
            splitter->setSizes({ 230, 630 });
            rootLay->addWidget(splitter, 1);

            // Содержимое разделов справки
            const QStringList pagesHtml = {
                // 0. Быстрый старт и файлы
                "<h2>1. Быстрый старт и работа с файлами</h2>"
                "<p><b>АМП</b> предназначен для морфометрического анализа крыльев и хоботков медоносных пчёл "
                "и определения породной принадлежности семьи.</p>"
                "<h3>Поддерживаемые форматы</h3>"
                "<ul>"
                "<li><b>Изображения:</b> <code>.png</code>, <code>.jpg</code>, <code>.jpeg</code>, <code>.bmp</code>, <code>.tif</code>, <code>.tiff</code>, <code>.webp</code>, <code>.gif</code>;</li>"
                "<li><b>Файлы разметки АМП:</b> <code>.amp</code> (одиночные и склеенные многостраничные проекты);</li>"
                "<li><b>Файлы AEK:</b> <code>.aek</code> (импорт разметки и масштаба);</li>"
                "<li><b>Файлы TPS:</b> <code>.tps</code> (расчёт индексов по координатам без привязки к изображению).</li>"
                "</ul>"
                "<h3>Способы открытия и пакетная обработка</h3>"
                "<ul>"
                "<li>Нажмите <b>Ctrl+O</b>, кнопку <b>«Открыть...»</b> или перетащите файлы мышью прямо в окно программы.</li>"
                "<li>При выборе <b>нескольких файлов</b> программа предложит два режима:<br>"
                "• <b>Склеить файлы</b> — объединяет все образцы в единую выборку со сквозной нумерацией и общим расчётом;<br>"
                "• <b>Обработать раздельно</b> — последовательная обработка каждого файла с индивидуальным сохранением.</li>"
                "<li><b>Автосохранение:</b> при несохранённых изменениях программа автоматически создаёт резервную копию (интервал настраивается в <i>Инструменты → Настройки...</i>) и предлагает восстановить её при аварийном завершении.</li>"
                "</ul>",

                // 1. Расстановка меток
                "<h2>2. Расстановка меток и схемы разметки</h2>"
                "<p>Перед началом разметки выберите схему на панели инструментов (от 3 до 8 меток на крыло, с хоботком или без).</p>"
                "<h3>Режимы трассировки</h3>"
                "<ul>"
                "<li><b>Ручная (клавиша 1):</b> клик <b>ЛКМ</b> устанавливает следующую недостающую метку образца. "
                "Клик <b>ПКМ</b> по метке удаляет её. Зажатие <b>ЛКМ</b> на существующей метке позволяет перетащить её для точной подстройки.</li>"
                "<li><b>По двум точкам (клавиша 3):</b> доступна для схем на 7 и 8 меток. "
                "Кликните левый опорный узел <b>P1</b>, затем правый узел <b>P2</b> — программа автоматически распознает жилки крыла (и кончик хоботка, если выбрана схема с хоботком) и расставит все точки.</li>"
                "<li><b>Автоматическая (автопоиск на всём листе):</b> при выборе этого режима на панели инструментов появляются селектор <b>порога достоверности</b> и кнопка <b>«Начать трассировку»</b> (также доступно через <i>Режим → Автопоиск крыльев и хоботков на листе</i>). Программа сама находит все крылья и хоботки на скане и расставляет метки.</li>"
                "<li><b>Перемещение холста (клавиша 2):</b> перетаскивание изображения <b>ЛКМ</b> (также работает в любом режиме при удержании <b>Ctrl + ЛКМ</b>).</li>"
                "</ul>"
                "<h3>Контроль достоверности авторазметки</h3>"
                "<ul>"
                "<li><b>Высокая (≥ 90%):</b> строгий режим — расставляет метки только на крыльях, где попадание в узлы жилок подтверждено не менее чем на 90%.</li>"
                "<li><b>Средняя (≥ 50%):</b> принимает крылья с достоверностью от 50%. Образцы с достоверностью ниже 90% подсвечиваются в боковой панели <b>янтарным цветом</b> и <b>исключаются из расчёта</b> до ручной проверки.</li>"
                "<li><b>Низкая (все подряд):</b> размечает все найденные контуры без отсева, помечая сомнительные образцы для обязательной проверки.</li>"
                "<li><b>Подтверждение образца:</b> достаточно слегка поправить любую метку сомнительного образца <b>ЛКМ</b>, чтобы снять предупреждение и включить его в расчёт.</li>"
                "</ul>"
                "<h3>Умное переключение, настройка изображения и выделение</h3>"
                "<ul>"
                "<li><b>Настройка изображения (Вид → Настройка изображения...):</b> позволяет поворачивать снимок (с шагом 0,1° или на ±90°), отражать по горизонтали/вертикали и регулировать яркость, контрастность и насыщенность. При включении пункта <i>Вид → Применять индивидуальные настройки образцов</i> параметры сохраняются отдельно для каждого крыла.</li>"
                "<li>При наведении курсора на <b>неполный образец</b> в режиме авторасстановки программа временно переключается в ручной режим, позволяя докликать недостающие метки, а при выходе на пустое место снова возвращает авторасстановку (отключается в <i>Вид → Отключить переключение при выходе за пределы образца</i>).</li>"
                "<li><b>Выделение рамкой:</b> удерживайте <b>Shift + ЛКМ</b> и обведите группу меток; нажмите <b>Delete</b> или <b>ПКМ</b> для удаления выделенных меток, <b>Esc</b> — для снятия выделения.</li>"
                "<li><b>Боковая панель образцов:</b> клик по номеру образца центрирует его на экране. <b>Красная</b> подсветка номера означает неполный образец или выход индекса за допустимые границы, <b>янтарная</b> — низкую достоверность авторазметки.</li>"
                "</ul>",


                // 2. Масштаб и DPI
                "<h2>3. Масштаб, DPI и калибровка</h2>"
                "<h3>Масштабирование</h3>"
                "<ul>"
                "<li><b>Ctrl + Колесо мыши</b> — плавное приближение и отдаление относительно точки под курсором.</li>"
                "<li><b>Ctrl + + / Ctrl + −</b> — изменение масштаба на 25%.</li>"
                "<li><b>Ctrl + 0</b> — вписать изображение целиком в окно просмотра.</li>"
                "</ul>"
                "<h3>Разрешение сканера (DPI)</h3>"
                "<p>Значение DPI необходимо для перевода длины хоботка (<b>Dh</b>) из пикселей в миллиметры. "
                "Если в метаданных снимка отсутствует DPI, при выборе схемы с хоботком откроется окно выбора способа определения DPI:</p>"
                "<ol>"
                "<li><b>Калибровка по эталонному отрезку (рекомендуется):</b> поставьте 2 точки на делениях линейки или шкалы на снимке и введите реальную длину в миллиметрах (также доступно через <i>Инструменты → Определить DPI...</i>).</li>"
                "<li><b>Автоопределение шага сканера:</b> программа оценит масштаб по первому размеченному крылу (отрезок P1–P2) и подберёт ближайшее стандартное значение (300, 600, 1200, 2400, 4800 dpi).</li>"
                "<li><b>Оценка по среднему размеру крыла (~2.65 мм):</b> приблизительный расчёт по отрезку P1–P2.</li>"
                "</ol>",

                // 3. Эталоны пород и анализ
                "<h2>4. Эталоны пород и морфометрический анализ</h2>"
                "<h3>Вычисляемые показатели</h3>"
                "<ul>"
                "<li><b>Ci (Кубитальный индекс):</b> отношение отрезков жилок <code>P5–P6 / P6–P7</code>.</li>"
                "<li><b>DsA (Дискоидальное смещение, °):</b> угол отклонения точки <code>P8</code> относительно перпендикуляра к линии <code>P1–P2</code> через проекцию <code>P3</code>.</li>"
                "<li><b>Hi (Гантельный индекс):</b> отношение отрезков <code>P5–P7 / P3–P4</code> (для схем на 8 меток).</li>"
                "<li><b>Dh (Длина хоботка, мм):</b> длина осевой линии хоботка между точками <code>P9–P10</code> (с автоматическим учётом кривизны/изгиба хоботка по изображению) с переводом в миллиметры по DPI.</li>"
                "</ul>"
                "<h3>Вкладка «Результаты» (клавиша F5)</h3>"
                "<ul>"
                "<li><b>Левая таблица:</b> индивидуальные промеры каждого образца, среднее значение, СКО, коэффициент вариации (Cv) и 95% доверительный интервал. Двойной клик <b>ЛКМ</b> разворачивает таблицу на весь экран; клик <b>ПКМ</b> по номеру образца возвращает на главный холст и центрирует выбранное крыло.</li>"
                "<li><b>Правая таблица и шкала:</b> комплексная балльная оценка семьи по методике <b>А. Карташева</b>.</li>"
                "</ul>"
                "<h3>Таблица эталонов пород</h3>"
                "<p>Открывается через <i>Режим → Показать таблицу эталонов пород</i>. Клик <b>ПКМ</b> по ячейке с порядковым номером породы (или по ячейке <i>«Помесь»</i>) открывает меню для изменения цвета на графиках, добавления новых пород, редактирования диапазонов и сброса на заводские значения.</p>",

                // 4. Графики и диаграммы
                "<h2>5. Графики и диаграммы</h2>"
                "<p>На вкладке <b>«Графики»</b> отображаются гистограммы распределения по 40 биометрическим классам (Ф. Руттнера / В. Крубера), диаграммы породного состава и диаграммы рассеяния.</p>"
                "<h3>Панель управления графиками</h3>"
                "<ul>"
                "<li><b>Вид диаграммы:</b> переключение между объёмной круговой (кольцевой) и столбчатой диаграммами.</li>"
                "<li><b>Вид линий графика:</b> переключение вариационной кривой между монотонным кубическим сплайном (PCHIP) и ломаной линией.</li>"
                "<li><b>Показать распределение:</b> вывод диаграмм рассеяния в нижнюю панель вместо диаграмм состава (первый клик по кнопке вида диаграммы возвращает диаграммы обратно).</li>"
                "<li><b>Распределения с хоботками:</b> (для схем с хоботком) выводит сверху диаграммы рассеяния по признакам крыла, а снизу — по длине хоботка (<code>Ci/Dh</code>, <code>DsA/Dh</code>, <code>Hi/Dh</code>).</li>"
                "</ul>"
                "<h3>Интерактивные возможности</h3>"
                "<ul>"
                "<li><b>Двойной клик ЛКМ по гистограмме или диаграмме рассеяния:</b> разворачивает график на весь экран с эталонными зонами пород, 95% доверительным интервалом и слайдером охвата шкалы. Выход — двойной клик <b>ЛКМ</b> или клавиша <b>Esc</b>.</li>"
                "<li><b>Двойной клик ЛКМ по круговой диаграмме:</b> включает режим ручной настройки (колесо мыши — размер диаграммы, <b>Ctrl + колесо</b> — длина выносок, <b>Shift + колесо</b> — размер шрифта, <b>стрелки</b> — сдвиг). Повторный двойной клик сохраняет настройки.</li>"
                "</ul>",
                // 5. Горячие клавиши и управление мышью
                "<h2>6. Горячие клавиши и управление мышью</h2>"
                "<table border='1' cellspacing='0' cellpadding='6' width='100%'>"
                "<tr><th align='left'>Комбинация / действие</th><th align='left'>Назначение</th></tr>"
                "<tr><td><b>Ctrl + O</b></td><td>Открыть изображения или файлы разметки (.amp, .aek, .tps)</td></tr>"
                "<tr><td><b>Ctrl + S</b></td><td>Сохранить текущую разметку в файл .amp</td></tr>"
                "<tr><td><b>Ctrl + Shift + S</b></td><td>Сохранить разметку как новый файл .amp</td></tr>"
                "<tr><td><b>Ctrl + Z / Ctrl + Y</b></td><td>Отменить / повторить последнее действие с метками</td></tr>"
                "<tr><td><b>1</b></td><td>Режим ручной разметки</td></tr>"
                "<tr><td><b>2</b></td><td>Режим перемещения холста (рука)</td></tr>"
                "<tr><td><b>3</b></td><td>Режим авторасстановки по 2 опорным точкам (P1, P2)</td></tr>"
                "<tr><td><b>F5</b></td><td>Выполнить морфометрический анализ и открыть вкладку «Результаты»</td></tr>"
                "<tr><td><b>F1</b></td><td>Открыть окно справки</td></tr>"
                "<tr><td><b>ЛКМ по холсту</b></td><td>Поставить метку (в режиме разметки) или опорную точку P1 / P2</td></tr>"
                "<tr><td><b>ПКМ по метке</b></td><td>Удалить метку (или отменить первую опорную точку P1)</td></tr>"
                "<tr><td><b>Shift + ЛКМ</b></td><td>Выделить группу меток прямоугольной рамкой</td></tr>"
                "<tr><td><b>Delete</b></td><td>Удалить все выделенные рамкой метки</td></tr>"
                "<tr><td><b>Ctrl + Delete</b></td><td>Удалить все метки на открытом файле (с подтверждением)</td></tr>"
                "<tr><td><b>Esc</b></td><td>Снять выделение меток / вернуться в ручной режим / выйти из полноэкранного графика</td></tr>"
                "<tr><td><b>Ctrl + ЛКМ</b></td><td>Временное перемещение холста в любом режиме разметки</td></tr>"
                "<tr><td><b>Ctrl + Колесо мыши</b></td><td>Масштабирование изображения относительно курсора</td></tr>"
                "<tr><td><b>Ctrl + + / − / 0</b></td><td>Увеличить на 25% / уменьшить на 25% / вписать в окно</td></tr>"
                "<tr><td><b>← / →</b></td><td>Переключение между файлами / страницами в пакетном режиме</td></tr>"
                "<tr><td><b>↑ / ↓</b></td><td>Переключение между листами многостраничного файла в раздельном режиме</td></tr>"
                "</table>"
            };
            auto *suppressAutoFind = new bool(false);

            connect(tocList, &QListWidget::currentRowChanged, m_helpDialog, [browser, pagesHtml, searchEdit, suppressAutoFind](int row) {
                if (row < 0 || row >= pagesHtml.size()) return;
                browser->setHtml(pagesHtml[row]);
                browser->document()->setTextWidth(browser->viewport()->width());
                if (!(*suppressAutoFind) && !searchEdit->text().isEmpty()) {
                    browser->find(searchEdit->text());
                }
            });

            auto doSearch = [tocList, browser, pagesHtml, searchEdit, suppressAutoFind]() {
                const QString query = searchEdit->text().trimmed();
                if (query.isEmpty() || pagesHtml.isEmpty()) return;

                // 1. Ищем следующее вхождение в текущем открытом разделе
                if (browser->find(query)) {
                    return;
                }

                // 2. Если в текущем разделе больше нет совпадений — перебираем остальные разделы по кругу
                int totalPages = pagesHtml.size();
                int startRow = qMax(0, tocList->currentRow());
                for (int offset = 1; offset <= totalPages; ++offset) {
                    int targetRow = (startRow + offset) % totalPages;
                    QTextDocument probeDoc;
                    probeDoc.setHtml(pagesHtml[targetRow]);
                    if (!probeDoc.find(query).isNull()) {
                        if (targetRow != startRow) {
                            *suppressAutoFind = true;
                            tocList->setCurrentRow(targetRow);
                            *suppressAutoFind = false;
                        }
                        QTextCursor cursor = browser->textCursor();
                        cursor.movePosition(QTextCursor::Start);
                        browser->setTextCursor(cursor);
                        browser->find(query);
                        return;
                    }
                }
            };

            connect(findNextBtn, &QPushButton::clicked, m_helpDialog, doSearch);
            connect(searchEdit, &QLineEdit::returnPressed, m_helpDialog, doSearch);

            // Перехват нажатия Enter / Return в любом месте открытого окна справки
            class HelpEnterFilter : public QObject {
            public:
                std::function<void()> onEnter;
                explicit HelpEnterFilter(QObject *parent) : QObject(parent) {}
            protected:
                bool eventFilter(QObject *obj, QEvent *ev) override {
                    if (ev->type() == QEvent::KeyPress) {
                        auto *ke = static_cast<QKeyEvent *>(ev);
                        if (ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter) {
                            if (onEnter) onEnter();
                            return true;
                        }
                    }
                    return QObject::eventFilter(obj, ev);
                }
            };

            auto *enterFilter = new HelpEnterFilter(m_helpDialog);
            enterFilter->onEnter = doSearch;
            m_helpDialog->installEventFilter(enterFilter);
            searchEdit->installEventFilter(enterFilter);
            tocList->installEventFilter(enterFilter);
            browser->installEventFilter(enterFilter);

            auto *btnLay = new QHBoxLayout();
            btnLay->addStretch();
            auto *closeBtn = new QPushButton("Закрыть", m_helpDialog);
            closeBtn->setAutoDefault(false);
            closeBtn->setDefault(false);
            closeBtn->setMinimumWidth(115);
            closeBtn->setMinimumHeight(30);
            closeBtn->setCursor(Qt::PointingHandCursor);
            connect(closeBtn, &QPushButton::clicked, m_helpDialog, &QDialog::close);
            btnLay->addWidget(closeBtn);
            rootLay->addLayout(btnLay);

            tocList->setCurrentRow(0);
            searchEdit->setFocus();


            m_helpDialog->show();
            QTimer::singleShot(0, m_helpDialog, [browser]() {
                if (browser && browser->viewport()) {
                    browser->document()->setTextWidth(browser->viewport()->width());
                }
            });
        }
        bool MainWindow::confirmSaveIfDirty()
        {
            if (!m_currentFileDirty) return true;

            bool hasWork = (!m_markers.isEmpty() || !m_samples.isEmpty())
                    || (m_batchMode == BatchMode::Merge && !m_mergedPages.isEmpty())
                    || (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty());
            if (!hasWork) {
                setFileDirty(false);
                return true;
            }

            QString docName;
            if (m_batchMode == BatchMode::Merge) {
                docName = m_currentAmpPath.isEmpty()
                        ? "склеенного файла"
                        : QString("«%1»").arg(QFileInfo(m_currentAmpPath).fileName());
            } else if (!m_currentOpenedFilePath.isEmpty()) {
                docName = QString("«%1»").arg(QFileInfo(m_currentOpenedFilePath).fileName());
            } else if (!m_currentImagePath.isEmpty()) {
                docName = QString("«%1»").arg(QFileInfo(m_currentImagePath).fileName());
            } else {
                docName = "текущего файла";
            }

            auto ans = QMessageBox::question(
                this,
                "Сохранение изменений",
                QString("Файл %1 был изменен. Сохранить изменения?").arg(docName),
                QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
                QMessageBox::Yes
            );

            if (ans == QMessageBox::Cancel) {
                return false;
            }
            if (ans == QMessageBox::Yes) {
                saveFile();
                if (m_currentFileDirty) {
                    return false; // Пользователь отменил диалог «Сохранить как...»
                }
            } else {
                setFileDirty(false);
            }
            return true;
        }
        QPolygonF MainWindow::predictWingZonePolygon(int sampleIdx,
                                                    double padLeft, double padRight,
                                                    double padTop, double padBottom) const
        {
            if (sampleIdx < 0 || sampleIdx >= m_samples.size()) return QPolygonF();
            const SampleGroup &grp = m_samples[sampleIdx];
            int wingReq = expectedWingCount();

            static const double uAll[8] = { 0.0000, 1.0000, 0.4155, 0.3400, 0.4165, 0.5615, 0.6475, 0.4850 };
            static const double vAll[8] = { 0.0000, 0.0000, 0.0725, 0.0850, 0.2585, 0.3285, 0.3125, 0.5450 };

            auto refUV = [&](int slotIdx) -> QPointF {
                if (wingReq == 3) {
                    int map3[3] = { 4, 5, 6 };
                    return QPointF(uAll[map3[slotIdx]], vAll[map3[slotIdx]]);
                } else if (wingReq == 7) {
                    int map7[7] = { 0, 1, 2, 4, 5, 6, 7 };
                    return QPointF(uAll[map7[slotIdx]], vAll[map7[slotIdx]]);
                }
                return QPointF(uAll[slotIdx], vAll[slotIdx]);
            };

            QVector<QPointF> knownScene;
            QVector<QPointF> knownRef;
            for (int i = 0; i < grp.wingMarkers.size(); ++i) {
                if (grp.wingMarkers[i]) {
                    knownScene.append(grp.wingMarkers[i]->pos());
                    knownRef.append(refUV(i));
                }
            }

            if (knownScene.size() < 2) return QPolygonF();

            int bestA = 0, bestB = 1;
            double maxRefDist = -1.0;
            for (int a = 0; a < knownRef.size(); ++a) {
                for (int b = a + 1; b < knownRef.size(); ++b) {
                    double d = std::hypot(knownRef[b].x() - knownRef[a].x(), knownRef[b].y() - knownRef[a].y());
                    if (d > maxRefDist) {
                        maxRefDist = d;
                        bestA = a;
                        bestB = b;
                    }
                }
            }
            if (maxRefDist <= 1e-6) return QPolygonF();

            QPointF dRef = knownRef[bestB] - knownRef[bestA];
            QPointF dScn = knownScene[bestB] - knownScene[bestA];
            double scale = std::hypot(dScn.x(), dScn.y()) / maxRefDist;
            double rot = std::atan2(dScn.y(), dScn.x()) - std::atan2(dRef.y(), dRef.x());
            double cosR = std::cos(rot);
            double sinR = std::sin(rot);

            auto mapRefToScene = [&](double u, double v) -> QPointF {
                QPointF rel = (QPointF(u, v) - knownRef[bestA]) * scale;
                return knownScene[bestA] + QPointF(rel.x() * cosR - rel.y() * sinR,
                                                   rel.x() * sinR + rel.y() * cosR);
            };

            double uMin = (wingReq == 3) ? 0.34 : 0.00;
            double uMax = (wingReq == 3) ? 0.72 : 1.00;
            double vMin = (wingReq == 3) ? 0.20 : 0.00;
            double vMax = (wingReq == 3) ? 0.40 : 0.56;

            QPolygonF poly;
            poly << mapRefToScene(uMin - padLeft,  vMin - padTop)
                 << mapRefToScene(uMax + padRight, vMin - padTop)
                 << mapRefToScene(uMax + padRight, vMax + padBottom)
                 << mapRefToScene(uMin - padLeft,  vMax + padBottom);
            return poly;
        }

        bool MainWindow::isPointForbiddenOutsideMarkerZone(const QPointF &scenePos) const
        {
            if (m_cachedGrayImage.isNull()) return false;

            int imgW = m_cachedGrayImage.width();
            int imgH = m_cachedGrayImage.height();
            QPointF imgPos = mapSceneToImage(scenePos);
            int cx = qRound(imgPos.x());
            int cy = qRound(imgPos.y());
            if (cx < 0 || cx >= imgW || cy < 0 || cy >= imgH) return true;


            int wingReq = expectedWingCount();
            bool hasProb = currentSchemeHasProboscis();

            // 0. Если курсор находится внутри рабочей зоны меток любого неполного образца —
            //    всегда разрешаем установку и держим пользовательский прицел (даже над светлой ячейкой мембраны между жилками)
            for (int s = 0; s < m_samples.size(); ++s) {
                const SampleGroup &grp = m_samples[s];
                int activeW = grp.activeWingCount();

                if (activeW >= 2 && activeW < wingReq) {
                    QPolygonF allowedMarkersPoly = predictWingZonePolygon(s, 0.16, 0.16, 0.16, 0.16);
                    if (!allowedMarkersPoly.isEmpty() && allowedMarkersPoly.containsPoint(scenePos, Qt::OddEvenFill)) {
                        return false;
                    }
                } else if (activeW == 1) {
                    for (MarkerItem *m : grp.wingMarkers) {
                        if (m && std::hypot(scenePos.x() - m->pos().x(), scenePos.y() - m->pos().y()) <= 140.0) {
                            return false;
                        }
                    }
                }

                if (hasProb && grp.activeProbCount() == 1 && !grp.probContour.isEmpty()) {
                    if (grp.probContour.containsPoint(scenePos, Qt::OddEvenFill)) {
                        return false;
                    }
                }
            }

            // 1. Проверяем, находится ли курсор на крупном объекте (крыле/хоботке) или на пустом фоне с пылинками.

            //    Считаем долю пикселей в окне 13x13 px, заметно более тёмных, чем фон листа, и среднюю яркость окна 9x9 px.
            const double bgContrastThreshold = 26.0;
            int darkPixelsCount = 0;
            int totalAreaCount = 0;
            int sumInnerGray = 0;
            int innerCount = 0;

            for (int dy = -6; dy <= 6; ++dy) {
                int y = cy + dy;
                if (y < 0 || y >= imgH) continue;
                const uchar *line = m_cachedGrayImage.constScanLine(y);
                for (int dx = -6; dx <= 6; ++dx) {
                    int x = cx + dx;
                    if (x < 0 || x >= imgW) continue;
                    int g = line[x];
                    totalAreaCount++;
                    if ((m_sheetBgGray - g) >= bgContrastThreshold) {
                        darkPixelsCount++;
                    }
                    if (qAbs(dx) <= 4 && qAbs(dy) <= 4) {
                        sumInnerGray += g;
                        innerCount++;
                    }
                }
            }

            double darkCoverage = (totalAreaCount > 0) ? (static_cast<double>(darkPixelsCount) / totalAreaCount) : 0.0;
            double avgInnerGray = (innerCount > 0) ? (static_cast<double>(sumInnerGray) / innerCount) : 255.0;

            // Объектом (крылом или хоботком) считаем только область, где >= 32% окна занимают пиксели объекта
            // (мелкие пылинки и точечный шум фона дают < 15–20% и отсеиваются)
            bool onObject = (darkCoverage >= 0.32) || ((m_sheetBgGray - avgInnerGray) >= (bgContrastThreshold * 0.85));

            if (!onObject) {
                return true;
            }

            // 2. Если курсор находится на крыле, проверяем неполные образцы с >= 2 поставленными точками:
            //    на таком крыле разрешено ставить метки только внутри зоны расположения меток этого крыла.


            auto isPixelOnWing = [&](const QPointF &pt) -> bool {
                QPointF ipt = mapSceneToImage(pt);
                int px = qRound(ipt.x());
                int py = qRound(ipt.y());

                if (px < 0 || px >= imgW || py < 0 || py >= imgH) return false;
                int darkCnt = 0;
                int totCnt = 0;
                for (int dy = -4; dy <= 4; ++dy) {
                    int y = py + dy;
                    if (y < 0 || y >= imgH) continue;
                    const uchar *line = m_cachedGrayImage.constScanLine(y);
                    for (int dx = -4; dx <= 4; ++dx) {
                        int x = px + dx;
                        if (x >= 0 && x < imgW) {
                            totCnt++;
                            if ((m_sheetBgGray - line[x]) >= bgContrastThreshold) {
                                darkCnt++;
                            }
                        }
                    }
                }
                return (totCnt > 0) && (static_cast<double>(darkCnt) / totCnt >= 0.30);
            };


            for (int s = 0; s < m_samples.size(); ++s) {
                const SampleGroup &grp = m_samples[s];
                int activeW = grp.activeWingCount();

                if (activeW >= 2 && activeW < wingReq) {
                    // Зона расположения меток этого крыла
                    QPolygonF allowedMarkersPoly = predictWingZonePolygon(s, 0.16, 0.16, 0.16, 0.16);
                    // Максимальный анатомический контур самого крыла (включая вершину и заднюю лопасть)
                    QPolygonF maxWingEnvelope = predictWingZonePolygon(s, 0.45, 0.85, 0.30, 0.85);

                    if (allowedMarkersPoly.isEmpty() || maxWingEnvelope.isEmpty()) continue;

                    // Если курсор внутри зоны расположения меток — разрешаем ставить метку
                    if (allowedMarkersPoly.containsPoint(scenePos, Qt::OddEvenFill)) {
                        return false;
                    }

                    // Если курсор в пределах габаритов этого крыла — проверяем, не перешли ли мы
                    // через полосу пустого фона на соседнее крыло
                    if (maxWingEnvelope.containsPoint(scenePos, Qt::OddEvenFill)) {
                        // Находим ближайшую уже поставленную точку этого крыла и проверяем непрерывность пластинки крыла до курсора
                        QPointF nearestPt;
                        double minD = 1e18;
                        for (MarkerItem *m : grp.wingMarkers) {
                            if (!m) continue;
                            double d = std::hypot(scenePos.x() - m->pos().x(), scenePos.y() - m->pos().y());
                            if (d < minD) {
                                minD = d;
                                nearestPt = m->pos();
                            }
                        }

                        QPointF ray = scenePos - nearestPt;
                        double rayLen = std::hypot(ray.x(), ray.y());
                        int steps = qMax(4, qRound(rayLen / 5.0));
                        int bgGapStreak = 0;
                        bool crossedEmptyBg = false;

                        for (int st = 1; st <= steps; ++st) {
                            QPointF probe = nearestPt + ray * (static_cast<double>(st) / steps);
                            if (!isPixelOnWing(probe)) {
                                bgGapStreak++;
                                if (bgGapStreak >= 2) {
                                    crossedEmptyBg = true;
                                    break;
                                }
                            } else {
                                bgGapStreak = 0;
                            }
                        }

                        // Если разрыва пустым фоном не было — мы всё ещё на этом крыле, но вне зоны меток -> ЗАПРЕТ!
                        if (!crossedEmptyBg) {
                            return true;
                        }
                    }
                }

                // Если крыло полностью размечено, запрещаем ставить метки хоботка поверх самого крыла
                if (hasProb && activeW == wingReq && grp.activeProbCount() < 2) {
                    if (!grp.wingContour.isEmpty() && grp.wingContour.containsPoint(scenePos, Qt::OddEvenFill)) {
                        return true;
                    }
                }
            }

            return false;
        }
        QCursor MainWindow::buildZoneTargetCursor(bool inverted) const
        {
            const int size = 35;
            const double c = (size - 1) * 0.5; // Точный центр (17.0, 17.0)
            const double ringR = 5.0;          // Радиус пустой центральной окружности
            const double tipDist = ringR + 2.0;// Остриё стрелки в 2 px от края окружности
            const double outerDist = 15.5;     // Внешний край хвостовика стрелки
            const double barbLen = 4.5;        // Длина усиков наконечника стрелки
            const double barbSpread = 2.6;     // Ширина усиков наконечника стрелки

            QPixmap pm(size, size);
            pm.fill(Qt::transparent);

            QPainter p(&pm);
            p.setRenderHint(QPainter::Antialiasing, true);

            QColor mainCol    = inverted ? QColor("#FFFFFF") : QColor("#111827");
            QColor outlineCol = inverted ? QColor(15, 23, 42, 220) : QColor(255, 255, 255, 230);

            auto drawCrossArrows = [&](const QColor &col, double penW) {
                QPen pen(col, penW, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
                p.setPen(pen);
                p.setBrush(Qt::NoBrush);

                // Центральная пустая окружность (без точки в центре)
                p.drawEllipse(QPointF(c, c), ringR, ringR);

                // 4 стрелки остриём к центральной окружности:
                // 1. Верхняя (остриё вниз к центру)
                p.drawLine(QPointF(c, c - outerDist), QPointF(c, c - tipDist));
                p.drawLine(QPointF(c - barbSpread, c - tipDist - barbLen), QPointF(c, c - tipDist));
                p.drawLine(QPointF(c + barbSpread, c - tipDist - barbLen), QPointF(c, c - tipDist));

                // 2. Нижняя (остриё вверх к центру)
                p.drawLine(QPointF(c, c + outerDist), QPointF(c, c + tipDist));
                p.drawLine(QPointF(c - barbSpread, c + tipDist + barbLen), QPointF(c, c + tipDist));
                p.drawLine(QPointF(c + barbSpread, c + tipDist + barbLen), QPointF(c, c + tipDist));

                // 3. Левая (остриё вправо к центру)
                p.drawLine(QPointF(c - outerDist, c), QPointF(c - tipDist, c));
                p.drawLine(QPointF(c - tipDist - barbLen, c - barbSpread), QPointF(c - tipDist, c));
                p.drawLine(QPointF(c - tipDist - barbLen, c + barbSpread), QPointF(c - tipDist, c));

                // 4. Правая (остриё влево к центру)
                p.drawLine(QPointF(c + outerDist, c), QPointF(c + tipDist, c));
                p.drawLine(QPointF(c + tipDist + barbLen, c - barbSpread), QPointF(c + tipDist, c));
                p.drawLine(QPointF(c + tipDist + barbLen, c + barbSpread), QPointF(c + tipDist, c));
            };

            // Слой 1: контрастная подложка для читаемости на любом фоне
            drawCrossArrows(outlineCol, 2.8);
            // Слой 2: чёткий основной контур прицела
            drawCrossArrows(mainCol, 1.3);

            return QCursor(pm, qRound(c), qRound(c));
        }
        bool MainWindow::isPointNearMissingLandmark(const QPointF &scenePos) const
        {
            if (!m_highlightMarkerZone) return false;
            if (m_workMode != WorkMode::Mark) return false;
            if (!m_pixmapItem) return false;

            int wingReq = expectedWingCount();
            if (wingReq < 7) return false;

            // Узкий радиус прицеливания (~7 экранных пикселей, срабатывает прямо над узлом)
            double hitRadius = (m_scale > 0.05) ? (7.0 / m_scale) : 7.0;
            hitRadius = qBound(4.0, hitRadius, 12.0);

            bool hasProb = currentSchemeHasProboscis();

            for (int s = 0; s < m_samples.size(); ++s) {


                const SampleGroup &grp = m_samples[s];
                int activeW = grp.activeWingCount();
                if (activeW >= 2 && activeW < wingReq && grp.predictedWingPts.size() == wingReq) {
                    for (int i = 0; i < wingReq; ++i) {
                        if (!grp.wingMarkers[i]) {
                            const QPointF &targetPt = grp.predictedWingPts[i];
                            if (std::hypot(scenePos.x() - targetPt.x(), scenePos.y() - targetPt.y()) <= hitRadius) {
                                return true;
                            }
                        }
                    }
                }

                if (hasProb && grp.activeProbCount() < 2 && grp.predictedProbPts.size() == 2) {
                    for (int j = 0; j < 2; ++j) {
                        bool slotEmpty = (j >= grp.probMarkers.size() || !grp.probMarkers[j]);
                        if (slotEmpty) {
                            const QPointF &targetProbPt = grp.predictedProbPts[j];
                            if (std::hypot(scenePos.x() - targetProbPt.x(), scenePos.y() - targetProbPt.y()) <= hitRadius) {
                                return true;
                            }
                        }
                    }
                }




            }

            return false;
        }
        void MainWindow::computePendingPredictions()
        {
            if (!m_highlightMarkerZone || !m_pixmapItem) return;

            int wingPts = expectedWingCount();
            if (wingPts < 7) return;
            bool hasProb = currentSchemeHasProboscis();

            bool updatedAny = false;
            for (SampleGroup &grp : m_samples) {
                if (grp.predictionTried) continue;
                bool hasP1P2 = (grp.wingMarkers.size() >= 2 && grp.wingMarkers[0] && grp.wingMarkers[1]);
                if (!hasP1P2) continue;

                int aliveW = grp.activeWingCount();
                bool needWing = (aliveW < wingPts);
                bool needProb = (hasProb && grp.activeProbCount() < 2);
                if (!needWing && !needProb) continue;

                grp.predictionTried = true;
                updatedAny = true;

                if (needWing) {
                    QVector<QPointF> all8 = predictWingFromTwoAnchors(grp.wingMarkers[0]->pos(), grp.wingMarkers[1]->pos());
                    if (all8.size() == 8) {
                        if (wingPts == 7) {
                            grp.predictedWingPts = { all8[0], all8[1], all8[2], all8[4], all8[5], all8[6], all8[7] };
                        } else {
                            grp.predictedWingPts = all8;
                        }
                    }
                }
                if (needProb) {
                    QVector<QPointF> all8 = grp.predictedWingPts;
                    if (all8.size() < 8) {
                        all8 = predictWingFromTwoAnchors(grp.wingMarkers[0]->pos(), grp.wingMarkers[1]->pos());
                    }
                    QPointF probStart, probEnd;
                    int probPx = 0;
                    if (all8.size() == 8 && detectSingleProboscisForWing(all8, probStart, probEnd, probPx)) {
                        grp.predictedProbPts = { probStart, probEnd };
                    }
                }


            }

            if (updatedAny && m_view && m_view->viewport()) {
                QPoint vpPos = m_view->viewport()->mapFromGlobal(QCursor::pos());
                if (m_view->viewport()->rect().contains(vpPos)) {
                    updateHoverContext(m_view->mapToScene(vpPos));
                }
            }
        }


        // ============================================================================
        // МОДУЛЬ НАСТРОЙКИ ИЗОБРАЖЕНИЯ И ИНДИВИДУАЛЬНЫХ НАСТРОЕК ОБРАЗЦОВ
        // ============================================================================

        QTransform MainWindow::buildImageAdjustTransform() const
        {
            if (!m_pixmapItem || m_originalImage.isNull()) return QTransform();
            double cx = m_originalImage.width() * 0.5;
            double cy = m_originalImage.height() * 0.5;

            QTransform t;
            t.translate(cx, cy);
            if (qAbs(m_currentImgAdj.angleDeg) > 1e-4) {
                t.rotate(m_currentImgAdj.angleDeg);
            }
            t.scale(m_currentImgAdj.flipH ? -1.0 : 1.0,
                    m_currentImgAdj.flipV ? -1.0 : 1.0);
            t.translate(-cx, -cy);
            return t;
        }

        QPointF MainWindow::mapSceneToImage(const QPointF &scenePos) const
        {
            if (m_currentImgAdj.isDefault()) return scenePos;
            bool inv = false;
            QTransform invT = buildImageAdjustTransform().inverted(&inv);
            return inv ? invT.map(scenePos) : scenePos;
        }

        QPointF MainWindow::mapImageToScene(const QPointF &imgPos) const
        {
            if (m_currentImgAdj.isDefault()) return imgPos;
            return buildImageAdjustTransform().map(imgPos);
        }

        void MainWindow::resetImageAdjustments(bool resetSceneTransform)
        {
            m_currentImgAdj = SampleImageAdjustments();
            m_lastRenderedColorAdj = SampleImageAdjustments();
            m_previewSmallImage = QImage();
            m_activeSampleForImgAdj = -1;


            if (resetSceneTransform && m_pixmapItem && !m_originalImage.isNull()) {
                m_pixmapItem->setScale(1.0);
                m_pixmapItem->setTransform(QTransform());
                m_pixmapItem->setPixmap(QPixmap::fromImage(m_originalImage));

                m_cachedGrayImage = m_originalImage.convertToFormat(QImage::Format_Grayscale8);
                m_scene->setSceneRect(m_pixmapItem->boundingRect());
            }
            syncImageAdjustDialogControls();
        }

        void MainWindow::applyImageAdjustments(const SampleImageAdjustments &adj, bool recordToActiveSample)
        {
            if (!m_pixmapItem || m_originalImage.isNull()) return;

            SampleImageAdjustments prevAdj = m_currentImgAdj;
            m_currentImgAdj = adj;
            m_currentImgAdj.hasCustom = !m_currentImgAdj.isDefault();

            // 1. Матрица предыдущей трансформации
            bool invPrev = false;
            QTransform oldT;
            {
                double cx = m_originalImage.width() * 0.5;
                double cy = m_originalImage.height() * 0.5;
                oldT.translate(cx, cy);
                if (qAbs(prevAdj.angleDeg) > 1e-4) oldT.rotate(prevAdj.angleDeg);
                oldT.scale(prevAdj.flipH ? -1.0 : 1.0, prevAdj.flipV ? -1.0 : 1.0);
                oldT.translate(-cx, -cy);
            }
            QTransform toBase = oldT.inverted(&invPrev);
            QTransform newT = buildImageAdjustTransform();

            // Определяем опорную точку удержания кадра (точка P6 активного образца или центр текущего вида)
            int focusSampleIdx = m_activeSampleForImgAdj;
            if (focusSampleIdx < 0 || focusSampleIdx >= m_samples.size()) {
                focusSampleIdx = m_samples.isEmpty() ? -1 : (m_samples.size() - 1);
            }

            QPointF oldPivotScene;
            bool hasPivot = false;
            if (focusSampleIdx >= 0 && focusSampleIdx < m_samples.size()) {
                const SampleGroup &grp = m_samples[focusSampleIdx];
                int p6Slot = (grp.wingMarkers.size() == 3) ? 1
                           : (grp.wingMarkers.size() == 7) ? 4 : 5;
                if (p6Slot < grp.wingMarkers.size() && grp.wingMarkers[p6Slot]) {
                    oldPivotScene = grp.wingMarkers[p6Slot]->pos();
                    hasPivot = true;
                } else {
                    for (MarkerItem *m : grp.wingMarkers) {
                        if (m) { oldPivotScene = m->pos(); hasPivot = true; break; }
                    }
                }
            }
            if (!hasPivot && m_view && m_view->viewport()) {
                oldPivotScene = m_view->mapToScene(m_view->viewport()->rect().center());
                hasPivot = true;
            }

            // Запоминаем экранную позицию опорной точки P6 до поворота, чтобы при вращении она оставалась на том же месте экрана
            QPointF pivotScreenPos = (hasPivot && m_view) ? m_view->mapFromScene(oldPivotScene) : QPointF();
            QPointF basePivotImg = (hasPivot && invPrev) ? toBase.map(oldPivotScene) : oldPivotScene;

            if (invPrev) {
                for (MarkerItem *m : m_markers) {
                    if (m) {
                        QPointF basePt = toBase.map(m->pos());
                        m->setPos(newT.map(basePt));
                    }
                }
                if (m_hasFirstAnchor && m_anchorPreviewItem) {
                    m_anchorPreviewItem->setPos(newT.map(toBase.map(m_anchorPreviewItem->pos())));
                    m_firstAnchorPos = m_anchorPreviewItem->pos();
                }
            }

            // 2. Применяем геометрическую трансформацию к картинке на сцене (мгновенно)
            m_pixmapItem->setTransform(newT);
            QRectF transformedRect = newT.mapRect(QRectF(0, 0, m_originalImage.width(), m_originalImage.height()));
            m_scene->setSceneRect(transformedRect);

            // 3. Удерживаем точку P6 на прежнем месте экрана при повороте/отражении
            if (hasPivot && invPrev && m_view && m_view->viewport()) {
                QPointF newPivotScene = newT.map(basePivotImg);
                if (m_fitToWindow) {
                    resetZoom();
                } else {
                    m_fitToWindow = false;
                    // Вычисляем сдвиг скроллбаров так, чтобы точка P6 осталась ровно в pivotScreenPos
                    QPointF curNewPivotScreen = m_view->mapFromScene(newPivotScene);
                    QPointF deltaScreen = curNewPivotScreen - pivotScreenPos;
                    m_view->horizontalScrollBar()->setValue(m_view->horizontalScrollBar()->value() + qRound(deltaScreen.x()));
                    m_view->verticalScrollBar()->setValue(m_view->verticalScrollBar()->value() + qRound(deltaScreen.y()));
                }
            }
            // 4. Применяем цветокоррекцию ТОЛЬКО если изменились яркость, контраст или насыщенность
            //    (при вращении/отражении QPixmap не трогаем — поворот работает аппаратно за 0 мс!)
            bool colorChanged = (m_currentImgAdj.brightness != m_lastRenderedColorAdj.brightness ||
                                 m_currentImgAdj.contrast   != m_lastRenderedColorAdj.contrast ||
                                 m_currentImgAdj.saturation != m_lastRenderedColorAdj.saturation);

            if (colorChanged || (!m_isDraggingImgAdjSlider && m_pixmapItem->pixmap().width() != m_originalImage.width())) {
                if (m_currentImgAdj.brightness == 0 && m_currentImgAdj.contrast == 0 && m_currentImgAdj.saturation == 0) {
                    m_pixmapItem->setScale(1.0);
                    m_pixmapItem->setPixmap(QPixmap::fromImage(m_originalImage));
                    if (!m_isDraggingImgAdjSlider) {
                        m_cachedGrayImage = m_originalImage.convertToFormat(QImage::Format_Grayscale8);
                    }
                } else {
                    // Во время перетаскивания ползунка используем уменьшенное в 2 раза превью (в 4 раза меньше пикселей — 0 задержек!)
                    bool useFastPreview = m_isDraggingImgAdjSlider && (m_originalImage.width() > 1200 || m_originalImage.height() > 1200);
                    if (useFastPreview && m_previewSmallImage.isNull()) {
                        m_previewSmallImage = m_originalImage.scaled(
                            m_originalImage.width() / 2,
                            m_originalImage.height() / 2,
                            Qt::IgnoreAspectRatio,
                            Qt::FastTransformation
                        ).convertToFormat(QImage::Format_RGB32);
                    }

                    QImage dst = useFastPreview
                            ? m_previewSmallImage.copy()
                            : m_originalImage.convertToFormat(QImage::Format_RGB32);
                    int w = dst.width();
                    int h = dst.height();


                    uchar lut[256];
                    double brightShift = m_currentImgAdj.brightness * 2.55;
                    double cVal = m_currentImgAdj.contrast * 2.55;
                    double factor = (259.0 * (cVal + 255.0)) / (255.0 * (259.0 - cVal));
                    for (int i = 0; i < 256; ++i) {
                        double v = factor * (i - 128.0) + 128.0 + brightShift;
                        lut[i] = static_cast<uchar>(qBound(0, qRound(v), 255));
                    }

                    bool changeSat = (m_currentImgAdj.saturation != 0);
                    int satFix = qRound((1.0 + m_currentImgAdj.saturation / 100.0) * 256.0);

                    if (!changeSat) {
                        // Быстрый проход только по таблице LUT (без вычисления насыщенности)
                        for (int y = 0; y < h; ++y) {
                            QRgb *line = reinterpret_cast<QRgb *>(dst.scanLine(y));
                            for (int x = 0; x < w; ++x) {
                                QRgb px = line[x];
                                line[x] = qRgb(lut[qRed(px)], lut[qGreen(px)], lut[qBlue(px)]);
                            }
                        }
                    } else {
                        // Целочисленный расчёт насыщенности (в 4 раза быстрее double + qRound)
                        for (int y = 0; y < h; ++y) {
                            QRgb *line = reinterpret_cast<QRgb *>(dst.scanLine(y));
                            for (int x = 0; x < w; ++x) {
                                QRgb px = line[x];
                                int r = lut[qRed(px)];
                                int g = lut[qGreen(px)];
                                int b = lut[qBlue(px)];
                                int lum = (77 * r + 150 * g + 29 * b) >> 8;
                                r = qBound(0, lum + (((r - lum) * satFix) >> 8), 255);
                                g = qBound(0, lum + (((g - lum) * satFix) >> 8), 255);
                                b = qBound(0, lum + (((b - lum) * satFix) >> 8), 255);
                                line[x] = qRgb(r, g, b);
                            }
                        }
                    }

                    m_pixmapItem->setScale(useFastPreview ? 2.0 : 1.0);
                    m_pixmapItem->setPixmap(QPixmap::fromImage(dst));
                    // Тяжёлую конвертацию в Grayscale8 откладываем до отпускания ползунка
                    if (!m_isDraggingImgAdjSlider) {
                        m_cachedGrayImage = dst.convertToFormat(QImage::Format_Grayscale8);
                    }
                }
                m_lastRenderedColorAdj = m_currentImgAdj;
            }




            // 5. Записываем настройки в активный образец, если включён режим индивидуальных настроек
            if (recordToActiveSample && m_useSampleImageAdjAct && m_useSampleImageAdjAct->isChecked()) {
                int targetIdx = m_activeSampleForImgAdj;
                if (targetIdx < 0 || targetIdx >= m_samples.size()) {
                    targetIdx = m_samples.isEmpty() ? -1 : (m_samples.size() - 1);
                }
                if (targetIdx >= 0 && targetIdx < m_samples.size()) {
                    m_samples[targetIdx].imgAdj = m_currentImgAdj;
                    m_samples[targetIdx].imgAdj.hasCustom = !m_currentImgAdj.isDefault();
                    setFileDirty(true);
                }
            }

            for (SampleGroup &g : m_samples) {
                g.predictedWingPts.clear();
                g.predictedProbPts.clear();
                g.predictionTried = false;
            }
            updateSampleBadges();
            syncImageAdjustDialogControls();
        }

        void MainWindow::onSampleSelectedForImageAdj(int localSampleIdx)
        {
            if (localSampleIdx < 0 || localSampleIdx >= m_samples.size()) return;
            m_activeSampleForImgAdj = localSampleIdx;

            if (!m_useSampleImageAdjAct || !m_useSampleImageAdjAct->isChecked()) return;

            const SampleImageAdjustments &targetAdj = m_samples[localSampleIdx].imgAdj;
            if (!(targetAdj == m_currentImgAdj)) {
                applyImageAdjustments(targetAdj, false);
            }
        }

        void MainWindow::syncImageAdjustDialogControls()
        {
            if (!m_imageAdjustDialog || m_updatingImgAdjUi) return;
            m_updatingImgAdjUi = true;

            if (auto *angleSpin = m_imageAdjustDialog->findChild<QDoubleSpinBox *>("adjAngleSpin")) {
                angleSpin->setValue(m_currentImgAdj.angleDeg);
            }
            if (auto *angleSlider = m_imageAdjustDialog->findChild<QSlider *>("adjAngleSlider")) {
                angleSlider->setValue(qRound(m_currentImgAdj.angleDeg * 10.0));
            }
            if (auto *flipHBtn = m_imageAdjustDialog->findChild<QPushButton *>("adjFlipHBtn")) {
                flipHBtn->setChecked(m_currentImgAdj.flipH);
            }
            if (auto *flipVBtn = m_imageAdjustDialog->findChild<QPushButton *>("adjFlipVBtn")) {
                flipVBtn->setChecked(m_currentImgAdj.flipV);
            }
            if (auto *brSlider = m_imageAdjustDialog->findChild<QSlider *>("adjBrightSlider")) {
                brSlider->setValue(m_currentImgAdj.brightness);
            }
            if (auto *brVal = m_imageAdjustDialog->findChild<QLabel *>("adjBrightVal")) {
                brVal->setText(QString::number(m_currentImgAdj.brightness));
            }
            if (auto *ctSlider = m_imageAdjustDialog->findChild<QSlider *>("adjContrastSlider")) {
                ctSlider->setValue(m_currentImgAdj.contrast);
            }
            if (auto *ctVal = m_imageAdjustDialog->findChild<QLabel *>("adjContrastVal")) {
                ctVal->setText(QString::number(m_currentImgAdj.contrast));
            }
            if (auto *satSlider = m_imageAdjustDialog->findChild<QSlider *>("adjSatSlider")) {
                satSlider->setValue(m_currentImgAdj.saturation);
            }
            if (auto *satVal = m_imageAdjustDialog->findChild<QLabel *>("adjSatVal")) {
                satVal->setText(QString::number(m_currentImgAdj.saturation));
            }

            m_updatingImgAdjUi = false;
        }

        void MainWindow::openImageAdjustDialog()
        {
            if (!m_pixmapItem || m_originalImage.isNull()) return;

            if (m_imageAdjustDialog) {
                syncImageAdjustDialogControls();
                m_imageAdjustDialog->show();
                m_imageAdjustDialog->raise();
                m_imageAdjustDialog->activateWindow();
                return;
            }

            m_imageAdjustDialog = new QDialog(this);
            m_imageAdjustDialog->setWindowTitle("Настройка изображения");
            m_imageAdjustDialog->setMinimumWidth(420);

            auto *root = new QVBoxLayout(m_imageAdjustDialog);
            root->setSpacing(10);
            root->setContentsMargins(12, 12, 12, 12);

            // 1. Геометрия: повороты и отражения
            auto *geomGroup = new QGroupBox("Поворот и отражение", m_imageAdjustDialog);
            auto *geomLay = new QVBoxLayout(geomGroup);

            auto *btnRow = new QHBoxLayout();
            auto *rotLeft90Btn  = new QPushButton("↺ −90°", geomGroup);
            auto *rotRight90Btn = new QPushButton("↻ +90°", geomGroup);
            auto *flipHBtn      = new QPushButton("⇄ Отразить по гориз.", geomGroup);
            auto *flipVBtn      = new QPushButton("⇅ Отразить по верт.", geomGroup);
            flipHBtn->setObjectName("adjFlipHBtn");
            flipVBtn->setObjectName("adjFlipVBtn");
            flipHBtn->setCheckable(true);
            flipVBtn->setCheckable(true);
            btnRow->addWidget(rotLeft90Btn);
            btnRow->addWidget(rotRight90Btn);
            btnRow->addWidget(flipHBtn);
            btnRow->addWidget(flipVBtn);
            geomLay->addLayout(btnRow);

            auto *angleRow = new QHBoxLayout();
            auto *angleSlider = new QSlider(Qt::Horizontal, geomGroup);
            angleSlider->setObjectName("adjAngleSlider");
            angleSlider->setRange(-1800, 1800); // шаг 0.1°
            auto *angleSpin = new QDoubleSpinBox(geomGroup);
            angleSpin->setObjectName("adjAngleSpin");
            angleSpin->setRange(-180.0, 180.0);
            angleSpin->setSingleStep(0.5);
            angleSpin->setDecimals(1);
            angleSpin->setSuffix("°");
            angleSpin->setFixedWidth(82);
            angleRow->addWidget(new QLabel("Угол:", geomGroup));
            angleRow->addWidget(angleSlider, 1);
            angleRow->addWidget(angleSpin);
            geomLay->addLayout(angleRow);
            root->addWidget(geomGroup);
            // 2. Цвет и яркость
            auto *colorGroup = new QGroupBox("Яркость, контрастность, насыщенность", m_imageAdjustDialog);
            auto *colorGrid = new QGridLayout(colorGroup);
            auto addColorRow = [&](int row, const QString &title, const QString &slName, const QString &lblName) -> QSlider * {
            auto *sl = new QSlider(Qt::Horizontal, colorGroup);
            sl->setObjectName(slName);
            sl->setRange(-100, 100);
            auto *valLbl = new QLabel("0", colorGroup);
            valLbl->setObjectName(lblName);
            valLbl->setFixedWidth(36);
            valLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            colorGrid->addWidget(new QLabel(title, colorGroup), row, 0);
            colorGrid->addWidget(sl, row, 1);
            colorGrid->addWidget(valLbl, row, 2);
            return sl;
            };
            auto *brSlider  = addColorRow(0, "Яркость:",       "adjBrightSlider",   "adjBrightVal");
            auto *ctSlider  = addColorRow(1, "Контрастность:", "adjContrastSlider", "adjContrastVal");
            auto *satSlider = addColorRow(2, "Насыщенность:",  "adjSatSlider",      "adjSatVal");
            root->addWidget(colorGroup);
            // 3. Нижние кнопки
            auto *bottomRow = new QHBoxLayout();
            auto *resetBtn = new QPushButton("Сбросить всё", m_imageAdjustDialog);
            auto *closeBtn = new QPushButton("Закрыть", m_imageAdjustDialog);
            bottomRow->addWidget(resetBtn);
            bottomRow->addStretch();
            bottomRow->addWidget(closeBtn);
            root->addLayout(bottomRow);
            auto normalizeAngle = [](double deg) -> double {
            while (deg > 180.0) deg -= 360.0;
            while (deg <= -180.0) deg += 360.0;
            return deg;
            };
            connect(rotLeft90Btn, &QPushButton::clicked, m_imageAdjustDialog, [this, normalizeAngle]() {
                         SampleImageAdjustments next = m_currentImgAdj;
                         next.angleDeg = normalizeAngle(next.angleDeg - 90.0);
                         applyImageAdjustments(next, true);
                     });
                     connect(rotRight90Btn, &QPushButton::clicked, m_imageAdjustDialog, [this, normalizeAngle]() {
                         SampleImageAdjustments next = m_currentImgAdj;
                         next.angleDeg = normalizeAngle(next.angleDeg + 90.0);
                         applyImageAdjustments(next, true);
                     });
            connect(flipHBtn, &QPushButton::toggled, m_imageAdjustDialog, [this](bool checked) {
            if (m_updatingImgAdjUi) return;
            SampleImageAdjustments next = m_currentImgAdj;
            next.flipH = checked;
            applyImageAdjustments(next, true);
            });
            connect(flipVBtn, &QPushButton::toggled, m_imageAdjustDialog, [this](bool checked) {
            if (m_updatingImgAdjUi) return;
            SampleImageAdjustments next = m_currentImgAdj;
            next.flipV = checked;
            applyImageAdjustments(next, true);
            });
            connect(angleSlider, &QSlider::sliderPressed, m_imageAdjustDialog, [this]() {
                m_isDraggingImgAdjSlider = true;
            });
            connect(angleSlider, &QSlider::sliderReleased, m_imageAdjustDialog, [this]() {
                m_isDraggingImgAdjSlider = false;
                if (m_imgAdjDebounceTimer && m_imgAdjDebounceTimer->isActive()) {
                    m_imgAdjDebounceTimer->stop();
                }
                applyImageAdjustments(m_pendingImgAdj, true);
            });
            connect(angleSlider, &QSlider::valueChanged, m_imageAdjustDialog, [this, angleSpin](int val) {
                if (m_updatingImgAdjUi) return;
                double deg = val / 10.0;
                if (angleSpin) {
                    QSignalBlocker b(angleSpin);
                    angleSpin->setValue(deg);
                }
                if (!m_imgAdjDebounceTimer || !m_imgAdjDebounceTimer->isActive()) {
                    m_pendingImgAdj = m_currentImgAdj;
                }
                m_pendingImgAdj.angleDeg = deg;
                if (m_isDraggingImgAdjSlider) {
                    if (m_imgAdjDebounceTimer) m_imgAdjDebounceTimer->start();
                } else {
                    applyImageAdjustments(m_pendingImgAdj, true);
                }
            });

            connect(angleSpin, &QDoubleSpinBox::valueChanged, m_imageAdjustDialog, [this](double val) {
            if (m_updatingImgAdjUi) return;
            SampleImageAdjustments next = m_currentImgAdj;
            next.angleDeg = val;
            applyImageAdjustments(next, true);
            });
            if (!m_imgAdjDebounceTimer) {
                m_imgAdjDebounceTimer = new QTimer(this);
                m_imgAdjDebounceTimer->setSingleShot(true);
                m_imgAdjDebounceTimer->setInterval(20);
                connect(m_imgAdjDebounceTimer, &QTimer::timeout, this, [this]() {
                    applyImageAdjustments(m_pendingImgAdj, true);
                });
            }

            auto bindColorSlider = [&](QSlider *sl, QLabel *valLbl, int SampleImageAdjustments::*member) {
                connect(sl, &QSlider::sliderPressed, m_imageAdjustDialog, [this]() {
                    m_isDraggingImgAdjSlider = true;
                });
                connect(sl, &QSlider::sliderReleased, m_imageAdjustDialog, [this]() {
                    m_isDraggingImgAdjSlider = false;
                    if (m_imgAdjDebounceTimer && m_imgAdjDebounceTimer->isActive()) {
                        m_imgAdjDebounceTimer->stop();
                    }
                    applyImageAdjustments(m_pendingImgAdj, true);
                });
                connect(sl, &QSlider::valueChanged, m_imageAdjustDialog, [this, valLbl, member](int val) {
                    if (m_updatingImgAdjUi) return;
                    if (valLbl) valLbl->setText(QString::number(val));
                    if (!m_imgAdjDebounceTimer || !m_imgAdjDebounceTimer->isActive()) {
                        m_pendingImgAdj = m_currentImgAdj;
                    }
                    m_pendingImgAdj.*member = val;
                    if (m_isDraggingImgAdjSlider) {
                        if (m_imgAdjDebounceTimer) m_imgAdjDebounceTimer->start();
                    } else {
                        applyImageAdjustments(m_pendingImgAdj, true);
                    }
                });
            };

            auto *brValLbl  = m_imageAdjustDialog->findChild<QLabel *>("adjBrightVal");
            auto *ctValLbl  = m_imageAdjustDialog->findChild<QLabel *>("adjContrastVal");
            auto *satValLbl = m_imageAdjustDialog->findChild<QLabel *>("adjSatVal");

            bindColorSlider(brSlider,  brValLbl,  &SampleImageAdjustments::brightness);
            bindColorSlider(ctSlider,  ctValLbl,  &SampleImageAdjustments::contrast);
            bindColorSlider(satSlider, satValLbl, &SampleImageAdjustments::saturation);

            connect(resetBtn, &QPushButton::clicked, m_imageAdjustDialog, [this]() {
                SampleImageAdjustments def;
                applyImageAdjustments(def, true);
            });
            connect(closeBtn, &QPushButton::clicked, m_imageAdjustDialog, &QDialog::hide);
            syncImageAdjustDialogControls();
            m_imageAdjustDialog->show();
            m_imageAdjustDialog->raise();
            }

////////////////////////////////// отладочный модуль ///////////////////////////////////////////////////////////////////////////

                double MainWindow::evaluateWingPlacementConfidence(const QImage &srcRgb,
                                                                   const QVector<QPointF> &ptsOrig,
                                                                   QVector<int> &outWeakSlots) const
                {
                    outWeakSlots.clear();
                    if (srcRgb.isNull() || ptsOrig.size() < 8) return 0.0;

                    int imgW = srcRgb.width();
                    int imgH = srcRgb.height();
                    QPointF v12 = ptsOrig[1] - ptsOrig[0];
                    double len12 = std::hypot(v12.x(), v12.y());
                    if (len12 < 30.0) return 0.0;

                    // 1. Оцениваем локальный уровень плёнки по центру радиальной и 2-й кубитальной ячеек
                    auto sampleRed = [&](double wx, double wy) -> double {
                        int x = qBound(0, qRound(wx), imgW - 1);
                        int y = qBound(0, qRound(wy), imgH - 1);
                        return static_cast<double>(qRed(srcRgb.pixel(x, y)));
                    };

                    // Минимальный R в окрестности 2.5 px вокруг точки (учитываем субпиксельную толщину жилки)
                    auto minRedAround = [&](const QPointF &pt, int rad) -> double {
                        int cx = qRound(pt.x());
                        int cy = qRound(pt.y());
                        double minR = 255.0;
                        for (int dy = -rad; dy <= rad; ++dy) {
                            int y = cy + dy;
                            if (y < 0 || y >= imgH) continue;
                            const QRgb *line = reinterpret_cast<const QRgb *>(srcRgb.constScanLine(y));
                            for (int dx = -rad; dx <= rad; ++dx) {
                                int x = cx + dx;
                                if (x < 0 || x >= imgW) continue;
                                double r = static_cast<double>(qRed(line[x]));
                                if (r < minR) minR = r;
                            }
                        }
                        return minR;
                    };

                    // Локальная яркость чистой плёнки в окне 36x36 px (85-й перцентиль R)
                    auto localFilmAround = [&](const QPointF &pt) -> double {
                        int cx = qRound(pt.x());
                        int cy = qRound(pt.y());
                        int r = qBound(14, qRound(len12 * 0.09), 30);
                        std::vector<double> vals;
                        vals.reserve((r + 1) * (r + 1));
                        for (int dy = -r; dy <= r; dy += 2) {
                            int y = cy + dy;
                            if (y < 0 || y >= imgH) continue;
                            const QRgb *line = reinterpret_cast<const QRgb *>(srcRgb.constScanLine(y));
                            for (int dx = -r; dx <= r; dx += 2) {
                                int x = cx + dx;
                                if (x >= 0 && x < imgW) vals.push_back(static_cast<double>(qRed(line[x])));
                            }
                        }
                        if (vals.empty()) return 245.0;
                        std::sort(vals.begin(), vals.end());
                        return std::max(10.0, vals[qBound<size_t>(0, (vals.size() * 85) / 100, vals.size() - 1)]);
                    };

                    // Критерий 1 (вес 45%): Попадание каждого из 8 узлов на реальную жилку (контраст R относительно плёнки)
                    double nodeHitSum = 0.0;
                    for (int k = 0; k < 8; ++k) {
                        double filmR = localFilmAround(ptsOrig[k]);
                        double veinR = minRedAround(ptsOrig[k], 2);
                        double relDrop = std::max(0.0, 1.0 - (veinR / filmR));

                        // Если узел попал на жилку — падение R относительно плёнки >= 6% (на тёмных >= 25%)
                        double hitScore = qBound(0.0, (relDrop - 0.025) / 0.065, 1.0);
                        nodeHitSum += hitScore;
                        if (hitScore < 0.55) {
                            outWeakSlots.append(k);
                        }
                    }
                    double nodeHitRatio = nodeHitSum / 8.0;

                    // Критерий 2 (вес 30%): Прохождение продольных магистралей (P1-P4-P3-P2 и P5-P6-P7) по жилкам
                    static const int mainSegs[5][2] = { {0, 3}, {3, 2}, {2, 1}, {4, 5}, {5, 6} };
                    double edgeHitSum = 0.0;
                    for (int e = 0; e < 5; ++e) {
                        QPointF a = ptsOrig[mainSegs[e][0]];
                        QPointF b = ptsOrig[mainSegs[e][1]];
                        int hits = 0;
                        const int samples = 7;
                        for (int s = 1; s <= samples; ++s) {
                            double t = double(s) / (samples + 1);
                            QPointF p = a + (b - a) * t;
                            double filmR = localFilmAround(p);
                            double vR = minRedAround(p, 2);
                            if ((1.0 - vR / filmR) >= 0.04) hits++;
                        }
                        edgeHitSum += double(hits) / samples;
                    }
                    double edgeHitRatio = edgeHitSum / 5.0;

                    // Критерий 3 (вес 15%): Полости ячеек R и 2Cu должны быть светлее, чем узлы по их углам
                    QPointF cRad = (ptsOrig[0] + ptsOrig[1] + ptsOrig[2] + ptsOrig[3]) * 0.25;
                    QPointF cCub = (ptsOrig[3] + ptsOrig[2] + ptsOrig[4] + ptsOrig[5]) * 0.25;
                    double radHollow = qBound(0.0, (sampleRed(cRad.x(), cRad.y()) - minRedAround(ptsOrig[2], 2)) / 14.0, 1.0);
                    double cubHollow = qBound(0.0, (sampleRed(cCub.x(), cCub.y()) - minRedAround(ptsOrig[4], 2)) / 12.0, 1.0);
                    double hollowScore = 0.5 * (radHollow + cubHollow);

                    // Критерий 4 (вес 10%): Анатомическая адекватность пропорций (Ci, Hi, отсутствие перехлёста)
                    double d56 = std::hypot(ptsOrig[5].x() - ptsOrig[4].x(), ptsOrig[5].y() - ptsOrig[4].y());
                    double d67 = std::hypot(ptsOrig[6].x() - ptsOrig[5].x(), ptsOrig[6].y() - ptsOrig[5].y());
                    double d34 = std::hypot(ptsOrig[3].x() - ptsOrig[2].x(), ptsOrig[3].y() - ptsOrig[2].y());
                    double d57 = std::hypot(ptsOrig[6].x() - ptsOrig[4].x(), ptsOrig[6].y() - ptsOrig[4].y());
                    double ci = (d67 > 1e-4) ? (d56 / d67) : 0.0;
                    double hi = (d34 > 1e-4) ? (d57 / d34) : 0.0;
                    bool geomOk = (ci >= 0.85 && ci <= 8.5 && hi >= 0.58 && hi <= 1.48);
                    double geomScore = geomOk ? 1.0 : 0.0;

                    double confidence = 0.45 * nodeHitRatio + 0.30 * edgeHitRatio + 0.15 * hollowScore + 0.10 * geomScore;
                    return qBound(0.0, confidence, 1.0);
                }




                namespace {

                inline int clampCoord(int v, int lo, int hi) {
                    return (v < lo) ? lo : ((v > hi) ? hi : v);
                }

                void boxBlurChannel(std::vector<uint8_t> &ch, int w, int h, int r, int passes = 2) {
                    if (r <= 0 || w <= 0 || h <= 0) return;
                    std::vector<uint8_t> tmp(ch.size());
                    int win = 2 * r + 1;
                    for (int p = 0; p < passes; ++p) {
                        for (int y = 0; y < h; ++y) {
                            int sum = 0;
                            const uint8_t *row = ch.data() + size_t(y) * w;
                            uint8_t *dstRow = tmp.data() + size_t(y) * w;
                            for (int x = -r; x <= r; ++x) {
                                sum += row[clampCoord(x, 0, w - 1)];
                            }
                            for (int x = 0; x < w; ++x) {
                                dstRow[x] = static_cast<uint8_t>(sum / win);
                                sum += row[clampCoord(x + r + 1, 0, w - 1)] - row[clampCoord(x - r, 0, w - 1)];
                            }
                        }
                        for (int x = 0; x < w; ++x) {
                            int sum = 0;
                            for (int y = -r; y <= r; ++y) {
                                sum += tmp[size_t(clampCoord(y, 0, h - 1)) * w + x];
                            }
                            for (int y = 0; y < h; ++y) {
                                ch[size_t(y) * w + x] = static_cast<uint8_t>(sum / win);
                                sum += tmp[size_t(clampCoord(y + r + 1, 0, h - 1)) * w + x]
                                     - tmp[size_t(clampCoord(y - r, 0, h - 1)) * w + x];
                            }
                        }
                    }
                }

                double computeLaplacianSharpness(const QImage &gray8) {
                    int w = gray8.width();
                    int h = gray8.height();
                    if (w < 4 || h < 4) return 0.0;
                    double sum = 0.0, sum2 = 0.0;
                    int n = 0;
                    for (int y = 1; y < h - 1; ++y) {
                        const uchar *prev = gray8.constScanLine(y - 1);
                        const uchar *curr = gray8.constScanLine(y);
                        const uchar *next = gray8.constScanLine(y + 1);
                        for (int x = 1; x < w - 1; ++x) {
                            int lap = 4 * int(curr[x]) - int(curr[x - 1]) - int(curr[x + 1]) - int(prev[x]) - int(next[x]);
                            sum += lap;
                            sum2 += double(lap) * lap;
                            ++n;
                        }
                    }
                    if (n == 0) return 0.0;
                    double mean = sum / n;
                    return (sum2 / n) - (mean * mean);
                }

                } // namespace

                // =============================================================================
                // ЭТАП 1: Нарезка общего скана на отдельные крылья
                // =============================================================================
                QVector<QRect> MainWindow::detectWingCropsFromSheet(const QImage &srcRgb) const
                {
                    QVector<QRect> finalWingBoxes;
                    if (srcRgb.isNull()) return finalWingBoxes;

                    int w = srcRgb.width();
                    int h = srcRgb.height();
                    if (w < 60 || h < 60) return finalWingBoxes;

                    std::vector<double> warmMap(w * h, 0.0);
                    std::vector<double> integral((w + 1) * (h + 1), 0.0);
                    std::vector<double> warmSamples;
                    warmSamples.reserve((w / 4) * (h / 4));

                    for (int y = 0; y < h; ++y) {
                        const QRgb *line = reinterpret_cast<const QRgb *>(srcRgb.constScanLine(y));
                        double rowSum = 0.0;
                        for (int x = 0; x < w; ++x) {
                            QRgb px = line[x];
                            double warm = std::max(0.0, 0.5 * (qRed(px) + qGreen(px)) - qBlue(px));
                            warmMap[y * w + x] = warm;
                            rowSum += warm;
                            integral[(y + 1) * (w + 1) + (x + 1)] = integral[y * (w + 1) + (x + 1)] + rowSum;
                            if ((x & 3) == 0 && (y & 3) == 0) {
                                warmSamples.push_back(warm);
                            }
                        }
                    }

                    double bgWarm   = 2.0;
                    double highWarm = 30.0;
                    if (!warmSamples.empty()) {
                        std::sort(warmSamples.begin(), warmSamples.end());
                        bgWarm   = warmSamples[qBound<size_t>(0, (warmSamples.size() * 75) / 100, warmSamples.size() - 1)];
                        highWarm = warmSamples[qBound<size_t>(0, (warmSamples.size() * 99) / 100, warmSamples.size() - 1)];
                    }

                    auto boxMeanWarm = [&](int cx, int cy, int r) -> double {
                        int x1 = std::max(0, cx - r), x2 = std::min(w - 1, cx + r);
                        int y1 = std::max(0, cy - r), y2 = std::min(h - 1, cy + r);
                        double area = double((x2 - x1 + 1) * (y2 - y1 + 1));
                        double sum = integral[(y2 + 1) * (w + 1) + (x2 + 1)]
                                   - integral[y1 * (w + 1) + (x2 + 1)]
                                   - integral[(y2 + 1) * (w + 1) + x1]
                                   + integral[y1 * (w + 1) + x1];
                        return sum / area;
                    };

                    double warmSpan = std::max(6.0, highWarm - bgWarm);
                    double warmThresh = std::max(1.0, warmSpan * 0.07);
                    int bgWinR = qBound(18, std::min(w, h) / 45, 45);

                    std::vector<uint8_t> rawMask(w * h, 0);
                    for (int y = 2; y < h - 2; ++y) {
                        for (int x = 2; x < w - 2; ++x) {
                            double locBgWarm = std::min(bgWarm + 4.0, boxMeanWarm(x, y, bgWinR));
                            if ((warmMap[y * w + x] - locBgWarm) >= warmThresh) {
                                rawMask[y * w + x] = 1;
                            }
                        }
                    }

                    std::vector<uint8_t> cleanMask(w * h, 0);
                    for (int y = 1; y < h - 1; ++y) {
                        for (int x = 1; x < w - 1; ++x) {
                            if (!rawMask[y * w + x]) continue;
                            int nb = rawMask[(y - 1) * w + (x - 1)] + rawMask[(y - 1) * w + x] + rawMask[(y - 1) * w + (x + 1)] +
                                     rawMask[y * w + (x - 1)]                                   + rawMask[y * w + (x + 1)] +
                                     rawMask[(y + 1) * w + (x - 1)] + rawMask[(y + 1) * w + x] + rawMask[(y + 1) * w + (x + 1)];
                            if (nb >= 3) cleanMask[y * w + x] = 1;
                        }
                    }

                    std::vector<uint8_t> closedMask(w * h, 0);
                    const int closeR = 4;
                    for (int y = closeR; y < h - closeR; ++y) {
                        for (int x = closeR; x < w - closeR; ++x) {
                            if (!cleanMask[y * w + x]) continue;
                            for (int dy = -closeR; dy <= closeR; ++dy) {
                                for (int dx = -closeR; dx <= closeR; ++dx) {
                                    if (dx * dx + dy * dy <= closeR * closeR + 2) {
                                        closedMask[(y + dy) * w + (x + dx)] = 1;
                                    }
                                }
                            }
                        }
                    }

                    struct WingBlob {
                        QRect bbox;
                        double area = 0.0;
                        double length = 0.0;
                        double width = 0.0;
                        double aspect = 0.0;
                        double fill = 0.0;
                    };
                    QVector<WingBlob> blobs;

                    std::vector<uint8_t> vis(w * h, 0);
                    std::vector<int> stack;
                    const int dx8[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
                    const int dy8[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };

                    for (int y = 2; y < h - 2; ++y) {
                        for (int x = 2; x < w - 2; ++x) {
                            int sIdx = y * w + x;
                            if (!closedMask[sIdx] || vis[sIdx]) continue;

                            std::vector<int> pixels;
                            stack.clear();
                            stack.push_back(sIdx);
                            vis[sIdx] = 1;
                            int minX = x, maxX = x, minY = y, maxY = y;

                            while (!stack.empty()) {
                                int cur = stack.back();
                                stack.pop_back();
                                pixels.push_back(cur);
                                int cx = cur % w, cy = cur / w;
                                minX = std::min(minX, cx); maxX = std::max(maxX, cx);
                                minY = std::min(minY, cy); maxY = std::max(maxY, cy);

                                for (int d = 0; d < 8; ++d) {
                                    int nx = cx + dx8[d], ny = cy + dy8[d];
                                    if (nx >= 1 && nx < w - 1 && ny >= 1 && ny < h - 1) {
                                        int nIdx = ny * w + nx;
                                        if (closedMask[nIdx] && !vis[nIdx]) {
                                            vis[nIdx] = 1;
                                            stack.push_back(nIdx);
                                        }
                                    }
                                }
                            }

                            int bw = maxX - minX + 1;
                            int bh = maxY - minY + 1;
                            if (pixels.size() < 1200 || std::max(bw, bh) < 90) continue;
                            if (minX <= 3 || minY <= 3 || maxX >= w - 4 || maxY >= h - 4) continue;

                            double m00 = pixels.size(), m10 = 0.0, m01 = 0.0;
                            for (int idx : pixels) { m10 += (idx % w); m01 += (idx / w); }
                            double cx = m10 / m00, cy = m01 / m00;

                            double mu20 = 0.0, mu02 = 0.0, mu11 = 0.0;
                            for (int idx : pixels) {
                                double dx = (idx % w) - cx, dy = (idx / w) - cy;
                                mu20 += dx * dx; mu02 += dy * dy; mu11 += dx * dy;
                            }
                            double theta = 0.5 * std::atan2(2.0 * mu11, mu20 - mu02);
                            double ux = std::cos(theta), uy = std::sin(theta);
                            double vx = -uy, vy = ux;

                            double minU = 1e18, maxU = -1e18, minV = 1e18, maxV = -1e18;
                            for (int idx : pixels) {
                                double dx = (idx % w) - cx, dy = (idx / w) - cy;
                                double pu = dx * ux + dy * uy, pv = dx * vx + dy * vy;
                                minU = std::min(minU, pu); maxU = std::max(maxU, pu);
                                minV = std::min(minV, pv); maxV = std::max(maxV, pv);
                            }
                            double len = maxU - minU;
                            double wid = std::max(1.0, maxV - minV);
                            double asp = len / wid;
                            double fill = m00 / (len * wid);

                            if (asp < 0.65 || asp > 4.80 || fill < 0.20 || fill > 0.92) continue;

                            WingBlob wb;
                            wb.bbox   = QRect(minX, minY, bw, bh);
                            wb.area   = len * wid;
                            wb.length = len;
                            wb.width  = wid;
                            wb.aspect = asp;
                            wb.fill   = fill;
                            blobs.append(wb);
                        }
                    }

                    if (blobs.isEmpty()) return finalWingBoxes;

                    std::vector<double> boxAreas, widths;
                    boxAreas.reserve(blobs.size());
                    widths.reserve(blobs.size());
                    for (const auto &b : blobs) {
                        boxAreas.push_back(b.area);
                        widths.push_back(b.width);
                    }
                    std::sort(boxAreas.begin(), boxAreas.end());
                    std::sort(widths.begin(), widths.end());

                    double refBoxArea    = boxAreas[qBound<size_t>(0, (boxAreas.size() * 80) / 100, boxAreas.size() - 1)];
                    double refWidth      = widths[qBound<size_t>(0, (widths.size() * 80) / 100, widths.size() - 1)];
                    double minBoxArea    = refBoxArea * 0.50;
                    double maxSingleArea = refBoxArea * 1.36;
                    double maxDoubleArea = refBoxArea * 4.20;
                    double minWidth      = refWidth   * 0.60;

                    for (const auto &b : blobs) {
                        if (b.area < minBoxArea || b.area > maxDoubleArea || b.width < minWidth) continue;

                        if (b.area > maxSingleArea) {
                            if (b.bbox.height() >= b.bbox.width() * 0.55) {
                                int midY = b.bbox.top() + b.bbox.height() / 2;
                                finalWingBoxes.append(QRect(b.bbox.left(), b.bbox.top(), b.bbox.width(), midY - b.bbox.top()));
                                finalWingBoxes.append(QRect(b.bbox.left(), midY, b.bbox.width(), b.bbox.bottom() - midY + 1));
                            } else {
                                int midX = b.bbox.left() + b.bbox.width() / 2;
                                finalWingBoxes.append(QRect(b.bbox.left(), b.bbox.top(), midX - b.bbox.left(), b.bbox.height()));
                                finalWingBoxes.append(QRect(midX, b.bbox.top(), b.bbox.right() - midX + 1, b.bbox.height()));
                            }
                        } else {
                            finalWingBoxes.append(b.bbox);
                        }
                    }

                    return finalWingBoxes;
                }

                // =============================================================================
                // ЭТАП 2: Нормализация освещения (flattenIllumination) + автоповорот по PCA
                // =============================================================================
                MainWindow::NormalizedWingCrop MainWindow::normalizeAndAlignWingCrop(const QImage &srcRgb, const QRect &wingRect) const
                {
                    NormalizedWingCrop out;
                    if (srcRgb.isNull() || wingRect.width() < 50 || wingRect.height() < 30) return out;

                    const int pad = 8;
                    QRect roi = wingRect.adjusted(-pad, -pad, pad, pad).intersected(srcRgb.rect());
                    int w = roi.width();
                    int h = roi.height();
                    if (w < 50 || h < 30) return out;

                    QImage patch = srcRgb.copy(roi).convertToFormat(QImage::Format_RGB32);

                    // 1. Выравнивание освещённости (деление на 2-проходный размытый фон по каждому каналу RGB)
                    int blurR = qBound(16, std::min(w, h) / 7, 45);
                    std::vector<uint8_t> chR(w * h), chG(w * h), chB(w * h);
                    for (int y = 0; y < h; ++y) {
                        const QRgb *line = reinterpret_cast<const QRgb *>(patch.constScanLine(y));
                        for (int x = 0; x < w; ++x) {
                            QRgb px = line[x];
                            chR[y * w + x] = static_cast<uint8_t>(qRed(px));
                            chG[y * w + x] = static_cast<uint8_t>(qGreen(px));
                            chB[y * w + x] = static_cast<uint8_t>(qBlue(px));
                        }
                    }

                    std::vector<uint8_t> bgR = chR, bgG = chG, bgB = chB;
                    boxBlurChannel(bgR, w, h, blurR, 2);
                    boxBlurChannel(bgG, w, h, blurR, 2);
                    boxBlurChannel(bgB, w, h, blurR, 2);

                    QImage flatRgb(w, h, QImage::Format_RGB32);
                    for (int y = 0; y < h; ++y) {
                        QRgb *dst = reinterpret_cast<QRgb *>(flatRgb.scanLine(y));
                        for (int x = 0; x < w; ++x) {
                            int idx = y * w + x;
                            int r = clampCoord(int(chR[idx]) * 255 / std::max(1, int(bgR[idx])), 0, 255);
                            int g = clampCoord(int(chG[idx]) * 255 / std::max(1, int(bgG[idx])), 0, 255);
                            int b = clampCoord(int(chB[idx]) * 255 / std::max(1, int(bgB[idx])), 0, 255);
                            dst[x] = qRgb(r, g, b);
                        }
                    }

                    QImage gray8 = flatRgb.convertToFormat(QImage::Format_Grayscale8);
                    out.sharpness = computeLaplacianSharpness(gray8);

                    // 2. Выделение основного компонента крыла в центре ROI для точной ориентации PCA
                    std::vector<double> warmArr(w * h, 0.0);
                    std::vector<double> warmSamples;
                    warmSamples.reserve((w * h) / 4);

                    for (int y = 0; y < h; ++y) {
                        const QRgb *line = reinterpret_cast<const QRgb *>(flatRgb.constScanLine(y));
                        for (int x = 0; x < w; ++x) {
                            QRgb px = line[x];
                            double warm = std::max(0.0, 0.5 * (qRed(px) + qGreen(px)) - qBlue(px));
                            warmArr[y * w + x] = warm;
                            warmSamples.push_back(warm);
                        }
                    }

                    std::sort(warmSamples.begin(), warmSamples.end());
                    double bgWarm     = warmSamples[qBound<size_t>(0, (warmSamples.size() * 25) / 100, warmSamples.size() - 1)];
                    double highWarm   = warmSamples[qBound<size_t>(0, (warmSamples.size() * 96) / 100, warmSamples.size() - 1)];
                    double warmThresh = std::max(1.2, (highWarm - bgWarm) * 0.12);

                    std::vector<uint8_t> wingMask(w * h, 0);
                    for (int i = 0; i < w * h; ++i) {
                        if ((warmArr[i] - bgWarm) >= warmThresh) wingMask[i] = 1;
                    }

                    std::vector<uint8_t> closedMask(w * h, 0);
                    const int closeR = 3;
                    for (int y = closeR; y < h - closeR; ++y) {
                        for (int x = closeR; x < w - closeR; ++x) {
                            if (!wingMask[y * w + x]) continue;
                            for (int dy = -closeR; dy <= closeR; ++dy) {
                                for (int dx = -closeR; dx <= closeR; ++dx) {
                                    if (dx * dx + dy * dy <= closeR * closeR + 2) {
                                        closedMask[(y + dy) * w + (x + dx)] = 1;
                                    }
                                }
                            }
                        }
                    }

                    std::vector<int> bestPixels;
                    std::vector<uint8_t> vis(w * h, 0);
                    std::vector<int> stack;
                    const int dx8[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
                    const int dy8[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };

                    int cxRoi = w / 2, cyRoi = h / 2;
                    for (int y = 2; y < h - 2; ++y) {
                        for (int x = 2; x < w - 2; ++x) {
                            int sIdx = y * w + x;
                            if (!closedMask[sIdx] || vis[sIdx]) continue;

                            std::vector<int> comp;
                            stack.clear();
                            stack.push_back(sIdx);
                            vis[sIdx] = 1;
                            bool nearCenter = false;

                            while (!stack.empty()) {
                                int cur = stack.back();
                                stack.pop_back();
                                comp.push_back(cur);
                                int lx = cur % w, ly = cur / w;
                                if (std::abs(lx - cxRoi) <= w / 3 && std::abs(ly - cyRoi) <= h / 3) {
                                    nearCenter = true;
                                }
                                for (int d = 0; d < 8; ++d) {
                                    int nx = lx + dx8[d], ny = ly + dy8[d];
                                    if (nx >= 1 && nx < w - 1 && ny >= 1 && ny < h - 1) {
                                        int nIdx = ny * w + nx;
                                        if (closedMask[nIdx] && !vis[nIdx]) {
                                            vis[nIdx] = 1;
                                            stack.push_back(nIdx);
                                        }
                                    }
                                }
                            }
                            if (nearCenter && comp.size() > bestPixels.size()) {
                                bestPixels = std::move(comp);
                            }
                        }
                    }
                    if (bestPixels.size() < 400) return out;

                    // 3. Взвешенный PCA + проверка канонической ориентации (передний край сверху, корень слева)
                    double m00 = 0.0, m10 = 0.0, m01 = 0.0;
                    for (int idx : bestPixels) {
                        double weight = std::max(1.0, 255.0 - gray8.constScanLine(idx / w)[idx % w]);
                        m00 += weight;
                        m10 += (idx % w) * weight;
                        m01 += (idx / w) * weight;
                    }
                    double cx = m10 / m00, cy = m01 / m00;

                    double mu20 = 0.0, mu02 = 0.0, mu11 = 0.0;
                    for (int idx : bestPixels) {
                        double weight = std::max(1.0, 255.0 - gray8.constScanLine(idx / w)[idx % w]);
                        double dx = (idx % w) - cx, dy = (idx / w) - cy;
                        mu20 += dx * dx * weight;
                        mu02 += dy * dy * weight;
                        mu11 += dx * dy * weight;
                    }
                    double theta = 0.5 * std::atan2(2.0 * mu11, mu20 - mu02);

                    QTransform rotOnly;
                    rotOnly.translate(cx, cy);
                    rotOnly.rotate(-qRadiansToDegrees(theta));
                    rotOnly.translate(-cx, -cy);

                    QRectF rotB = rotOnly.mapRect(QRectF(0, 0, w, h));
                    QTransform toPre;
                    toPre.translate(-rotB.left(), -rotB.top());
                    QTransform preT = rotOnly * toPre;

                    int aw = std::max(24, qCeil(rotB.width()) + 4);
                    int ah = std::max(24, qCeil(rotB.height()) + 4);
                    QPointF alC = preT.map(QPointF(cx, cy));

                    double topMass = 0.0, botMass = 0.0;
                    for (int idx : bestPixels) {
                        QPointF ap = preT.map(QPointF(idx % w, idx / w));
                        double d = std::max(0.0, 255.0 - gray8.constScanLine(idx / w)[idx % w]);
                        if (ap.y() < alC.y()) topMass += d;
                        else botMass += d;
                    }

                    QTransform toAl = preT;
                    if (botMass > topMass * 1.04) {
                        QTransform flV;
                        flV.translate(aw * 0.5, ah * 0.5);
                        flV.scale(1.0, -1.0);
                        flV.translate(-aw * 0.5, -ah * 0.5);
                        toAl = toAl * flV;
                    }

                    double fMinX = 1e18, fMaxX = -1e18;
                    for (int idx : bestPixels) {
                        QPointF ap = toAl.map(QPointF(idx % w, idx / w));
                        fMinX = std::min(fMinX, ap.x());
                        fMaxX = std::max(fMaxX, ap.x());
                    }
                    double fSpanX = std::max(1.0, fMaxX - fMinX);

                    double lMinY = 1e18, lMaxY = -1e18, rMinY = 1e18, rMaxY = -1e18;
                    for (int idx : bestPixels) {
                        QPointF ap = toAl.map(QPointF(idx % w, idx / w));
                        double tx = (ap.x() - fMinX) / fSpanX;
                        if (tx < 0.25) {
                            lMinY = std::min(lMinY, ap.y());
                            lMaxY = std::max(lMaxY, ap.y());
                        } else if (tx > 0.65 && tx < 0.92) {
                            rMinY = std::min(rMinY, ap.y());
                            rMaxY = std::max(rMaxY, ap.y());
                        }
                    }
                    double wLeft  = (lMaxY > lMinY) ? (lMaxY - lMinY) : 0.0;
                    double wRight = (rMaxY > rMinY) ? (rMaxY - rMinY) : 0.0;

                    if (wLeft > wRight * 1.15) {
                        QTransform flH;
                        flH.translate(aw * 0.5, ah * 0.5);
                        flH.scale(-1.0, 1.0);
                        flH.translate(-aw * 0.5, -ah * 0.5);
                        toAl = toAl * flH;
                    }

                    bool invOk = false;
                    QTransform fromAl = toAl.inverted(&invOk);
                    if (!invOk) return out;

                    // 4. Физический рендеринг выровненного и повёрнутого крыла в новый QImage
                    QImage alignedRgb(aw, ah, QImage::Format_RGB32);
                    alignedRgb.fill(Qt::white);
                    {
                        QPainter p(&alignedRgb);
                        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
                        p.setTransform(toAl);
                        p.drawImage(0, 0, flatRgb);
                    }

                    // Полная обратная матрица: из координат alignedRgb -> в координаты исходного скана
                    QTransform shiftToSheet;
                    shiftToSheet.translate(roi.left(), roi.top());

                    // 5. Построение чистой бинарной карты жилок (чёрное/белое) по красному каналу выровненного кропа
                    QImage veinBin(aw, ah, QImage::Format_Grayscale8);
                    veinBin.fill(0);
                    {
                        std::vector<int> intR((aw + 1) * (ah + 1), 0);
                        std::vector<int> rVals;
                        rVals.reserve((aw * ah) / 4);

                        for (int y = 0; y < ah; ++y) {
                            const QRgb *line = reinterpret_cast<const QRgb *>(alignedRgb.constScanLine(y));
                            int rowSum = 0;
                            for (int x = 0; x < aw; ++x) {
                                int rVal = qRed(line[x]);
                                rowSum += rVal;
                                intR[(y + 1) * (aw + 1) + (x + 1)] = intR[y * (aw + 1) + (x + 1)] + rowSum;
                                if ((x & 1) == 0 && (y & 1) == 0 && rVal < 248) {
                                    rVals.push_back(rVal);
                                }
                            }
                        }

                        double filmR = 245.0, veinR = 120.0;
                        if (rVals.size() >= 20) {
                            std::sort(rVals.begin(), rVals.end());
                            veinR = rVals[qBound<size_t>(0, (rVals.size() * 10) / 100, rVals.size() - 1)];
                            filmR = rVals[qBound<size_t>(0, (rVals.size() * 82) / 100, rVals.size() - 1)];
                        }
                        double rContrast = std::max(8.0, filmR - veinR);
                        double minDrop   = qBound(2.5, rContrast * 0.14, 14.0);
                        int winR         = qBound(6, std::min(aw, ah) / 16, 14);

                        std::vector<uint8_t> rawVein(aw * ah, 0);
                        for (int y = 1; y < ah - 1; ++y) {
                            const QRgb *line = reinterpret_cast<const QRgb *>(alignedRgb.constScanLine(y));
                            int y1 = std::max(0, y - winR), y2 = std::min(ah - 1, y + winR);
                            for (int x = 1; x < aw - 1; ++x) {
                                int rVal = qRed(line[x]);
                                if (rVal >= 246) continue;
                                int x1 = std::max(0, x - winR), x2 = std::min(aw - 1, x + winR);
                                int area = (x2 - x1 + 1) * (y2 - y1 + 1);
                                int sum = intR[(y2 + 1) * (aw + 1) + (x2 + 1)]
                                        - intR[y1 * (aw + 1) + (x2 + 1)]
                                        - intR[(y2 + 1) * (aw + 1) + x1]
                                        + intR[y1 * (aw + 1) + x1];
                                double locMean = double(sum) / area;
                                if ((locMean - rVal) >= minDrop) {
                                    rawVein[y * aw + x] = 1;
                                }
                            }
                        }

                        // Убираем одиночные шумовые точки (< 2 соседей)
                        std::vector<uint8_t> cleanVein(aw * ah, 0);
                        for (int y = 1; y < ah - 1; ++y) {
                            for (int x = 1; x < aw - 1; ++x) {
                                if (!rawVein[y * aw + x]) continue;
                                int nb = rawVein[(y - 1) * aw + (x - 1)] + rawVein[(y - 1) * aw + x] + rawVein[(y - 1) * aw + (x + 1)] +
                                         rawVein[y * aw + (x - 1)]                                   + rawVein[y * aw + (x + 1)] +
                                         rawVein[(y + 1) * aw + (x - 1)] + rawVein[(y + 1) * aw + x] + rawVein[(y + 1) * aw + (x + 1)];
                                if (nb >= 2) {
                                    cleanVein[y * aw + x] = 1;
                                }
                            }
                        }

                        // Направленное мостиковое замыкание микроразрывов (до 4 px) строго вдоль 4 осей жилок
                        const int dirX[4] = { 1, 0, 1,  1 };
                        const int dirY[4] = { 0, 1, 1, -1 };

                        for (int y = 4; y < ah - 4; ++y) {
                            uchar *dst = veinBin.scanLine(y);
                            for (int x = 4; x < aw - 4; ++x) {
                                if (cleanVein[y * aw + x]) {
                                    dst[x] = 255;
                                    continue;
                                }
                                for (int d = 0; d < 4; ++d) {
                                    bool hitNeg = false, hitPos = false;
                                    for (int s = 1; s <= 4; ++s) {
                                        if (cleanVein[(y - dirY[d] * s) * aw + (x - dirX[d] * s)]) hitNeg = true;
                                        if (cleanVein[(y + dirY[d] * s) * aw + (x + dirX[d] * s)]) hitPos = true;
                                    }
                                    if (hitNeg && hitPos) {
                                        dst[x] = 255;
                                        break;
                                    }
                                }
                            }
                        }
                    }

                    out.alignedRgb = std::move(alignedRgb);

                    out.veinBinary = std::move(veinBin);
                    out.toOriginal = fromAl * shiftToSheet;
                    out.valid = true;
                    return out;
                }


                // =============================================================================
                // ЭТАП 3: Поиск радиальной ячейки (P1, P2) по двум картам (veinBinary + alignedRgb)
                // =============================================================================
                bool MainWindow::findRadialCellBoxInWing(const NormalizedWingCrop &normCrop,
                                                         QPolygonF &outRadialBoxOrig,
                                                         QPointF &outP1Orig,
                                                         QPointF &outP2Orig) const
                {
                    outRadialBoxOrig.clear();
                    if (!normCrop.valid || normCrop.alignedRgb.isNull() || normCrop.veinBinary.isNull()) return false;

                    const QImage &rgb = normCrop.alignedRgb;
                    const QImage &bin = normCrop.veinBinary;
                    int aw = bin.width();
                    int ah = bin.height();
                    if (aw < 50 || ah < 30 || rgb.width() != aw || rgb.height() != ah) return false;

                    // 1. Читаем бинарную карту жилок и оставляем ТОЛЬКО центральное крыло (отсекаем углы соседних крыльев)
                    std::vector<uint8_t> rawWall(aw * ah, 0);
                    for (int y = 0; y < ah; ++y) {
                        const uchar *bLine = bin.constScanLine(y);
                        for (int x = 0; x < aw; ++x) {
                            if (bLine[x] > 128) rawWall[y * aw + x] = 1;
                        }
                    }

                    std::vector<uint8_t> groupMask(aw * ah, 0);
                    const int gRad = 5;
                    for (int y = gRad; y < ah - gRad; ++y) {
                        for (int x = gRad; x < aw - gRad; ++x) {
                            if (!rawWall[y * aw + x]) continue;
                            for (int dy = -gRad; dy <= gRad; ++dy) {
                                for (int dx = -gRad; dx <= gRad; ++dx) {
                                    if (dx * dx + dy * dy <= gRad * gRad + 2) {
                                        groupMask[(y + dy) * aw + (x + dx)] = 1;
                                    }
                                }
                            }
                        }
                    }

                    std::vector<uint8_t> gVis(aw * ah, 0);
                    std::vector<int> gStack;
                    std::vector<int> mainWingPixels;
                    const int dx8[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
                    const int dy8[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };
                    int cxMid = aw / 2, cyMid = ah / 2;

                    for (int y = 2; y < ah - 2; ++y) {
                        for (int x = 2; x < aw - 2; ++x) {
                            int sIdx = y * aw + x;
                            if (!groupMask[sIdx] || gVis[sIdx]) continue;

                            std::vector<int> comp;
                            gStack.clear();
                            gStack.push_back(sIdx);
                            gVis[sIdx] = 1;
                            bool hitsCenter = false;

                            while (!gStack.empty()) {
                                int cur = gStack.back();
                                gStack.pop_back();
                                comp.push_back(cur);
                                int lx = cur % aw, ly = cur / aw;
                                if (std::abs(lx - cxMid) <= aw / 4 && std::abs(ly - cyMid) <= ah / 4) {
                                    hitsCenter = true;
                                }
                                for (int d = 0; d < 8; ++d) {
                                    int nx = lx + dx8[d], ny = ly + dy8[d];
                                    if (nx >= 1 && nx < aw - 1 && ny >= 1 && ny < ah - 1) {
                                        int nIdx = ny * aw + nx;
                                        if (groupMask[nIdx] && !gVis[nIdx]) {
                                            gVis[nIdx] = 1;
                                            gStack.push_back(nIdx);
                                        }
                                    }
                                }
                            }
                            if (hitsCenter && comp.size() > mainWingPixels.size()) {
                                mainWingPixels = std::move(comp);
                            }
                        }
                    }

                    std::vector<uint8_t> mainRegion(aw * ah, 0);
                    for (int idx : mainWingPixels) mainRegion[idx] = 1;

                    std::vector<uint8_t> wall(aw * ah, 0);
                    double fMinX = 1e18, fMaxX = -1e18, fMinY = 1e18, fMaxY = -1e18;
                    int wallCount = 0;

                    for (int y = 0; y < ah; ++y) {
                        for (int x = 0; x < aw; ++x) {
                            int idx = y * aw + x;
                            if (rawWall[idx] && (mainRegion.empty() || mainRegion[idx])) {
                                wall[idx] = 1;
                                wallCount++;
                                fMinX = std::min(fMinX, double(x));
                                fMaxX = std::max(fMaxX, double(x));
                                fMinY = std::min(fMinY, double(y));
                                fMaxY = std::max(fMaxY, double(y));
                            }
                        }
                    }
                    if (wallCount < 180) return false;

                    double fSpanX = std::max(1.0, fMaxX - fMinX);
                    double fSpanY = std::max(1.0, fMaxY - fMinY);
                    if (fSpanX < 55.0 || fSpanY < 18.0) return false;

                    struct BinaryCell {
                        QVector<QPoint> pts;
                        int minX = 1000000, maxX = -1000000;
                        int minY = 1000000, maxY = -1000000;
                        double normCX = 0.0;
                        double normCY = 0.0;
                        double lenX = 0.0;
                        double lenY = 0.0;
                    };

                    const int fdx[4] = { 1, -1, 0, 0 };
                    const int fdy[4] = { 0, 0, 1, -1 };
                    int minCellArea = std::max(35, qRound((fSpanX * fSpanY) * 0.002));
                    int maxCellArea = qRound((fSpanX * fSpanY) * 0.28);

                    auto extractCandidateCells = [&](const std::vector<uint8_t> &grid) -> QVector<BinaryCell> {
                        QVector<BinaryCell> found;
                        std::vector<uint8_t> vis(aw * ah, 0);
                        std::vector<int> stack;

                        for (int y = 2; y < ah - 2; ++y) {
                            for (int x = 2; x < aw - 2; ++x) {
                                int idx = y * aw + x;
                                if (grid[idx] || vis[idx]) continue;

                                QVector<QPoint> cPts;
                                stack.clear();
                                stack.push_back(idx);
                                vis[idx] = 1;
                                bool touchesBorder = false;
                                int cMinX = x, cMaxX = x, cMinY = y, cMaxY = y;
                                double sx = 0.0, sy = 0.0;

                                while (!stack.empty()) {
                                    int cur = stack.back();
                                    stack.pop_back();
                                    int lx = cur % aw, ly = cur / aw;
                                    if (lx == 0 || lx == aw - 1 || ly == 0 || ly == ah - 1) {
                                        touchesBorder = true;
                                    }
                                    cPts.append(QPoint(lx, ly));
                                    sx += lx;
                                    sy += ly;
                                    cMinX = std::min(cMinX, lx);
                                    cMaxX = std::max(cMaxX, lx);
                                    cMinY = std::min(cMinY, ly);
                                    cMaxY = std::max(cMaxY, ly);

                                    for (int d = 0; d < 4; ++d) {
                                        int nx = lx + fdx[d], ny = ly + fdy[d];
                                        if (nx >= 0 && nx < aw && ny >= 0 && ny < ah) {
                                            int nIdx = ny * aw + nx;
                                            if (!grid[nIdx] && !vis[nIdx]) {
                                                vis[nIdx] = 1;
                                                stack.push_back(nIdx);
                                            }
                                        }
                                    }
                                }

                                if (touchesBorder || cPts.size() < minCellArea || cPts.size() > maxCellArea) continue;

                                double ccx = sx / cPts.size();
                                double ccy = sy / cPts.size();
                                double normCX = (ccx - fMinX) / fSpanX;
                                double normCY = (ccy - fMinY) / fSpanY;

                                // Радиальная ячейка всегда у верхнего (костального) края в правой половине крыла
                                if (normCY > 0.36 || normCX < 0.48 || normCX > 0.89) continue;
                                if (cMinX < fMinX + fSpanX * 0.39) continue;

                                double lenX = cMaxX - cMinX + 1;
                                double lenY = std::max(1.0, double(cMaxY - cMinY + 1));
                                double aspect = lenX / lenY;

                                // Отсекаем слипшиеся по вертикали двойные ячейки
                                if (lenY > fSpanY * 0.20 || aspect < 2.5 || aspect > 10.5 || lenX < fSpanX * 0.20) continue;

                                BinaryCell bc;
                                bc.pts    = std::move(cPts);
                                bc.minX   = cMinX;
                                bc.maxX   = cMaxX;
                                bc.minY   = cMinY;
                                bc.maxY   = cMaxY;
                                bc.normCX = normCX;
                                bc.normCY = normCY;
                                bc.lenX   = lenX;
                                bc.lenY   = lenY;
                                found.append(std::move(bc));
                            }
                        }
                        return found;
                    };

                    // Проход 1: ищем замкнутую полость на исходной бинарной карте (идеальная точность углов)
                    QVector<BinaryCell> cells = extractCandidateCells(wall);

                    // Проход 2 (резервный): замыкаем микроразрывы 3x3
                    if (cells.isEmpty()) {
                        std::vector<uint8_t> closedWall(aw * ah, 0);
                        for (int y = 1; y < ah - 1; ++y) {
                            for (int x = 1; x < aw - 1; ++x) {
                                if (!wall[y * aw + x]) continue;
                                for (int dy = -1; dy <= 1; ++dy) {
                                    for (int dx = -1; dx <= 1; ++dx) {
                                        closedWall[(y + dy) * aw + (x + dx)] = 1;
                                    }
                                }
                            }
                        }
                        cells = extractCandidateCells(closedWall);
                    }

                    // Проход 3 (резервный для крыльев с разрывом в нижней стенке Rs, как на Крыле #10):
                    // находим самое широкое «ядро» радиальной ячейки (x = 0.58..0.76) и идём от него влево и вправо до схождения стенок
                    if (cells.isEmpty()) {
                        int xCoreStart = std::max(3, qRound(fMinX + fSpanX * 0.56));
                        int xCoreEnd   = std::min(aw - 4, qRound(fMinX + fSpanX * 0.78));
                        int yTopLim    = std::max(2, qRound(fMinY));
                        int yBotLim    = std::min(ah - 4, qRound(fMinY + fSpanY * 0.36));
                        int maxGap     = std::max(10, qRound(fSpanY * 0.19));

                        struct SliceBand { int x, y1, y2, gap; };
                        QVector<SliceBand> coreBands;

                        for (int x = xCoreStart; x <= xCoreEnd; ++x) {
                            int topWall = -1;
                            for (int y = yTopLim; y <= yBotLim; ++y) {
                                if (wall[y * aw + x]) { topWall = y; break; }
                            }
                            if (topWall < 0) continue;

                            int yGapStart = topWall + 1;
                            while (yGapStart <= yBotLim && wall[yGapStart * aw + x]) yGapStart++;

                            int botWall = -1;
                            for (int y = yGapStart + 4; y <= yBotLim; ++y) {
                                if (wall[y * aw + x]) { botWall = y; break; }
                            }

                            int gap = botWall - yGapStart;
                            if (botWall > 0 && gap >= 4 && gap <= maxGap) {
                                coreBands.append({ x, yGapStart, botWall - 1, gap });
                            }
                        }

                        if (!coreBands.isEmpty()) {
                            // Берём срез с максимальной высотой просвета в ядре ячейки
                            int bestCore = 0;
                            for (int i = 1; i < coreBands.size(); ++i) {
                                if (coreBands[i].gap > coreBands[bestCore].gap) bestCore = i;
                            }

                            QVector<SliceBand> fullBands;
                            fullBands.append(coreBands[bestCore]);

                            // Идём влево от ядра до схождения стенок (P1), перешагивая разрывы в нижней жилке
                            int curTop = coreBands[bestCore].y1;
                            int curBot = coreBands[bestCore].y2;
                            int xLeftMin = std::max(3, qRound(fMinX + fSpanX * 0.41));
                            int missLeft = 0;

                            for (int x = coreBands[bestCore].x - 1; x >= xLeftMin; --x) {
                                int topW = -1;
                                for (int y = std::max(2, curTop - 3); y <= std::min(ah - 3, curTop + 4); ++y) {
                                    if (wall[y * aw + x]) { topW = y; break; }
                                }
                                if (topW < 0) {
                                    if (++missLeft > 18) break;
                                    continue;
                                }
                                int gStart = topW + 1;
                                while (gStart < ah - 2 && wall[gStart * aw + x]) gStart++;

                                int botW = -1;
                                for (int y = std::max(gStart, curBot - 4); y <= std::min(ah - 3, curBot + 3); ++y) {
                                    if (wall[y * aw + x]) { botW = y; break; }
                                }
                                if (botW < 0) {
                                    if (++missLeft > 22) break;
                                    continue;
                                }
                                missLeft = 0;
                                int gap = botW - gStart;
                                if (gap <= 2) {
                                    fullBands.prepend({ x, gStart, std::max(gStart, botW - 1), std::max(1, gap) });
                                    break;
                                }
                                curTop = gStart;
                                curBot = botW - 1;
                                fullBands.prepend({ x, curTop, curBot, gap });
                            }

                            // Идём вправо от ядра до схождения стенок у вершины (P2)
                            curTop = coreBands[bestCore].y1;
                            curBot = coreBands[bestCore].y2;
                            int xRightMax = std::min(aw - 4, qRound(fMinX + fSpanX * 0.90));
                            int missRight = 0;

                            for (int x = coreBands[bestCore].x + 1; x <= xRightMax; ++x) {
                                int topW = -1;
                                for (int y = std::max(2, curTop - 3); y <= std::min(ah - 3, curTop + 5); ++y) {
                                    if (wall[y * aw + x]) { topW = y; break; }
                                }
                                if (topW < 0) {
                                    if (++missRight > 14) break;
                                    continue;
                                }
                                int gStart = topW + 1;
                                while (gStart < ah - 2 && wall[gStart * aw + x]) gStart++;

                                int botW = -1;
                                for (int y = std::max(gStart, curBot - 5); y <= std::min(ah - 3, curBot + 3); ++y) {
                                    if (wall[y * aw + x]) { botW = y; break; }
                                }
                                if (botW < 0) {
                                    if (++missRight > 14) break;
                                    continue;
                                }
                                missRight = 0;
                                int gap = botW - gStart;
                                if (gap <= 2) {
                                    fullBands.append({ x, gStart, std::max(gStart, botW - 1), std::max(1, gap) });
                                    break;
                                }
                                curTop = gStart;
                                curBot = botW - 1;
                                fullBands.append({ x, curTop, curBot, gap });
                            }

                            int spanXFound = fullBands.last().x - fullBands.first().x + 1;
                            if (spanXFound >= qRound(fSpanX * 0.22) && fullBands.size() >= 10) {
                                BinaryCell bc;
                                for (const auto &b : fullBands) {
                                    bc.minX = std::min(bc.minX, b.x);
                                    bc.maxX = std::max(bc.maxX, b.x);
                                    bc.minY = std::min(bc.minY, b.y1);
                                    bc.maxY = std::max(bc.maxY, b.y2);
                                    for (int y = b.y1; y <= b.y2; ++y) {
                                        bc.pts.append(QPoint(b.x, y));
                                    }
                                }
                                bc.lenX = bc.maxX - bc.minX + 1;
                                bc.lenY = std::max(1, bc.maxY - bc.minY + 1);
                                bc.normCX = (0.5 * (bc.minX + bc.maxX) - fMinX) / fSpanX;
                                bc.normCY = (0.5 * (bc.minY + bc.maxY) - fMinY) / fSpanY;
                                cells.append(std::move(bc));
                            }
                        }
                    }

                    if (cells.isEmpty()) return false;

                    // 3. Выбираем радиальную ячейку (самая верхняя и длинная среди кандидатов)
                    int bestIdx = -1;
                    double bestScore = -1e18;
                    for (int i = 0; i < cells.size(); ++i) {
                        const BinaryCell &c = cells[i];
                        double score = c.lenX * 2.5 - c.normCY * 180.0 + c.normCX * 40.0;
                        if (score > bestScore) {
                            bestScore = score;
                            bestIdx = i;
                        }
                    }
                    if (bestIdx < 0) return false;

                    const BinaryCell &radCell = cells[bestIdx];

                    // 4. Находим острые углы полости: левый (P1) и правый (P2 — самая крайняя правая вершина ячейки)
                    QPoint leftTip  = radCell.pts.first();
                    QPoint rightTip = radCell.pts.first();
                    double minLeftMetric  = 1e18;
                    double maxRightMetric = -1e18;
                    double minAllowedP1X  = fMinX + fSpanX * 0.39;

                    for (const QPoint &pt : radCell.pts) {
                        if (pt.x() >= minAllowedP1X) {
                            double mL = pt.x() + 0.25 * pt.y();
                            if (mL < minLeftMetric) {
                                minLeftMetric = mL;
                                leftTip = pt;
                            }
                        }
                        // Для P2 ищем строго самую правую вершину схождения стенок (без задирания вверх)
                        double mR = double(pt.x());
                        if (mR > maxRightMetric) {
                            maxRightMetric = mR;
                            rightTip = pt;
                        }
                    }

                    // Усредняем Y по всем пикселям самого правого столбца полости (точное острие угла)
                    int rightMaxX = rightTip.x();
                    double sumRightY = 0.0;
                    int cntRightY = 0;
                    for (const QPoint &pt : radCell.pts) {
                        if (pt.x() >= rightMaxX - 1) {
                            sumRightY += pt.y();
                            cntRightY++;
                        }
                    }
                    double exactRightY = (cntRightY > 0) ? (sumRightY / cntRightY) : double(rightTip.y());

                    QPointF p1Al(leftTip.x() - 1.5, leftTip.y());
                    QPointF p2Al(rightMaxX + 1.5, exactRightY);

                    // 5. Субпиксельная доводка P1 и P2 по полутоновой карте alignedRgb (красный канал R)
                    auto refineCornerOnRedMap = [&](const QPointF &startAl, bool isLeftCorner) -> QPointF {
                        int cx = qRound(startAl.x());
                        int cy = qRound(startAl.y());
                        int sr = 4;

                        std::vector<int> rVals;
                        rVals.reserve(169);
                        for (int dy = -6; dy <= 6; ++dy) {
                            int y = cy + dy;
                            if (y < 0 || y >= ah) continue;
                            const QRgb *line = reinterpret_cast<const QRgb *>(rgb.constScanLine(y));
                            for (int dx = -6; dx <= 6; ++dx) {
                                int x = cx + dx;
                                if (x >= 0 && x < aw) rVals.push_back(qRed(line[x]));
                            }
                        }
                        if (rVals.size() < 10) return startAl;
                        std::sort(rVals.begin(), rVals.end());
                        double filmR = std::max(20.0, double(rVals[(rVals.size() * 85) / 100]));

                        double bestScore = -1.0;
                        QPointF bestPt = startAl;

                        for (int dy = -sr; dy <= sr; ++dy) {
                            int y = cy + dy;
                            if (y < 2 || y >= ah - 2) continue;
                            const QRgb *line = reinterpret_cast<const QRgb *>(rgb.constScanLine(y));
                            for (int dx = -sr; dx <= sr; ++dx) {
                                int x = cx + dx;
                                if (x < 2 || x >= aw - 2) continue;
                                if (dx * dx + dy * dy > sr * sr) continue;

                                double dark = std::max(0.0, filmR - qRed(line[x]));
                                if (dark < 4.0) continue;

                                double dirSign = isLeftCorner ? 1.0 : -1.0;
                                const QRgb *lUp = reinterpret_cast<const QRgb *>(rgb.constScanLine(y - 2));
                                const QRgb *lDn = reinterpret_cast<const QRgb *>(rgb.constScanLine(y + 2));
                                int xWall = clampCoord(qRound(x + dirSign * 4.0), 0, aw - 1);

                                double wallUp = std::max(0.0, filmR - qRed(lUp[xWall]));
                                double wallDn = std::max(0.0, filmR - qRed(lDn[xWall]));
                                double prox   = std::exp(-(dx * dx + dy * dy) / 14.0);

                                double score = dark * (1.0 + 0.04 * (wallUp + wallDn)) * prox;
                                if (score > bestScore) {
                                    bestScore = score;
                                    bestPt = QPointF(x, y);
                                }
                            }
                        }
                        return bestPt;
                    };

                    p1Al = refineCornerOnRedMap(p1Al, true);
                    p2Al = refineCornerOnRedMap(p2Al, false);


                    if (std::hypot(p2Al.x() - p1Al.x(), p2Al.y() - p1Al.y()) < 45.0) return false;

                    outRadialBoxOrig << normCrop.toOriginal.map(QPointF(radCell.minX, radCell.minY))
                                     << normCrop.toOriginal.map(QPointF(radCell.maxX, radCell.minY))
                                     << normCrop.toOriginal.map(QPointF(radCell.maxX, radCell.maxY))
                                     << normCrop.toOriginal.map(QPointF(radCell.minX, radCell.maxY));

                    outP1Orig = normCrop.toOriginal.map(p1Al);
                    outP2Orig = normCrop.toOriginal.map(p2Al);
                    return true;
                }

                // =============================================================================
                // ПОЛНЫЙ АВТОПОИСК: Нарезка -> Нормализация -> Поиск P1, P2 -> Расстановка всех меток
                // =============================================================================
                void MainWindow::debugTestRadialAnchorsF6()
                {
                    if (!m_pixmapItem || !m_scene || m_originalImage.isNull()) return;

                    QImage srcRgb = m_pixmapItem->pixmap().toImage().convertToFormat(QImage::Format_RGB32);
                    if (srcRgb.width() < 60 || srcRgb.height() < 60) return;

                    int schemeIdx = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;
                    if (schemeIdx == 0 || schemeIdx == 1) {
                        QMessageBox::information(
                            this,
                            "Автоматическая трассировка",
                            "Автоматическая трассировка на листе доступна только для схем на 7 или 8 меток."
                        );
                        return;
                    }

                    QProgressDialog progress("Поиск крыльев на изображении...", "Отмена", 0, 100, this);
                    progress.setWindowTitle("Автоматическая трассировка");
                    progress.setWindowModality(Qt::WindowModal);
                    progress.setMinimumDuration(120);
                    progress.setValue(5);
                    QApplication::processEvents();
                    if (progress.wasCanceled()) return;

                    // 1. Нарезка общего скана на отдельные крылья
                    QVector<QRect> wingBoxes = detectWingCropsFromSheet(srcRgb);/////////////////////////////////
                    if (wingBoxes.isEmpty()) {
                        progress.setValue(100);
                        setTopConsoleText("Автотрассировка: на изображении не найдено ни одного крыла");
                        return;
                    }

                    progress.setValue(15);
                    QApplication::processEvents();
                    if (progress.wasCanceled()) return;


                    bool needProboscis = currentSchemeHasProboscis();
                    double reqConfThresh = m_autoConfidenceCombo ? m_autoConfidenceCombo->currentData().toDouble() : 0.90;

                    struct ConfirmedWingCandidate {
                        QRect bbox;
                        QPointF p1Orig;
                        QPointF p2Orig;
                    };
                    QVector<ConfirmedWingCandidate> confirmedWings;
                    bool wasCanceled = false;

                    const int totalCrops = wingBoxes.size();
                    for (int idx = 0; idx < totalCrops; ++idx) {
                        if (progress.wasCanceled()) {
                            wasCanceled = true;
                            break;
                        }
                        progress.setLabelText(QString("Поиск крыльев: %1 из %2...").arg(idx + 1).arg(totalCrops));
                        progress.setValue(15 + qRound(40.0 * idx / totalCrops));
                        QApplication::processEvents();

                        const QRect &wbRect = wingBoxes[idx];
                        NormalizedWingCrop normCrop = normalizeAndAlignWingCrop(srcRgb, wbRect);
                        if (!normCrop.valid) continue;

                        QPolygonF radPolyOrig;
                        QPointF p1Orig, p2Orig;
                        if (!findRadialCellBoxInWing(normCrop, radPolyOrig, p1Orig, p2Orig)) continue;

                        confirmedWings.append({ wbRect, p1Orig, p2Orig });
                    }

                    int radFoundCount = confirmedWings.size();

                    pushUndoSnapshot(captureUndoSnapshot());
                    clearMarkerSelection();

                    m_samples.clear();
                    for (MarkerItem *m : m_markers) {
                        if (m) {
                            m_scene->removeItem(m);
                            delete m;
                        }
                    }
                    m_markers.clear();


                    int placedWingsCount = 0;
                    int probFoundCount = 0;


                    for (int idx = 0; idx < confirmedWings.size(); ++idx) {
                        if (progress.wasCanceled()) {
                            wasCanceled = true;
                            break;
                        }

                        progress.setLabelText(QString("Разметка образца %1 из %2...").arg(idx + 1).arg(confirmedWings.size()));
                        progress.setValue(55 + qRound(40.0 * idx / std::max<qsizetype>(1, confirmedWings.size())));
                        QApplication::processEvents();

                        QPointF p1Orig = confirmedWings[idx].p1Orig;
                        QPointF p2Orig = confirmedWings[idx].p2Orig;

                        // 4. Проверяем достоверность и вызываем нативный autoPlaceFromTwoAnchors(p1Scene, p2Scene)
                        QPointF p1Scene = mapImageToScene(p1Orig);
                        QPointF p2Scene = mapImageToScene(p2Orig);
                        QVector<QPointF> scenePts8 = predictWingFromTwoAnchors(p1Scene, p2Scene);
                        if (scenePts8.size() < 8) continue;

                        QVector<QPointF> origPts8(8);
                        for (int k = 0; k < 8; ++k) {
                            origPts8[k] = mapSceneToImage(scenePts8[k]);
                        }

                        QVector<int> weakSlots;
                        double wingConf = evaluateWingPlacementConfidence(srcRgb, origPts8, weakSlots);
                        if (reqConfThresh > 0.01 && wingConf < reqConfThresh) continue;

                        int prevSamplesCount = m_samples.size();
                        m_suppressNoProboscisWarning = true;
                        autoPlaceFromTwoAnchors(p1Scene, p2Scene);
                        m_suppressNoProboscisWarning = false;


                        if (m_samples.size() > prevSamplesCount) {
                            int placedIdx = m_activeSampleForImgAdj;
                            if (placedIdx < 0 || placedIdx >= m_samples.size()) {
                                placedIdx = m_samples.size() - 1;
                            }
                            SampleGroup &grp = m_samples[placedIdx];
                            grp.autoConfidence = wingConf;
                            if (wingConf < 0.90) {
                                grp.needsManualReview = true;
                                QStringList slotNames;
                                for (int sl : weakSlots) slotNames << QString("P%1").arg(sl + 1);
                                grp.lowConfidenceHint = QString("Низкая достоверность авторазметки (%1%)%2 — требуется проверка меток")
                                        .arg(qRound(wingConf * 100.0))
                                        .arg(slotNames.isEmpty() ? "" : QString(" [узлы: %1]").arg(slotNames.join(", ")));
                            }

                            placedWingsCount++;
                            if (needProboscis && grp.activeProbCount() == 2) {
                                probFoundCount++;
                            }
                        }


                    }

                    progress.setValue(100);

                    if (placedWingsCount == 0 && !wasCanceled) {
                        if (reqConfThresh >= 0.89 && radFoundCount > 0) {
                            QMessageBox::warning(
                                this,
                                "Недостаточная достоверность скана",
                                QString("На изображении найдено крыльев: %1, но ни одно из них не прошло порог достоверности ≥ 90%.\n\n"
                                        "Вы можете выбрать уровень достоверности «Средняя (≥ 50%)» или «Низкая (все подряд)» "
                                        "на панели инструментов и проверить проблемные крылья вручную.")
                                .arg(radFoundCount)
                            );
                        }
                    }

                    if (needProboscis && placedWingsCount > 0 && probFoundCount == 0 && !wasCanceled) {
                        QMessageBox::warning(
                            this,
                            "Хоботки не обнаружены",
                            "На изображении рядом с найденными крыльями не обнаружены хоботки.\n\n"
                            "После нажатия «ОК» программа автоматически перейдёт в режим разметки без хоботка."
                        );

                        int curIdx = m_schemeCombo ? m_schemeCombo->currentIndex() : 5;
                        int noProbSchemeIdx = (curIdx == 1) ? 0 : (curIdx == 3) ? 2 : 4;
                        if (m_schemeCombo) {
                            QSignalBlocker b(m_schemeCombo);
                            m_schemeCombo->setCurrentIndex(noProbSchemeIdx);
                        }
                        m_prevSchemeIdx = noProbSchemeIdx;
                        needProboscis = false;
                        m_pendingDpiEstimateMode = 0;

                        for (SampleGroup &grp : m_samples) {
                            ensureSampleSlots(grp);
                        }
                    }

                    setWorkMode(m_workMode);
                    sortSamplesSpatially();
                    rebuildMarkerNumbers();
                    updateGroupList();

                    setFileDirty(true);
                    hideAnalysisTabs();

                    if (m_batchMode == BatchMode::Merge) {
                        syncCurrentPageToMergedData();
                    } else if (m_batchMode == BatchMode::Separate && !m_separateInnerPages.isEmpty()) {
                        syncCurrentInnerPageToSeparateData();
                    }

                    if (m_pendingDpiEstimateMode > 0 && m_imageDpiX <= 0.0) {
                        estimateDpiFromFirstWing(m_pendingDpiEstimateMode == 1);
                    }
                    updateTopConsoleForSample(-1);

                    int reviewNeededCount = 0;
                    for (const SampleGroup &g : m_samples) {
                        if (g.needsManualReview) reviewNeededCount++;
                    }

                    auto declineRu = [](int n, const QString &form1, const QString &form24, const QString &form50) -> QString {
                        int m100 = qAbs(n) % 100;
                        int m10  = qAbs(n) % 10;
                        if (m100 >= 11 && m100 <= 19) return form50;
                        if (m10 == 1) return form1;
                        if (m10 >= 2 && m10 <= 4) return form24;
                        return form50;
                    };

                    int wingsWithoutProb = needProboscis ? (placedWingsCount - probFoundCount) : 0;
                    QString probNote = needProboscis
                            ? QString(", %1: %2").arg(declineRu(probFoundCount, "хоботок", "хоботка", "хоботков")).arg(probFoundCount)
                            : "";
                    if (needProboscis && wingsWithoutProb > 0) {
                        probNote += QString(" | %1 без хоботка — %2")
                                .arg(declineRu(wingsWithoutProb, "крыло", "крыла", "крыльев"))
                                .arg(wingsWithoutProb);
                    }

                    QString reviewNote;
                    if (reviewNeededCount > 0) {
                        const QString sampWord = declineRu(reviewNeededCount, "образец", "образца", "образцов");
                        const QString reqWord  = (reviewNeededCount % 100 != 11 && reviewNeededCount % 10 == 1)
                                ? "требует" : "требуют";
                        reviewNote = QString(" | ВНИМАНИЕ: %1 %2 с достоверностью < 90% %3 проверки")
                                .arg(reviewNeededCount)
                                .arg(sampWord)
                                .arg(reqWord);
                    }
                    QString cancelNote = wasCanceled ? " (прервано пользователем)" : "";

                    setTopConsoleText(QString("Авторазметка завершена%1: найдено %2 — %3, размечено — %4 (%5: %6%7)%8")
                                      .arg(cancelNote)
                                      .arg(declineRu(wingBoxes.size(), "крыло", "крыла", "крыльев"))
                                      .arg(wingBoxes.size())
                                      .arg(placedWingsCount)
                                      .arg(declineRu(m_markers.size(), "метка", "метки", "меток"))
                                      .arg(m_markers.size())
                                      .arg(probNote)
                                      .arg(reviewNote));
                                }

              void MainWindow::startBatchAutoMode(const QStringList &filePaths)
              {
                  int schemeIdx = m_schemeCombo ? m_schemeCombo->currentIndex() : 4;
                  if (schemeIdx == 0 || schemeIdx == 1) {
                      QMessageBox::information(
                          this,
                          "Автоматическая пакетная обработка",
                          "Автоматическая трассировка доступна только для схем на 7 или 8 меток.\n\n"
                          "Выберите соответствующую схему на панели инструментов и повторите запуск."
                      );
                      return;
                  }

                  // 1. Определяем базовый каталог сохранения (если не задан или не существует — запрашиваем у пользователя)
                  QString baseSaveDir = m_lastSaveDir;
                  if (baseSaveDir.isEmpty() || !QDir(baseSaveDir).exists()) {
                      QString startDir = !m_lastOpenDir.isEmpty() && QDir(m_lastOpenDir).exists()
                              ? m_lastOpenDir
                              : QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
                      baseSaveDir = QFileDialog::getExistingDirectory(
                          this,
                          "Выберите каталог для сохранения результатов разметки",
                          startDir,
                          QFileDialog::ShowDirsOnly | QFileDialog::DontUseNativeDialog
                      );
                      if (baseSaveDir.isEmpty()) return;
                      m_lastSaveDir = baseSaveDir;
                      saveSettings();
                  }

                  // 2. Отбираем файлы, для которых доступен графический файл изображения
                  struct BatchAutoItem {
                      QString sourcePath;
                      QString imagePath;
                      QString outFileName;
                      int schemeIndex = 4;
                      double dpiX = 0.0;
                      double dpiY = 0.0;
                      double scale = 1.0;
                      bool fitToWindow = true;
                      int hScroll = 0;
                      int vScroll = 0;
                      QVector<QPointF> existingPoints;
                      SampleImageAdjustments imgAdj;
                  };

                  auto resolveImagePath = [](const QString &baseDir, QString imgPath) -> QString {
                      if (imgPath.isEmpty()) return QString();
                      if (!QFileInfo::exists(imgPath)) {
                          QString fb = baseDir + "/" + QFileInfo(imgPath).fileName();
                          if (QFileInfo::exists(fb)) imgPath = fb;
                      }
                      if (QFileInfo::exists(imgPath) && !QImageReader::imageFormat(imgPath).isEmpty()) {
                          return imgPath;
                      }
                      return QString();
                  };

                  QVector<BatchAutoItem> items;
                  QStringList skippedNames;

                  for (const QString &path : filePaths) {
                      QFileInfo fi(path);
                      const QString baseDir = fi.absolutePath();
                      const QString fileName = fi.fileName();

                      if (path.endsWith(".tps", Qt::CaseInsensitive)) {
                          skippedNames.append(fileName + " (формат TPS не содержит изображения)");
                          continue;
                      }

                      if (path.endsWith(".amp", Qt::CaseInsensitive)) {
                          QFile f(path);
                          if (!f.open(QIODevice::ReadOnly)) {
                              skippedNames.append(fileName + " (ошибка чтения файла)");
                              continue;
                          }
                          QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
                          f.close();
                          if (!doc.isObject()) {
                              skippedNames.append(fileName + " (повреждённый JSON)");
                              continue;
                          }
                          QJsonObject root = doc.object();
                          if (root.value("type").toString() == "merged" || root.contains("pages")) {
                              skippedNames.append(fileName + " (многостраничный склеенный файл)");
                              continue;
                          }

                          QString validImg = resolveImagePath(baseDir, root.value("imagePath").toString());
                          if (validImg.isEmpty()) {
                              skippedNames.append(fileName + " (отсутствует файл изображения)");
                              continue;
                          }

                          BatchAutoItem it;
                          it.sourcePath  = path;
                          it.imagePath   = validImg;
                          it.outFileName = fileName; // для .amp сохраняем исходное имя
                          it.schemeIndex = root.value("schemeIndex").toInt(schemeIdx);
                          if (root.contains("schemeName") && m_schemeCombo) {
                              int foundIdx = m_schemeCombo->findText(root.value("schemeName").toString());
                              if (foundIdx != -1) it.schemeIndex = foundIdx;
                          }
                          if (it.schemeIndex == 0 || it.schemeIndex == 1) it.schemeIndex = schemeIdx;

                          if (root.contains("view") && root.value("view").isObject()) {
                              QJsonObject vo = root.value("view").toObject();
                              it.scale       = vo.value("scale").toDouble(1.0);
                              it.fitToWindow = vo.value("fitToWindow").toBool(true);
                              it.hScroll     = vo.value("hScroll").toInt(0);
                              it.vScroll     = vo.value("vScroll").toInt(0);
                          }
                          for (const QJsonValue &mv : root.value("markers").toArray()) {
                              QJsonObject mo = mv.toObject();
                              it.existingPoints.append(QPointF(mo.value("x").toDouble(), mo.value("y").toDouble()));
                          }
                          items.append(std::move(it));
                          continue;
                      }

                      if (path.endsWith(".aek", Qt::CaseInsensitive)) {
                          QFile f(path);
                          if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
                              skippedNames.append(fileName + " (ошибка чтения AEK)");
                              continue;
                          }
                          QStringList lines;
                          QTextStream in(&f);
                          while (!in.atEnd()) lines.append(in.readLine().trimmed());
                          f.close();
                          if (lines.size() < 9) {
                              skippedNames.append(fileName + " (повреждённый файл AEK)");
                              continue;
                          }

                          QString validImg = resolveImagePath(baseDir, lines[0]);
                          if (validImg.isEmpty()) {
                              skippedNames.append(fileName + " (отсутствует файл изображения)");
                              continue;
                          }

                          BatchAutoItem it;
                          it.sourcePath  = path;
                          it.imagePath   = validImg;
                          it.outFileName = fi.completeBaseName() + ".amp"; // для .aek сохраняем базовое имя с расширением .amp
                          double sc = lines[1].toDouble();
                          if (sc > 0.0) {
                              it.scale = sc / 100.0;
                              it.fitToWindow = false;
                          }
                          int wingPts = lines[4].toInt();
                          bool hasProb = (lines[5].toInt() == 1);
                          if (wingPts == 7) it.schemeIndex = hasProb ? 3 : 2;
                          else if (wingPts == 8) it.schemeIndex = hasProb ? 5 : 4;
                          else it.schemeIndex = schemeIdx;

                          for (int i = 8; i < lines.size(); ++i) {
                              if (lines[i].isEmpty()) continue;
                              const QStringList parts = lines[i].split(QRegularExpression(R"(\s+)"), Qt::SkipEmptyParts);
                              if (parts.size() >= 2) {
                                  bool okX = false, okY = false;
                                  double x = parts[0].toDouble(&okX);
                                  double y = parts[1].toDouble(&okY);
                                  if (okX && okY) it.existingPoints.append(QPointF(x, y));
                              }
                          }
                          items.append(std::move(it));
                          continue;
                      }

                      if (!QImageReader::imageFormat(path).isEmpty()) {
                          BatchAutoItem it;
                          it.sourcePath  = path;
                          it.imagePath   = path;
                          it.outFileName = fi.completeBaseName() + ".amp"; // для графического файла: <имя файла>.amp
                          it.schemeIndex = schemeIdx;
                          items.append(std::move(it));
                      } else {
                          skippedNames.append(fileName + " (неподдерживаемый формат)");
                      }
                  }

                  if (items.isEmpty()) {
                      QMessageBox::warning(
                          this,
                          "Нет файлов для автообработки",
                          "Ни один из выбранных файлов не содержит доступного изображения для автоматической расстановки меток."
                      );
                      return;
                  }

                  // 3. Создаём целевую папку: «разметка <полная дата с годом>»
                  const QString dateStr = QDate::currentDate().toString("dd.MM.yyyy");
                  QString folderName = QString("разметка %1").arg(dateStr);
                  QDir parentDir(baseSaveDir);
                  if (parentDir.exists(folderName)) {
                      folderName = QString("разметка %1 %2").arg(dateStr, QTime::currentTime().toString("HH-mm-ss"));
                  }
                  if (!parentDir.mkpath(folderName)) {
                      QMessageBox::warning(this, "Ошибка создания папки",
                                           "Не удалось создать каталог для сохранения:\n" + parentDir.filePath(folderName));
                      return;
                  }
                  const QString outDirPath = parentDir.filePath(folderName);

                  // 4. Фоновая авторазметка всех файлов с прогресс-баром (без отрисовки каждого файла на экране)
                  QProgressDialog progress("Подготовка к автоматической пакетной обработке...", "Отмена", 0, items.size(), this);
                  progress.setWindowTitle("Автоматическая пакетная обработка");
                  progress.setWindowModality(Qt::WindowModal);
                  progress.setMinimumDuration(0);
                  progress.setValue(0);
                  QApplication::processEvents();

                  // Сохраняем текущее состояние холста на случай, если оно было не пустым, чтобы восстановить в конце
                  QGraphicsPixmapItem *prevPixmapItem = m_pixmapItem;
                  QImage prevOriginalImage = m_originalImage;
                  QImage prevGrayImage = m_cachedGrayImage;
                  SampleImageAdjustments prevImgAdj = m_currentImgAdj;
                  double prevPxMmX = m_pxPerMmX;
                  double prevPxMmY = m_pxPerMmY;

                  QGraphicsPixmapItem batchTempPixmap;
                  m_pixmapItem = &batchTempPixmap;



                  QStringList savedAmpPaths;
                  int processedFilesCount = 0;
                  int totalPlacedSamples = 0;
                  bool wasCanceled = false;
                  double reqConfThresh = m_autoConfidenceCombo ? m_autoConfidenceCombo->currentData().toDouble() : 0.90;

                  auto stepForScheme = [](int idx, int &wingPts, bool &hasProb) {
                      switch (idx) {
                      case 2: wingPts = 7; hasProb = false; return 7;
                      case 3: wingPts = 7; hasProb = true;  return 9;
                      case 4: wingPts = 8; hasProb = false; return 8;
                      case 5: wingPts = 8; hasProb = true;  return 10;
                      default: wingPts = 8; hasProb = false; return 8;
                      }
                  };
                  for (int fIdx = 0; fIdx < items.size(); ++fIdx) {
                      if (progress.wasCanceled()) {
                          wasCanceled = true;
                          break;
                      }

                      BatchAutoItem &it = items[fIdx];
                      int fileProbsFound = 0;
                      progress.setLabelText(QString("Обработка файла %1 из %2: %3")


                                            .arg(fIdx + 1)
                                            .arg(items.size())
                                            .arg(QFileInfo(it.sourcePath).fileName()));
                      progress.setValue(fIdx);
                      QApplication::processEvents();

                      QImage rawImg(it.imagePath);
                      if (rawImg.isNull()) continue;
                      QImage srcRgb = rawImg.convertToFormat(QImage::Format_RGB32);

                      int wingReq = 8;
                      bool needProboscis = false;
                      int step = stepForScheme(it.schemeIndex, wingReq, needProboscis);

                      // Собираем уже существующие полные образцы из .amp / .aek (если файл уже частично размечен)
                      struct FinalSample {
                          QPointF anchor;
                          QVector<QPointF> pts; // все точки образца в координатах изображения (7/8/9/10)
                      };
                      QVector<FinalSample> finalSamples;

                      int existingFullGroups = it.existingPoints.size() / step;
                      for (int g = 0; g < existingFullGroups; ++g) {
                          FinalSample fs;
                          fs.pts.reserve(step);
                          QPointF sum(0.0, 0.0);
                          for (int k = 0; k < step; ++k) {
                              QPointF pt = it.existingPoints[g * step + k];
                              fs.pts.append(pt);
                              if (k < wingReq) sum += pt;
                          }
                          fs.anchor = sum / std::max(1, wingReq);
                          finalSamples.append(std::move(fs));
                      }

                      // Подключаем во временный невидимый QGraphicsPixmapItem для работы predictWingFromTwoAnchors / detectSingleProboscisForWing
                      batchTempPixmap.setPixmap(QPixmap::fromImage(rawImg));
                      m_originalImage = rawImg;
                      m_cachedGrayImage = rawImg.convertToFormat(QImage::Format_Grayscale8);
                      m_currentImgAdj = SampleImageAdjustments();

                      if (rawImg.dotsPerMeterX() > 0 && rawImg.dotsPerMeterY() > 0) {
                          double dx = rawImg.dotsPerMeterX() * 0.0254;
                          double dy = rawImg.dotsPerMeterY() * 0.0254;
                          if (!(qRound(dx) == 96 && qRound(dy) == 96)) {
                              m_pxPerMmX = dx / 25.4;
                              m_pxPerMmY = dy / 25.4;
                          }
                      }

                      // Нарезаем лист на отдельные крылья и доразмечаем те, которых ещё нет в finalSamples
                      QVector<QRect> wingBoxes = detectWingCropsFromSheet(srcRgb);
                      for (const QRect &wbRect : wingBoxes) {
                          if (progress.wasCanceled()) {
                              wasCanceled = true;
                              break;
                          }
                          QApplication::processEvents();

                          NormalizedWingCrop normCrop = normalizeAndAlignWingCrop(srcRgb, wbRect);
                          if (!normCrop.valid) continue;

                          QPolygonF radPolyOrig;
                          QPointF p1Orig, p2Orig;
                          if (!findRadialCellBoxInWing(normCrop, radPolyOrig, p1Orig, p2Orig)) continue;

                          // Проверяем, не размечено ли уже это крыло в загруженном .amp/.aek
                          bool alreadyDigitized = false;
                          double radSpan = std::max(45.0, std::hypot(p2Orig.x() - p1Orig.x(), p2Orig.y() - p1Orig.y()));
                          for (const FinalSample &ex : finalSamples) {
                              if (ex.pts.size() >= 2) {
                                  double d1 = std::hypot(ex.pts[0].x() - p1Orig.x(), ex.pts[0].y() - p1Orig.y());
                                  double d2 = std::hypot(ex.pts[1].x() - p2Orig.x(), ex.pts[1].y() - p2Orig.y());
                                  if (d1 < radSpan * 0.35 && d2 < radSpan * 0.35) {
                                      alreadyDigitized = true;
                                      break;
                                  }
                              }
                          }
                          if (alreadyDigitized) continue;

                          QVector<QPointF> origPts8 = predictWingFromTwoAnchors(p1Orig, p2Orig);
                          if (origPts8.size() < 8) continue;

                          const double rawLen12 = std::hypot(p2Orig.x() - p1Orig.x(), p2Orig.y() - p1Orig.y());
                          for (int k = 2; k < 8; ++k) {
                              const RefinedPoint rp = refineDarkStructure(origPts8[k], WingGeom::kRefineR, rawLen12);
                              origPts8[k] = rp.imgPos;
                          }

                          QVector<int> weakSlots;
                          double wingConf = evaluateWingPlacementConfidence(srcRgb, origPts8, weakSlots);
                          if (reqConfThresh > 0.01 && wingConf < reqConfThresh) continue;

                          QVector<QPointF> wingSlots;
                          if (wingReq == 7) {
                              wingSlots << origPts8[0] << origPts8[1] << origPts8[2]
                                        << origPts8[4] << origPts8[5] << origPts8[6] << origPts8[7];
                          } else {
                              wingSlots = origPts8;
                          }

                          FinalSample fs;
                          fs.pts = wingSlots;
                          QPointF sum(0.0, 0.0);
                          for (const QPointF &pt : wingSlots) sum += pt;
                          fs.anchor = sum / std::max<qsizetype>(1, wingSlots.size());

                          if (needProboscis) {
                              QPointF probStart, probEnd;
                              int probPx = 0;
                              if (detectSingleProboscisForWing(origPts8, probStart, probEnd, probPx)) {
                                  const QPointF probAxis = probEnd - probStart;
                                  if (std::hypot(probAxis.x(), probAxis.y()) > 1e-6) {
                                      const RefinedPoint rA = refineProboscisTipImg(probStart, -probAxis,
                                                                                    WingGeom::kTipSearchMm, rawLen12);
                                      const RefinedPoint rB = refineProboscisTipImg(probEnd, probAxis,
                                                                                    WingGeom::kTipSearchMm, rawLen12);
                                      if (rA.refined) probStart = rA.imgPos;
                                      if (rB.refined) probEnd   = rB.imgPos;
                                  }
                                  fs.pts << probStart << probEnd;
                                  fileProbsFound++;
                              }
                          }

                          finalSamples.append(std::move(fs));
                      }

                      // Пространственная сортировка образцов (по столбцам слева направо, сверху вниз)
                      if (finalSamples.size() >= 2) {
                          double avgSpanX = 0.0;
                          int spanSamples = 0;
                          for (const FinalSample &fs : finalSamples) {
                              double minX = 1e18, maxX = -1e18;
                              int lim = std::min<int>(wingReq, fs.pts.size());
                              for (int k = 0; k < lim; ++k) {
                                  minX = qMin(minX, fs.pts[k].x());
                                  maxX = qMax(maxX, fs.pts[k].x());
                              }
                              if (lim >= 2 && (maxX - minX) > 20.0) {
                                  avgSpanX += (maxX - minX);
                                  ++spanSamples;
                              }
                          }
                          double colThresh = (spanSamples > 0)
                                  ? qMax(180.0, (avgSpanX / spanSamples) * 1.4)
                                  : 350.0;
                          std::stable_sort(finalSamples.begin(), finalSamples.end(), [&](const FinalSample &a, const FinalSample &b) {
                              if (qAbs(a.anchor.x() - b.anchor.x()) > colThresh) {
                                  return a.anchor.x() < b.anchor.x();
                              }
                              return a.anchor.y() < b.anchor.y();
                          });
                      }


                      // Если на этом листе хоботки не обнаружены — сохраняем файл в схеме без хоботка без прерывания цикла
                      if (needProboscis && !finalSamples.isEmpty() && fileProbsFound == 0) {
                          it.schemeIndex = (it.schemeIndex == 3) ? 2 : 4;
                      }

                      // Формируем JSON-файл .amp и записываем в созданную папку
                      QJsonObject root;

                      root["version"] = 1;
                      root["type"] = "single";
                      root["imagePath"] = it.imagePath;
                      root["schemeIndex"] = it.schemeIndex;
                      if (m_schemeCombo && it.schemeIndex >= 0 && it.schemeIndex < m_schemeCombo->count()) {
                          root["schemeName"] = m_schemeCombo->itemText(it.schemeIndex);
                      }

                      QJsonObject viewObj;
                      viewObj["scale"] = it.scale;
                      viewObj["panOffsetX"] = 0.0;
                      viewObj["panOffsetY"] = 0.0;
                      viewObj["fitToWindow"] = it.fitToWindow;
                      viewObj["hScroll"] = it.hScroll;
                      viewObj["vScroll"] = it.vScroll;
                      root["view"] = viewObj;

                      QJsonObject styleObj;
                      styleObj["radius"] = m_markerRadius;
                      styleObj["fontSize"] = m_markerFontSize;
                      styleObj["offsetX"] = m_markerOffsetX;
                      styleObj["offsetY"] = m_markerOffsetY;
                      styleObj["shape"] = m_markerShape;
                      styleObj["penWidth"] = m_markerPenWidth;
                      styleObj["normalColor"] = m_markerNormalColor.name();
                      styleObj["selectedColor"] = m_markerSelectedColor.name();
                      styleObj["normalTextColor"] = m_markerNormalTextColor.name();
                      styleObj["selectedTextColor"] = m_markerSelectedTextColor.name();
                      root["markerStyle"] = styleObj;

                      QJsonArray markersArray;
                      int mNum = 1;
                      for (const FinalSample &fs : finalSamples) {
                          for (const QPointF &pt : fs.pts) {
                              QJsonObject mObj;
                              mObj["number"] = mNum++;
                              mObj["x"] = pt.x();
                              mObj["y"] = pt.y();
                              markersArray.append(mObj);
                          }
                      }
                      root["markers"] = markersArray;

                      const QString outAmpPath = QDir(outDirPath).filePath(it.outFileName);
                      QFile outFile(outAmpPath);
                      if (outFile.open(QIODevice::WriteOnly)) {
                          outFile.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
                          outFile.close();
                          savedAmpPaths.append(outAmpPath);
                          processedFilesCount++;
                          totalPlacedSamples += finalSamples.size();
                      }
                  }

                  // Восстанавливаем указатели сцены перед финальным сообщением
                  m_pixmapItem = prevPixmapItem;
                  m_originalImage = prevOriginalImage;
                  m_cachedGrayImage = prevGrayImage;
                  m_currentImgAdj = prevImgAdj;
                  m_pxPerMmX = prevPxMmX;
                  m_pxPerMmY = prevPxMmY;


                  progress.setValue(items.size());

                  auto declineRu = [](int n, const QString &form1, const QString &form24, const QString &form50) -> QString {
                      int m100 = qAbs(n) % 100;
                      int m10  = qAbs(n) % 10;
                      if (m100 >= 11 && m100 <= 19) return form50;
                      if (m10 == 1) return form1;
                      if (m10 >= 2 && m10 <= 4) return form24;
                      return form50;
                  };

                  const QString fileVerb = (processedFilesCount % 100 != 11 && processedFilesCount % 10 == 1)
                          ? "обработан" : "обработано";
                  const QString fileWord = declineRu(processedFilesCount, "файл", "файла", "файлов");
                  const QString sampWord = declineRu(totalPlacedSamples, "образец", "образца", "образцов");

                  QString summaryMsg = QString("Автоматически %1 %2 %3 (размечено %4: %5).\n\n"
                                               "Результаты сохранены в папке:\n%6")
                          .arg(fileVerb)
                          .arg(processedFilesCount)
                          .arg(fileWord)
                          .arg(sampWord)
                          .arg(totalPlacedSamples)
                          .arg(QDir::toNativeSeparators(outDirPath));


                  if (!skippedNames.isEmpty()) {
                      summaryMsg += QString("\n\nПропущены файлы без изображения (%1):\n• %2")
                              .arg(skippedNames.size())
                              .arg(skippedNames.join("\n• "));
                  }
                  if (savedAmpPaths.isEmpty()) {
                      QMessageBox::information(this, "Автоматическая пакетная обработка завершена", summaryMsg);
                      return;
                  }

                  summaryMsg += "\n\nОткрыть сохраненные файлы для просмотра?";

                  QMessageBox msgBox(this);
                  msgBox.setWindowTitle("Автоматическая пакетная обработка завершена");
                  msgBox.setIcon(QMessageBox::Information);
                  msgBox.setText(summaryMsg);
                  QPushButton *yesBtn = msgBox.addButton("Да", QMessageBox::AcceptRole);
                  QPushButton *noBtn  = msgBox.addButton("Нет", QMessageBox::RejectRole);
                  msgBox.setDefaultButton(yesBtn);
                  msgBox.exec();

                  if (msgBox.clickedButton() == yesBtn) {
                      if (savedAmpPaths.size() == 1) {
                          m_batchMode = BatchMode::Single;
                          loadAmpFromPath(savedAmpPaths.first());
                      } else {
                          startSeparateMode(savedAmpPaths);
                      }
                  }
                  Q_UNUSED(noBtn);
              }
              void MainWindow::focusOnSample(int localIdx)
              {
                  if (!m_pixmapItem || !m_view || localIdx < 0 || localIdx >= m_samples.size()) return;

                  const SampleGroup &grp = m_samples[localIdx];
                  QVector<QPointF> allPts;
                  for (MarkerItem *m : grp.wingMarkers) {
                      if (m) allPts.append(m->pos());
                  }
                  for (MarkerItem *m : grp.probMarkers) {
                      if (m) allPts.append(m->pos());
                  }
                  if (allPts.isEmpty()) return;

                  // 1. Собираем полный габаритный прямоугольник образца (крыло + хоботок)
                  double minX = 1e18, maxX = -1e18, minY = 1e18, maxY = -1e18;
                  for (const QPointF &pt : allPts) {
                      minX = qMin(minX, pt.x());
                      maxX = qMax(maxX, pt.x());
                      minY = qMin(minY, pt.y());
                      maxY = qMax(maxY, pt.y());
                  }
                  if (!grp.wingContour.isEmpty()) {
                      QRectF wc = grp.wingContour.boundingRect();
                      minX = qMin(minX, wc.left());  maxX = qMax(maxX, wc.right());
                      minY = qMin(minY, wc.top());   maxY = qMax(maxY, wc.bottom());
                  }
                  if (!grp.probContour.isEmpty()) {
                      QRectF pc = grp.probContour.boundingRect();
                      minX = qMin(minX, pc.left());  maxX = qMax(maxX, pc.right());
                      minY = qMin(minY, pc.top());   maxY = qMax(maxY, pc.bottom());
                  }

                  QRectF sampleBounds(QPointF(minX, minY), QPointF(maxX, maxY));
                  double padX = qMax(55.0, sampleBounds.width() * 0.16);
                  double padY = qMax(55.0, sampleBounds.height() * 0.16);
                  sampleBounds.adjust(-padX, -padY, padX, padY);

                  // 2. Если лист был открыт целиком («По окну»), автоматически масштабируем под весь образец (включая хоботок)
                  if (m_fitToWindow && m_view->viewport()) {
                      QSizeF vpSize = m_view->viewport()->size();
                      if (!vpSize.isEmpty() && sampleBounds.width() > 10.0 && sampleBounds.height() > 10.0) {
                          double targetScale = qMin(vpSize.width() / sampleBounds.width(),
                                                    vpSize.height() / sampleBounds.height());
                          QRectF imgRect = m_pixmapItem->sceneBoundingRect();
                          double fitScale = (!imgRect.isEmpty())
                                  ? qMin(vpSize.width() / imgRect.width(), vpSize.height() / imgRect.height())
                                  : 0.05;
                          double minScale = qMin(fitScale, 1.0);

                          m_scale = qBound(minScale, targetScale, 15.0);
                          m_fitToWindow = false;
                          applyTransform();
                          updateZoomActions();
                          centerOnClamped(sampleBounds.center());
                          return;
                      }
                  }

                  // Если масштаб уже был задан пользователем вручную — просто центрируем образец на экране
                  m_fitToWindow = false;
                  centerOnClamped(sampleBounds.center());
              }

              void MainWindow::applyLoadedFileView(bool hasCustomScale, double customScale,
                                                   int hScroll, int vScroll, int pageStartSampleIdx)
              {
                  if (!m_pixmapItem || !m_view) return;

                  // Вариант 0: Весь лист
                  if (m_loadViewBehavior == 0 || m_samples.isEmpty()) {
                      resetZoom();
                      if (!m_samples.isEmpty()) {
                          m_isFileLoadSummaryActive = true;
                          if (m_groupList) {
                              m_groupList->clearSelection();
                              m_groupList->setCurrentRow(-1);
                          }
                          updateGroupListHighlights();
                          showLoadedFileSummaryInTopConsole();
                      } else {
                          m_isFileLoadSummaryActive = false;
                          updateTopConsoleIdleStatus();
                      }
                      Q_UNUSED(hasCustomScale);
                      Q_UNUSED(customScale);
                      Q_UNUSED(hScroll);
                      Q_UNUSED(vScroll);
                      Q_UNUSED(pageStartSampleIdx);
                      return;
                  }

                  m_isFileLoadSummaryActive = false;
                  updateGroupListHighlights();

                  // Вариант 1: Первый образец (0), Вариант 2: Последний образец (m_samples.size() - 1)

                  int targetLocalIdx = (m_loadViewBehavior == 1) ? 0 : (m_samples.size() - 1);
                  int targetRow = pageStartSampleIdx + targetLocalIdx;
                  if (m_groupList && targetRow >= 0 && targetRow < m_groupList->count()) {
                      m_groupList->setCurrentRow(targetRow);
                      m_groupList->scrollToItem(m_groupList->item(targetRow));
                  }

                  auto getSampleCenterPt = [&](int localIdx, QPointF &outPt) -> bool {
                      if (localIdx < 0 || localIdx >= m_samples.size()) return false;
                      const SampleGroup &grp = m_samples[localIdx];
                      int p6Slot = (grp.wingMarkers.size() == 3) ? 1
                                 : (grp.wingMarkers.size() == 7) ? 4 : 5;
                      if (p6Slot < grp.wingMarkers.size() && grp.wingMarkers[p6Slot]) {
                          outPt = grp.wingMarkers[p6Slot]->pos();
                          return true;
                      }
                      for (MarkerItem *m : grp.wingMarkers) {
                          if (m) { outPt = m->pos(); return true; }
                      }
                      for (MarkerItem *m : grp.probMarkers) {
                          if (m) { outPt = m->pos(); return true; }
                      }
                      return false;
                  };

                  if (hasCustomScale && customScale > 0.0) {
                      m_fitToWindow = false;
                      m_scale = qBound(0.05, customScale, 15.0);
                      applyTransform();
                      updateZoomActions();

                      QPointF focusPt;
                      if (getSampleCenterPt(targetLocalIdx, focusPt)) {
                          centerOnClamped(focusPt);
                          QTimer::singleShot(0, this, [this, focusPt, targetLocalIdx]() {
                              if (m_pixmapItem && m_view) centerOnClamped(focusPt);
                              updateTopConsoleForSample(targetLocalIdx);
                              updateCanvasNavButtons();
                          });
                      }
                  } else {
                      resetZoom();
                      QTimer::singleShot(0, this, [this, targetLocalIdx]() {
                          if (m_pixmapItem && targetLocalIdx >= 0 && targetLocalIdx < m_samples.size()) {
                              focusOnSample(targetLocalIdx);
                              updateTopConsoleForSample(targetLocalIdx);
                          }
                          updateCanvasNavButtons();
                      });
                  }
              }



              bool MainWindow::detectSingleProboscisForWing(const QVector<QPointF> &wingPts8Scene,
                                                            QPointF &outStartScene,
                                                            QPointF &outEndScene,
                                                            int &outPixels)
              {
                  outPixels = 0;
                  if (!m_pixmapItem || m_originalImage.isNull() || wingPts8Scene.size() < 8) return false;

                  QImage srcRgb = m_pixmapItem->pixmap().toImage().convertToFormat(QImage::Format_RGB32);
                  const int w = srcRgb.width();
                  const int h = srcRgb.height();
                  if (w < 60 || h < 60) return false;

                  // 1. Координаты и базис текущего крыла на исходном снимке
                  QVector<QPointF> wImg(8);
                  for (int i = 0; i < 8; ++i) {
                      wImg[i] = mapSceneToImage(wingPts8Scene[i]);
                  }
                  const QPointF p1 = wImg[0];
                  const QPointF p2 = wImg[1];
                  const QPointF v12 = p2 - p1;
                  const double len12 = std::hypot(v12.x(), v12.y());
                  if (len12 < mmToPx(WingGeom::kMinBaseMm, len12)) return false;

                  const QPointF ex = v12 / len12;
                  QPointF ey(-ex.y(), ex.x());
                  if (QPointF::dotProduct(wImg[7] - p1, ey) < 0.0) {
                      ey = -ey; // ey всегда смотрит от костального края через диск крыла в сторону хоботка
                  }

                  QPointF wingCenter(0.0, 0.0);
                  for (int i = 0; i < 8; ++i) wingCenter += wImg[i];
                  wingCenter /= 8.0;

                  // 2. Карта поглощения хитина (0.65 * B + 0.35 * G) и адаптивный локальный фон листа
                  std::vector<int> chitin(size_t(w) * h, 0);
                  std::vector<int> integral(size_t(w + 1) * (h + 1), 0);
                  std::vector<int> bgSamples;
                  bgSamples.reserve((w / 4) * (h / 4));

                  for (int y = 0; y < h; ++y) {
                      const QRgb *line = reinterpret_cast<const QRgb *>(srcRgb.constScanLine(y));
                      int rowSum = 0;
                      for (int x = 0; x < w; ++x) {
                          QRgb px = line[x];
                          int val = qBound(0, qRound(0.65 * qBlue(px) + 0.35 * qGreen(px)), 255);
                          chitin[size_t(y) * w + x] = val;
                          rowSum += val;
                          integral[size_t(y + 1) * (w + 1) + (x + 1)] = integral[size_t(y) * (w + 1) + (x + 1)] + rowSum;
                          if ((x & 3) == 0 && (y & 3) == 0) bgSamples.push_back(val);
                      }
                  }

                  int sheetBg = 242;
                  if (!bgSamples.empty()) {
                      std::sort(bgSamples.begin(), bgSamples.end());
                      sheetBg = bgSamples[qBound<size_t>(0, (bgSamples.size() * 82) / 100, bgSamples.size() - 1)];
                  }

                  const int bgR = qBound(24, qRound(len12 * 0.35), 110);
                  std::vector<uint8_t> wingVeinMask(size_t(w) * h, 0);
                  std::vector<uint8_t> probCoreMask(size_t(w) * h, 0);
                  std::vector<uint8_t> probSoftMask(size_t(w) * h, 0);

                  for (int y = 1; y < h - 1; ++y) {
                      int y1 = std::max(0, y - bgR), y2 = std::min(h - 1, y + bgR);
                      for (int x = 1; x < w - 1; ++x) {
                          int x1 = std::max(0, x - bgR), x2 = std::min(w - 1, x + bgR);
                          int area = (x2 - x1 + 1) * (y2 - y1 + 1);
                          int sum = integral[size_t(y2 + 1) * (w + 1) + (x2 + 1)]
                                  - integral[size_t(y1) * (w + 1) + (x2 + 1)]
                                  - integral[size_t(y2 + 1) * (w + 1) + x1]
                                  + integral[size_t(y1) * (w + 1) + x1];
                          int locBg = std::max(sheetBg - 22, sum / area);
                          int drop = locBg - chitin[size_t(y) * w + x];

                          if (drop >= 14) wingVeinMask[size_t(y) * w + x] = 1;
                          if (drop >= 30) probCoreMask[size_t(y) * w + x] = 1;
                          if (drop >= 16) probSoftMask[size_t(y) * w + x] = 1;
                      }
                  }

                  // 3. НАХОДИМ ТОЧНУЮ МАСКУ ТЕКУЩЕГО КРЫЛА (заливка жилок прямо из P1..P8 + заливка внутренних ячеек)
                  std::vector<uint8_t> currentWingMask(size_t(w) * h, 0);
                  std::vector<int> q;
                  const int dx8[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
                  const int dy8[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };
                  const int seedR = std::max(4, qRound(len12 * 0.05));

                  // Засеваем поиск строго по известным точкам крыла P1..P8
                  for (int k = 0; k < 8; ++k) {
                      int cx = qRound(wImg[k].x());
                      int cy = qRound(wImg[k].y());
                      for (int dy = -seedR; dy <= seedR; ++dy) {
                          int ny = cy + dy;
                          if (ny < 1 || ny >= h - 1) continue;
                          for (int dx = -seedR; dx <= seedR; ++dx) {
                              int nx = cx + dx;
                              if (nx < 1 || nx >= w - 1) continue;
                              int idx = ny * w + nx;
                              if (wingVeinMask[idx] && !currentWingMask[idx]) {
                                  currentWingMask[idx] = 1;
                                  q.push_back(idx);
                              }
                          }
                      }
                  }

                  // Выращиваем всю связную сеть жилок текущего крыла (шаг 2 px перешагивает микроразрывы в жилках)
                  const double maxWingDist = len12 * 1.65;
                  for (size_t head = 0; head < q.size(); ++head) {
                      int cur = q[head];
                      int cx = cur % w, cy = cur / w;
                      for (int dy = -2; dy <= 2; ++dy) {
                          int ny = cy + dy;
                          if (ny < 1 || ny >= h - 1) continue;
                          for (int dx = -2; dx <= 2; ++dx) {
                              int nx = cx + dx;
                              if (nx < 1 || nx >= w - 1) continue;
                              int nIdx = ny * w + nx;
                              if (currentWingMask[nIdx] || !wingVeinMask[nIdx]) continue;
                              if (std::hypot(nx - wingCenter.x(), ny - wingCenter.y()) > maxWingDist) continue;
                              currentWingMask[nIdx] = 1;
                              q.push_back(nIdx);
                          }
                      }
                  }

                  // Заполняем внутренние ячейки мембраны крыла и расширяем силуэт на 0.03 * len12 (стираем всю кромку крыла)
                  if (!q.empty()) {
                      int wMinX = w, wMaxX = 0, wMinY = h, wMaxY = 0;
                      for (int idx : q) {
                          wMinX = std::min(wMinX, idx % w); wMaxX = std::max(wMaxX, idx % w);
                          wMinY = std::min(wMinY, idx / w); wMaxY = std::max(wMaxY, idx / w);
                      }
                      int pad = std::max(6, qRound(len12 * 0.04));
                      int rx0 = std::max(0, wMinX - pad), rx1 = std::min(w - 1, wMaxX + pad);
                      int ry0 = std::max(0, wMinY - pad), ry1 = std::min(h - 1, wMaxY + pad);
                      int rw = rx1 - rx0 + 1, rh = ry1 - ry0 + 1;

                      std::vector<uint8_t> outside(size_t(rw) * rh, 0);
                      std::vector<int> fq;
                      const int fdx[4] = { 1, -1, 0, 0 };
                      const int fdy[4] = { 0, 0, 1, -1 };

                      for (int x = 0; x < rw; ++x) {
                          if (!currentWingMask[size_t(ry0) * w + (rx0 + x)]) { outside[x] = 1; fq.push_back(x); }
                          int b = (rh - 1) * rw + x;
                          if (!currentWingMask[size_t(ry1) * w + (rx0 + x)]) { outside[b] = 1; fq.push_back(b); }
                      }
                      for (int y = 0; y < rh; ++y) {
                          int l = y * rw;
                          if (!currentWingMask[size_t(ry0 + y) * w + rx0] && !outside[l]) { outside[l] = 1; fq.push_back(l); }
                          int r = y * rw + (rw - 1);
                          if (!currentWingMask[size_t(ry0 + y) * w + rx1] && !outside[r]) { outside[r] = 1; fq.push_back(r); }
                      }
                      for (size_t head = 0; head < fq.size(); ++head) {
                          int cur = fq[head];
                          int lx = cur % rw, ly = cur / rw;
                          for (int d = 0; d < 4; ++d) {
                              int nx = lx + fdx[d], ny = ly + fdy[d];
                              if (nx >= 0 && nx < rw && ny >= 0 && ny < rh) {
                                  int nIdx = ny * rw + nx;
                                  if (!outside[nIdx] && !currentWingMask[size_t(ry0 + ny) * w + (rx0 + nx)]) {
                                      outside[nIdx] = 1;
                                      fq.push_back(nIdx);
                                  }
                              }
                          }
                      }

                      int haloR = std::max(3, qRound(len12 * 0.03));
                      for (int ly = 0; ly < rh; ++ly) {
                          for (int lx = 0; lx < rw; ++lx) {
                              if (outside[ly * rw + lx]) continue;
                              for (int dy = -haloR; dy <= haloR; ++dy) {
                                  int gy = ry0 + ly + dy;
                                  if (gy < 0 || gy >= h) continue;
                                  for (int dx = -haloR; dx <= haloR; ++dx) {
                                      int gx = rx0 + lx + dx;
                                      if (gx >= 0 && gx < w) currentWingMask[size_t(gy) * w + gx] = 1;
                                  }
                              }
                          }
                      }
                  }

                  // 4. Вычитаем текущее крыло из карты и собираем все оставшиеся объекты под ним
                  const int bridgeR = std::max(1, qRound(len12 * 0.008));
                  std::vector<uint8_t> bridged(size_t(w) * h, 0);
                  for (int y = bridgeR; y < h - bridgeR; ++y) {
                      for (int x = bridgeR; x < w - bridgeR; ++x) {
                          int idx = y * w + x;
                          if (!probCoreMask[idx] || currentWingMask[idx]) continue;
                          for (int dy = -bridgeR; dy <= bridgeR; ++dy) {
                              for (int dx = -bridgeR; dx <= bridgeR; ++dx) {
                                  int nIdx = (y + dy) * w + (x + dx);
                                  if (!currentWingMask[nIdx]) bridged[nIdx] = 1;
                              }
                          }
                      }
                  }

                  struct CandidateObj {
                      QVector<int> corePixels;
                      QPointF center;
                      QPointF axisDir;
                      double length = 0.0;
                      double width = 0.0;
                      double downDist = 0.0;
                      bool isWing = false;
                  };
                  QVector<CandidateObj> candidatesBelow;
                  std::vector<uint8_t> vis(size_t(w) * h, 0);
                  std::vector<int> stack;
                  const double minArea = std::max(80.0, 0.014 * len12 * len12);



                  for (int y = 2; y < h - 2; ++y) {
                      for (int x = 2; x < w - 2; ++x) {
                          int sIdx = y * w + x;
                          if (!bridged[sIdx] || vis[sIdx]) continue;

                          std::vector<int> comp;
                          stack.clear();
                          stack.push_back(sIdx);
                          vis[sIdx] = 1;
                          int minX = x, maxX = x, minY = y, maxY = y;

                          while (!stack.empty()) {
                              int cur = stack.back();
                              stack.pop_back();
                              comp.push_back(cur);
                              int cx = cur % w, cy = cur / w;
                              minX = std::min(minX, cx); maxX = std::max(maxX, cx);
                              minY = std::min(minY, cy); maxY = std::max(maxY, cy);

                              for (int d = 0; d < 8; ++d) {
                                  int nx = cx + dx8[d], ny = cy + dy8[d];
                                  if (nx >= 1 && nx < w - 1 && ny >= 1 && ny < h - 1) {
                                      int nIdx = ny * w + nx;
                                      if (bridged[nIdx] && !vis[nIdx]) {
                                          vis[nIdx] = 1;
                                          stack.push_back(nIdx);
                                      }
                                  }
                              }
                          }

                          if (comp.size() < minArea) continue;
                          if (minX <= 2 || minY <= 2 || maxX >= w - 3 || maxY >= h - 3) continue;

                          double m00 = comp.size(), m10 = 0.0, m01 = 0.0;
                          for (int idx : comp) { m10 += (idx % w); m01 += (idx / w); }
                          double cx = m10 / m00, cy = m01 / m00;

                          // Проверяем, что объект находится ниже крыла (в направлении ey) и в его колонне по X
                          QPointF rel = QPointF(cx, cy) - wingCenter;
                          double alongX = QPointF::dotProduct(rel, ex);
                          double downY  = QPointF::dotProduct(rel, ey);
                          if (downY <= len12 * 0.15) continue;
                          if (std::abs(alongX) > len12 * 1.25) continue;

                          double mu20 = 0.0, mu02 = 0.0, mu11 = 0.0;
                          for (int idx : comp) {
                              double dx = (idx % w) - cx, dy = (idx / w) - cy;
                              mu20 += dx * dx; mu02 += dy * dy; mu11 += dx * dy;
                          }
                          double theta = 0.5 * std::atan2(2.0 * mu11, mu20 - mu02);
                          double ux = std::cos(theta), uy = std::sin(theta);
                          double vx = -uy, vy = ux;

                          double minU = 1e18, maxU = -1e18, minV = 1e18, maxV = -1e18;
                          for (int idx : comp) {
                              double dx = (idx % w) - cx, dy = (idx / w) - cy;
                              double pu = dx * ux + dy * uy, pv = dx * vx + dy * vy;
                              minU = std::min(minU, pu); maxU = std::max(maxU, pu);
                              minV = std::min(minV, pv); maxV = std::max(maxV, pv);
                          }

                          double objLen = maxU - minU;
                          double objWid = std::max(1.0, maxV - minV);
                          double aspect = objLen / objWid;


                          // Широкий объект — это следующее нижележащее крыло
                          bool isAnotherWing = (objWid > len12 * 0.34) && (aspect < 3.8);
                          if (!isAnotherWing && (objLen < len12 * 0.42 || objWid < len12 * 0.035 || aspect < 2.2)) continue;

                          CandidateObj obj;
                          obj.center   = QPointF(cx, cy);
                          obj.axisDir  = QPointF(ux, uy);
                          obj.length   = objLen;
                          obj.width    = objWid;
                          obj.downDist = downY;
                          obj.isWing   = isAnotherWing;
                          obj.corePixels.reserve(int(comp.size()));
                          for (int idx : comp) obj.corePixels.append(idx);
                          candidatesBelow.append(std::move(obj));
                      }
                  }

                  if (candidatesBelow.isEmpty()) return false;

                  // 5. Сортируем объекты сверху вниз по расстоянию от текущего крыла:
                  //    если первым встретилось следующее крыло — значит, у нашего крыла хоботка нет!
                  std::sort(candidatesBelow.begin(), candidatesBelow.end(),
                            [](const CandidateObj &a, const CandidateObj &b) { return a.downDist < b.downDist; });

                  if (candidatesBelow.first().isWing) {
                      return false;
                  }

                  const CandidateObj &chosen = candidatesBelow.first();

                  // 6. Дотягиваем кончики найденного хоботка по probSoftMask (захватываем тонкую глоссу)
                  std::vector<uint8_t> grown(size_t(w) * h, 0);
                  QVector<int> fullPixels;
                  fullPixels.reserve(chosen.corePixels.size() * 2);
                  QVector<int> gQueue;
                  gQueue.reserve(chosen.corePixels.size() * 2);

                  for (int idx : chosen.corePixels) {
                      if (!grown[idx] && !currentWingMask[idx]) {
                          grown[idx] = 1;
                          fullPixels.append(idx);
                          gQueue.append(idx);
                      }
                  }

                  const QPointF dir = chosen.axisDir;
                  const QPointF norm(-dir.y(), dir.x());
                  const double maxPerpDist  = std::max(mmToPx(0.22, len12), chosen.width * 0.65);
                  const double maxAlongDist = chosen.length * 0.85;
                  const int growRad = std::max(1, qRound(mmToPx(0.025, len12)));

                  for (int head = 0; head < gQueue.size(); ++head) {
                      int cur = gQueue[head];
                      int cx = cur % w, cy = cur / w;
                      for (int dy = -growRad; dy <= growRad; ++dy) {
                          int ny = cy + dy;
                          if (ny < 1 || ny >= h - 1) continue;
                          for (int dx = -growRad; dx <= growRad; ++dx) {
                              int nx = cx + dx;
                              if (nx < 1 || nx >= w - 1) continue;
                              int nIdx = ny * w + nx;
                              if (grown[nIdx] || !probSoftMask[nIdx] || currentWingMask[nIdx]) continue;

                              double rx = nx - chosen.center.x();
                              double ry = ny - chosen.center.y();
                              double u = rx * dir.x() + ry * dir.y();
                              double v = rx * norm.x() + ry * norm.y();
                              if (std::abs(v) > maxPerpDist || std::abs(u) > maxAlongDist) continue;

                              grown[nIdx] = 1;
                              fullPixels.append(nIdx);
                              gQueue.append(nIdx);
                          }
                      }
                  }

                  outPixels = fullPixels.size();

                  double minU = 1e18, maxU = -1e18;
                  for (int idx : fullPixels) {
                      double rx = (idx % w) - chosen.center.x();
                      double ry = (idx / w) - chosen.center.y();
                      double u = rx * dir.x() + ry * dir.y();
                      if (u < minU) minU = u;
                      if (u > maxU) maxU = u;
                  }

                  const double span = maxU - minU;
                  if (span < len12 * 0.40) return false;

                  const double tipBand = qBound(mmToPx(0.06, len12), span * 0.025, mmToPx(0.12, len12));
                  double sumV1 = 0.0, w1 = 0.0;
                  double sumV2 = 0.0, w2 = 0.0;

                  for (int idx : fullPixels) {
                      double rx = (idx % w) - chosen.center.x();
                      double ry = (idx / w) - chosen.center.y();
                      double u = rx * dir.x() + ry * dir.y();
                      double v = rx * norm.x() + ry * norm.y();
                      double sig = std::max(1.0, double(sheetBg - chitin[idx]));

                      if (u <= minU + tipBand) {
                          double wt = sig / (1.0 + (u - minU));
                          sumV1 += v * wt;
                          w1 += wt;
                      }
                      if (u >= maxU - tipBand) {
                          double wt = sig / (1.0 + (maxU - u));
                          sumV2 += v * wt;
                          w2 += wt;
                      }
                  }

                  QPointF tipA = chosen.center + dir * minU + norm * ((w1 > 0.0) ? (sumV1 / w1) : 0.0);
                  QPointF tipB = chosen.center + dir * maxU + norm * ((w2 > 0.0) ? (sumV2 / w2) : 0.0);

                  // Ориентируем P9 (ближе к P1 — основанию крыла) и P10 (ближе к P2 — вершине крыла)
                  if (QPointF::dotProduct(tipA - p1, ex) > QPointF::dotProduct(tipB - p1, ex)) {
                      std::swap(tipA, tipB);
                  }

                  outStartScene = mapImageToScene(tipA);
                  outEndScene   = mapImageToScene(tipB);
                  return true;
              }

              void MainWindow::cleanupOldExecutable()
              {
                  const QString oldExePath = QCoreApplication::applicationFilePath() + ".old";
                  if (QFileInfo::exists(oldExePath)) {
                      QFile::remove(oldExePath);
                  }
                  const QString newExePath = QCoreApplication::applicationFilePath() + ".new";
                  if (QFileInfo::exists(newExePath)) {
                      QFile::remove(newExePath);
                  }
              }

              void MainWindow::checkForUpdates(bool silent)
              {
                  auto *nam = new QNetworkAccessManager(this);
                  QUrl apiUrl;
                  apiUrl.setScheme(QStringLiteral("https"));
                  apiUrl.setHost(QStringLiteral("api.github.com"));
                  apiUrl.setPath(QStringLiteral("/repos/") + QString::fromLatin1(kGithubRepo) + QStringLiteral("/releases/latest"));


                  QNetworkRequest req(apiUrl);
                  req.setRawHeader("Accept", "application/vnd.github+json");
                  req.setRawHeader("User-Agent", "AMP-Updater");
                  req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
                  req.setTransferTimeout(30000);


                  QNetworkReply *reply = nam->get(req);
                  connect(this, &QObject::destroyed, reply, &QNetworkReply::abort);
                  connect(reply, &QNetworkReply::finished, this, [this, nam, reply, silent]() {
                      reply->deleteLater();
                      nam->deleteLater();


                      const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                      if (httpStatus == 404) {
                          if (!silent) {
                              QMessageBox::information(this, "Проверка обновлений",
                                                       QString("У вас установлена актуальная версия программы (АМП %1).\n"
                                                               "(Опубликованных обновлений на GitHub пока нет.)")
                                                       .arg(kAppVersion));
                          }
                          return;
                      }

                      if (reply->error() != QNetworkReply::NoError) {
                          if (!silent) {
                              QMessageBox::warning(this, "Проверка обновлений",
                                                   QString("Не удалось проверить наличие обновлений.\n"
                                                           "Проверьте подключение к интернету.\n\n"
                                                           "Код ошибки: %1 (HTTP %2)\n%3")
                                                   .arg(int(reply->error()))
                                                   .arg(httpStatus)
                                                   .arg(reply->errorString()));
                          }
                          return;
                      }

                      const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
                      if (!doc.isObject()) {
                          if (!silent) {
                              QMessageBox::warning(this, "Проверка обновлений", "Получен некорректный ответ от сервера GitHub.");
                          }
                          return;
                      }

                      const QJsonObject root = doc.object();
                      QString tagName = root.value("tag_name").toString().trimmed();
                      if (tagName.startsWith('v', Qt::CaseInsensitive)) {
                          tagName.remove(0, 1);
                      }

                      const QVersionNumber currentVer = QVersionNumber::fromString(QString::fromLatin1(kAppVersion));
                      const QVersionNumber latestVer  = QVersionNumber::fromString(tagName);

                      if (latestVer.isNull() || latestVer <= currentVer) {
                          if (!silent) {
                              QMessageBox::information(this, "Проверка обновлений",
                                                       QString("У вас установлена актуальная версия программы (АМП %1).")
                                                       .arg(kAppVersion));
                          }
                          return;
                      }

                      // Ищем .exe файл среди прикреплённых файлов (assets) релиза
                      QString exeDownloadUrl;
                      const QJsonArray assets = root.value("assets").toArray();
                      for (const QJsonValue &val : assets) {
                          const QJsonObject asset = val.toObject();
                          const QString assetName = asset.value("name").toString();
                          if (assetName.endsWith(".exe", Qt::CaseInsensitive)) {
                              exeDownloadUrl = asset.value("browser_download_url").toString();
                              break;
                          }
                      }

                      if (exeDownloadUrl.isEmpty()) {
                          if (!silent) {
                              QMessageBox::warning(this, "Проверка обновлений",
                                                   QString("Найдена новая версия %1, но исполняемый файл (.exe) ещё не загружен в релиз.")
                                                   .arg(tagName));
                          }
                          return;
                      }

                      const QString releaseNotes = root.value("body").toString().trimmed();
                      QString msg = QString("Доступна новая версия программы: <b>АМП %1</b> (текущая: %2).<br><br>"
                                            "Скачать и установить обновление сейчас?")
                              .arg(tagName.toHtmlEscaped(), kAppVersion);
                      if (!releaseNotes.isEmpty()) {
                          msg += QString("<br><br><b>Что нового:</b><br><pre style='white-space: pre-wrap;'>%1</pre>")
                                  .arg(releaseNotes.toHtmlEscaped());
                      }

                      QMessageBox msgBox(this);
                      msgBox.setWindowTitle("Доступно обновление");
                      msgBox.setIcon(QMessageBox::Information);
                      msgBox.setTextFormat(Qt::RichText);
                      msgBox.setText(msg);
                      QPushButton *updBtn   = msgBox.addButton("Обновить и перезапустить", QMessageBox::AcceptRole);
                      QPushButton *laterBtn = msgBox.addButton("Позже", QMessageBox::RejectRole);
                      msgBox.setDefaultButton(updBtn);
                      msgBox.exec();

                      if (msgBox.clickedButton() == updBtn) {
                          downloadAndInstallUpdate(exeDownloadUrl, tagName);
                      }
                      Q_UNUSED(laterBtn);
                  });
              }

              void MainWindow::downloadAndInstallUpdate(const QString &downloadUrl, const QString &newVersion)
              {
                  if (!confirmSaveIfDirty()) return;

                  const QString currentExe = QCoreApplication::applicationFilePath();
                  const QString newExe     = currentExe + ".new";
                  const QString oldExe     = currentExe + ".old";

                  QFile::remove(newExe);
                  auto *outFile = new QFile(newExe, this);
                  if (!outFile->open(QIODevice::WriteOnly)) {
                      delete outFile;
                      QMessageBox::critical(this, "Ошибка обновления",
                                            "Нет прав на запись в папку программы:\n" + QFileInfo(currentExe).absolutePath());
                      return;
                  }

                  auto *progress = new QProgressDialog(QString("Загрузка обновления АМП %1...").arg(newVersion),
                                                       "Отмена", 0, 100, this);
                  progress->setWindowTitle("Обновление программы");
                  progress->setWindowModality(Qt::WindowModal);
                  progress->setMinimumDuration(0);
                  progress->setValue(0);

                  auto *nam = new QNetworkAccessManager(this);
                  QNetworkRequest req{ QUrl(downloadUrl) };
                  req.setRawHeader("User-Agent", "AMP-Updater");
                  req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

                  QNetworkReply *reply = nam->get(req);

                  connect(reply, &QNetworkReply::readyRead, this, [reply, outFile]() {
                      outFile->write(reply->readAll());
                  });

                  connect(reply, &QNetworkReply::downloadProgress, this, [progress](qint64 received, qint64 total) {
                      if (total > 0) {
                          progress->setValue(qBound(0, int((received * 100) / total), 100));
                      }
                  });

                  connect(progress, &QProgressDialog::canceled, reply, &QNetworkReply::abort);

                  connect(reply, &QNetworkReply::finished, this, [this, nam, reply, outFile, progress, currentExe, newExe, oldExe]() {
                      progress->close();
                      progress->deleteLater();

                      const bool aborted = (reply->error() == QNetworkReply::OperationCanceledError);
                      const bool hasErr  = (reply->error() != QNetworkReply::NoError);
                      const QString errStr = reply->errorString();

                      outFile->write(reply->readAll());
                      outFile->flush();
                      outFile->close();
                      const qint64 fileSize = outFile->size();
                      outFile->deleteLater();
                      reply->deleteLater();
                      nam->deleteLater();

                      if (aborted || hasErr || fileSize < 100000) {
                          QFile::remove(newExe);
                          if (!aborted) {
                              QMessageBox::critical(this, "Ошибка загрузки",
                                                    "Не удалось скачать файл обновления:\n" + errStr);
                          }
                          return;
                      }

                      // Подменяем запущенный .exe через переименование
                      QFile::remove(oldExe);
                      if (!QFile::rename(currentExe, oldExe)) {
                          QFile::remove(newExe);
                          QMessageBox::critical(this, "Ошибка установки",
                                                "Не удалось переименовать текущий исполняемый файл.\n"
                                                "Попробуйте запустить программу от имени администратора или переместить её в папку пользователя.");
                          return;
                      }

                      if (!QFile::rename(newExe, currentExe)) {
                          QFile::rename(oldExe, currentExe); // откат
                          QMessageBox::critical(this, "Ошибка установки",
                                                "Не удалось установить новый исполняемый файл.");
                          return;
                      }

                      clearSessionLock();
                      saveSettings();

                      if (QProcess::startDetached(currentExe, QStringList())) {
                          qApp->quit();
                      } else {
                          QMessageBox::information(this, "Обновление установлено",
                                                   "Обновление успешно установлено. Пожалуйста, перезапустите программу вручную.");
                      }
                  });
              }

              // ============================================================================
              // МОДУЛЬ ЭКСПОРТА ОТЧЁТОВ В PDF С ПРЕДВАРИТЕЛЬНЫМ ПРОСМОТРОМ
              // ============================================================================

              QString MainWindow::buildReportSourceDescription() const
              {
                  if (m_batchMode == BatchMode::Merge && !m_mergedPages.isEmpty()) {
                      QStringList names;
                      for (const MergedPageData &pg : m_mergedPages) {
                          const QString p = pg.sourcePath.isEmpty() ? pg.imagePath : pg.sourcePath;
                          if (!p.isEmpty()) names << QFileInfo(p).fileName();
                      }
                      names.removeDuplicates();
                      if (names.size() <= 3) {
                          return QString("Склейка (%1 шт.): %2").arg(m_mergedPages.size()).arg(names.join(", "));
                      }
                      return QString("Склейка файлов (%1 листов): %2, %3 и др.")
                              .arg(m_mergedPages.size()).arg(names[0], names[1]);
                  }
                  if (!m_currentOpenedFilePath.isEmpty()) {
                      return QFileInfo(m_currentOpenedFilePath).fileName();
                  }
                  if (!m_currentImagePath.isEmpty()) {
                      return QFileInfo(m_currentImagePath).fileName();
                  }
                  return "Текущий проект";
              }

              void MainWindow::exportReportToPdf()
              {
                  if (!m_lastAnalysis.valid || m_lastAnalysis.fullGroups < 2) {
                      QMessageBox::information(
                          this,
                          "Экспорт отчёта в PDF",
                          "Для формирования отчёта необходимо минимум 2 полных размеченных образца.\n"
                          "Выполните разметку и нажмите «Начать анализ» (F5)."
                      );
                      return;
                  }

                  const QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
                  QDir().mkpath(configDir);
                  QSettings settings(configDir + "/settings.ini", QSettings::IniFormat);

                  PdfReportOptions opts;
                  opts.noteText       = settings.value("PdfReport/NoteText", "").toString();
                  opts.operatorName   = settings.value("PdfReport/OperatorName", "").toString();
                  opts.includeSummary = settings.value("PdfReport/IncludeSummary", true).toBool();
                  opts.includeCharts  = settings.value("PdfReport/IncludeCharts", true).toBool();
                  opts.includeBreeds  = settings.value("PdfReport/IncludeBreeds", false).toBool();
                  opts.includeSamples = settings.value("PdfReport/IncludeSamples", true).toBool();
                  opts.openAfterSave  = settings.value("PdfReport/OpenAfterSave", true).toBool();

                  QDialog dlg(this);
                  dlg.setWindowTitle("Настройка экспорта отчёта в PDF");
                  dlg.setMinimumWidth(520);

                  auto *rootLay = new QVBoxLayout(&dlg);
                  rootLay->setContentsMargins(16, 16, 16, 14);
                  rootLay->setSpacing(12);

                  // 1. Сведения о пробе и операторе
                  auto *metaGroup = new QGroupBox("Сведения для протокола", &dlg);
                  auto *metaGrid = new QGridLayout(metaGroup);
                  metaGrid->setSpacing(8);

                  auto *noteEdit = new QLineEdit(opts.noteText, metaGroup);
                  noteEdit->setPlaceholderText("Например: Пасека №2, семья №14 (выводная)");
                  noteEdit->setClearButtonEnabled(true);

                  auto *operEdit = new QLineEdit(opts.operatorName, metaGroup);
                  operEdit->setPlaceholderText("Фамилия И.О. оператора / селекционера");
                  operEdit->setClearButtonEnabled(true);

                  metaGrid->addWidget(new QLabel("Примечание / Семья:", metaGroup), 0, 0);
                  metaGrid->addWidget(noteEdit, 0, 1);
                  metaGrid->addWidget(new QLabel("Оператор (подпись):", metaGroup), 1, 0);
                  metaGrid->addWidget(operEdit, 1, 1);
                  rootLay->addWidget(metaGroup);

                  // 2. Выбор разделов отчёта
                  auto *secGroup = new QGroupBox("Включить разделы в отчёт", &dlg);
                  auto *secLay = new QVBoxLayout(secGroup);
                  secLay->setSpacing(7);

                  auto *chkSummary = new QCheckBox("Сводный паспорт пробы и оценка по методике А. Карташева", secGroup);
                  chkSummary->setChecked(opts.includeSummary);

                  auto *chkCharts = new QCheckBox("Векторные графики распределений, породного состава и рассеяния", secGroup);
                  chkCharts->setChecked(opts.includeCharts);

                  auto *chkBreeds = new QCheckBox("Справочная таблица используемых эталонов пород", secGroup);
                  chkBreeds->setChecked(opts.includeBreeds);

                  auto *chkSamples = new QCheckBox(
                      QString("Ведомость индивидуальных промеров всех образцов (%1 шт.)").arg(m_lastAnalysis.fullGroups),
                      secGroup
                  );

                  chkSamples->setChecked(opts.includeSamples);

                  secLay->addWidget(chkSummary);
                  secLay->addWidget(chkCharts);
                  secLay->addWidget(chkBreeds);
                  secLay->addWidget(chkSamples);
                  rootLay->addWidget(secGroup);

                  // 3. Дополнительные параметры
                  auto *chkOpenAfter = new QCheckBox("Открыть PDF-файл после сохранения", &dlg);
                  chkOpenAfter->setChecked(opts.openAfterSave);
                  rootLay->addWidget(chkOpenAfter);

                  // 4. Кнопки управления
                  auto *btnLay = new QHBoxLayout();
                  btnLay->setSpacing(10);

                  auto *previewBtn = new QPushButton("Показать отчёт...", &dlg);
                  previewBtn->setMinimumHeight(30);
                  previewBtn->setCursor(Qt::PointingHandCursor);
                  previewBtn->setToolTip("Предварительный просмотр сформированного отчёта перед сохранением");

                  auto *savePdfBtn = new QPushButton("Сохранить в PDF...", &dlg);
                  savePdfBtn->setDefault(true);
                  savePdfBtn->setMinimumHeight(30);
                  savePdfBtn->setCursor(Qt::PointingHandCursor);

                  auto *cancelBtn = new QPushButton("Отмена", &dlg);
                  cancelBtn->setMinimumHeight(30);
                  cancelBtn->setCursor(Qt::PointingHandCursor);

                  btnLay->addWidget(previewBtn);
                  btnLay->addStretch();
                  btnLay->addWidget(savePdfBtn);
                  btnLay->addWidget(cancelBtn);
                  rootLay->addLayout(btnLay);

                  auto collectOptions = [&]() -> PdfReportOptions {
                      PdfReportOptions cur;
                      cur.noteText       = noteEdit->text().trimmed();
                      cur.operatorName   = operEdit->text().trimmed();
                      cur.includeSummary = chkSummary->isChecked();
                      cur.includeCharts  = chkCharts->isChecked();
                      cur.includeBreeds  = chkBreeds->isChecked();
                      cur.includeSamples = chkSamples->isChecked();
                      cur.openAfterSave  = chkOpenAfter->isChecked();
                      return cur;
                  };

                  auto hasAnySection = [](const PdfReportOptions &o) -> bool {
                      return o.includeSummary || o.includeCharts || o.includeBreeds || o.includeSamples;
                  };

                  auto persistOptions = [&](const PdfReportOptions &o) {
                      settings.setValue("PdfReport/NoteText", o.noteText);
                      settings.setValue("PdfReport/OperatorName", o.operatorName);
                      settings.setValue("PdfReport/IncludeSummary", o.includeSummary);
                      settings.setValue("PdfReport/IncludeCharts", o.includeCharts);
                      settings.setValue("PdfReport/IncludeBreeds", o.includeBreeds);
                      settings.setValue("PdfReport/IncludeSamples", o.includeSamples);
                      settings.setValue("PdfReport/OpenAfterSave", o.openAfterSave);
                  };

                  // Кнопка «Показать отчёт...» — открывает встроенный предпросмотр страниц А4
                  connect(previewBtn, &QPushButton::clicked, &dlg, [&]() {
                      PdfReportOptions cur = collectOptions();
                      if (!hasAnySection(cur)) {
                          QMessageBox::warning(&dlg, "Не выбраны разделы", "Выберите хотя бы один раздел для формирования отчёта.");
                          return;
                      }
                      persistOptions(cur);

                      QPrinter printer(QPrinter::HighResolution);
                      printer.setPageSize(QPageSize(QPageSize::A4));
                      printer.setPageOrientation(QPageLayout::Portrait);
                      printer.setFullPage(true);

                      QPrintPreviewDialog previewDlg(&printer, &dlg);
                      previewDlg.setWindowTitle("Предварительный просмотр отчёта");
                      previewDlg.resize(980, 760);

                      // Заменяем неработающий QComboBox масштаба на QLabel-индикатор текущего масштаба
                      if (QToolBar *tb = previewDlg.findChild<QToolBar *>()) {
                          for (QAction *act : tb->actions()) {
                              if (auto *zoomCb = qobject_cast<QComboBox *>(tb->widgetForAction(act))) {
                                  auto *zoomLbl = new QLabel(zoomCb->currentText(), tb);
                                  zoomLbl->setMinimumWidth(54);
                                  zoomLbl->setAlignment(Qt::AlignCenter);
                                  zoomLbl->setToolTip("Текущий масштаб предварительного просмотра");
                                  zoomLbl->setStyleSheet(
                                      "QLabel { padding: 2px 6px; border: 1px solid rgba(128,128,128,0.45); "
                                      "border-radius: 3px; font-weight: bold; }"
                                  );

                                  tb->insertWidget(act, zoomLbl);
                                  tb->removeAction(act);
                                  zoomCb->hide();

                                  // Синхронизируем текст QLabel при изменении масштаба кнопками +/- или подгона страницы
                                  auto *syncTimer = new QTimer(&previewDlg);
                                  syncTimer->setInterval(120);
                                  connect(syncTimer, &QTimer::timeout, &previewDlg, [zoomLbl, zoomCb]() {
                                      if (zoomLbl && zoomCb) {
                                          QString txt = zoomCb->currentText().trimmed();
                                          if (!txt.isEmpty() && zoomLbl->text() != txt) {
                                              zoomLbl->setText(txt);
                                          }
                                      }
                                  });
                                  syncTimer->start();
                                  break;
                              }
                          }
                      }

                      class PageSetupQtTranslator : public QTranslator {
                      public:
                          using QTranslator::QTranslator;
                          QString translate(const char *context, const char *sourceText, const char *disambiguation = nullptr, int n = -1) const override {
                              Q_UNUSED(context);
                              Q_UNUSED(disambiguation);
                              Q_UNUSED(n);
                              QString clean = QString::fromUtf8(sourceText);
                              clean.remove('&');
                              if (clean.startsWith("Pages per sheet", Qt::CaseInsensitive)) return "Страниц на листе:";
                              if (clean.startsWith("Page order", Qt::CaseInsensitive))      return "Порядок страниц:";
                              if (clean == "Left to right, top to bottom") return "Слева направо, сверху вниз";
                              if (clean == "Left to right, bottom to top") return "Слева направо, снизу вверх";
                              if (clean == "Right to left, top to bottom") return "Справа налево, сверху вниз";
                              if (clean == "Right to left, bottom to top") return "Справа налево, снизу вверх";
                              if (clean == "Top to bottom, left to right") return "Сверху вниз, слева направо";
                              if (clean == "Top to bottom, right to left") return "Сверху вниз, справа налево";
                              if (clean == "Bottom to top, left to right") return "Снизу вверх, слева направо";
                              if (clean == "Bottom to top, right to left") return "Снизу вверх, справа налево";
                              return QString();
                          }
                      };

                      class PageSetupRuTranslator : public QObject {
                      public:
                          explicit PageSetupRuTranslator(QObject *parent) : QObject(parent) {}
                          static void translateDialogWidgets(QWidget *w) {
                              if (!w) return;
                              for (QLabel *lbl : w->findChildren<QLabel *>()) {
                                  QString t = lbl->text().remove('&');
                                  if (t.contains("Pages per sheet", Qt::CaseInsensitive)) {
                                      lbl->setText("Страниц на листе:");
                                  } else if (t.contains("Page order", Qt::CaseInsensitive)) {
                                      lbl->setText("Порядок страниц:");
                                  }
                              }
                              for (QGroupBox *gb : w->findChildren<QGroupBox *>()) {
                                  QString t = gb->title().remove('&');
                                  if (t.contains("Pages per sheet", Qt::CaseInsensitive)) {
                                      gb->setTitle("Страниц на листе");
                                  } else if (t.contains("Page order", Qt::CaseInsensitive)) {
                                      gb->setTitle("Порядок страниц");
                                  }
                              }
                              for (QComboBox *cb : w->findChildren<QComboBox *>()) {
                                  for (int i = 0; i < cb->count(); ++i) {
                                      QString it = cb->itemText(i);
                                      if (it == "Left to right, top to bottom")      cb->setItemText(i, "Слева направо, сверху вниз");
                                      else if (it == "Left to right, bottom to top") cb->setItemText(i, "Слева направо, снизу вверх");
                                      else if (it == "Right to left, top to bottom") cb->setItemText(i, "Справа налево, сверху вниз");
                                      else if (it == "Right to left, bottom to top") cb->setItemText(i, "Справа налево, снизу вверх");
                                      else if (it == "Top to bottom, left to right") cb->setItemText(i, "Сверху вниз, слева направо");
                                      else if (it == "Top to bottom, right to left") cb->setItemText(i, "Сверху вниз, справа налево");
                                      else if (it == "Bottom to top, left to right") cb->setItemText(i, "Снизу вверх, слева направо");
                                      else if (it == "Bottom to top, right to left") cb->setItemText(i, "Снизу вверх, справа налево");
                                  }
                              }
                          }
                      protected:
                          bool eventFilter(QObject *obj, QEvent *ev) override {
                              if (ev->type() == QEvent::Show || ev->type() == QEvent::WindowActivate) {
                                  if (auto *w = qobject_cast<QWidget *>(obj)) {
                                      if (w->isWindow()) {
                                          QPointer<QWidget> wp(w);
                                          translateDialogWidgets(w);
                                          QTimer::singleShot(0, this, [wp]() { translateDialogWidgets(wp); });
                                          QTimer::singleShot(40, this, [wp]() { translateDialogWidgets(wp); });
                                      }
                                  }
                              }
                              return QObject::eventFilter(obj, ev);
                          }
                      };

                      PageSetupQtTranslator qtTr;
                      qApp->installTranslator(&qtTr);

                      auto *ruTranslator = new PageSetupRuTranslator(&previewDlg);
                      qApp->installEventFilter(ruTranslator);

                      connect(&previewDlg, &QPrintPreviewDialog::paintRequested, &dlg, [this, cur](QPrinter *pr) {
                          renderPdfReport(pr, cur);
                      });

                      previewDlg.exec();
                      qApp->removeEventFilter(ruTranslator);
                      qApp->removeTranslator(&qtTr);




                  });

                  connect(savePdfBtn, &QPushButton::clicked, &dlg, [&]() {
                      PdfReportOptions cur = collectOptions();
                      if (!hasAnySection(cur)) {
                          QMessageBox::warning(&dlg, "Не выбраны разделы", "Выберите хотя бы один раздел для сохранения отчёта.");
                          return;
                      }
                      opts = cur;
                      persistOptions(opts);
                      dlg.accept();
                  });

                  connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);

                  if (dlg.exec() != QDialog::Accepted) return;

                  // Выбор имени и пути файла PDF
                  QString baseName = "Отчет_АМП";
                  if (!m_currentOpenedFilePath.isEmpty()) {
                      baseName = QFileInfo(m_currentOpenedFilePath).completeBaseName() + "_отчет";
                  } else if (!m_currentImagePath.isEmpty()) {
                      baseName = QFileInfo(m_currentImagePath).completeBaseName() + "_отчет";
                  }

                  const QString defaultPath = QDir(m_lastSaveDir).filePath(baseName + ".pdf");
                  QFileDialog fileDlg(this, "Сохранить отчёт в PDF", defaultPath);
                  fileDlg.setOption(QFileDialog::DontUseNativeDialog, true);
                  fileDlg.setAcceptMode(QFileDialog::AcceptSave);
                  fileDlg.setDefaultSuffix("pdf");
                  fileDlg.setNameFilter("Документы PDF (*.pdf);;Все файлы (*)");
                  fileDlg.setLabelText(QFileDialog::LookIn, "Папка:");
                  fileDlg.setLabelText(QFileDialog::FileName, "Имя файла:");
                  fileDlg.setLabelText(QFileDialog::FileType, "Тип файлов:");
                  fileDlg.setLabelText(QFileDialog::Accept, "Сохранить");
                  fileDlg.setLabelText(QFileDialog::Reject, "Отмена");

                  if (fileDlg.exec() != QDialog::Accepted) return;
                  const QStringList selFiles = fileDlg.selectedFiles();
                  if (selFiles.isEmpty()) return;

                  QString pdfPath = selFiles.first();
                  if (!pdfPath.endsWith(".pdf", Qt::CaseInsensitive)) {
                      pdfPath += ".pdf";
                  }

                  m_lastSaveDir = QFileInfo(pdfPath).absolutePath();
                  saveSettings();

                  const QString appTitleWithVer = QString("АМП %1").arg(kAppVersion);
                  QPdfWriter writer(pdfPath);
                  writer.setPageSize(QPageSize(QPageSize::A4));
                  writer.setPageOrientation(QPageLayout::Portrait);
                  writer.setResolution(300);
                  writer.setPageMargins(QMarginsF(0, 0, 0, 0));
                  writer.setTitle("Протокол морфометрического анализа — " + appTitleWithVer);
                  writer.setCreator(appTitleWithVer);


                  if (!renderPdfReport(&writer, opts)) {
                      QMessageBox::warning(this, "Ошибка экспорта PDF", "Не удалось сформировать PDF-файл:\n" + pdfPath);
                      return;
                  }

                  setTopConsoleText("Отчёт успешно сохранён в PDF: " + QFileInfo(pdfPath).fileName());

                  if (opts.openAfterSave) {
                      QDesktopServices::openUrl(QUrl::fromLocalFile(pdfPath));
                  }
              }

              bool MainWindow::renderPdfReport(QPagedPaintDevice *device, const PdfReportOptions &opts) const
              {
                  if (!device || !m_lastAnalysis.valid || m_lastAnalysis.fullGroups < 2) return false;

                  QPainter p;
                  if (!p.begin(device)) return false;

                  p.setRenderHint(QPainter::Antialiasing, true);
                  p.setRenderHint(QPainter::TextAntialiasing, true);
                  p.setRenderHint(QPainter::SmoothPixmapTransform, true);

                  const double dpi = device->logicalDpiX() > 0 ? device->logicalDpiX() : 300.0;
                  auto mm = [dpi](double v) -> double { return v * dpi / 25.4; };

                  const QRectF pageRect = device->pageLayout().fullRectPixels(qRound(dpi));
                  const double marginL = mm(14.0);
                  const double marginR = mm(14.0);
                  const double marginT = mm(14.0);
                  const double marginB = mm(15.0);
                  const double contentW = pageRect.width() - marginL - marginR;
                  const double headerBottomY = marginT + mm(10.0);
                  const double footerTopY = pageRect.height() - marginB - mm(7.0);

                  // Печатная светлая палитра
                  const QColor colInk("#0F172A");
                  const QColor colSubText("#475569");
                  const QColor colAccent("#1D4ED8");
                  const QColor colHeaderBg("#F1F5F9");
                  const QColor colAltRow("#F8FAFC");
                  const QColor colBorder("#CBD5E1");
                  const QColor colDarkBorder("#94A3B8");

                  auto makeFont = [](double ptSize, bool bold = false, bool italic = false) -> QFont {
                      QFont f("Arial");
                      f.setPointSizeF(ptSize);
                      f.setBold(bold);
                      f.setItalic(italic);
                      return f;
                  };

                  const QString appTitleWithVer = QString("АМП %1").arg(kAppVersion);
                  const QString generatedDateStr = QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm");
                  const AnalysisResult &res = m_lastAnalysis;


                  // Предварительный подсчёт общего числа страниц для колонтитулов («Страница X из Y»)
                  int totalPages = 0;
                  if (opts.includeSummary) totalPages++;
                  if (opts.includeCharts)  totalPages++;
                  if (opts.includeBreeds)  totalPages++;
                  if (opts.includeSamples) {
                      double usedWEst = mm(13.0 + 28.0)
                                      + (res.canCalcDsa ? mm(32.0) : 0.0)
                                      + (res.canCalcHi ? mm(28.0) : 0.0)
                                      + (res.hasProboscis ? mm(28.0) : 0.0);
                      double breedColWEst = qMax(mm(31.0), contentW - usedWEst - mm(4.0));
                      QFont estFont = makeFont(8.2, false);
                      QFontMetricsF estFm(estFont, device);

                      int simPages = 1;
                      double simY = headerBottomY + mm(3.0 + 7.5 + 9.0);
                      for (int g = 0; g < res.fullGroups; ++g) {
                          QRectF br = estFm.boundingRect(
                              QRectF(0, 0, breedColWEst, mm(40.0)),
                              Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap,
                              res.sampleBreedLabels[g]
                          );
                          double rH = qMax(mm(5.6), br.height() + mm(2.0));
                          if (simY + rH > footerTopY - mm(3.0)) {
                              simPages++;
                              simY = headerBottomY + mm(3.0 + 7.5 + 9.0);
                          }
                          simY += rH;
                      }
                      if (simY + mm(12.0) > footerTopY - mm(2.0)) {
                          simPages++;
                      }
                      totalPages += simPages;
                  }

                  if (totalPages == 0) {
                      p.end();
                      return false;
                  }

                  int pageNum = 0;
                  auto beginPage = [&](bool isFirstPage) -> double {
                      if (pageNum > 0) {
                          device->newPage();
                      }
                      pageNum++;

                      // Верхний колонтитул (на всех страницах, кроме первой)
                      if (!isFirstPage) {
                          p.setFont(makeFont(8.5, false));
                          p.setPen(colSubText);
                          p.drawText(QRectF(marginL, marginT, contentW * 0.65, mm(6.0)),
                                     Qt::AlignLeft | Qt::AlignVCenter,
                                     appTitleWithVer + " — Протокол морфометрического анализа пчёл");
                          p.drawText(QRectF(marginL + contentW * 0.65, marginT, contentW * 0.35, mm(6.0)),
                                     Qt::AlignRight | Qt::AlignVCenter,
                                     generatedDateStr);
                          p.setPen(QPen(colBorder, mm(0.25)));
                          p.drawLine(QPointF(marginL, marginT + mm(7.5)), QPointF(marginL + contentW, marginT + mm(7.5)));
                      }

                      // Нижний колонтитул на каждой странице
                      p.setPen(QPen(colBorder, mm(0.25)));
                      p.drawLine(QPointF(marginL, footerTopY), QPointF(marginL + contentW, footerTopY));
                      p.setFont(makeFont(8.5, false));
                      p.setPen(colSubText);
                      p.drawText(QRectF(marginL, footerTopY + mm(1.2), contentW * 0.65, mm(5.5)),
                                 Qt::AlignLeft | Qt::AlignVCenter,
                                 "Сформировано в программе " + appTitleWithVer);

                      p.drawText(QRectF(marginL + contentW * 0.65, footerTopY + mm(1.2), contentW * 0.35, mm(5.5)),
                                 Qt::AlignRight | Qt::AlignVCenter,
                                 QString("Страница %1 из %2").arg(pageNum).arg(totalPages));

                      return isFirstPage ? marginT : (headerBottomY + mm(3.0));
                  };

                  auto drawStatusBadge = [&](const QRectF &cellRect, const QString &text, int level) {
                      QColor bg = Qt::white;
                      QColor fg = colInk;
                      if (level == 1)      { bg = QColor("#DCFCE7"); fg = QColor("#14532D"); }
                      else if (level == 2) { bg = QColor("#ECFCCB"); fg = QColor("#365314"); }
                      else if (level == 3) { bg = QColor("#FEF3C7"); fg = QColor("#78350F"); }
                      else if (level == 4) { bg = QColor("#FEE2E2"); fg = QColor("#7F1D1D"); }

                      if (level > 0) {
                          p.fillRect(cellRect.adjusted(mm(0.3), mm(0.3), -mm(0.3), -mm(0.3)), bg);
                      }
                      p.setFont(makeFont(8.5, level > 0));
                      p.setPen(fg);
                      QString oneLine = text;
                      oneLine.replace('\n', ' ');
                      p.drawText(cellRect.adjusted(mm(1.5), 0, -mm(1.5), 0), Qt::AlignCenter | Qt::TextWordWrap, oneLine);
                  };

                  // =========================================================================
                  // РАЗДЕЛ 1: СВОДНЫЙ ПАСПОРТ ПРОБЫ И ОЦЕНКА ПО МЕТОДИКЕ А. КАРТАШЕВА
                  // =========================================================================
                  if (opts.includeSummary) {
                      double curY = beginPage(true);

                      // Шапка с логотипом
                      QPixmap logoPm(":/Images/3.png");
                      double logoSize = mm(15.0);
                      if (!logoPm.isNull()) {
                          p.drawPixmap(QRectF(marginL, curY, logoSize, logoSize), logoPm, logoPm.rect());
                      }

                      double titleX = marginL + (logoPm.isNull() ? 0.0 : (logoSize + mm(4.0)));
                      double titleW = contentW - (titleX - marginL);

                      p.setFont(makeFont(15.0, true));
                      p.setPen(colInk);
                      p.drawText(QRectF(titleX, curY, titleW, mm(8.0)),
                                 Qt::AlignLeft | Qt::AlignVCenter,
                                 "ПРОТОКОЛ МОРФОМЕТРИЧЕСКОГО АНАЛИЗА");

                      p.setFont(makeFont(9.5, false));
                      p.setPen(colSubText);
                      p.drawText(QRectF(titleX, curY + mm(8.2), titleW, mm(5.5)),
                                 Qt::AlignLeft | Qt::AlignVCenter,
                                 QString("Дата формирования: %1   •   Программа: %2").arg(generatedDateStr, appTitleWithVer));


                      curY += mm(17.5);
                      p.setPen(QPen(colAccent, mm(0.6)));
                      p.drawLine(QPointF(marginL, curY), QPointF(marginL + contentW, curY));
                      curY += mm(4.0);

                      // Блок метаданных исследования
                      const QString schemeText = m_schemeCombo ? m_schemeCombo->currentText() : "8 меток без хоботка";
                      const QString dpiStr = (m_imageDpiX > 0.0)
                              ? QString("%1 × %2 dpi").arg(qRound(m_imageDpiX)).arg(qRound(m_imageDpiY))
                              : "не задано";

                      QVector<QPair<QString, QString>> metaRows;
                      metaRows.append({ "Исследуемый файл:", buildReportSourceDescription() });
                      metaRows.append({ "Схема разметки / DPI:", QString("%1   |   Разрешение: %2   |   Исследовано образцов: %3 шт.")
                                        .arg(schemeText, dpiStr).arg(res.fullGroups) });
                      if (!opts.noteText.isEmpty()) {
                          metaRows.append({ "Примечание / Семья:", opts.noteText });
                      }

                      double metaBoxH = metaRows.size() * mm(5.8) + mm(3.0);
                      QRectF metaBox(marginL, curY, contentW, metaBoxH);
                      p.setPen(QPen(colBorder, mm(0.25)));
                      p.setBrush(colAltRow);
                      p.drawRoundedRect(metaBox, mm(1.5), mm(1.5));

                      double my = curY + mm(1.5);
                      for (const auto &mr : metaRows) {
                          p.setFont(makeFont(9.0, true));
                          p.setPen(colSubText);
                          p.drawText(QRectF(marginL + mm(3.0), my, mm(44.0), mm(5.8)),
                                     Qt::AlignLeft | Qt::AlignVCenter, mr.first);

                          p.setFont(makeFont(9.0, false));
                          p.setPen(colInk);
                          p.drawText(QRectF(marginL + mm(48.0), my, contentW - mm(51.0), mm(5.8)),
                                     Qt::AlignLeft | Qt::AlignVCenter, mr.second);
                          my += mm(5.8);
                      }
                      curY += metaBoxH + mm(4.5);

                      // Карточка итогового заключения (превалирующая порода + балл Карташева)
                      QString prevBreedName = "Помесная группа (не идентифицирована)";
                      QString prevBreedLat;
                      QColor breedBadgeCol("#64748B");
                      if (res.prevailingBreedIdx >= 0 && res.prevailingBreedIdx < m_breedStandards.size()) {
                          const BreedStandard &pb = m_breedStandards[res.prevailingBreedIdx];
                          prevBreedName = pb.name;
                          prevBreedLat  = pb.latinName;
                          breedBadgeCol = pb.color;
                      }

                      QString verdictText;
                      QColor verdictBg, verdictFg;
                      if (res.totalScore >= 17) {
                          verdictText = "Рекомендуется в качестве родоначальницы линии";
                          verdictBg = QColor("#DCFCE7"); verdictFg = QColor("#14532D");
                      } else if (res.totalScore >= 15) {
                          verdictText = "Рекомендуется как одна из семей репродуктора маток";
                          verdictBg = QColor("#DCFCE7"); verdictFg = QColor("#14532D");
                      } else if (res.totalScore >= 10) {
                          verdictText = "Семья пригодна для дальнейшей селекции";
                          verdictBg = QColor("#FEF3C7"); verdictFg = QColor("#78350F");
                      } else if (res.totalScore >= 5) {
                          verdictText = "Вывод маток для собственных нужд пасеки";
                          verdictBg = QColor("#FEF3C7"); verdictFg = QColor("#78350F");
                      } else {
                          verdictText = "Семья не пригодна для вывода маток";
                          verdictBg = QColor("#FEE2E2"); verdictFg = QColor("#7F1D1D");
                      }

                      double cardH = mm(23.0);
                      QRectF summaryCard(marginL, curY, contentW, cardH);
                      p.setPen(QPen(colDarkBorder, mm(0.3)));
                      p.setBrush(Qt::white);
                      p.drawRoundedRect(summaryCard, mm(1.8), mm(1.8));

                      // Левая цветная полоса породы
                      p.setPen(Qt::NoPen);
                      p.setBrush(breedBadgeCol);
                      p.drawRect(QRectF(marginL + mm(0.3), curY + mm(0.3), mm(2.2), cardH - mm(0.6)));

                      // Левая часть карточки: порода
                      double leftCardW = contentW * 0.56;
                      p.setFont(makeFont(8.0, true));
                      p.setPen(colSubText);
                      p.drawText(QRectF(marginL + mm(5.0), curY + mm(1.5), leftCardW, mm(6.0)),
                                 Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap, "ПРЕВАЛИРУЮЩАЯ ПОРОДА И ВЕРОЯТНОСТНОЕ СООТВЕТСТВИЕ");


                      p.setFont(makeFont(11.5, true));
                      p.setPen(colInk);
                      p.drawText(QRectF(marginL + mm(5.0), curY + mm(6.5), leftCardW, mm(6.5)),
                                 Qt::AlignLeft | Qt::AlignVCenter,
                                 QString("%1 — %2 %").arg(prevBreedName).arg(res.prevailingPct, 0, 'f', 2));

                      if (!prevBreedLat.isEmpty()) {
                          p.setFont(makeFont(9.0, false, true));
                          p.setPen(colSubText);
                          p.drawText(QRectF(marginL + mm(5.0), curY + mm(13.2), leftCardW, mm(5.0)),
                                     Qt::AlignLeft | Qt::AlignVCenter, prevBreedLat);
                      }

                      // Разделитель внутри карточки
                      double divX = marginL + leftCardW + mm(3.0);
                      p.setPen(QPen(colBorder, mm(0.25)));
                      p.drawLine(QPointF(divX, curY + mm(2.5)), QPointF(divX, curY + cardH - mm(2.5)));

                      // Правая часть карточки: итоговый балл и вердикт
                      double rightCardX = divX + mm(3.0);
                      double rightCardW = contentW - (rightCardX - marginL) - mm(3.0);
                      p.setFont(makeFont(7.8, true));
                      p.setPen(colSubText);
                      p.drawText(QRectF(rightCardX, curY + mm(1.5), rightCardW, mm(6.0)),
                                 Qt::AlignCenter | Qt::TextWordWrap, "ИТОГОВАЯ ОЦЕНКА (МЕТОДИКА А. КАРТАШЕВА)");

                      p.setFont(makeFont(12.5, true));
                      p.setPen(colAccent);
                      p.drawText(QRectF(rightCardX, curY + mm(7.2), rightCardW, mm(6.0)),
                                 Qt::AlignCenter, QString("%1 баллов").arg(res.totalScore));


                      QRectF vBadge(rightCardX, curY + mm(13.8), rightCardW, mm(6.8));
                      p.setPen(Qt::NoPen);
                      p.setBrush(verdictBg);
                      p.drawRoundedRect(vBadge, mm(1.2), mm(1.2));
                      p.setFont(makeFont(8.0, true));
                      p.setPen(verdictFg);
                      p.drawText(vBadge, Qt::AlignCenter | Qt::TextWordWrap, verdictText);

                      curY += cardH + mm(5.0);

                      // Таблица 1: Сводная статистика промеров
                      p.setFont(makeFont(10.5, true));
                      p.setPen(colInk);
                      p.drawText(QRectF(marginL, curY, contentW, mm(6.0)),
                                 Qt::AlignLeft | Qt::AlignVCenter, "1. Сводные статистические показатели выборки");
                      curY += mm(6.5);

                      struct StatCol { QString title; ColumnStats st; int dec; };
                      QVector<StatCol> statCols;
                      statCols.append({ "Кубитальный индекс (Ci)", res.statCi, 3 });
                      if (res.canCalcDsa) statCols.append({ "Дискоидальное смещение (DsA, °)", res.statDsa, 2 });
                      if (res.canCalcHi)  statCols.append({ "Гантельный индекс (Hi)", res.statHi, 3 });
                      if (res.hasProboscis) {
                          statCols.append({ res.probInMm ? "Длина хоботка (Dh, мм)" : "Длина хоботка (px)", res.statProb, 2 });
                      }

                      double firstColW = mm(56.0);
                      double otherColW = (contentW - firstColW) / qMax(1, statCols.size());
                      double sRowH = mm(6.2);

                      const QStringList statRowNames = {
                          "Показатель",
                          "Среднее значение (M)",
                          "Среднее квадратичное отклонение (σ)",
                          "Коэффициент вариации (Cv, %)",
                          "Доверительный интервал 95% (min)",
                          "Доверительный интервал 95% (max)"
                      };

                      for (int r = 0; r < statRowNames.size(); ++r) {
                          bool isHdr = (r == 0);
                          QRectF rowRect(marginL, curY, contentW, sRowH);
                          p.fillRect(rowRect, isHdr ? colHeaderBg : ((r % 2 == 0) ? colAltRow : Qt::white));
                          p.setPen(QPen(colBorder, mm(0.22)));
                          p.drawRect(rowRect);

                          p.setFont(makeFont(8.5, isHdr));
                          p.setPen(colInk);
                          p.drawText(QRectF(marginL + mm(2.0), curY, firstColW - mm(3.0), sRowH),
                                     isHdr ? Qt::AlignCenter : (Qt::AlignLeft | Qt::AlignVCenter),
                                     statRowNames[r]);

                          for (int c = 0; c < statCols.size(); ++c) {
                              double cx = marginL + firstColW + c * otherColW;
                              p.drawLine(QPointF(cx, curY), QPointF(cx, curY + sRowH));

                              QString cellVal;
                              if (isHdr) {
                                  cellVal = statCols[c].title;
                              } else {
                                  const ColumnStats &st = statCols[c].st;
                                  int d = statCols[c].dec;
                                  if (r == 1)      cellVal = QString::number(st.mean, 'f', d);
                                  else if (r == 2) cellVal = QString::number(st.stdDev, 'f', d);
                                  else if (r == 3) cellVal = QString::number(st.cv, 'f', 2) + " %";
                                  else if (r == 4) cellVal = QString::number(st.ciMin, 'f', d);
                                  else if (r == 5) cellVal = QString::number(st.ciMax, 'f', d);
                              }

                              p.drawText(QRectF(cx + mm(1.0), curY, otherColW - mm(2.0), sRowH),
                                         Qt::AlignCenter | Qt::TextWordWrap, cellVal);
                          }
                          curY += sRowH;
                      }
                      curY += mm(5.5);

                      // Таблица 2: Комплексная оценка по методике А. Карташева
                      p.setFont(makeFont(10.5, true));
                      p.setPen(colInk);
                      p.drawText(QRectF(marginL, curY, contentW, mm(6.0)),
                                 Qt::AlignLeft | Qt::AlignVCenter, "2. Комплексная оценка семьи по методике А. Карташева");
                      curY += mm(6.5);

                      struct KartRow { QString name; QString val; QString score; int status; bool bold; };
                      QVector<KartRow> kRows;
                      kRows.append({ "Показатель", "Значение / Заключение", "Баллы", 0, true });
                      kRows.append({ "Количество исследованных образцов", QString("%1 шт.").arg(res.fullGroups), "—", 0, false });
                      kRows.append({ "Неидентифицированные (помесные) образцы",
                                     QString("%1 шт. (%2 %)").arg(res.hybridCount).arg(res.hybridPct, 0, 'f', 1),
                                     QString::number(res.scoreHybrid), 0, false });
                      kRows.append({ "Вероятностное соответствие превалирующей породе",
                                     QString("%1 (%2 %)").arg(prevBreedName).arg(res.prevailingPct, 0, 'f', 2),
                                     QString::number(res.scorePrevailing), 0, false });
                      kRows.append({ "Целостность семьи по кубитальному индексу", res.textCiIntegrity,
                                     QString::number(res.scoreCiIntegrity), res.statusCiIntegrity, false });
                      kRows.append({ "Целостность семьи по гантельному индексу", res.textHiIntegrity,
                                     res.canCalcHi ? QString::number(res.scoreHiIntegrity) : "—",
                                     res.canCalcHi ? res.statusHiIntegrity : 0, false });
                      kRows.append({ "Степень гибридизации по кубитальному индексу", res.textHybCi,
                                     QString::number(res.scoreHybCi), res.statusHybCi, false });
                      kRows.append({ "Степень гибридизации по дискоидальному смещению", res.textHybDsa,
                                     res.canCalcDsa ? QString::number(res.scoreHybDsa) : "—",
                                     res.canCalcDsa ? res.statusHybDsa : 0, false });
                      kRows.append({ "Степень гибридизации по гантельному индексу", res.textHybHi,
                                     res.canCalcHi ? QString::number(res.scoreHybHi) : "—",
                                     res.canCalcHi ? res.statusHybHi : 0, false });
                      kRows.append({ "Итоговая сумма набранных баллов", verdictText,
                                     QString::number(res.totalScore), 0, true });

                      double kCol1W = contentW * 0.54;
                      double kCol2W = contentW * 0.34;
                      double kCol3W = contentW * 0.12;
                      double kRowH  = mm(6.5);

                      for (int r = 0; r < kRows.size(); ++r) {
                          const KartRow &kr = kRows[r];
                          bool isHdr = (r == 0);
                          bool isTot = (r == kRows.size() - 1);
                          QRectF rowRect(marginL, curY, contentW, kRowH);
                          p.fillRect(rowRect, (isHdr || isTot) ? colHeaderBg : ((r % 2 == 0) ? colAltRow : Qt::white));
                          p.setPen(QPen(colBorder, mm(0.22)));
                          p.drawRect(rowRect);

                          double x2 = marginL + kCol1W;
                          double x3 = x2 + kCol2W;
                          p.drawLine(QPointF(x2, curY), QPointF(x2, curY + kRowH));
                          p.drawLine(QPointF(x3, curY), QPointF(x3, curY + kRowH));

                          p.setFont(makeFont(8.5, kr.bold));
                          p.setPen(colInk);
                          p.drawText(QRectF(marginL + mm(2.0), curY, kCol1W - mm(3.0), kRowH),
                                     isHdr ? Qt::AlignCenter : (Qt::AlignLeft | Qt::AlignVCenter), kr.name);

                          QRectF valRect(x2, curY, kCol2W, kRowH);
                          if (kr.status > 0) {
                              drawStatusBadge(valRect, kr.val, kr.status);
                          } else {
                              p.setFont(makeFont(8.5, kr.bold));
                              p.setPen(colInk);
                              p.drawText(valRect.adjusted(mm(1.5), 0, -mm(1.5), 0),
                                         Qt::AlignCenter | Qt::TextWordWrap, kr.val);
                          }

                          p.setFont(makeFont(9.0, kr.bold));
                          p.setPen(isTot ? colAccent : colInk);
                          p.drawText(QRectF(x3, curY, kCol3W, kRowH), Qt::AlignCenter, kr.score);

                          curY += kRowH;
                      }

                      // Если это единственная страница отчёта — ставим строку подписи внизу страницы
                      if (!opts.includeSamples && !opts.includeBreeds && !opts.includeCharts) {
                          double sigY = footerTopY - mm(10.0);
                          p.setFont(makeFont(9.0, false));
                          p.setPen(colInk);
                          QString opText = opts.operatorName.isEmpty()
                                  ? "Оператор / Селекционер: ___________________________     Подпись: _______________"
                                  : QString("Оператор / Селекционер: %1     Подпись: _______________").arg(opts.operatorName);
                          p.drawText(QRectF(marginL, sigY, contentW, mm(6.0)), Qt::AlignRight | Qt::AlignVCenter, opText);
                      }
                  }


          // =========================================================================
          // РАЗДЕЛ 2: ВЕКТОРНЫЕ ГРАФИКИ И ДИАГРАММЫ РАСПРЕДЕЛЕНИЯ
          // =========================================================================
          if (opts.includeCharts) {
              double curY = beginPage(pageNum == 0);

              p.setFont(makeFont(12.0, true));
              p.setPen(colInk);
              p.drawText(QRectF(marginL, curY, contentW, mm(7.0)),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         "Графический анализ распределения признаков и породного состава");
              curY += mm(8.5);

              auto drawVectorHistogram = [&](const QRectF &box, const QString &title, const QVector<int> &hist, int metricIdx) {
                  p.setPen(QPen(colBorder, mm(0.25)));
                  p.setBrush(Qt::white);
                  p.drawRoundedRect(box, mm(1.5), mm(1.5));

                  p.setFont(makeFont(8.5, true));
                  p.setPen(colInk);
                  p.drawText(QRectF(box.left() + mm(2.0), box.top() + mm(1.2), box.width() - mm(4.0), mm(5.5)),
                             Qt::AlignCenter, title);

                  QRectF plot(box.left() + mm(8.5), box.top() + mm(7.5),
                              box.width() - mm(11.0), box.height() - mm(13.5));
                  if (plot.width() <= 10.0 || plot.height() <= 10.0 || hist.size() < 40) return;

                  int maxC = 1;
                  for (int v : hist) if (v > maxC) maxC = v;
                  double yTop = maxC + 1.0;

                  // Сетка
                  p.setPen(QPen(QColor("#E2E8F0"), mm(0.2)));
                  int yTicks = qMin(6, maxC + 1);
                  for (int t = 0; t <= yTicks; ++t) {
                      double yy = plot.bottom() - (double(t) / yTicks) * plot.height();
                      p.drawLine(QPointF(plot.left(), yy), QPointF(plot.right(), yy));
                      int tickVal = qRound((double(t) / yTicks) * yTop);
                      p.setFont(makeFont(6.5, false));
                      p.setPen(colSubText);
                      p.drawText(QRectF(box.left() + mm(0.5), yy - mm(2.0), mm(7.0), mm(4.0)),
                                 Qt::AlignRight | Qt::AlignVCenter, QString::number(tickVal));
                      p.setPen(QPen(QColor("#E2E8F0"), mm(0.2)));
                  }

                  // Подсветка диапазона превалирующей породы (зелёная зона)
                  if (res.prevailingBreedIdx >= 0 && res.prevailingBreedIdx < m_breedStandards.size()) {
                      static const double cMaxCi[40] = {
                          0.76,0.81,0.87,0.93,1.00,1.07,1.14,1.22,1.31,1.40,1.50,1.61,1.73,1.86,2.00,2.16,2.33,2.53,2.75,3.00,
                          3.29,3.62,4.00,4.45,5.00,5.67,6.50,7.57,9.00,9.63,10.30,11.02,11.79,12.62,13.50,14.45,15.46,16.54,17.70,18.94
                      };
                      static const double cMaxDsa[40] = {
                          -20.28,-19.27,-18.27,-17.28,-16.29,-15.31,-14.33,-13.36,-12.39,-11.42,-10.46,-9.50,-8.54,-7.59,-6.63,
                          -5.68,-4.73,-3.78,-2.84,-1.89,-0.95,0.00,0.95,1.89,2.84,3.78,4.73,5.68,6.63,7.59,8.54,9.50,10.46,
                          11.42,12.39,13.36,14.33,15.31,16.29,17.28
                      };
                      static const double cMaxHi[40] = {
                          0.538,0.553,0.568,0.584,0.600,0.616,0.630,0.648,0.666,0.685,0.704,0.724,0.744,0.765,0.786,0.807,
                          0.829,0.852,0.875,0.899,0.923,0.948,0.974,1.000,1.027,1.053,1.083,1.113,1.143,1.174,1.206,1.239,
                          1.272,1.308,1.344,1.381,1.420,1.458,1.497,1.537
                      };
                      const BreedStandard &pb = m_breedStandards[res.prevailingBreedIdx];
                      double sMin = (metricIdx == 0) ? pb.ciMin : (metricIdx == 1 ? pb.dsaMin : pb.hiMin);
                      double sMax = (metricIdx == 0) ? pb.ciMax : (metricIdx == 1 ? pb.dsaMax : pb.hiMax);
                      const double *arr = (metricIdx == 0) ? cMaxCi : (metricIdx == 1) ? cMaxDsa : cMaxHi;
                      int iLow = 0, iHigh = 39;
                      for (int i = 0; i < 40; ++i) { if (sMin <= arr[i]) { iLow = i; break; } }
                      for (int i = 0; i < 40; ++i) { if (sMax <= arr[i]) { iHigh = i; break; } }

                      double colW = plot.width() / 40.0;
                      QRectF greenZone(plot.left() + iLow * colW, plot.top(), (iHigh - iLow + 1) * colW, plot.height());
                      p.fillRect(greenZone, QColor(34, 197, 94, 48));
                  }

                  // Столбцы гистограммы
                  double colW = plot.width() / 40.0;
                  for (int i = 0; i < 40; ++i) {
                      if (hist[i] <= 0) continue;
                      double barH = (hist[i] / yTop) * plot.height();
                      QRectF barR(plot.left() + i * colW + colW * 0.12,
                                  plot.bottom() - barH,
                                  colW * 0.76,
                                  barH);
                      p.setPen(QPen(QColor("#1D4ED8"), mm(0.15)));
                      p.setBrush(QColor(59, 130, 246, 175));
                      p.drawRect(barR);
                  }

                  // Огибающая кривая
                  QPainterPath curve;
                  for (int i = 0; i < 40; ++i) {
                      double cx = plot.left() + (i + 0.5) * colW;
                      double cy = plot.bottom() - (hist[i] / yTop) * plot.height();
                      if (i == 0) curve.moveTo(cx, cy);
                      else curve.lineTo(cx, cy);
                  }
                  p.setPen(QPen(QColor("#D97706"), mm(0.45), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                  p.setBrush(Qt::NoBrush);
                  p.drawPath(curve);

                  p.setPen(QPen(colDarkBorder, mm(0.25)));
                  p.drawRect(plot);

                  p.setFont(makeFont(6.5, false));
                  p.setPen(colSubText);
                  for (int cls : { 1, 10, 20, 30, 40 }) {
                      double tx = plot.left() + (cls - 0.5) * colW;
                      p.drawText(QRectF(tx - mm(4.0), plot.bottom() + mm(0.5), mm(8.0), mm(4.5)),
                                 Qt::AlignCenter, QString::number(cls));
                  }
              };

              // Ряд 1: Гистограммы распределений (Ci, DsA, Hi)
              double row1H = mm(62.0);
              int histCount = 1 + (res.canCalcDsa ? 1 : 0) + (res.canCalcHi ? 1 : 0);
              double histGap = mm(3.0);
              double histW = (contentW - histGap * (histCount - 1)) / histCount;

              double hx = marginL;
              drawVectorHistogram(QRectF(hx, curY, histW, row1H), "Кубитальный индекс (Ci)", res.histCi, 0);
              hx += histW + histGap;
              if (res.canCalcDsa) {
                  drawVectorHistogram(QRectF(hx, curY, histW, row1H), "Дискоидальное смещение (DsA)", res.histDsA, 1);
                  hx += histW + histGap;
              }
              if (res.canCalcHi) {
                  drawVectorHistogram(QRectF(hx, curY, histW, row1H), "Гантельный индекс (Hi)", res.histHi, 2);
              }
              curY += row1H + mm(4.5);

              // Ряд 2: Породный состав семьи (кольцевые векторные диаграммы с легендой)
              auto drawCompositionCard = [&](const QRectF &box, const QString &title, bool probabilistic) {
                  p.setPen(QPen(colBorder, mm(0.25)));
                  p.setBrush(Qt::white);
                  p.drawRoundedRect(box, mm(1.5), mm(1.5));

                  p.setFont(makeFont(8.8, true));
                  p.setPen(colInk);
                  p.drawText(QRectF(box.left() + mm(3.0), box.top() + mm(1.5), box.width() - mm(6.0), mm(5.5)),
                             Qt::AlignLeft | Qt::AlignVCenter, title);

                  struct SliceItem { QString name; double pct; QColor col; };
                  QVector<SliceItem> items;
                  double knownSum = 0.0;
                  if (!probabilistic) {
                      for (int i = 0; i < m_breedStandards.size() && i < res.breedCounts.size(); ++i) {
                          if (res.breedCounts[i] > 0) {
                              double pct = std::floor(10000.0 * res.breedCounts[i] / res.fullGroups) / 100.0;
                              knownSum += pct;
                              items.append({ m_breedStandards[i].name, pct, m_breedStandards[i].color });
                          }
                      }
                      if (res.hybridCount > 0) {
                          items.append({ "Помесь", qMax(0.0, 100.0 - knownSum), m_samplePlotColor });
                      }
                  } else {
                      for (int i = 0; i < m_breedStandards.size() && i < res.kartashevPct.size(); ++i) {
                          double pct = res.kartashevPct[i];
                          if (pct > 0.0) {
                              knownSum += pct;
                              items.append({ m_breedStandards[i].name, pct, m_breedStandards[i].color });
                          }
                      }
                      if (knownSum < 99.99) {
                          items.append({ "Помесь", qMax(0.0, 100.0 - knownSum), m_samplePlotColor });
                      }
                  }

                  double pieD = qMin(box.height() - mm(11.0), box.width() * 0.36);
                  QRectF pieRect(box.left() + mm(4.0), box.top() + mm(8.0) + ((box.height() - mm(10.0) - pieD) * 0.5),
                                 pieD, pieD);
                  double startAngle = 90.0 * 16.0;
                  for (const SliceItem &it : items) {
                      double spanAngle = -(it.pct / 100.0) * 360.0 * 16.0;
                      p.setPen(QPen(Qt::white, mm(0.35)));
                      p.setBrush(it.col);
                      p.drawPie(pieRect, qRound(startAngle), qRound(spanAngle));
                      startAngle += spanAngle;
                  }
                  double holeD = pieD * 0.44;
                  QRectF holeRect(pieRect.center().x() - holeD * 0.5, pieRect.center().y() - holeD * 0.5, holeD, holeD);
                  p.setPen(Qt::NoPen);
                  p.setBrush(Qt::white);
                  p.drawEllipse(holeRect);

                  double legX = pieRect.right() + mm(3.5);
                  double legW = box.right() - legX - mm(2.5);
                  double legY = box.top() + mm(8.0);
                  double textAreaW = qMax(mm(15.0), legW - mm(4.5));
                  QFont legFont = makeFont(7.4, false);
                  p.setFont(legFont);
                  QFontMetricsF legFm(legFont, device);

                  for (const SliceItem &it : items) {
                      const QString labelText = QString("%1 — %2%").arg(it.name).arg(it.pct, 0, 'f', 2);
                      QRectF textBounds = legFm.boundingRect(
                          QRectF(0, 0, textAreaW, mm(40.0)),
                          Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
                          labelText
                      );
                      double itemH = qMax(legFm.lineSpacing(), textBounds.height()) + mm(1.2);
                      if (legY + itemH > box.bottom() - mm(1.0)) break;

                      p.setPen(QPen(colDarkBorder, mm(0.2)));
                      p.setBrush(it.col);
                      p.drawRect(QRectF(legX, legY + mm(0.7), mm(3.0), mm(3.0)));

                      p.setPen(colInk);
                      p.drawText(QRectF(legX + mm(4.2), legY, textAreaW, itemH + mm(3.0)),
                                 Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
                                 labelText);
                      legY += itemH + mm(0.8);
                  }


              };

              double row2H = mm(56.0);
              double compGap = mm(4.0);
              double compW = (contentW - compGap) * 0.5;
              drawCompositionCard(QRectF(marginL, curY, compW, row2H), "Породный состав по особям (фактический)", false);
              drawCompositionCard(QRectF(marginL + compW + compGap, curY, compW, row2H), "Породный состав по методике А. Карташева", true);
              curY += row2H + mm(4.5);
              // Ряд 3: Диаграммы рассеяния (DsA/Ci, DsA/Hi, Hi/Ci + при наличии хоботка Ci/Dh)
              if (res.canCalcDsa) {
                  auto drawVectorScatter = [&](const QRectF &box, const QString &title,
                                               const QVector<double> &xv, const QVector<double> &yv,
                                               const ColumnStats &sx, const ColumnStats &sy, int pairType) {
                      p.save();
                      p.setPen(QPen(colBorder, mm(0.25)));
                      p.setBrush(QBrush(Qt::white));
                      p.drawRoundedRect(box, mm(1.5), mm(1.5));

                      p.setFont(makeFont(8.5, true));
                      p.setPen(colInk);
                      p.drawText(QRectF(box.left() + mm(2.0), box.top() + mm(1.2), box.width() - mm(4.0), mm(5.2)),
                                 Qt::AlignCenter, title);

                      QRectF plot(box.left() + mm(9.5), box.top() + mm(7.2),
                                  box.width() - mm(12.0), box.height() - mm(13.0));
                      int n = qMin(xv.size(), yv.size());
                      if (n <= 0 || plot.width() <= 2.0 || plot.height() <= 2.0) {
                          p.restore();
                          return;
                      }

                      double minX = xv[0], maxX = xv[0];
                      double minY = yv[0], maxY = yv[0];
                      for (int i = 1; i < n; ++i) {
                          minX = qMin(minX, xv[i]); maxX = qMax(maxX, xv[i]);
                          minY = qMin(minY, yv[i]); maxY = qMax(maxY, yv[i]);
                      }
                      minX = qMin(minX, sx.ciMin); maxX = qMax(maxX, sx.ciMax);
                      minY = qMin(minY, sy.ciMin); maxY = qMax(maxY, sy.ciMax);

                      double spanX = maxX - minX;
                      double spanY = maxY - minY;
                      double padX = (spanX > 1e-6) ? (spanX * 0.16) : qMax(0.15, qAbs(minX) * 0.15);
                      double padY = (spanY > 1e-6) ? (spanY * 0.16) : qMax(0.15, qAbs(minY) * 0.15);
                      minX -= padX; maxX += padX;
                      minY -= padY; maxY += padY;

                      auto mapPt = [&](double vx, double vy) -> QPointF {
                          double px = plot.left() + ((vx - minX) / qMax(1e-9, maxX - minX)) * plot.width();
                          double py = plot.bottom() - ((vy - minY) / qMax(1e-9, maxY - minY)) * plot.height();
                          return QPointF(px, py);
                      };

                      auto drawOutlineOnly = [&](const QRectF &r) {
                          QPolygonF poly;
                          poly << r.topLeft() << r.topRight() << r.bottomRight() << r.bottomLeft() << r.topLeft();
                          p.drawPolyline(poly);
                      };

                      p.setPen(QPen(QColor("#E2E8F0"), mm(0.2)));
                      for (int g = 1; g < 5; ++g) {
                          double gx = plot.left() + (g / 5.0) * plot.width();
                          double gy = plot.top() + (g / 5.0) * plot.height();
                          p.drawLine(QPointF(gx, plot.top()), QPointF(gx, plot.bottom()));
                          p.drawLine(QPointF(plot.left(), gy), QPointF(plot.right(), gy));
                      }

                      // Эталонные зоны пород (рисуем полилинией — заливка исключена)
                      for (const BreedStandard &b : m_breedStandards) {
                          double bx1 = 0, bx2 = 0, by1 = 0, by2 = 0;
                          if (pairType == 0)      { bx1 = b.ciMin;   bx2 = b.ciMax;   by1 = b.dsaMin; by2 = b.dsaMax; }
                          else if (pairType == 1) { bx1 = b.hiMin;   bx2 = b.hiMax;   by1 = b.dsaMin; by2 = b.dsaMax; }
                          else if (pairType == 2) { bx1 = b.ciMin;   bx2 = b.ciMax;   by1 = b.hiMin;  by2 = b.hiMax; }
                          else                    { bx1 = b.probMin; bx2 = b.probMax; by1 = b.ciMin;  by2 = b.ciMax; }
                          QRectF zr = QRectF(mapPt(bx1, by1), mapPt(bx2, by2)).normalized().intersected(plot);
                          if (zr.width() > 1.0 && zr.height() > 1.0) {
                              QColor edgeCol = b.color.darker(115);
                              p.setPen(QPen(edgeCol, mm(0.4), Qt::DashLine));
                              drawOutlineOnly(zr);
                          }
                      }

                      // Рамка 95% доверительного интервала и перекрестие среднего значения (M)
                      QRectF ciR = QRectF(mapPt(sx.ciMin, sy.ciMin), mapPt(sx.ciMax, sy.ciMax)).normalized().intersected(plot);
                      if (ciR.width() > 0.5 || ciR.height() > 0.5) {
                          if (ciR.width() < mm(0.8)) ciR.adjust(-mm(0.4), 0, mm(0.4), 0);
                          if (ciR.height() < mm(0.8)) ciR.adjust(0, -mm(0.4), 0, mm(0.4));
                          p.setPen(QPen(QColor("#0F172A"), mm(0.45), Qt::SolidLine));
                          drawOutlineOnly(ciR);
                      }
                      QPointF meanPt = mapPt(sx.mean, sy.mean);
                      if (plot.contains(meanPt)) {
                          double cr = mm(1.3);
                          p.setPen(QPen(QColor("#DC2626"), mm(0.4)));
                          p.drawLine(QPointF(meanPt.x() - cr, meanPt.y()), QPointF(meanPt.x() + cr, meanPt.y()));
                          p.drawLine(QPointF(meanPt.x(), meanPt.y() - cr), QPointF(meanPt.x(), meanPt.y() + cr));
                      }

                      // Точки образцов
                      for (int i = 0; i < n; ++i) {
                          QPointF pt = mapPt(xv[i], yv[i]);
                          if (plot.contains(pt)) {
                              p.setPen(QPen(Qt::white, mm(0.25)));
                              p.setBrush(QBrush(QColor("#1D4ED8")));
                              p.drawEllipse(pt, mm(1.0), mm(1.0));
                          }
                      }

                      p.setPen(QPen(colDarkBorder, mm(0.25)));
                      drawOutlineOnly(plot);

                      p.setFont(makeFont(6.5, false));
                      p.setPen(colSubText);
                      p.drawText(QRectF(plot.left(), plot.bottom() + mm(0.4), plot.width() * 0.5, mm(4.2)),
                                 Qt::AlignLeft | Qt::AlignVCenter, QString::number(minX, 'f', 2));
                      p.drawText(QRectF(plot.left() + plot.width() * 0.5, plot.bottom() + mm(0.4), plot.width() * 0.5, mm(4.2)),
                                 Qt::AlignRight | Qt::AlignVCenter, QString::number(maxX, 'f', 2));
                      p.drawText(QRectF(box.left() + mm(0.5), plot.top(), mm(8.2), mm(4.2)),
                                 Qt::AlignRight | Qt::AlignTop, QString::number(maxY, 'f', 1));
                      p.drawText(QRectF(box.left() + mm(0.5), plot.bottom() - mm(4.2), mm(8.2), mm(4.2)),
                                 Qt::AlignRight | Qt::AlignBottom, QString::number(minY, 'f', 1));
                      p.restore();
                  };


                  double row3H = qMax(mm(55.0), (footerTopY - curY) - mm(4.0));
                  bool showDhScatter = (res.hasProboscis && res.probInMm);
                  int scCount = 1 + (res.canCalcHi ? 2 : 0) + (showDhScatter ? 1 : 0);
                  double scGap = mm(3.0);
                  double scW = (contentW - scGap * (scCount - 1)) / scCount;

                  double sxPos = marginL;
                  drawVectorScatter(QRectF(sxPos, curY, scW, row3H), "Рассеяние DsA / Ci",
                                    res.ciVals, res.dsaVals, res.statCi, res.statDsa, 0);
                  sxPos += scW + scGap;

                  if (res.canCalcHi) {
                      drawVectorScatter(QRectF(sxPos, curY, scW, row3H), "Рассеяние DsA / Hi",
                                        res.hiVals, res.dsaVals, res.statHi, res.statDsa, 1);
                      sxPos += scW + scGap;

                      drawVectorScatter(QRectF(sxPos, curY, scW, row3H), "Рассеяние Hi / Ci",
                                        res.ciVals, res.hiVals, res.statCi, res.statHi, 2);
                      sxPos += scW + scGap;
                  }
                  if (showDhScatter) {
                      drawVectorScatter(QRectF(sxPos, curY, scW, row3H), "Рассеяние Ci / Dh",
                                        res.probVals, res.ciVals, res.statProb, res.statCi, 3);
                  }
              }
          }

          // =========================================================================
          // РАЗДЕЛ 3: СПРАВОЧНАЯ ТАБЛИЦА ЭТАЛОНОВ ПОРОД
          // =========================================================================
          if (opts.includeBreeds && !m_breedStandards.isEmpty()) {
              p.setBrush(Qt::NoBrush);
              double curY = beginPage(pageNum == 0);

              p.setFont(makeFont(12.0, true));
              p.setPen(colInk);
              p.drawText(QRectF(marginL, curY, contentW, mm(7.0)),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         "Справочная таблица используемых эталонов пород");
              curY += mm(8.5);

              QVector<double> bColW = {
                  mm(10.0), // №
                  contentW - mm(10.0 + 36.0 + 24.0 + 26.0 + 24.0 + 24.0),
                  mm(36.0), // Латынь
                  mm(24.0), // Ci
                  mm(26.0), // DsA
                  mm(24.0), // Hi
                  mm(24.0)  // Dh
              };
              const QStringList bHdrs = {
                  "№", "Порода пчёл", "Латинское название", "Ci", "DsA, °", "Hi", "Dh, мм"
              };

              double bHdrH = mm(7.5);
              p.fillRect(QRectF(marginL, curY, contentW, bHdrH), Qt::white);
              p.setPen(QPen(colDarkBorder, mm(0.25)));
              p.drawRect(QRectF(marginL, curY, contentW, bHdrH));

              double bx = marginL;
              p.setFont(makeFont(8.5, true));
              p.setPen(colInk);
              for (int c = 0; c < bColW.size(); ++c) {
                  if (c > 0) p.drawLine(QPointF(bx, curY), QPointF(bx, curY + bHdrH));
                  p.drawText(QRectF(bx + mm(1.0), curY, bColW[c] - mm(2.0), bHdrH), Qt::AlignCenter, bHdrs[c]);
                  bx += bColW[c];
              }
              curY += bHdrH;

              const double minBRowH = mm(7.0);
              for (int i = 0; i < m_breedStandards.size(); ++i) {
                  const BreedStandard &b = m_breedStandards[i];
                  QStringList vals = {
                      QString::number(i + 1),
                      b.name,
                      b.latinName,
                      QString("%1 – %2").arg(b.ciMin, 0, 'f', 2).arg(b.ciMax, 0, 'f', 2),
                      QString("%1 – %2").arg(b.dsaMin, 0, 'f', 2).arg(b.dsaMax, 0, 'f', 2),
                      QString("%1 – %2").arg(b.hiMin, 0, 'f', 3).arg(b.hiMax, 0, 'f', 3),
                      QString("%1 – %2").arg(b.probMin, 0, 'f', 1).arg(b.probMax, 0, 'f', 1)
                  };

                  // Авторасчёт высоты строки по самому длинному тексту (название или латинское имя)
                  double dynRowH = minBRowH;
                  for (int c = 1; c <= 2; ++c) {
                      QFont cellFont = makeFont(8.2, false, c == 2);
                      QFontMetricsF fmCell(cellFont, device);
                      double availW = qMax(mm(10.0), bColW[c] - mm(3.0));
                      QRectF br = fmCell.boundingRect(
                          QRectF(0, 0, availW, mm(60.0)),
                          Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap,
                          vals[c]
                      );
                      dynRowH = qMax(dynRowH, br.height() + mm(2.6));
                  }

                  QRectF rRect(marginL, curY, contentW, dynRowH);
                  p.fillRect(rRect, Qt::white);
                  p.setPen(QPen(colBorder, mm(0.22)));
                  p.drawRect(rRect);

                  bx = marginL;
                  for (int c = 0; c < bColW.size(); ++c) {
                      if (c > 0) p.drawLine(QPointF(bx, curY), QPointF(bx, curY + dynRowH));
                      p.setFont(makeFont(8.2, c == 0, c == 2));
                      p.setPen(colInk);
                      if (c == 1 || c == 2) {
                          p.drawText(QRectF(bx + mm(1.5), curY, bColW[c] - mm(3.0), dynRowH),
                                     Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap, vals[c]);
                      } else {
                          p.drawText(QRectF(bx + mm(1.0), curY, bColW[c] - mm(2.0), dynRowH),
                                     Qt::AlignCenter, vals[c]);
                      }
                      bx += bColW[c];
                  }
                  curY += dynRowH;
              }

          }

          // =========================================================================
          // РАЗДЕЛ 4: ВЕДОМОСТЬ ПОШТУЧНЫХ ПРОМЕРОВ ВСЕХ ОБРАЗЦОВ
          // =========================================================================
          if (opts.includeSamples) {
              p.setBrush(Qt::NoBrush);
              QStringList sHdrs;

              QVector<double> sWidths;
              sHdrs << "№";
              sWidths << mm(13.0);

              sHdrs << "Кубитальный\nиндекс (Ci)";
              sWidths << mm(28.0);

              if (res.canCalcDsa) {
                  sHdrs << "Дискоидальное\nсмещение (DsA, °)";
                  sWidths << mm(32.0);
              }
              if (res.canCalcHi) {
                  sHdrs << "Гантельный\nиндекс (Hi)";
                  sWidths << mm(28.0);
              }
              if (res.hasProboscis) {
                  sHdrs << (res.probInMm ? "Длина\nхоботка (Dh, мм)" : "Длина\nхоботка (px)");
                  sWidths << mm(28.0);
              }

              double usedW = 0.0;
              for (double w : sWidths) usedW += w;
              sHdrs << "Предполагаемая порода";
              sWidths << qMax(mm(35.0), contentW - usedW);
              const double hdrH = mm(9.0);
              const double baseRowH = mm(5.6);
              double curY = 0.0;

              auto drawSamplesTableHeader = [&](bool isFirstTablePage) {
                  curY = beginPage(pageNum == 0);
                  p.setFont(makeFont(11.5, true));
                  p.setPen(colInk);
                  p.drawText(QRectF(marginL, curY, contentW, mm(6.5)),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             isFirstTablePage
                                 ? QString("Ведомость индивидуальных промеров образцов (%1 шт.)").arg(res.fullGroups)
                                 : "Ведомость индивидуальных промеров образцов (продолжение)");
                  curY += mm(7.5);

                  QRectF hRect(marginL, curY, contentW, hdrH);
                  p.fillRect(hRect, Qt::white);
                  p.setBrush(Qt::NoBrush);
                  p.setPen(QPen(colDarkBorder, mm(0.28)));
                  p.drawRect(hRect);

                  double sx = marginL;
                  p.setFont(makeFont(8.2, true));
                  for (int c = 0; c < sWidths.size(); ++c) {
                      if (c > 0) {
                          p.setPen(QPen(colDarkBorder, mm(0.28)));
                          p.drawLine(QPointF(sx, curY), QPointF(sx, curY + hdrH));
                      }
                      p.setPen(colInk);
                      p.drawText(QRectF(sx + mm(1.0), curY, sWidths[c] - mm(2.0), hdrH),
                                 Qt::AlignCenter | Qt::TextWordWrap, sHdrs[c]);
                      sx += sWidths[c];
                  }
                  curY += hdrH;
              };

              drawSamplesTableHeader(true);

              QFont sampleFont = makeFont(8.2, false);
              QFontMetricsF sampleFm(sampleFont, device);
              double breedColW = qMax(mm(20.0), sWidths.last() - mm(4.0));

              for (int g = 0; g < res.fullGroups; ++g) {
                  QStringList rowVals;
                  rowVals << QString::number(res.sampleNumbers[g]);
                  rowVals << QString::number(res.ciVals[g], 'f', 3);
                  if (res.canCalcDsa)   rowVals << QString::number(res.dsaVals[g], 'f', 2);
                  if (res.canCalcHi)    rowVals << QString::number(res.hiVals[g], 'f', 3);
                  if (res.hasProboscis) rowVals << QString::number(res.probVals[g], 'f', 2);
                  rowVals << res.sampleBreedLabels[g];

                  // Авторасчёт высоты строки для длинных названий пород в последнем столбце
                  QRectF breedBounds = sampleFm.boundingRect(
                      QRectF(0, 0, breedColW, mm(40.0)),
                      Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap,
                      rowVals.last()
                  );
                  double curRowH = qMax(baseRowH, breedBounds.height() + mm(2.0));

                  if (curY + curRowH > footerTopY - mm(3.0)) {
                      drawSamplesTableHeader(false);
                  }

                  QRectF rRect(marginL, curY, contentW, curRowH);
                  p.fillRect(rRect, Qt::white);
                  p.setBrush(Qt::NoBrush);
                  p.setPen(QPen(colBorder, mm(0.24)));
                  p.drawRect(rRect);

                  double sx = marginL;
                  for (int c = 0; c < sWidths.size(); ++c) {
                      if (c > 0) {
                          p.setPen(QPen(colBorder, mm(0.24)));
                          p.drawLine(QPointF(sx, curY), QPointF(sx, curY + curRowH));
                      }
                      bool isBreedCol = (c == sWidths.size() - 1);
                      p.setFont(makeFont(8.2, c == 0));
                      p.setPen(colInk);

                      if (isBreedCol) {
                          p.drawText(QRectF(sx + mm(2.0), curY, sWidths[c] - mm(4.0), curRowH),
                                     Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap, rowVals[c]);
                      } else {
                          p.drawText(QRectF(sx + mm(1.0), curY, sWidths[c] - mm(2.0), curRowH),
                                     Qt::AlignCenter, rowVals[c]);
                      }
                      sx += sWidths[c];
                  }
                  curY += curRowH;
              }

              // Строка подписи оператора в конце ведомости

              if (curY + mm(12.0) > footerTopY - mm(2.0)) {
                  curY = beginPage(false);
              } else {
                  curY += mm(6.0);
              }

              p.setFont(makeFont(9.0, false));
              p.setPen(colInk);
              QString opText = opts.operatorName.isEmpty()
                      ? "Оператор / Селекционер: ___________________________     Подпись: _______________"
                      : QString("Оператор / Селекционер: %1     Подпись: _______________").arg(opts.operatorName);
              p.drawText(QRectF(marginL, curY, contentW, mm(6.0)), Qt::AlignRight | Qt::AlignVCenter, opText);

          }

          p.end();
          return true;
      }





