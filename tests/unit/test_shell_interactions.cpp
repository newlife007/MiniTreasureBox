#include "app/main_window.h"
#include "core/settings.h"
#include "core/tool_history.h"
#include "core/tool_registry.h"
#include "domain/tools/builtin_tools.h"
#include "domain/tools/tool_logic.h"
#include "domain/tools/tool_widgets.h"
#include "ui/pages/home_page.h"
#include "ui/widgets/tool_card.h"
#include "ui/widgets/tool_grid.h"

#include <QApplication>
#include <QComboBox>
#include <QFrame>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScreen>
#include <QSettings>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QTextEdit>
#include <QTest>

#include <memory>

using namespace mtb;

namespace {

QListWidgetItem* itemWithText(QListWidget* list, const QString& text)
{
    for (int row = 0; row < list->count(); ++row) {
        if (list->item(row)->text().trimmed() == text) {
            return list->item(row);
        }
    }
    return nullptr;
}

void clickItem(QListWidget* list, QListWidgetItem* item)
{
    QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier,
                      list->visualItemRect(item).center());
    QCoreApplication::processEvents();
}

void pressFullScreen(QWidget* widget)
{
    const QKeyCombination combination = QKeySequence(QKeySequence::FullScreen)[0];
    QTest::keyClick(widget, combination.key(), combination.keyboardModifiers());
    QCoreApplication::processEvents();
}

QPushButton* buttonWithText(QWidget* widget, const QString& text)
{
    const auto buttons = widget->findChildren<QPushButton*>();
    for (QPushButton* button : buttons) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

class ShellInteractionsTest final : public QObject {
    Q_OBJECT

private slots:
    void searchIntersectsActiveView();
    void practicalNavigationShortcutsRecentsAndTheme();
    void toolWidgetActions();
    void workspaceFullscreenForToolsAndGames();
};

void ShellInteractionsTest::searchIntersectsActiveView()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings storage(directory.filePath(QStringLiteral("views.ini")), QSettings::IniFormat);
    Settings settings(storage);
    ToolHistory history(storage);
    ToolRegistry registry;
    registerBuiltinTools(registry);
    settings.setFavorite(QStringLiteral("base64-codec"), true);
    history.recordToolOpened(QStringLiteral("json-formatter"));

    HomePage page(registry, settings, history);
    auto* search = page.findChild<QLineEdit*>(QStringLiteral("globalSearch"));
    auto* grid = page.findChild<ToolGrid*>(QStringLiteral("toolGrid"));
    QVERIFY(search);
    QVERIFY(grid);

    page.showFavorites();
    search->setText(QStringLiteral("JSON"));
    QCOMPARE(grid->cardCount(), 0);
    search->setText(QStringLiteral("Base64"));
    QCOMPARE(grid->toolIds(), QStringList{QStringLiteral("base64-codec")});

    page.showCategory(QStringLiteral("开发工具"));
    search->setText(QStringLiteral("Base64"));
    QCOMPARE(grid->cardCount(), 0);
    search->setText(QStringLiteral("UUID"));
    QCOMPARE(grid->toolIds(), QStringList{QStringLiteral("uuid-generator")});

    page.showRecent();
    search->setText(QStringLiteral("Base64"));
    QCOMPARE(grid->cardCount(), 0);
    search->setText(QStringLiteral("JSON"));
    QCOMPARE(grid->toolIds(), QStringList{QStringLiteral("json-formatter")});
}

