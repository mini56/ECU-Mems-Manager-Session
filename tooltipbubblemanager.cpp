#include "tooltipbubblemanager.h"
#include "styles.h"
#include "i18n.h"
#include "nativewindowstyle.h"
#include <QInputDialog>
#include <QFileDialog>
#include <QPushButton>
#include <QComboBox>

#include <QApplication>
#include <QEvent>
#include <QDialog>
#include <QLabel>
#include <QMargins>
#include <QPixmap>
#include <QVariant>
#include <QWidget>
#include <QAbstractItemView>
#include <QAbstractItemModel>
#include <QHelpEvent>
#include <QToolTip>
#include <QScrollBar>
#include <QPalette>
#include <QColor>
#include <QScreen>
#include <QTextDocument>
#include <QFontMetrics>
#include <QStringList>
#include <QAbstractButton>
#include <QGuiApplication>

namespace {
const char *kBubbleObjectName = "_ecuHelpBubble";

QString plainHelp(const QString &s)
{
    if(!Qt::mightBeRichText(s))return s;
    QTextDocument document;document.setHtml(s);return document.toPlainText();
}
// Limit the decluttering to the authorised raw-data page, all ECU families.
bool isRawDataLabel(QWidget *widget)
{
    if(!qobject_cast<QLabel*>(widget))return false;
    for(auto *parent=widget->parentWidget();parent;parent=parent->parentWidget())
        if(parent->objectName()==QStringLiteral("raw"))return true;
    return false;
}
QStringList helpLines(QWidget *widget,const QString &detail,const QString &title)
{
    const bool raw=isRawDataLabel(widget);
    QStringList lines;
    const QString label=plainHelp(title).simplified();
    for(const QString &line:plainHelp(detail).split(QLatin1Char('\n'))){
        const QString clean=line.trimmed(), normalized=clean.simplified();
        if(clean.isEmpty()||normalized==label||lines.contains(clean))continue;
        // These two generic placeholders provide no additional information.
        if(raw&&(normalized==I18n::text(29048).simplified()||
                 normalized==I18n::text(29114).simplified()))continue;
        lines<<clean;
    }
    return lines;
}

// Dialogs without their own approved stylesheet inherit the SESSION palette,
// rather than the old Qt blue controls. Preserve specialised dialogs.
QString standardDialogStyle(bool dark)
{
    return QStringLiteral(
        "QDialog{background:%1;color:%2;}"
        "QLabel{background:transparent;color:%2;}"
        "QGroupBox{background:%3;color:%2;border:1px solid %4;border-radius:6px;margin-top:15px;font-weight:700;}"
        "QGroupBox::title{subcontrol-origin:margin;left:12px;padding:0 6px;color:%5;}"
        "QPushButton{background:%3;color:%2;border:1px solid %4;border-radius:5px;padding:6px 12px;font-weight:700;min-height:20px;}"
        "QPushButton:hover{border-color:%5;}"
        "QPushButton:pressed{background:%6;}"
        "QPushButton:default{border:1px solid %5;}"
        "QPushButton:disabled{color:%7;border-color:%4;}"
        "QLineEdit,QComboBox,QSpinBox,QDoubleSpinBox,QTextEdit,QPlainTextEdit,QTextBrowser{background:%1;color:%2;border:1px solid %4;border-radius:5px;padding:5px 7px;selection-background-color:%6;selection-color:%2;}"
        "QLineEdit:focus,QComboBox:focus,QSpinBox:focus,QDoubleSpinBox:focus{border-color:%5;}"
        "QComboBox{padding-right:26px;}"
        "QComboBox::drop-down{border:none;width:24px;subcontrol-origin:padding;subcontrol-position:top right;}"
        "QComboBox::down-arrow{image:url(:/icons/options_combo_chevron.png);width:12px;height:8px;}"
        "QAbstractItemView{background:%1;color:%2;border:1px solid %4;selection-background-color:%6;selection-color:%2;}"
        "QCheckBox,QRadioButton{color:%2;background:transparent;}"
        "QProgressBar{background:%3;color:%2;border:1px solid %4;border-radius:4px;text-align:center;}"
        "QProgressBar::chunk{background:#ff8a1c;border-radius:3px;}"
        "QTabWidget::pane{border:1px solid %4;}"
        "QTabBar::tab{background:%3;color:%2;border:1px solid %4;padding:7px 12px;}"
        "QTabBar::tab:selected{color:%5;border-bottom:2px solid %5;}"
        "QTabBar::tab:hover{color:%5;}")
        .arg(dark?QStringLiteral("#090e13"):QStringLiteral("#ffffff"),
             dark?QStringLiteral("#e7ecef"):QStringLiteral("#202936"),
             dark?QStringLiteral("#18232b"):QStringLiteral("#f0f4f8"),
             dark?QStringLiteral("#3b4b58"):QStringLiteral("#bfcbd7"),
             dark?QStringLiteral("#ff9828"):QStringLiteral("#a95800"),
             dark?QStringLiteral("#3a2918"):QStringLiteral("#ffead4"),
             dark?QStringLiteral("#7b8790"):QStringLiteral("#87939f"));
}
bool workshopDialog(const QDialog *dialog)
{
    if(dialog->property("sessionWorkshopInput").toBool())return true;
    for(auto *parent=dialog->parentWidget();parent;parent=parent->parentWidget())
        if(parent->property("sessionWorkshopDialogOwner").toBool()||
           parent->objectName()==QStringLiteral("workshop_tests_page"))return true;
    return false;
}
void applyDialogTheme(QDialog *dialog,bool native)
{
    if(!dialog)return;
    const bool dark=qApp->property("ecuDarkTheme").toBool();
    // Native file choosers are controlled by the operating system.
    if(!qobject_cast<QFileDialog*>(dialog)){
        const auto previous=dialog->property("_sessionStandardDialogStyle").toString();
        if(dialog->styleSheet().isEmpty()||(!previous.isEmpty()&&dialog->styleSheet()==previous)){
            const auto style=standardDialogStyle(dark);
            if(dialog->styleSheet()!=style){
                dialog->setProperty("_sessionStandardDialogStyle",style);
                dialog->setStyleSheet(style);
            }
            QPalette p=dialog->palette();
            p.setColor(QPalette::Window,QColor(dark?"#090e13":"#ffffff"));
            p.setColor(QPalette::WindowText,QColor(dark?"#e7ecef":"#202936"));
            p.setColor(QPalette::Base,QColor(dark?"#090e13":"#ffffff"));
            p.setColor(QPalette::Text,QColor(dark?"#e7ecef":"#202936"));
            p.setColor(QPalette::Highlight,QColor(dark?"#754016":"#ffead4"));
            p.setColor(QPalette::HighlightedText,QColor(dark?"#ffffff":"#202936"));
            if(dialog->palette()!=p)dialog->setPalette(p);
        }
        if(workshopDialog(dialog)){
            // Keep selection and confirmation dialogs readable on compact
            // screens. Do not change their return values, modality or actions.
            QScreen *screen=QGuiApplication::screenAt(dialog->parentWidget()->mapToGlobal(dialog->parentWidget()->rect().center()));
            if(!screen)screen=QGuiApplication::primaryScreen();
            const int width=screen?qMin(520,qMax(160,screen->availableGeometry().width()-48)):520;
            if(auto *input=qobject_cast<QInputDialog*>(dialog)){
                if(input->property("sessionWorkshopInput").toBool()){
                    // The explicit input class owns geometry after Qt show.
                }else{
                if(input->minimumWidth()<width)input->setMinimumWidth(width);
                if(input->width()<width)input->resize(width,input->height());
                for(auto *button:input->findChildren<QPushButton*>())button->setMinimumHeight(qMax(button->minimumHeight(),32));
                for(auto *combo:input->findChildren<QComboBox*>())combo->setMinimumHeight(qMax(combo->minimumHeight(),32));
                }
            }
        }
        if(native)applyNativeTitleBar(dialog,dark);
    }
}

// One presenter for widget and item-view help, including dialogs created later.
// Native Qt tooltip owns its lifetime, palette and screen-edge repositioning.
class HelpPresenter final : public QObject
{
public:
    explicit HelpPresenter(QObject *parent) : QObject(parent) {}
protected:
    bool eventFilter(QObject *watched,QEvent *event) override
    {
        // Native tooltip windows inherit their source widget's local stylesheet.
        // Assign the common style to the actual Qt tooltip, not its parent label.
        if(event->type()==QEvent::Show || event->type()==QEvent::Polish) {
            if(auto *surface=qobject_cast<QWidget*>(watched)) {
                if(surface->windowType()==Qt::ToolTip && surface->inherits("QTipLabel")) {
                    const QString style=helpTooltipStyle(qApp->property("ecuDarkTheme").toBool());
                    if(surface->styleSheet()!=style)surface->setStyleSheet(style);
                }
                if(auto *bar=qobject_cast<QScrollBar*>(surface)) {
                    const QString style=sessionScrollBarStyle(qApp->property("ecuDarkTheme").toBool());
                    if(bar->styleSheet()!=style)bar->setStyleSheet(style);
                }
            }
        }
        if(event->type()==QEvent::ApplicationDeactivate ||
           (watched==qApp && event->type()==QEvent::DynamicPropertyChange)) {
            QToolTip::hideText();
        }
        // A dialog created after MainWindow (Help, zoom, database, options)
        // must also use the same icon manager; never depend on construction order.
        if(event->type()==QEvent::Polish)
            if(auto *dialog=qobject_cast<QDialog*>(watched)){
                if(workshopDialog(dialog)&&qobject_cast<QInputDialog*>(dialog)&&!dialog->property("sessionWorkshopInput").toBool())
                    dialog->setWindowFlag(Qt::WindowContextHelpButtonHint,false);
                applyDialogTheme(dialog,false);
            }
        if(event->type()==QEvent::Show)
            if(auto *dialog=qobject_cast<QDialog*>(watched)){
                applyDialogTheme(dialog,true);
                TooltipBubbleManager::install(dialog);
            }
        if(watched==qApp&&event->type()==QEvent::DynamicPropertyChange){
            for(auto *surface:QApplication::topLevelWidgets())
                if(auto *dialog=qobject_cast<QDialog*>(surface))
                    if(dialog->isVisible())applyDialogTheme(dialog,true);
        }
        if(event->type()!=QEvent::ToolTip)return false;
        QWidget *widget=qobject_cast<QWidget*>(watched);
        if(!widget)return false;
        auto *help=static_cast<QHelpEvent*>(event);
        QString detail=widget->toolTip(),title,overflow;
        bool fixed2JRawLabel=false;
        QRect region=widget->rect();
        if(auto *view=qobject_cast<QAbstractItemView*>(widget->parentWidget())) {
            if(view->viewport()==widget) {
                const QModelIndex index=view->indexAt(help->pos());
                if(index.isValid()) {
                    if(view->property("session2JStableGeometry").toBool()){
                        const QString full=index.data(Qt::DisplayRole).toString();
                        const int width=qMax(1,view->visualRect(index).width()-8);
                        if(QFontMetrics(view->font()).horizontalAdvance(full)>width)overflow=full;
                        region=view->visualRect(index);
                        title=index.sibling(index.row(),0).data(Qt::DisplayRole).toString();
                        // The help column is permanent; elsewhere show only
                        // the full clipped text, never mix it into help.
                        if(index.column()==1)overflow.clear();
                        else {detail.clear();title.clear();}
                    }
                    const QString itemHelp=index.data(Qt::ToolTipRole).toString();
                    if(!itemHelp.isEmpty()&&(!view->property("session2JStableGeometry").toBool()||index.column()==1)) {
                        detail=itemHelp;
                        region=view->visualRect(index);
                        title=index.sibling(index.row(),0).data(Qt::DisplayRole).toString();
                    }
                }
            }
        }
        if(auto *label=qobject_cast<QLabel*>(widget)){
            for(auto *parent=label->parentWidget();parent;parent=parent->parentWidget()){
                if(parent->objectName()!=QStringLiteral("raw"))continue;
                if(parent->property("session2JRawRows").toBool()&&label->objectName()!=kBubbleObjectName){
                    fixed2JRawLabel=true;
                    const int width=qMax(1,label->contentsRect().width()-2*label->margin()-qMax(0,label->indent()));
                    if(QFontMetrics(label->font()).horizontalAdvance(label->text())>width)overflow=label->text();
                }
                break;
            }
        }
        if(auto *icon=widget->findChild<QLabel*>(kBubbleObjectName,Qt::FindDirectChildrenOnly)) {
            if(!icon->isHidden() && qobject_cast<QLabel*>(widget)) {
                region=icon->geometry().intersected(widget->rect());
                if(!region.contains(help->pos())) {
                    if(overflow.isEmpty()){QToolTip::hideText();event->accept();return true;}
                    region=widget->rect();
                    if(fixed2JRawLabel)detail.clear();
                }else if(fixed2JRawLabel)overflow.clear();
            }
        }
        if(detail.trimmed().isEmpty()&&overflow.isEmpty())return false;
        // MEMS 2J error labels contain changing observations. Their help
        // heading, like the explanatory text, must be independent of them.
        const QString fixedErrorTitle=widget->property("session2JErrorHelpTitle").toString();
        if(!fixedErrorTitle.isEmpty())title=fixedErrorTitle;
        if(title.isEmpty()) {
            if(auto *label=qobject_cast<QLabel*>(widget))title=label->text();
            else if(auto *button=qobject_cast<QAbstractButton*>(widget))title=button->text();
        }
        // Convert existing rich help to text, then escape all content exactly once.
        title=plainHelp(title).trimmed();
        QStringList lines=helpLines(widget,detail,title);
        // No new bubble or modified cell value: only show the original
        // complete text on hover when the fixed-width cell clips it.
        if(!overflow.isEmpty()){
            if(title==overflow)title.clear();
            if(!lines.contains(overflow))lines.prepend(overflow);
        }
        if(lines.isEmpty()&&overflow.isEmpty()&&!detail.trimmed().isEmpty()){
            QToolTip::hideText();event->accept();return true;
        }
        if(title.size()>100)title.clear(); // do not turn long explanatory labels into headings
        if(lines.isEmpty() && title.isEmpty())return false;
        QScreen *screen=QGuiApplication::screenAt(help->globalPos());
        if(!screen)screen=QGuiApplication::primaryScreen();
        const int maximum=screen?qMax(120,qMin(450,screen->availableGeometry().width()/3)):420;
        QString body=lines.join(QLatin1Char('\n')).toHtmlEscaped();
        body.replace(QLatin1Char('\n'),QStringLiteral("<br/>"));
        if(!title.isEmpty())body=QStringLiteral("<b>")+title.toHtmlEscaped()+QStringLiteral("</b>")+
            (body.isEmpty()?QString():QStringLiteral("<br/>")+body);
        // Short help needs no fixed-width table. Measure natural text width
        // in the native tooltip font; constrain only long explanations.
        QTextDocument measure;measure.setDefaultFont(QToolTip::font());
        measure.setDocumentMargin(0);measure.setHtml(body);measure.setTextWidth(-1);
        const int natural=qMax(1,int(measure.idealWidth()+0.999));
        const int width=qMin(natural,maximum);
        const QString html=natural<=maximum?body:
            QStringLiteral("<table width='%1' cellspacing='0' cellpadding='0'><tr><td>%2</td></tr></table>").arg(width).arg(body);
        QPoint anchor=widget->mapToGlobal(region.bottomRight());
        // Prefer the adjacent side; Qt clamps the tooltip to the active screen.
        if(screen && anchor.x()+width+30>screen->availableGeometry().right())
            anchor.setX(qMax(screen->availableGeometry().left(),widget->mapToGlobal(region.topLeft()).x()-width-24));
        const bool dark=qApp->property("ecuDarkTheme").toBool();
        QPalette palette=QToolTip::palette();
        palette.setColor(QPalette::ToolTipBase,QColor(dark?Qt::black:Qt::white));
        palette.setColor(QPalette::ToolTipText,QColor(dark?Qt::white:Qt::black));
        QToolTip::setPalette(palette);
        QToolTip::showText(anchor,html,widget,region);
        for(QWidget *surface:QApplication::topLevelWidgets())
            if(surface->windowType()==Qt::ToolTip && surface->inherits("QTipLabel") && surface->isVisible()) {
                const QString style=helpTooltipStyle(dark);
                if(surface->styleSheet()!=style)surface->setStyleSheet(style);
            }
        event->accept();return true;
    }
};
void installHelpPresenter()
{
    if(!qApp || qApp->property("_ecuHelpPresenterInstalled").toBool())return;
    qApp->setProperty("_ecuHelpPresenterInstalled",true);
    qApp->installEventFilter(new HelpPresenter(qApp));
}
}

