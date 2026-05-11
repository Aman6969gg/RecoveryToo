#pragma once
#include <QWidget>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTabWidget>

class FilePreviewPage : public QWidget {
    Q_OBJECT
public:
    explicit FilePreviewPage(QWidget* parent = nullptr);
    void previewFile(const QString& path);
private:
    void setupUi();
    QLabel*         m_imageLabel;
    QPlainTextEdit* m_textView;
    QPlainTextEdit* m_hexView;
    QTabWidget*     m_tabs;
    QLabel*         m_infoLabel;
    QLabel*         m_pathLabel;
};
