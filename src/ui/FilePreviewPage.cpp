#include "FilePreviewPage.h"
#include "../utils/HexUtils.h"
#include "../utils/FormatUtils.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFile>
#include <QFileInfo>
#include <QPixmap>
#include <QImageReader>
#include <QScrollArea>
#include <QPushButton>
#include <QGroupBox>
#include <QTabWidget>

FilePreviewPage::FilePreviewPage(QWidget* parent) : QWidget(parent) { setupUi(); }

void FilePreviewPage::setupUi()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);

    // ── Title + info bar ──────────────────────────────────────────────────────
    QLabel* title = new QLabel("👁  File Preview", this);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #58A6FF;");
    layout->addWidget(title);

    m_infoLabel = new QLabel("Double-click a file in the Recovery Explorer to preview it.", this);
    m_infoLabel->setStyleSheet(
        "color: #8B949E; font-size: 12px;"
        "background-color: #161B22; border: 1px solid #30363D;"
        "border-radius: 4px; padding: 8px;");
    m_infoLabel->setWordWrap(true);
    layout->addWidget(m_infoLabel);

    // ── Tab widget: Image / Text / Hex ────────────────────────────────────────
    m_tabs = new QTabWidget(this);
    m_tabs->setStyleSheet(
        "QTabBar::tab { padding: 6px 16px; }"
        "QTabBar::tab:selected { color: #58A6FF; }");

    // Image tab
    QScrollArea* imgScroll = new QScrollArea(m_tabs);
    imgScroll->setWidgetResizable(true);
    imgScroll->setAlignment(Qt::AlignCenter);
    imgScroll->setStyleSheet("background-color: #0D1117; border: none;");
    m_imageLabel = new QLabel(imgScroll);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setStyleSheet("background-color: #0D1117;");
    m_imageLabel->setText("No image loaded.");
    imgScroll->setWidget(m_imageLabel);
    m_tabs->addTab(imgScroll, "🖼  Image");

    // Text tab
    m_textView = new QPlainTextEdit(m_tabs);
    m_textView->setReadOnly(true);
    m_textView->setStyleSheet(
        "background-color: #0D1117; color: #E6EDF3;"
        "font-family: 'JetBrains Mono', monospace; font-size: 12px;"
        "border: none;");
    m_tabs->addTab(m_textView, "📄  Text");

    // Hex tab
    m_hexView = new QPlainTextEdit(m_tabs);
    m_hexView->setReadOnly(true);
    m_hexView->setStyleSheet(
        "background-color: #0D1117; color: #00FF88;"
        "font-family: 'JetBrains Mono', monospace; font-size: 12px;"
        "border: none;");
    m_tabs->addTab(m_hexView, "🔢  Hex Dump");

    layout->addWidget(m_tabs, 1);

    // ── Bottom: file path label ───────────────────────────────────────────────
    m_pathLabel = new QLabel("", this);
    m_pathLabel->setStyleSheet("color: #484F58; font-size: 11px;");
    m_pathLabel->setWordWrap(true);
    layout->addWidget(m_pathLabel);
}

void FilePreviewPage::previewFile(const QString& path)
{
    if (path.isEmpty()) return;

    QFileInfo fi(path);
    if (!fi.exists()) {
        m_infoLabel->setText(QString("⚠  File not found: %1").arg(path));
        m_infoLabel->setStyleSheet(
            "color: #F78166; font-size: 12px;"
            "background-color: #2A1A1A; border: 1px solid #F78166;"
            "border-radius: 4px; padding: 8px;");
        return;
    }

    // Update info bar
    m_infoLabel->setText(
        QString("<b>%1</b>  ·  <span style='color:#58A6FF'>%2</span>"
                "  ·  %3  ·  <span style='color:#8B949E'>%4</span>")
            .arg(fi.fileName().toHtmlEscaped(),
                 fi.suffix().toUpper(),
                 FormatUtils::formatSize(fi.size()),
                 fi.lastModified().toString("yyyy-MM-dd HH:mm:ss")));
    m_infoLabel->setStyleSheet(
        "color: #E6EDF3; font-size: 12px;"
        "background-color: #161B22; border: 1px solid #30363D;"
        "border-radius: 4px; padding: 8px;");

    m_pathLabel->setText(path);

    const QString ext = fi.suffix().toLower();

    // ── Always load hex dump (first 4 KB) ─────────────────────────────────────
    {
        QFile f(path);
        if (f.open(QIODevice::ReadOnly)) {
            QByteArray data = f.read(4096);
            m_hexView->setPlainText(HexUtils::hexDump(data));
        }
    }

    // ── Image preview ─────────────────────────────────────────────────────────
    if (ext == "jpg" || ext == "jpeg" || ext == "png" || ext == "webp" ||
        ext == "bmp" || ext == "gif"  || ext == "tiff" || ext == "tif") {

        // Use QImageReader for better error reporting than QPixmap directly
        QImageReader reader(path);
        reader.setAutoTransform(true);

        if (reader.canRead()) {
            QImage img = reader.read();
            if (!img.isNull()) {
                QPixmap px = QPixmap::fromImage(img);
                // Scale to fit the label while keeping aspect ratio
                QSize maxSize(1200, 900);
                if (px.width() > maxSize.width() || px.height() > maxSize.height())
                    px = px.scaled(maxSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

                m_imageLabel->setPixmap(px);
                m_imageLabel->resize(px.size());
                m_tabs->setCurrentIndex(0);  // Switch to image tab
                return;
            }
        }

        // Image failed to load — show why
        m_imageLabel->setText(
            QString("⚠  Could not decode image\n\nError: %1\n\n"
                    "The file may be partially recovered or corrupt.\n"
                    "Check the Hex Dump tab to inspect the raw data.")
                .arg(reader.errorString()));
        m_imageLabel->setStyleSheet(
            "color: #F78166; background-color: #0D1117; padding: 20px;");
        m_tabs->setCurrentIndex(0);
        return;
    }

    // ── Text preview ──────────────────────────────────────────────────────────
    if (ext == "txt" || ext == "log" || ext == "csv" || ext == "json" ||
        ext == "xml" || ext == "sh"  || ext == "py"  || ext == "md") {
        QFile f(path);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QByteArray raw = f.read(128 * 1024);  // 128 KB max
            // Try UTF-8 first, fall back to Latin-1
            QString text = QString::fromUtf8(raw);
            if (text.contains(QChar(0xFFFD)))  // replacement char = bad UTF-8
                text = QString::fromLatin1(raw);
            m_textView->setPlainText(text);
            m_tabs->setCurrentIndex(1);
            return;
        }
    }

    // ── PDF: show first-page info from header ─────────────────────────────────
    if (ext == "pdf") {
        QFile f(path);
        if (f.open(QIODevice::ReadOnly)) {
            QByteArray header = f.read(1024);
            QString info = QString("PDF File\nSize: %1\n\nHeader:\n%2")
                               .arg(FormatUtils::formatSize(fi.size()))
                               .arg(QString::fromLatin1(header).left(256));
            m_textView->setPlainText(info);
            m_tabs->setCurrentIndex(1);
            return;
        }
    }

    // ── Default: hex dump ─────────────────────────────────────────────────────
    m_tabs->setCurrentIndex(2);
}