void ShellInteractionsTest::practicalNavigationShortcutsRecentsAndTheme()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings storage(directory.filePath(QStringLiteral("shell.ini")), QSettings::IniFormat);
    Settings settings(storage);
    ToolHistory history(storage);
    ToolRegistry registry;
    registerBuiltinTools(registry);
    settings.setFavorite(QStringLiteral("json-formatter"), true);

    MainWindow window(registry, settings, history);
    window.show();
    QCoreApplication::processEvents();

    auto* navigation = window.findChild<QListWidget*>(QStringLiteral("mainNavigation"));
    auto* grid = window.findChild<ToolGrid*>(QStringLiteral("toolGrid"));
    auto* pages = window.findChild<QStackedWidget*>(QStringLiteral("mainPages"));
    auto* search = window.findChild<QLineEdit*>(QStringLiteral("globalSearch"));
    auto* heading = window.findChild<QLabel*>(QStringLiteral("pageHeading"));
    QVERIFY(navigation);
    QVERIFY(grid);
    QVERIFY(pages);
    QVERIFY(search);
    QVERIFY(heading);

    QListWidgetItem* practical = itemWithText(navigation, QStringLiteral("实用工具"));
    QListWidgetItem* games = itemWithText(navigation, QStringLiteral("小游戏"));
    QVERIFY(practical);
    QVERIFY(games);
    const QStringList subcategoryNames{QStringLiteral("开发工具"),
                                       QStringLiteral("文本工具"),
                                       QStringLiteral("时间工具"),
                                       QStringLiteral("编码转换")};
    QList<QListWidgetItem*> subcategories;
    for (const QString& name : subcategoryNames) {
        auto* item = itemWithText(navigation, name);
        QVERIFY(item);
        QVERIFY(item->isHidden());
        QVERIFY(navigation->row(item) > navigation->row(practical));
        QVERIFY(navigation->row(item) < navigation->row(games));
        subcategories.append(item);
    }
    QListWidgetItem* development = itemWithText(navigation, QStringLiteral("开发工具"));
    QVERIFY(development);

    clickItem(navigation, practical);
    for (QListWidgetItem* item : subcategories) {
        QVERIFY(!item->isHidden());
    }
    QCOMPARE(grid->cardCount(), 6);

    QListWidgetItem* favorites = itemWithText(navigation, QStringLiteral("收藏"));
    QVERIFY(favorites);
    clickItem(navigation, favorites);
    for (QListWidgetItem* item : subcategories) {
        QVERIFY(item->isHidden());
    }
    QCOMPARE(grid->toolIds(), QStringList{QStringLiteral("json-formatter")});

    ToolCard* favoriteTool = grid->cardForTool(QStringLiteral("json-formatter"));
    QVERIFY(favoriteTool);
    auto* openButton = favoriteTool->findChild<QPushButton*>(QStringLiteral("openButton"));
    QVERIFY(openButton);
    openButton->click();
    QCoreApplication::processEvents();
    QCOMPARE(history.recentToolIds().value(0), QStringLiteral("json-formatter"));
    QCOMPARE(pages->currentWidget()->objectName(), QStringLiteral("toolPage_json-formatter"));

    auto* backButton = pages->currentWidget()->findChild<QPushButton*>(
        QStringLiteral("backButton"));
    QVERIFY(backButton);
    QCOMPARE(backButton->text(), QStringLiteral("返回上一页"));
    QCOMPARE(backButton->accessibleName(), QStringLiteral("返回上一页"));
    QVERIFY(backButton->toolTip().contains(QStringLiteral("工具列表")));
    QVERIFY(backButton->accessibleDescription().contains(QStringLiteral("工具列表")));
    backButton->click();
    QCoreApplication::processEvents();
    QCOMPARE(navigation->currentItem(), favorites);
    QCOMPARE(heading->text(), QStringLiteral("收藏工具"));
    QCOMPARE(grid->toolIds(), QStringList{QStringLiteral("json-formatter")});
    QVERIFY(!grid->toolIds().contains(QStringLiteral("base64-codec")));
    QVERIFY(pages->currentWidget()->objectName() != QStringLiteral("toolPage_json-formatter"));

    clickItem(navigation, practical);
    clickItem(navigation, development);
    QCOMPARE(grid->toolIds(),
             QStringList({QStringLiteral("json-formatter"),
                          QStringLiteral("uuid-generator")}));
    ToolCard* categoryTool = grid->cardForTool(QStringLiteral("json-formatter"));
    QVERIFY(categoryTool);
    categoryTool->findChild<QPushButton*>(QStringLiteral("openButton"))->click();
    QCoreApplication::processEvents();
    QCOMPARE(pages->currentWidget()->objectName(), QStringLiteral("toolPage_json-formatter"));

    QTest::keyClick(&window, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCOMPARE(navigation->currentItem(), development);
    QCOMPARE(heading->text(), QStringLiteral("分类：开发工具"));
    QCOMPARE(grid->toolIds(),
             QStringList({QStringLiteral("json-formatter"),
                          QStringLiteral("uuid-generator")}));

    QListWidgetItem* recent = itemWithText(navigation, QStringLiteral("最近使用"));
    QVERIFY(recent);
    clickItem(navigation, recent);
    QCOMPARE(grid->toolIds(), QStringList{QStringLiteral("json-formatter")});
    ToolCard* themedCard = grid->cardForTool(QStringLiteral("json-formatter"));
    QVERIFY(themedCard);

    QListWidgetItem* settingsItem = itemWithText(navigation, QStringLiteral("设置"));
    QVERIFY(settingsItem);
    clickItem(navigation, settingsItem);
    QCOMPARE(pages->currentWidget()->objectName(), QStringLiteral("settingsPage"));
    auto* themeSelector = window.findChild<QComboBox*>(QStringLiteral("themeSelector"));
    QVERIFY(themeSelector);
    themeSelector->setCurrentIndex(themeSelector->findData(static_cast<int>(Theme::Dark)));
    QCoreApplication::processEvents();
    QCOMPARE(settings.theme(), Theme::Dark);
    QCOMPARE(QApplication::palette().color(QPalette::Window), QColor(45, 45, 48));
    QVERIFY(themedCard->palette().color(QPalette::WindowText).lightness()
            > themedCard->palette().color(QPalette::Base).lightness());

    QTest::keyClick(&window, Qt::Key_K, Qt::ControlModifier);
    QCoreApplication::processEvents();
    QCOMPARE(navigation->currentRow(), 0);
    QCOMPARE(heading->text(), QStringLiteral("工具首页"));
    QVERIFY(search->hasFocus());

    ToolCard* homeTool = grid->cardForTool(QStringLiteral("json-formatter"));
    QVERIFY(homeTool);
    homeTool->findChild<QPushButton*>(QStringLiteral("openButton"))->click();
    QCoreApplication::processEvents();
    auto* homeBackButton = pages->currentWidget()->findChild<QPushButton*>(
        QStringLiteral("backButton"));
    QVERIFY(homeBackButton);
    homeBackButton->click();
    QCoreApplication::processEvents();
    QCOMPARE(navigation->currentRow(), 0);
    QCOMPARE(heading->text(), QStringLiteral("工具首页"));

    themeSelector->setCurrentIndex(themeSelector->findData(static_cast<int>(Theme::System)));
    QCOMPARE(settings.theme(), Theme::System);
    window.close();
}

