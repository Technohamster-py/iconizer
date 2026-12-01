#include "appsettings.h"

AppSettings::AppSettings(QObject* parent)
    : QObject(parent),
      m_darkTheme(m_settings.value(QStringLiteral("appearance/darkTheme"), false).toBool())
{
}

bool AppSettings::darkTheme() const
{
    return m_darkTheme;
}

void AppSettings::setDarkTheme(bool enabled)
{
    if (m_darkTheme == enabled)
        return;

    m_darkTheme = enabled;
    m_settings.setValue(QStringLiteral("appearance/darkTheme"), enabled);
    m_settings.sync();
    emit darkThemeChanged();
}
