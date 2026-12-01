#pragma once

#include <QObject>
#include <QSettings>

class AppSettings final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool darkTheme READ darkTheme WRITE setDarkTheme NOTIFY darkThemeChanged)

public:
    explicit AppSettings(QObject* parent = nullptr);
    bool darkTheme() const;
    void setDarkTheme(bool enabled);

signals:
    void darkThemeChanged();

private:
    QSettings m_settings;
    bool m_darkTheme = false;
};
