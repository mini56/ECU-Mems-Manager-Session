#pragma once
#include <QInputDialog>
#include <QApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QLayout>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QShowEvent>

// Keep Qt's existing input modes, value handling and modal accept/reject
// semantics. Only the window chrome and geometry are made explicit.
class WorkshopInputDialog final : public QInputDialog
{
public:
    explicit WorkshopInputDialog(QWidget *parent=nullptr)
        :QInputDialog(parent,Qt::Dialog|Qt::CustomizeWindowHint|
                            Qt::WindowTitleHint|Qt::WindowSystemMenuHint|
                            Qt::WindowCloseButtonHint)
    {
        setProperty("sessionWorkshopInput",true);
    }

    static QString getItem(QWidget *parent,const QString &title,const QString &label,
                           const QStringList &items,int current,bool editable,bool *ok)
    {
        WorkshopInputDialog dialog(parent);
        dialog.setWindowTitle(title);dialog.setLabelText(label);
        dialog.setComboBoxItems(items);dialog.setComboBoxEditable(editable);
        if(current>=0&&current<items.size())dialog.setTextValue(items.at(current));
        const bool accepted=dialog.exec()==QDialog::Accepted;
        if(ok)*ok=accepted;
        return accepted?dialog.textValue():QString();
    }

    static double getDouble(QWidget *parent,const QString &title,const QString &label,
                            double value,double minimum,double maximum,int decimals,bool *ok)
    {
        WorkshopInputDialog dialog(parent);
        dialog.setWindowTitle(title);dialog.setLabelText(label);
        dialog.setInputMode(QInputDialog::DoubleInput);
        dialog.setDoubleDecimals(decimals);dialog.setDoubleRange(minimum,maximum);
        dialog.setDoubleValue(value);
        const bool accepted=dialog.exec()==QDialog::Accepted;
        if(ok)*ok=accepted;
        return accepted?dialog.doubleValue():value;
    }

    static int getInt(QWidget *parent,const QString &title,const QString &label,
                      int value,int minimum,int maximum,int step,bool *ok)
    {
        WorkshopInputDialog dialog(parent);
        dialog.setWindowTitle(title);dialog.setLabelText(label);
        dialog.setInputMode(QInputDialog::IntInput);
        dialog.setIntRange(minimum,maximum);dialog.setIntStep(step);dialog.setIntValue(value);
        const bool accepted=dialog.exec()==QDialog::Accepted;
        if(ok)*ok=accepted;
        return accepted?dialog.intValue():value;
    }

protected:
    void showEvent(QShowEvent *event) override
    {
        QInputDialog::showEvent(event);
        // QInputDialog creates its internal layout lazily and may impose
        // SetFixedSize during show. Apply geometry AFTER that initialization.
        auto *screen=parentWidget()?QGuiApplication::screenAt(
            parentWidget()->mapToGlobal(parentWidget()->rect().center())):nullptr;
        if(!screen)screen=QGuiApplication::primaryScreen();
        const int available=screen?screen->availableGeometry().width():1024;
        const int preferred=qMin(520,qMax(160,available-48));
        if(layout())layout()->setSizeConstraint(QLayout::SetNoConstraint);
        for(auto *label:findChildren<QLabel*>())label->setWordWrap(true);
        for(auto *button:findChildren<QPushButton*>())button->setMinimumHeight(qMax(button->minimumHeight(),32));
        for(auto *combo:findChildren<QComboBox*>()){
            combo->setMinimumHeight(qMax(combo->minimumHeight(),32));
            combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            combo->setMinimumContentsLength(12);
        }
        setMaximumWidth(qMax(preferred,available-24));
        setMinimumWidth(preferred);
        if(layout()){layout()->invalidate();layout()->activate();}
        resize(qMin(qMax(preferred,sizeHint().width()),maximumWidth()),
               qMax(height(),sizeHint().height()));
    }
};
