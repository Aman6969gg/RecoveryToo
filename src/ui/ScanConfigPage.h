#pragma once
#include <QWidget>
#include <QComboBox>
#include <QCheckBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QLabel>
#include <QMap>
#include <QVBoxLayout>
#include "../core/ScanSession.h"

class ScanConfigPage : public QWidget {
    Q_OBJECT
public:
    explicit ScanConfigPage(QWidget* parent = nullptr);
    ScanSession buildSession() const;
public slots:
    void setDevice(const QString& devicePath);
signals:
    void scanStarted();
private:
    void setupUi();
    void setupFileTypePanel(QWidget* parent, QVBoxLayout* layout);
    QStringList selectedExtensions() const;

    QLabel*    m_deviceLabel;
    QComboBox* m_scanTypeCombo;
    QCheckBox* m_ext4Check;
    QCheckBox* m_deepScanCheck;
    QCheckBox* m_directIOCheck;
    QSpinBox*  m_threadSpin;
    QLineEdit* m_outputEdit;
    QString    m_devicePath;

    // File type checkboxes: extension → checkbox widget
    QMap<QString, QCheckBox*> m_typeChecks;
    QCheckBox* m_allTypesCheck{nullptr};
};