// The same transparent orange question mark is packaged at 3x resolution.
// One asset serves all widgets, table cells, themes and the offline guide.
QPixmap TooltipBubbleManager::helpBubblePixmap(bool darkTheme)
{
    Q_UNUSED(darkTheme);
    QPixmap pixmap(QStringLiteral(":/icons/helpbubble.png"));
    if(!pixmap.isNull())
        pixmap.setDevicePixelRatio(qreal(pixmap.width())/helpIconSize());
    return pixmap;
}

TooltipBubbleManager::TooltipBubbleManager(QWidget *root) : QObject(root)
{
    registerWidget(root);
    const QList<QWidget*> widgets = root->findChildren<QWidget*>();
    for (QWidget *widget : widgets)
        registerWidget(widget);
}

void TooltipBubbleManager::install(QWidget *root)
{
    installHelpPresenter();
    if (!root || root->findChild<TooltipBubbleManager*>(QString(),Qt::FindDirectChildrenOnly))
        return;
    new TooltipBubbleManager(root);
}

void TooltipBubbleManager::refreshSubtree(QWidget *root)
{
    if(!root)return;
    // QScrollArea adopts an already populated widget. ChildAdded registers
    // the adopted widget but not the labels constructed before adoption.
    // Reuse the owning manager after setWidget; never create a second one.
    for(QWidget *owner=root;owner;owner=owner->parentWidget()){
        auto *manager=owner->findChild<TooltipBubbleManager*>(QString(),Qt::FindDirectChildrenOnly);
        if(!manager)continue;
        manager->registerWidget(root);
        const auto descendants=root->findChildren<QWidget*>();
        for(auto *child:descendants)
            if(child->objectName()!=QString::fromLatin1(kBubbleObjectName))
                manager->registerWidget(child);
        return;
    }
    // When the main manager has not been installed yet, its constructor
    // will register the complete existing tree.
}

