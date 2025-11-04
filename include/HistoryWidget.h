#ifndef HISTORYWIDGET_H
#define HISTORYWIDGET_H

#include <QWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QDateTime>
#include <opencv2/opencv.hpp>
#include "ScanDataStructure.h"

class HistoryDetailWidget : public QWidget {
    Q_OBJECT
public:
    explicit HistoryDetailWidget(QWidget *parent = nullptr);
    void showScan(const Scan& scan);

signals:
    void backClicked();
    void deleteClicked(const QString& scanId);
    void scanEdited(const Scan& scan);

private slots:
    void toggleImageView();
    void onEditClicked();
    void onDeleteClicked();

private:
    void setupUI();
    QImage cvMatToQImage(const cv::Mat& mat);
    void loadAndDisplayImage(bool showAnalyzed);
    
    QWidget* imageContainer;
    QLabel* imageLabel;
    QPushButton* imageToggleButton;
    QLabel* dateLabel;
    QLabel* logCountLabel;
    QLabel* volumeLabel;
    QLabel* accuracyLabel;
    QLabel* locationLabel;
    QPushButton* backButton;
    QPushButton* editButton;
    QPushButton* deleteButton;
    QPushButton* exportButton;
    
    Scan currentScan;
    bool showingAnalyzedImage;
};

class HistoryWidget : public QWidget {
    Q_OBJECT
public:
    explicit HistoryWidget(QWidget *parent = nullptr);
    void loadHistory();
    void addScan(const Scan& scan);

signals:
    void scanSelected(const QString& scanId);

private slots:
    void onSearchTextChanged(const QString& text);
    void onFilterChanged(int index);
    void onScanRowClicked(int row, int column);
    void showScanDetail(const Scan& scan);
    void onBackFromDetail();
    void onDeleteScan(const QString& scanId);

private:
    void setupUI();
    void filterScans();
    void loadDemoData();
    void addRowToTable(const Scan& scan, int row);
    bool fuzzyMatch(const QString& searchText, const Scan& scan) const;
    void loadPage(int page);
    void updatePaginationControls();
    void goToPreviousPage();
    void goToNextPage();
    void goToFirstPage();
    void goToLastPage();
    
    QStackedWidget* viewStack;
    QWidget* listView;
    HistoryDetailWidget* detailView;
    
    QLineEdit* searchBox;
    QComboBox* filterCombo;
    QTableWidget* scanTable;
    
    // Pagination
    QPushButton* firstPageBtn;
    QPushButton* prevPageBtn;
    QPushButton* nextPageBtn;
    QPushButton* lastPageBtn;
    QLabel* pageInfoLabel;
    int currentPage;
    int itemsPerPage;
    int totalPages;
    
    QList<Scan> allScans;
    QList<Scan> filteredScans;
};

#endif // HISTORYWIDGET_H

