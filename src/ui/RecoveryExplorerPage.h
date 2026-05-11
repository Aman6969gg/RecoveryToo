#pragma once
#include <QWidget>
#include <QTableView>
#include <QLineEdit>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include "../models/RecoveredFileModel.h"

class QSortFilterProxyModel;

class RecoveryExplorerPage : public QWidget {
    Q_OBJECT
public:
    explicit RecoveryExplorerPage(QWidget* parent = nullptr);

public slots:
    void addFile(const RecoveredFileEntry& entry);
    void clearFiles();

signals:
    void filePreviewRequested(const QString& path);  // emitted on double-click

private slots:
    void onRecoverSelected();
    void onSelectionChanged(int selected, int total);
    void onTableDoubleClicked(const QModelIndex& index);

private:
    void setupUi();
    void setupToolbar(QVBoxLayout* layout);

    RecoveredFileModel*     m_model;
    QSortFilterProxyModel*  m_proxy;
    QTableView*             m_table;
    QLineEdit*              m_filterEdit;
    QComboBox*              m_typeFilterCombo;
    QLabel*                 m_countLabel;
    QLabel*                 m_selectionLabel;
    QPushButton*            m_recoverBtn;
    QString                 m_outputDir;
};
