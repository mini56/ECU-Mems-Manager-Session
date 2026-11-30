#ifndef OVERVIEWPAGE_H
#define OVERVIEWPAGE_H
class QMainWindow;
class QWidget;
class QString;
// Native live overview: owns its cards, sampling, and responsive layout.
void buildOverviewPage(QMainWindow *window);
void fitOverviewPage(QWidget *page);
// Read-only evidence of the actual live card bindings, for the guided test.
QString overviewDataSnapshot(QMainWindow *window);
// Same live indicator, embedded in another page's existing card.
QWidget *createEmbeddedSystemStateIndicator(QMainWindow *window,QWidget *parent);
#endif