void ShellInteractionsTest::toolWidgetActions()
{
    std::unique_ptr<QWidget> json(tools::createJsonWidget());
    auto* jsonInput = json->findChild<QTextEdit*>(QStringLiteral("toolInput"));
    auto* jsonOutput = json->findChild<QTextEdit*>(QStringLiteral("toolOutput"));
    auto* jsonError = json->findChild<QLabel*>(QStringLiteral("errorLabel"));
    QVERIFY(jsonInput);
    QVERIFY(jsonOutput);
    QVERIFY(jsonError);
    jsonInput->setPlainText(QStringLiteral("{\"answer\":42}"));
    QVERIFY(buttonWithText(json.get(), QStringLiteral("格式化")));
    buttonWithText(json.get(), QStringLiteral("格式化"))->click();
    QVERIFY(jsonOutput->toPlainText().contains(QLatin1Char('\n')));
    jsonInput->setPlainText(QStringLiteral("{"));
    buttonWithText(json.get(), QStringLiteral("校验"))->click();
    QVERIFY(!jsonError->text().isEmpty());
    QVERIFY(!jsonError->isHidden());
    buttonWithText(json.get(), QStringLiteral("清空"))->click();
    QVERIFY(jsonInput->toPlainText().isEmpty());
    QVERIFY(jsonError->isHidden());

    std::unique_ptr<QWidget> base64(tools::createBase64Widget());
    auto* base64Input = base64->findChild<QTextEdit*>(QStringLiteral("toolInput"));
    auto* base64Output = base64->findChild<QTextEdit*>(QStringLiteral("toolOutput"));
    auto* base64Error = base64->findChild<QLabel*>(QStringLiteral("errorLabel"));
    QVERIFY(base64Input);
    QVERIFY(base64Output);
    QVERIFY(base64Error);
    base64Input->setPlainText(QStringLiteral("你好"));
    buttonWithText(base64.get(), QStringLiteral("编码"))->click();
    QCOMPARE(base64Output->toPlainText(), QStringLiteral("5L2g5aW9"));
    base64Input->setPlainText(QStringLiteral("not @ base64"));
    buttonWithText(base64.get(), QStringLiteral("解码"))->click();
    QVERIFY(!base64Error->text().isEmpty());

    std::unique_ptr<QWidget> url(tools::createUrlWidget());
    auto* urlInput = url->findChild<QTextEdit*>(QStringLiteral("toolInput"));
    auto* urlOutput = url->findChild<QTextEdit*>(QStringLiteral("toolOutput"));
    QVERIFY(urlInput);
    QVERIFY(urlOutput);
    urlInput->setPlainText(QStringLiteral("a b"));
    buttonWithText(url.get(), QStringLiteral("URL 编码"))->click();
    QCOMPARE(urlOutput->toPlainText(), QStringLiteral("a%20b"));

    std::unique_ptr<QWidget> timestamp(tools::createTimestampWidget());
    auto* timestampInput = timestamp->findChild<QLineEdit*>(QStringLiteral("timestampInput"));
    auto* utcOutput = timestamp->findChild<QLineEdit*>(QStringLiteral("utcOutput"));
    auto* timestampError = timestamp->findChild<QLabel*>(QStringLiteral("errorLabel"));
    QVERIFY(timestampInput);
    QVERIFY(utcOutput);
    QVERIFY(timestampError);
    timestampInput->setText(QStringLiteral("0"));
    buttonWithText(timestamp.get(), QStringLiteral("转换"))->click();
    QVERIFY(utcOutput->text().startsWith(QStringLiteral("1970-01-01T00:00:00")));
    timestampInput->setText(QStringLiteral("invalid"));
    buttonWithText(timestamp.get(), QStringLiteral("转换"))->click();
    QVERIFY(utcOutput->text().isEmpty());
    QVERIFY(!timestampError->text().isEmpty());

    std::unique_ptr<QWidget> uuid(tools::createUuidWidget());
    auto* uuidOutput = uuid->findChild<QLineEdit*>(QStringLiteral("uuidOutput"));
    QVERIFY(uuidOutput);
    buttonWithText(uuid.get(), QStringLiteral("生成 UUID"))->click();
    QVERIFY(tools::UuidLogic::isValid(uuidOutput->text()));
    buttonWithText(uuid.get(), QStringLiteral("清空"))->click();
    QVERIFY(uuidOutput->text().isEmpty());

    std::unique_ptr<QWidget> statistics(tools::createTextStatisticsWidget());
    auto* statisticsInput = statistics->findChild<QTextEdit*>(QStringLiteral("toolInput"));
    auto* characterCount = statistics->findChild<QLabel*>(QStringLiteral("characterCount"));
    auto* wordCount = statistics->findChild<QLabel*>(QStringLiteral("wordCount"));
    auto* byteCount = statistics->findChild<QLabel*>(QStringLiteral("byteCount"));
    QVERIFY(statisticsInput);
    QVERIFY(characterCount);
    QVERIFY(wordCount);
    QVERIFY(byteCount);
    statisticsInput->setPlainText(QStringLiteral("你好 a"));
    QCOMPARE(characterCount->text(), QStringLiteral("4"));
    QCOMPARE(wordCount->text(), QStringLiteral("2"));
    QCOMPARE(byteCount->text(), QStringLiteral("8"));
    buttonWithText(statistics.get(), QStringLiteral("清空"))->click();
    QCOMPARE(characterCount->text(), QStringLiteral("0"));
}

