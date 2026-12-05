#include "Theme.h"

#include "DesignTokens.h"

namespace
{
QString color(const QColor& value)
{
    return value.name();
}
}

QString Theme::styleSheet()
{
    return QStringLiteral(
               "* { color: %1; font-family: \"Segoe UI\"; }"
               "QMainWindow { background-color: %2; }"
               "QFrame#sidebar, QFrame#hero {"
               "  background-color: %3;"
               "  border: 1px solid %4;"
               "  border-radius: 18px;"
               "}"
               "QLabel#brandName { font-size: 18px; font-weight: 700; }"
               "QLabel#pageTitle { font-size: 28px; font-weight: 700; }"
               "QLabel#heroTitle { font-size: 23px; font-weight: 650; }"
               "QLabel#eyebrow { color: %5; font-size: 11px; font-weight: 700; }"
               "QLabel#muted { color: %5; }"
               "QLabel#navItem {"
               "  background-color: %6;"
               "  border-radius: 10px;"
               "  color: %7;"
               "  font-weight: 600;"
               "  padding: 11px 14px;"
               "}"
               "QLabel#statusBadge {"
               "  background-color: %8;"
               "  border-radius: 10px;"
               "  color: %9;"
               "  font-size: 11px;"
               "  font-weight: 700;"
               "  padding: 8px 11px;"
               "}"
               "QLabel#formatTag {"
               "  background-color: %6;"
               "  border-radius: 8px;"
               "  color: %5;"
               "  font-weight: 600;"
               "  padding: 7px 10px;"
               "}"
               "QFrame#accentMark { background-color: %9; border-radius: 3px; }"
               "QFrame#divider { background-color: %4; max-height: 1px; }")
        .arg(color(DesignTokens::textPrimary),
             color(DesignTokens::background),
             color(DesignTokens::surface),
             color(DesignTokens::border),
             color(DesignTokens::textMuted),
             color(DesignTokens::surfaceRaised),
             color(DesignTokens::textPrimary),
             color(DesignTokens::accentSurface),
             color(DesignTokens::accent));
}