void TooltipBubbleManager::registerWidget(QWidget *widget)
{
    if (!widget)
        return;
    widget->installEventFilter(this);
    ensureBubble(widget);
}

void TooltipBubbleManager::ensureBubble(QWidget *widget)
{
    if (!widget || widget->objectName() == kBubbleObjectName)
        return;

    QLabel *bubble = widget->findChild<QLabel*>(kBubbleObjectName, Qt::FindDirectChildrenOnly);
    // The sidebar collapse control is explicitly labelled; it must never
    // get the generic speech bubble. Own this rule in the tooltip source.
    if (widget->objectName() == QStringLiteral("darkSidebarToggle"))
    {
        if (!widget->toolTip().isEmpty()) widget->setToolTip(QString());
        if (bubble) bubble->hide();
        return;
    }
    // The header's new-version button is already self-explanatory. An icon
    // overlaid at its right edge obscured the version number on compact screens.
    // Keep its normal hover help, but never paint a speech bubble on the button.
    if (widget->objectName() == QStringLiteral("uiProgramUpdateButton"))
    {
        if (bubble) bubble->hide();
        return;
    }
    // The Analysis selector owns a standalone help icon outside both buttons.
    // Never add a second icon or reserve margins inside this dedicated icon.
    if (widget->objectName() == QStringLiteral("analysisViewModeHelp"))
    {
        if (bubble) bubble->hide();
        return;
    }
    // Where a combo has an explicit adjacent label, keep its native hover
    // text without drawing over the arrow or editable field.
    if(widget->property("helpBubbleNoIcon").toBool()) {
        if(bubble)bubble->hide();
        return;
    }
    const bool bubbleLeft = widget->property("helpBubbleLeft").toBool();

    // Labels explicitly marked helpBubbleLeft always reserve the HELP column,
    // even when that particular row has no tooltip/bubble.  This keeps the
    // text aligned with neighbouring rows without creating a fake bubble.
    if (bubbleLeft)
    {
        if (QLabel *textLabel = qobject_cast<QLabel*>(widget))
        {
            const QMargins m = textLabel->contentsMargins();
            if (m.left() < 30 || m.right() != 0)
                textLabel->setContentsMargins(qMax(m.left(), 30), m.top(), 0, m.bottom());
        }
    }

    // Hide an icon only when its current help adds nothing to the visible text.
    // Re-evaluate on tooltip changes so dynamic diagnostic help stays available.
    QString visibleTitle=widget->property("session2JErrorHelpTitle").toString();
    if(visibleTitle.isEmpty()){
        if(auto *label=qobject_cast<QLabel*>(widget))visibleTitle=label->text();
        else if(auto *button=qobject_cast<QAbstractButton*>(widget))visibleTitle=button->text();
    }
    if (widget->toolTip().trimmed().isEmpty() ||
        (!visibleTitle.isEmpty()&&helpLines(widget,widget->toolTip(),visibleTitle).isEmpty()))
    {
        if (bubble) bubble->hide();
        return;
    }

    // All other tooltip labels preserve the existing right-side behaviour.
    if (!bubbleLeft)
    {
        if (QLabel *textLabel = qobject_cast<QLabel*>(widget))
        {
            const QMargins m = textLabel->contentsMargins();
            if (m.right() < 30)
                textLabel->setContentsMargins(m.left(), m.top(), 30, m.bottom());
        }
    }

    if (!bubble)
    {
        bubble = new QLabel(widget);
        bubble->setObjectName(kBubbleObjectName);
        bubble->setFixedSize(helpHitSize(),helpHitSize());
        bubble->setScaledContents(false);
        bubble->setAlignment(Qt::AlignCenter);
        bubble->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        bubble->setStyleSheet("background: transparent;");
    }

    bubble->setFixedSize(helpHitSize(),helpHitSize());
    bubble->setPixmap(helpBubblePixmap(
        qApp && qApp->property("ecuDarkTheme").toBool()));
    const int y = qMax(0, (widget->height() - bubble->height()) / 2);
    const int inset=(30-helpHitSize())/2;
    if (bubbleLeft)
        bubble->move(inset, y);
    else
        bubble->move(qMax(0, widget->width() - bubble->width() - inset), y);
    bubble->raise();
    bubble->show();
}

bool TooltipBubbleManager::eventFilter(QObject *watched, QEvent *event)
{
    QWidget *widget = qobject_cast<QWidget*>(watched);
    if (!widget)
        return QObject::eventFilter(watched, event);

    if (event->type() == QEvent::ToolTipChange ||
        event->type() == QEvent::Resize ||
        event->type() == QEvent::Show ||
        event->type() == QEvent::StyleChange ||
        event->type() == QEvent::DynamicPropertyChange)
    {
        ensureBubble(widget);
    }
    else if (event->type() == QEvent::ChildAdded)
    {
        QChildEvent *ce = static_cast<QChildEvent*>(event);
        if (QWidget *child = qobject_cast<QWidget*>(ce->child()))
            registerWidget(child);
    }

    return QObject::eventFilter(watched, event);
}
