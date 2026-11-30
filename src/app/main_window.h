#pragma once

#include <QByteArray>
#include <QMainWindow>

#include "core/settings.h"

class QCloseEvent;
class QComboBox;
class QEvent;
class QFrame;
class QListWidget;
class QListWidgetItem;
class QStackedWidget;

namespace mtb {

class HomePage;
class ToolHistory;
class ToolRegistry;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(ToolRegistry& registry, Settings& settings, ToolHistory& history,
               QWidget* parent = nullptr);
    void startLocalFileIndexing();

protected:
    void changeEvent(QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    void buildNavigation();
    void setPracticalSubcategoriesVisible(bool visible);
    QWidget* createSettingsPage();
    void handleNavigation(QListWidgetItem* item);
    void openTool(const QString& toolId);
    void showToolOverview(const QString& toolId);
    void returnToPreviousView();
    void applyTheme(Theme theme);
    void setWorkspaceFullscreen(bool enabled);
    void toggleWorkspaceFullscreen();
    void applyWorkspaceFullscreenChrome(bool enabled);
    void focusFullscreenWorkspace();
    void syncWorkspaceFullscreenButton();

    ToolRegistry& registry_;
    Settings& settings_;
    ToolHistory& history_;
    QListWidget* navigation_;
    QStackedWidget* pages_;
    HomePage* homePage_;
    QWidget* settingsPage_{nullptr};
    QWidget* toolPage_{nullptr};
    QWidget* sidebar_{nullptr};
    QFrame* sidebarSeparator_{nullptr};
    QComboBox* themeSelector_{nullptr};
    bool workspaceFullscreen_{false};
    bool workspaceFullscreenGuard_{false};
    QByteArray preFullscreenGeometry_;
    bool preFullscreenMaximized_{false};
};

}  // namespace mtb