void ShellInteractionsTest::workspaceFullscreenForToolsAndGames()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings storage(directory.filePath(QStringLiteral("fullscreen.ini")), QSettings::IniFormat);
    Settings settings(storage);
    ToolHistory history(storage);
    ToolRegistry registry;
    registerBuiltinTools(registry);

    MainWindow window(registry, settings, history);
    window.resize(1000, 680);
    window.show();
    QCoreApplication::processEvents();

    auto* navigation = window.findChild<QListWidget*>(QStringLiteral("mainNavigation"));
    auto* grid = window.findChild<ToolGrid*>(QStringLiteral("toolGrid"));
    auto* pages = window.findChild<QStackedWidget*>(QStringLiteral("mainPages"));
    auto* search = window.findChild<QLineEdit*>(QStringLiteral("globalSearch"));
    auto* heading = window.findChild<QLabel*>(QStringLiteral("pageHeading"));
    auto* sidebar = window.findChild<QWidget*>(QStringLiteral("sidebar"));
    auto* separator = window.findChild<QWidget*>(QStringLiteral("sidebarSeparator"));
    auto* themeSelector = window.findChild<QComboBox*>(QStringLiteral("themeSelector"));
    QVERIFY(navigation);
    QVERIFY(grid);
    QVERIFY(pages);
    QVERIFY(search);
    QVERIFY(heading);
    QVERIFY(sidebar);
    QVERIFY(separator);
    QVERIFY(themeSelector);

    const QString fullscreenShortcut =
        QKeySequence(QKeySequence::FullScreen).toString(QKeySequence::NativeText);
    QVERIFY(!fullscreenShortcut.isEmpty());
    pressFullScreen(&window);
    QVERIFY(!window.isFullScreen());
    QVERIFY(sidebar->isVisible());
    QVERIFY(separator->isVisible());

    QListWidgetItem* settingsItem = itemWithText(navigation, QStringLiteral("设置"));
    QVERIFY(settingsItem);
    clickItem(navigation, settingsItem);
    pressFullScreen(&window);
    QVERIFY(!window.isFullScreen());
    QCOMPARE(pages->currentWidget()->objectName(), QStringLiteral("settingsPage"));

    QListWidgetItem* practical = itemWithText(navigation, QStringLiteral("实用工具"));
    QListWidgetItem* development = itemWithText(navigation, QStringLiteral("开发工具"));
    QVERIFY(practical);
    QVERIFY(development);
    clickItem(navigation, practical);
    clickItem(navigation, development);
    ToolCard* jsonCard = grid->cardForTool(QStringLiteral("json-formatter"));
    QVERIFY(jsonCard);
    jsonCard->findChild<QPushButton*>(QStringLiteral("openButton"))->click();
    QCoreApplication::processEvents();
    QCOMPARE(pages->currentWidget()->objectName(), QStringLiteral("toolPage_json-formatter"));

    window.resize(1000, 680);
    QCoreApplication::processEvents();
    auto* page = pages->currentWidget();
    auto* fullscreenButton = page->findChild<QPushButton*>(QStringLiteral("toolFullscreenButton"));
    auto* frame = page->findChild<QFrame*>(QStringLiteral("toolWorkspaceFrame"));
    auto* headerBack = page->findChild<QPushButton*>(QStringLiteral("toolHeaderBackButton"));
    auto* backButton = page->findChild<QPushButton*>(QStringLiteral("backButton"));
    auto* description = page->findChild<QLabel*>(QStringLiteral("toolDetailDescription"));
    auto* favoriteButton = page->findChild<QPushButton*>(QStringLiteral("toolDetailFavoriteButton"));
    QVERIFY(fullscreenButton);
    QVERIFY(frame);
    QVERIFY(headerBack);
    QVERIFY(backButton);
    QVERIFY(description);
    QVERIFY(favoriteButton);
    QCOMPARE(fullscreenButton->text(), QStringLiteral("全屏"));
    QVERIFY(!fullscreenButton->isChecked());
    QVERIFY(fullscreenButton->toolTip().contains(fullscreenShortcut));
    QVERIFY(fullscreenButton->toolTip().contains(QStringLiteral("工作空间")));
    QVERIFY(fullscreenButton->toolTip().contains(QStringLiteral("侧边栏")));
    QVERIFY(fullscreenButton->toolTip().contains(QStringLiteral("当前页面")));
    QCOMPARE(fullscreenButton->accessibleName(), QStringLiteral("全屏"));
    QVERIFY(!fullscreenButton->accessibleDescription().isEmpty());
    QVERIFY(fullscreenButton->accessibleDescription().contains(fullscreenShortcut));
    QVERIFY(fullscreenButton->isVisible());

    const QString headerBackText = headerBack->text();
    const QString headerBackTip = headerBack->toolTip();
    const QString headerBackDescription = headerBack->accessibleDescription();
    const QString backText = backButton->text();
    const QString backTip = backButton->toolTip();
    const QString backDescription = backButton->accessibleDescription();
    const QString descriptionText = description->text();
    const QString favoriteText = favoriteButton->text();
    const QString favoriteTip = favoriteButton->toolTip();
    const QString favoriteDescription = favoriteButton->accessibleDescription();
    const int normalFrameWidth = frame->width();
    QVERIFY(normalFrameWidth > 0);

    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(!sidebar->isVisible());
    QVERIFY(!separator->isVisible());
    QVERIFY(window.isFullScreen());
    QCOMPARE(window.property("workspaceFullscreen").toBool(), true);
    QCOMPARE(page->property("workspaceFullscreen").toBool(), true);
    QVERIFY(fullscreenButton->isChecked());
    QCOMPARE(fullscreenButton->text(), QStringLiteral("退出全屏"));
    QCOMPARE(fullscreenButton->accessibleName(), QStringLiteral("退出全屏"));
    const int fullscreenFrameWidth = frame->width();
    QVERIFY2(fullscreenFrameWidth > normalFrameWidth,
             qPrintable(QStringLiteral("fullscreen frame %1, normal frame %2, window %3x%4")
                            .arg(fullscreenFrameWidth)
                            .arg(normalFrameWidth)
                            .arg(window.width())
                            .arg(window.height())));
    QVERIFY(headerBack->isVisible());
    QVERIFY(backButton->isVisible());
    QVERIFY(description->isVisible());
    QVERIFY(favoriteButton->isVisible());
    QCOMPARE(headerBack->text(), headerBackText);
    QCOMPARE(headerBack->toolTip(), headerBackTip);
    QCOMPARE(headerBack->accessibleDescription(), headerBackDescription);
    QCOMPARE(backButton->text(), backText);
    QCOMPARE(backButton->toolTip(), backTip);
    QCOMPARE(backButton->accessibleDescription(), backDescription);
    QCOMPARE(description->text(), descriptionText);
    QCOMPARE(favoriteButton->text(), favoriteText);
    QCOMPARE(favoriteButton->toolTip(), favoriteTip);
    QCOMPARE(favoriteButton->accessibleDescription(), favoriteDescription);

    pressFullScreen(&window);
    QVERIFY(!window.isFullScreen());
    QVERIFY(!window.property("workspaceFullscreen").toBool());
    QVERIFY(sidebar->isVisible());
    QVERIFY(separator->isVisible());
    QCOMPARE(pages->currentWidget()->objectName(), QStringLiteral("toolPage_json-formatter"));
    QCOMPARE(fullscreenButton->text(), QStringLiteral("全屏"));
    QVERIFY(!fullscreenButton->isChecked());
    QVERIFY2(frame->width() < fullscreenFrameWidth,
             qPrintable(QStringLiteral("restored frame %1, fullscreen frame %2")
                            .arg(frame->width())
                            .arg(fullscreenFrameWidth)));

    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(window.isFullScreen());
    QTest::keyClick(&window, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!window.isFullScreen());
    QVERIFY(!window.property("workspaceFullscreen").toBool());
    QVERIFY(sidebar->isVisible());
    QVERIFY(separator->isVisible());
    QCOMPARE(navigation->currentItem(), development);
    QCOMPARE(heading->text(), QStringLiteral("分类：开发工具"));
    QCOMPARE(grid->toolIds(),
             QStringList({QStringLiteral("json-formatter"),
                          QStringLiteral("uuid-generator")}));

    QListWidgetItem* games = itemWithText(navigation, QStringLiteral("小游戏"));
    QVERIFY(games);
    clickItem(navigation, games);
    ToolCard* snakeCard = grid->cardForTool(QStringLiteral("snake"));
    QVERIFY(snakeCard);
    snakeCard->findChild<QPushButton*>(QStringLiteral("openButton"))->click();
    QCoreApplication::processEvents();
    QCOMPARE(pages->currentWidget()->objectName(), QStringLiteral("toolPage_snake"));
    page = pages->currentWidget();
    fullscreenButton = page->findChild<QPushButton*>(QStringLiteral("toolFullscreenButton"));
    auto* surface = page->findChild<QWidget*>(QStringLiteral("gameSurface"));
    auto* status = page->findChild<QLabel*>(QStringLiteral("gameStatus"));
    headerBack = page->findChild<QPushButton*>(QStringLiteral("toolHeaderBackButton"));
    QVERIFY(fullscreenButton);
    QVERIFY(surface);
    QVERIFY(status);
    QVERIFY(headerBack);
    QCOMPARE(fullscreenButton->text(), QStringLiteral("全屏"));
    QVERIFY(!fullscreenButton->isChecked());
    QVERIFY(fullscreenButton->toolTip().contains(fullscreenShortcut));
    // createSnakeWidget() starts the game immediately, so the status is no longer the shell default.
    const QString gameStatusBeforeFullscreen = status->text();
    QVERIFY(!gameStatusBeforeFullscreen.isEmpty());

    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(window.isFullScreen());
    QVERIFY(surface->isVisible());
    QCOMPARE(status->text(), gameStatusBeforeFullscreen);
    QVERIFY(surface->hasFocus());
    QTest::keyClick(&window, Qt::Key_F11);
    QCoreApplication::processEvents();
    QCOMPARE(status->text(), gameStatusBeforeFullscreen);
    QCOMPARE(pages->currentWidget()->objectName(), QStringLiteral("toolPage_snake"));
    QVERIFY(!window.isFullScreen());
    QVERIFY(sidebar->isVisible());

    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(window.isFullScreen());
    QVERIFY(surface->isVisible());
    QTest::mouseClick(headerBack, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(!window.isFullScreen());
    QVERIFY(!window.property("workspaceFullscreen").toBool());
    QVERIFY(sidebar->isVisible());
    QVERIFY(separator->isVisible());
    QCOMPARE(heading->text(), QStringLiteral("分类：小游戏"));
    QVERIFY(grid->toolIds().contains(QStringLiteral("snake")));

    clickItem(navigation, development);
    jsonCard = grid->cardForTool(QStringLiteral("json-formatter"));
    QVERIFY(jsonCard);
    jsonCard->findChild<QPushButton*>(QStringLiteral("openButton"))->click();
    QCoreApplication::processEvents();
    page = pages->currentWidget();
    fullscreenButton = page->findChild<QPushButton*>(QStringLiteral("toolFullscreenButton"));
    QVERIFY(fullscreenButton);
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(window.isFullScreen());
    QTest::keyClick(&window, Qt::Key_K, Qt::ControlModifier);
    QCoreApplication::processEvents();
    QCOMPARE(navigation->currentRow(), 0);
    QCOMPARE(heading->text(), QStringLiteral("工具首页"));
    QVERIFY(search->hasFocus());
    QVERIFY(sidebar->isVisible());
    QVERIFY(separator->isVisible());
    QVERIFY(!window.isFullScreen());
    QVERIFY(!window.property("workspaceFullscreen").toBool());

    ToolCard* homeTool = grid->cardForTool(QStringLiteral("json-formatter"));
    QVERIFY(homeTool);
    homeTool->findChild<QPushButton*>(QStringLiteral("openButton"))->click();
    QCoreApplication::processEvents();
    page = pages->currentWidget();
    fullscreenButton = page->findChild<QPushButton*>(QStringLiteral("toolFullscreenButton"));
    QVERIFY(fullscreenButton);
    themeSelector->setCurrentIndex(themeSelector->findData(static_cast<int>(Theme::Dark)));
    QCoreApplication::processEvents();
    QCOMPARE(settings.theme(), Theme::Dark);
    window.resize(1000, 680);
    QCoreApplication::processEvents();
    QVERIFY(fullscreenButton->isVisible());
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(window.isFullScreen());
    QVERIFY(fullscreenButton->isVisible());
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(!window.isFullScreen());
    QVERIFY(fullscreenButton->isVisible());

    themeSelector->setCurrentIndex(themeSelector->findData(static_cast<int>(Theme::System)));
    QCoreApplication::processEvents();
    QCOMPARE(settings.theme(), Theme::System);
    window.resize(1000, 680);
    QCoreApplication::processEvents();
    QVERIFY(fullscreenButton->isVisible());
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(window.isFullScreen());
    QVERIFY(fullscreenButton->isVisible());
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(!window.isFullScreen());
    QVERIFY(fullscreenButton->isVisible());

    window.showNormal();
    QCoreApplication::processEvents();
    window.resize(1000, 680);
    QCoreApplication::processEvents();
    QVERIFY(!window.isFullScreen());
    QVERIFY(!window.isMaximized());
    window.showMaximized();
    QCoreApplication::processEvents();
    QVERIFY(window.isMaximized());
    QVERIFY(!window.isFullScreen());
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(window.isFullScreen());
    QVERIFY(!sidebar->isVisible());
    QVERIFY(!separator->isVisible());
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(!window.isFullScreen());
    QVERIFY(window.isMaximized());
    QVERIFY(sidebar->isVisible());
    QVERIFY(separator->isVisible());
    QVERIFY(!window.property("workspaceFullscreen").toBool());
    QVERIFY(!page->property("workspaceFullscreen").toBool());
    QCOMPARE(fullscreenButton->text(), QStringLiteral("全屏"));
    QVERIFY(!fullscreenButton->isChecked());
    QCOMPARE(pages->currentWidget()->objectName(), QStringLiteral("toolPage_json-formatter"));

    window.showNormal();
    QCoreApplication::processEvents();
    window.resize(1000, 680);
    QCoreApplication::processEvents();
    QVERIFY(!window.isMaximized());
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(window.isFullScreen());
    QVERIFY(!sidebar->isVisible());
    window.setWindowState(window.windowState() & ~Qt::WindowFullScreen);
    QCoreApplication::processEvents();
    QVERIFY(!window.isFullScreen());
    QVERIFY(sidebar->isVisible());
    QVERIFY(separator->isVisible());
    QVERIFY(!window.property("workspaceFullscreen").toBool());
    QVERIFY(!page->property("workspaceFullscreen").toBool());
    QCOMPARE(fullscreenButton->text(), QStringLiteral("全屏"));
    QVERIFY(!fullscreenButton->isChecked());
    QCOMPARE(fullscreenButton->accessibleName(), QStringLiteral("全屏"));
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(window.isFullScreen());
    QVERIFY(!sidebar->isVisible());
    QCOMPARE(fullscreenButton->text(), QStringLiteral("退出全屏"));
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(!window.isFullScreen());
    QVERIFY(sidebar->isVisible());

    games = itemWithText(navigation, QStringLiteral("小游戏"));
    QVERIFY(games);
    clickItem(navigation, games);
    ToolCard* guessCard = grid->cardForTool(QStringLiteral("guess-number"));
    QVERIFY(guessCard);
    guessCard->findChild<QPushButton*>(QStringLiteral("openButton"))->click();
    QCoreApplication::processEvents();
    QCOMPARE(pages->currentWidget()->objectName(), QStringLiteral("toolPage_guess-number"));
    page = pages->currentWidget();
    fullscreenButton = page->findChild<QPushButton*>(QStringLiteral("toolFullscreenButton"));
    auto* guessInput = page->findChild<QLineEdit*>(QStringLiteral("guessInput"));
    auto* startButton = page->findChild<QPushButton*>(QStringLiteral("startButton"));
    surface = page->findChild<QWidget*>(QStringLiteral("gameSurface"));
    QVERIFY(fullscreenButton);
    QVERIFY(guessInput);
    QVERIFY(startButton);
    QVERIFY(surface);
    QVERIFY(!guessInput->isEnabled());
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(window.isFullScreen());
    QVERIFY(surface->hasFocus());
    pressFullScreen(&window);
    QVERIFY(!window.isFullScreen());
    QVERIFY(sidebar->isVisible());

    QTest::mouseClick(startButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(guessInput->isEnabled());
    QVERIFY(guessInput->hasFocus());
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(window.isFullScreen());
    QVERIFY(guessInput->hasFocus());
    QVERIFY(!surface->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_8);
    QCOMPARE(guessInput->text(), QStringLiteral("8"));
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Backspace);
    QCOMPARE(guessInput->text(), QString());
    pressFullScreen(&window);
    QVERIFY(!window.isFullScreen());
    QVERIFY(guessInput->hasFocus());
    pressFullScreen(&window);
    QVERIFY(window.isFullScreen());
    QVERIFY(guessInput->hasFocus());
    QVERIFY(!surface->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_4);
    QCOMPARE(guessInput->text(), QStringLiteral("4"));
    pressFullScreen(&window);
    QVERIFY(!window.isFullScreen());
    QVERIFY(sidebar->isVisible());
    QVERIFY(guessInput->hasFocus());

    window.showNormal();
    QCoreApplication::processEvents();
    window.resize(1000, 680);
    QCoreApplication::processEvents();
    const QSize normalWindowSize = window.size();
    QTest::mouseClick(fullscreenButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(window.isFullScreen());
    window.close();
    QCoreApplication::processEvents();

    MainWindow restored(registry, settings, history);
    restored.show();
    QCoreApplication::processEvents();
    QVERIFY(!restored.isFullScreen());
    QVERIFY(!restored.property("workspaceFullscreen").toBool());
    QVERIFY(restored.findChild<QWidget*>(QStringLiteral("sidebar"))->isVisible());
    QVERIFY(restored.findChild<QWidget*>(QStringLiteral("sidebarSeparator"))->isVisible());
    const int widthDelta = qAbs(restored.width() - normalWindowSize.width());
    const int heightDelta = qAbs(restored.height() - normalWindowSize.height());
    const int availableWidth = restored.screen()->availableGeometry().width();
    QVERIFY2(heightDelta <= 8
                 && (widthDelta <= 8 || restored.width() >= availableWidth - 8),
             qPrintable(QStringLiteral("restored %1x%2, pre-fullscreen %3x%4, available width %5")
                            .arg(restored.width())
                            .arg(restored.height())
                            .arg(normalWindowSize.width())
                            .arg(normalWindowSize.height())
                            .arg(availableWidth)));
    restored.close();
}

}  // namespace

QTEST_MAIN(ShellInteractionsTest)
#include "test_shell_interactions.moc"
