#ifndef UISHELL_H
#define UISHELL_H
class QMainWindow;
class MainWindow;
class QWidget;
class QIcon;
QIcon sessionNavigationIcon(int rank);
bool ensureMappedInjectionPage(MainWindow *window);
bool uiShellNavigationReady(QMainWindow *window, bool requireVisible);
// The MainWindow owns the UI shell lifecycle; this module builds and sizes it.
void buildUiShell(QMainWindow *window);
void resizeUiShell(QMainWindow *window);
enum class UiConnectionState { Disconnected, Connecting, Connected };
// Shared visual component; each caller owns its own connection state.
QWidget *createUiConnectionProgress(QWidget *parent,const char *objectName);
void updateUiConnectionProgress(QWidget *track,UiConnectionState state);
void setUiConnectionProgress(QMainWindow *window,UiConnectionState state);
void retranslateUiShell(QMainWindow *window);
void refreshUiShellTheme(QMainWindow *window);
#endif
