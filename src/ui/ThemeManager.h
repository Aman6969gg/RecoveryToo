#pragma once

#include <QObject>
#include <QString>
#include <QApplication>

// ─────────────────────────────────────────────────────────────────────────────
// ThemeManager — applies the dark cybersecurity theme to the Qt application
//
// Uses QApplication::setStyleSheet() with a comprehensive dark palette.
// Colors inspired by professional forensic tools (Autopsy, Wireshark dark).
// ─────────────────────────────────────────────────────────────────────────────

class ThemeManager : public QObject
{
    Q_OBJECT

public:
    static ThemeManager& instance();

    void applyDarkTheme (QApplication& app);
    void applyLightTheme(QApplication& app);
    void applyTheme     (QApplication& app, const QString& name);

    // Color constants for use in custom widgets
    static constexpr const char* kBgPrimary    = "#0D1117";
    static constexpr const char* kBgSecondary  = "#161B22";
    static constexpr const char* kBgTertiary   = "#21262D";
    static constexpr const char* kAccentGreen  = "#00FF88";
    static constexpr const char* kAccentBlue   = "#58A6FF";
    static constexpr const char* kAccentOrange = "#F78166";
    static constexpr const char* kTextPrimary  = "#E6EDF3";
    static constexpr const char* kTextMuted    = "#8B949E";
    static constexpr const char* kBorderColor  = "#30363D";

private:
    ThemeManager() = default;
    static QString darkStyleSheet();
};
