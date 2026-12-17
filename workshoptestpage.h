#pragma once
#include "diagnosticpanel.h"
#include "i18n.h"
#include "ecucommunicationlog.h"
#include "tooltipbubblemanager.h"
#include "uishell.h"
#include "styles.h"
#include "qledindicator/qledindicator.h"
#include <QApplication>
#include <QDateTime>
#include <QFile>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QRegularExpression>
#include <QTextBrowser>
#include <QSizePolicy>
#include <QDialog>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHash>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QVector>
#include <QLabel>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

// Presentation only: one existing DiagnosticPanel and its existing worker own
// every test and all receipts. The catalogue never sends ECU commands.
class WorkshopTestPage final : public QWidget {
public:
    static QString text(const char *fr,const char *en,const char *de,const char *it,const char *es,const char *pt,const char *nl,const char *ja){
        const auto l=I18n::language();
        return QString::fromUtf8(l=="fr"?fr:l=="de"?de:l=="it"?it:l=="es"?es:l=="pt"?pt:l=="nl"?nl:l=="ja"?ja:en);
    }
    static QString repairTitle(){return text("Diagnostic et réparation","Diagnostics and repair","Diagnose und Reparatur","Diagnosi e riparazione","Diagnóstico y reparación","Diagnóstico e reparação","Diagnose en reparatie","診断と修理");}
    static QString technicalTitle(){return text("Tests techniques","Technical tests","Technische Tests","Test tecnici","Pruebas técnicas","Testes técnicos","Technische tests","技術テスト");}
    static QString connectionTitle(){return text("Tests de connexion","Connection tests","Verbindungstests","Test di connessione","Pruebas de conexión","Testes de ligação","Verbindingstests","接続テスト");}
    static QStringList categoryLabels(){
        return {QString(),
                text("Alimentation électrique","Electrical supply","Stromversorgung","Alimentazione elettrica","Alimentación eléctrica","Alimentação elétrica","Elektrische voeding","電源"),
                text("Calculateur et communication","ECU and communication","Steuergerät und Kommunikation","Centralina e comunicazione","ECU y comunicación","ECU e comunicação","ECU en communicatie","ECUと通信"),
                text("Admission et papillon","Intake and throttle","Ansaugung und Drosselklappe","Aspirazione e farfalla","Admisión y mariposa","Admissão e borboleta","Inlaat en gasklep","吸気とスロットル"),
                text("Températures","Temperatures","Temperaturen","Temperature","Temperaturas","Temperaturas","Temperaturen","温度"),
                text("Régime et synchronisation","Speed and synchronization","Drehzahl und Synchronisation","Regime e sincronizzazione","Régimen y sincronización","Rotação e sincronização","Toerental en synchronisatie","回転数と同期"),
                text("Injection et carburant","Injection and fuel","Einspritzung und Kraftstoff","Iniezione e carburante","Inyección y combustible","Injeção e combustível","Injectie en brandstof","噴射と燃料"),
                text("Allumage","Ignition","Zündung","Accensione","Encendido","Ignição","Ontsteking","点火"),
                text("Lambda et antipollution","Lambda and emissions","Lambda und Abgas","Lambda ed emissioni","Lambda y emisiones","Lambda e emissões","Lambda en emissies","ラムダと排出ガス"),
                text("Ralenti et réglages","Idle and adjustments","Leerlauf und Einstellungen","Minimo e regolazioni","Ralentí y ajustes","Ralenti e ajustes","Stationair en afstellingen","アイドルと調整"),
                text("Actionneurs et relais","Actuators and relays","Stellglieder und Relais","Attuatori e relè","Actuadores y relés","Atuadores e relés","Actuatoren en relais","アクチュエーターとリレー"),
                text("Refroidissement et climatisation","Cooling and A/C","Kühlung und Klimaanlage","Raffreddamento e climatizzazione","Refrigeración y climatización","Arrefecimento e climatização","Koeling en airco","冷却と空調"),
                text("Recherche de défauts","Fault finding","Fehlersuche","Ricerca guasti","Búsqueda de averías","Pesquisa de avarias","Storingen zoeken","故障診断"),
                text("Diagnostic guidé","Guided diagnostics","Geführte Diagnose","Diagnosi guidata","Diagnóstico guiado","Diagnóstico guiado","Begeleide diagnose","ガイド診断")};
    }
    // Category indices are presentation metadata only; execution uses the
    // stable original catalogue index, never a translated label or filtered row.
    static int category(const QString &group,int index){
        static const int legacy[]={3,1,10,4,3,9,12,8,5,11,8,9,1,10,6,10,9,10,4,10,13,13,5,2,4,1,9};
        static const int twoJ[]={3,3,5,2,6,1,8,9,9,9,7,10,1,11,10,8,8,6,8,11,11,11,10,5,9,4,1,12,13,13,5,13,13,5,12,5,4,4,13,13,2,10,9,9,11};
        static const int three[]={3,4,3,8,7,5};
        static_assert(sizeof(legacy)/sizeof(legacy[0])==27,"legacy workshop catalogue");
        static_assert(sizeof(twoJ)/sizeof(twoJ[0])==45,"2J workshop catalogue");
        static_assert(sizeof(three)/sizeof(three[0])==6,"3 workshop catalogue");
        if(index<0)return 0;
        if(group==QStringLiteral("legacy")&&index<27)return legacy[index];
        if(group==QStringLiteral("2J")&&index<45)return twoJ[index];
        if(group==QStringLiteral("3")&&index<6)return three[index];
        return 0;
    }
    // Stable identifiers, independent of translated headings and catalogue text.
    static QString helpAnchor(const QString &group,int index){
        static const char *legacy[]={"legacy-tps","legacy-battery","legacy-pn","legacy-temperature","legacy-map","legacy-stepper","legacy-recurrence","legacy-lambda","legacy-crank","legacy-ac","legacy-regulation","legacy-idle","legacy-contact","legacy-lamps","legacy-injectors","legacy-current","legacy-hot-adjustment","legacy-lamps","workshop-extra-legacy-18","workshop-extra-legacy-19","workshop-extra-legacy-20","workshop-extra-legacy-21","workshop-extra-legacy-22","workshop-extra-legacy-23","workshop-extra-legacy-24","workshop-extra-legacy-25","workshop-extra-legacy-26"};
        static const char *twoJ[]={"testbook-ddbr5101","testbook-ddbr5704","testbook-ddbr5305","testbook-ddbr4406","testbook-ddbr4101","testbook-ddbr3907","testbook-ddbr5405","testbook-ddbr5202","testbook-ddbr5201","testbook-ddbr5203","testbook-ddbr5913","testbook-ddbr5904","testbook-ddbr4702","testbook-ddbr5702","testbook-ddbr6901","testbook-ddbr5502","testbook-ddbr5501","testbook-ddbr6901","testbook-ddbr6901","testbook-ddbr6901","testbook-ddbr6901","testbook-ddbr6901","testbook-ddbr5604","testbook-ddbr5300","testbook-ddbr9200","testbook-ddbr4301","testbook-ddbr3908","testbook-ddbr3600","testbook-ddbr8002","workshop-extra-2j-29","testbook-ddbr5300","workshop-extra-2j-31","workshop-extra-2j-32","workshop-extra-2j-33","workshop-extra-2j-34","workshop-extra-2j-35","workshop-extra-2j-36","workshop-extra-2j-37","workshop-extra-2j-38","workshop-extra-2j-39","workshop-extra-2j-40","workshop-extra-2j-41","workshop-extra-2j-42","workshop-extra-2j-43","workshop-extra-2j-44"};
        static const char *three[]={"workshop-extra-3-0","workshop-extra-3-1","workshop-extra-3-2","workshop-extra-3-3","workshop-extra-3-4","workshop-extra-3-5"};
        if(index<0)return {};
        if(group==QStringLiteral("legacy")&&index<int(sizeof(legacy)/sizeof(legacy[0])))return QString::fromLatin1(legacy[index]);
        if(group==QStringLiteral("2J")&&index<int(sizeof(twoJ)/sizeof(twoJ[0])))return QString::fromLatin1(twoJ[index]);
        if(group==QStringLiteral("3")&&index<int(sizeof(three)/sizeof(three[0])))return QString::fromLatin1(three[index]);
        return {};
    }
    static QString helpExcerpt(const QString &group,int index,const QString &language){
        const auto anchor=helpAnchor(group,index);
        if(anchor.isEmpty())return {};
        const auto lang=language.left(2).toLower();
        QFile source(lang==QStringLiteral("fr")?QStringLiteral(":/help/help.html"):QStringLiteral(":/help/help_%1.html").arg(lang));
        if(!source.open(QIODevice::ReadOnly))return {};
        const auto html=QString::fromUtf8(source.readAll());
        const auto family=group==QStringLiteral("legacy")?QStringLiteral("legacy"):group==QStringLiteral("2J")?QStringLiteral("2j"):QStringLiteral("mems3");
        const int begin=html.indexOf(QStringLiteral("id=\"chapter-testbook-")+family+QStringLiteral("\""));
        if(begin<0)return {};
        const QRegularExpression chapter(QStringLiteral("<h[23](?:\\s|>)"));
        const auto next=chapter.match(html,begin);
        const auto section=html.mid(begin,next.hasMatch()?next.capturedStart()-begin:-1);
        const QRegularExpression headings(QStringLiteral("<h4(?:\\s[^>]*)?>.*?</h4>"),QRegularExpression::DotMatchesEverythingOption);
        auto matches=headings.globalMatch(section);
        while(matches.hasNext()){
            const auto heading=matches.next();
            if(!heading.captured().contains(QStringLiteral("id=\"")+anchor+QStringLiteral("\"")))continue;
            const auto end=headings.match(section,heading.capturedEnd());
            return section.mid(heading.capturedStart(),end.hasMatch()?end.capturedStart()-heading.capturedStart():-1);
        }
        return {};
    }
    explicit WorkshopTestPage(DiagnosticPanel *panel,QWidget *parent=nullptr):QWidget(parent),m_panel(panel){
        setObjectName(QStringLiteral("workshop_tests_page"));
        auto *root=new QVBoxLayout(this);root->setContentsMargins(10,8,10,8);root->setSpacing(6);
        m_status=new QLabel(this);m_status->setWordWrap(true);root->addWidget(m_status);
        // The category grid remains visible; only the selected tests scroll.
        m_home=new QWidget(this);m_home->setObjectName(QStringLiteral("workshopGroups"));
        // The grid must never feed its previous width back into the parent minimum.
        m_home->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        m_grid=new QGridLayout(m_home);
        m_grid->setContentsMargins(0,0,0,0);m_grid->setSpacing(6);m_grid->setAlignment(Qt::AlignTop);
        m_grid->setSizeConstraint(QLayout::SetNoConstraint);
        root->addWidget(m_home);
        m_scroll=new QScrollArea(this);m_scroll->setObjectName(QStringLiteral("workshopCardsScroll"));
        m_scroll->setWidgetResizable(true);m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_scroll->setMinimumSize(0,0);
        m_cards=new QWidget(m_scroll);m_cards->setObjectName(QStringLiteral("workshopSelectedTests"));
        auto *detail=new QVBoxLayout(m_cards);detail->setContentsMargins(0,0,6,0);detail->setSpacing(6);
        m_detailLayout=new QVBoxLayout;m_detailLayout->setSpacing(6);detail->addLayout(m_detailLayout);detail->addStretch();
        m_scroll->setWidget(m_cards);root->addWidget(m_scroll,1);
        m_legend=new QWidget(this);m_legend->setObjectName(QStringLiteral("workshopLegend"));
        m_legendLayout=new QGridLayout(m_legend);m_legendLayout->setContentsMargins(0,0,0,0);m_legendLayout->setHorizontalSpacing(8);m_legendLayout->setVerticalSpacing(0);root->addWidget(m_legend);
        m_report=new QPushButton(this);m_report->setObjectName(QStringLiteral("workshopReport"));m_report->setProperty("sessionWorkshopControl",true);m_report->setMinimumHeight(34);root->addWidget(m_report);
        connect(m_report,&QPushButton::clicked,this,[this](){showReport();});
        auto *timer=new QTimer(this);timer->setInterval(500);
        connect(timer,&QTimer::timeout,this,[this](){if(isVisible())refresh();});timer->start();
        refresh();
    }
    void refresh(){
        if(m_busy)return;
        const QString language=I18n::language();
        const QString live=m_panel?m_panel->workshopLiveGroup():QString();
        const QString offline=window()?window()->property("offlineEcuPresentation").toString():QString();
        const QString group=!live.isEmpty()?live:
            (offline==QStringLiteral("1.3")||offline==QStringLiteral("1.6")||offline==QStringLiteral("1.9"))?QStringLiteral("legacy"):
            (offline==QStringLiteral("2J")||offline==QStringLiteral("3"))?offline:QString();
        const QString origin=live.isEmpty()?QString():EcuCommunicationLog::currentPath();
        if(!origin.isEmpty()&&(origin!=m_origin||group!=m_resultGroup)){m_states.clear();m_dates.clear();m_details.clear();m_reportPath.clear();m_report->setToolTip(QString());m_origin=origin;m_resultGroup=group;}
        if(group!=m_group||language!=m_language){
            if(group!=m_group)m_selectedCategory=0;
            m_group=group;m_language=language;buildCards();
            m_report->setText(text("Rapport des tests atelier","Workshop test report","Werkstatttestbericht","Rapporto test di officina","Informe de pruebas de taller","Relatório de testes de oficina","Werkplaatstestrapport","整備テスト報告"));
            while(auto *item=m_legendLayout->takeAt(0)){delete item->widget();delete item;}
            for(int state=0;state<=4;++state){
                auto *entry=new QWidget(m_legend);auto *h=new QHBoxLayout(entry);
                h->setContentsMargins(0,0,0,0);h->setSpacing(5);
                auto *lamp=makeLamp(entry);setLamp(lamp,state);
                entry->setObjectName(QStringLiteral("workshopLegend_%1").arg(state));
                h->addWidget(lamp);auto *label=new QLabel(legendText(state),entry);
                label->setWordWrap(false);label->setToolTip(stateText(state));label->setAccessibleName(stateText(state));h->addWidget(label,1);
                m_legendLayout->addWidget(entry,0,state);
            }
        }
        const bool ready=m_panel&&m_panel->workshopReady(group);
        const auto label=group==QStringLiteral("legacy")?(offline.isEmpty()||!live.isEmpty()?QStringLiteral("MEMS 1.3 / 1.6 / 1.9"):QStringLiteral("MEMS ")+offline):
            group.isEmpty()?QString():QStringLiteral("MEMS ")+group;
        const auto status=ready?text("Données ECU disponibles","ECU data available","ECU-Daten verfügbar","Dati ECU disponibili","Datos ECU disponibles","Dados ECU disponíveis","ECU-gegevens beschikbaar","ECUデータ利用可能"):
            live.isEmpty()?text("Hors connexion — consultation uniquement","Offline — reference only","Offline — nur Ansicht","Offline — sola consultazione","Sin conexión — solo consulta","Offline — só consulta","Offline — alleen raadplegen","未接続・参照のみ"):
            text("Attente des données ECU en mode normal","Waiting for ECU data in normal mode","Warte auf ECU-Daten im Normalmodus","Attesa dati ECU in modalità normale","Espera de datos ECU en modo normal","A aguardar dados ECU em modo normal","Wachten op ECU-gegevens in normale modus","通常モードのECUデータ待機");
        m_status->setText(label.isEmpty()?status:label+QStringLiteral(" — ")+status);
        applyTheme();arrangeCards();updateEnabled();
    }
protected:
    void resizeEvent(QResizeEvent *event) override {QWidget::resizeEvent(event);arrangeCards();}
private:
    struct Row {int index; QPushButton *run; QPushButton *result; QLabel *summary; QLedIndicator *lamp; QLabel *status; QPushButton *help;};
    static QString stateText(int state){
        switch(state){
        case 1:return text("Test en cours","Test running","Test läuft","Test in corso","Prueba en curso","Teste em curso","Test bezig","試験中");
        case 2:return text("Conforme au contrôle","Check passed","Prüfung bestanden","Controllo conforme","Control conforme","Control conforme","Controle geslaagd","試験適合");
        case 3:return text("Incomplet / non concluant","Incomplete / inconclusive","Unvollständig","Incompleto","Incompleto","Incompleto","Onvolledig","未完了・判定なし");
        case 4:return text("Anomalie constatée","Fault observed","Fehler festgestellt","Anomalia rilevata","Anomalía detectada","Anomalia detetada","Afwijking vastgesteld","異常検出");
        default:return text("Non testé","Not tested","Nicht geprüft","Non testato","Sin probar","Não testado","Niet getest","未実施");
        }
    }
    static QString legendText(int state){
        switch(state){
        case 1:return text("En cours","Running","Läuft","In corso","En curso","Em curso","Bezig","試験中");
        case 2:return text("Conforme","Passed","Bestanden","Conforme","Conforme","Conforme","Geslaagd","適合");
        case 3:return text("Non concluant","Inconclusive","Unvollständig","Inconcludente","No concluyente","Inconclusivo","Onbeslist","判定なし");
        case 4:return text("Anomalie","Fault","Fehler","Anomalia","Anomalía","Anomalia","Afwijking","異常");
        default:return stateText(0);
        }
    }
    static QString stateColor(int state){
        const char *colors[]={"#858b91","#ff8a1c","#36b66d","#e8c12c","#e35b55"};
        return QString::fromLatin1(colors[qBound(0,state,4)]);
    }
    static QLedIndicator *makeLamp(QWidget *parent){
        auto *lamp=new QLedIndicator(parent);lamp->setFixedSize(20,20);
        lamp->setFocusPolicy(Qt::NoFocus);lamp->setAttribute(Qt::WA_TransparentForMouseEvents);
        lamp->setEnabled(false);return lamp;
    }
    static void setLamp(QLedIndicator *lamp,int state){
        if(lamp->property("workshopLampState").isValid()&&lamp->property("workshopLampState").toInt()==state)return;
        const QColor c(stateColor(state));
        lamp->setOnColor1(c);lamp->setOnColor2(c.darker(145));
        lamp->setOffColor1(QColor("#858b91"));lamp->setOffColor2(QColor("#41464b"));
        lamp->setChecked(state!=0);lamp->setProperty("workshopLampState",state);lamp->update();
    }
    void applyTheme(){
        const bool dark=qApp->property("ecuDarkTheme").toBool();
        const QString normal=sessionWorkshopButtonStyle(dark,false),primary=sessionWorkshopButtonStyle(dark,true);
        const auto apply=[](QWidget *widget,const QString &style){if(widget->styleSheet()!=style)widget->setStyleSheet(style);};
        apply(m_report,normal);
        for(auto *button:m_groupButtons)apply(button,button->isChecked()?primary:normal);
        for(auto *box:m_groups)apply(box,sessionWorkshopGroupStyle(dark));
        for(const auto &row:m_rows){apply(row.run,primary);apply(row.help,normal);apply(row.result,normal);}
    }
    static QString runText(){return text("Lancer le test","Run test","Test starten","Avvia test","Iniciar prueba","Iniciar teste","Test starten","テスト開始");}
    static QString helpText(){return text("Aide","Help","Hilfe","Guida","Ayuda","Ajuda","Help","ヘルプ");}
    static QString qualifierText(){return text("Résultat calculé par la procédure ; un contrôle conforme ne certifie pas tout le système.","Result calculated by the procedure; a passed check does not certify the entire system.","Ergebnis der Prozedur; eine bestandene Prüfung bestätigt nicht das gesamte System.","Risultato della procedura; il controllo non certifica tutto il sistema.","Resultado de la prueba; no certifica todo el sistema.","Resultado do procedimento; não certifica todo o sistema.","Resultaat van de procedure; geen certificering van het hele systeem.","手順による結果。適合はシステム全体の保証ではありません。");}
    int stateFor(int index) const{return m_group==m_resultGroup?m_states.value(index,0):0;}
    bool sameOrigin(const QString &group,const QString &origin) const{
        return !origin.isEmpty()&&m_panel&&m_panel->workshopLiveGroup()==group&&m_group==group&&
               EcuCommunicationLog::currentPath()==origin&&m_origin==origin&&m_resultGroup==group;
    }
    static QIcon groupIcon(int cat){
        static const int ranks[]={0,2,15,2,8,7,1,1,8,2,3,3,4,5};
        return cat>=1&&cat<=13?sessionNavigationIcon(ranks[cat]):QIcon();
    }
    static QString groupButtonTitle(const QString &label,int count){
        QString title=label;
        if(title.size()>22){
            const int midpoint=title.size()/2;
            const int before=title.lastIndexOf(QLatin1Char(' '),midpoint);
            const int after=title.indexOf(QLatin1Char(' '),midpoint);
            const int split=before<0?after:after<0?before:midpoint-before<=after-midpoint?before:after;
            if(split>0)title[split]=QLatin1Char('\n');
        }
        const QString noun=count==1?text("test","test","Test","test","prueba","teste","test","テスト"):
            text("tests","tests","Tests","test","pruebas","testes","tests","テスト");
        return title+QStringLiteral("\n%1 %2").arg(count).arg(noun);
    }
    void arrangeCards(){
        if(!m_grid||!m_home||m_groupButtons.isEmpty())return;
        const int available=qMax(1,m_home->contentsRect().width());
        const int gap=m_grid->spacing();
        int required=1,height=56;
        for(auto *button:m_groupButtons){
            required=qMax(required,button->sizeHint().width());
            height=qMax(height,button->sizeHint().height());
        }
        const int columns=qBound(1,(available+gap)/(required+gap),qMin(4,int(m_groupButtons.size())));
        const int width=qMax(1,(available-gap*(columns-1))/columns);
        if(columns==m_columns&&width==m_buttonWidth&&height==m_buttonHeight)return;
        m_columns=columns;m_buttonWidth=width;m_buttonHeight=height;
        for(auto *button:m_groupButtons)m_grid->removeWidget(button);
        for(int i=0;i<4;++i)m_grid->setColumnStretch(i,i<columns?1:0);
        for(int i=0;i<m_groupButtons.size();++i){
            auto *button=m_groupButtons.at(i);
            // Equal maximum widths, but no width minimum: resizing can shrink
            // the entire grid instead of growing the enclosing window.
            button->setMinimumWidth(0);button->setMaximumWidth(width);
            button->setFixedHeight(height);
            m_grid->addWidget(button,i/columns,i%columns);
        }
        m_grid->setAlignment(Qt::AlignTop);
    }
    void showGroup(int category){
        bool exists=false;
        for(auto *card:m_groups)exists=exists||card->property("workshopCategory").toInt()==category;
        if(!exists&&!m_groups.isEmpty())category=m_groups.first()->property("workshopCategory").toInt();
        m_selectedCategory=m_groups.isEmpty()?0:category;
        for(auto *card:m_groups)card->setVisible(card->property("workshopCategory").toInt()==m_selectedCategory);
        for(auto *button:m_groupButtons)button->setChecked(button->property("workshopCategory").toInt()==m_selectedCategory);
        applyTheme();
        m_scroll->verticalScrollBar()->setValue(0);
    }
    void buildCards(){
        m_rows.clear();
        while(auto *item=m_grid->takeAt(0)){delete item->widget();delete item;}
        while(auto *item=m_detailLayout->takeAt(0)){delete item->widget();delete item;}
        m_groups.clear();m_groupButtons.clear();m_columns=0;m_buttonWidth=0;m_buttonHeight=0;
        const auto choices=DiagnosticPanel::workshopCatalog(m_group);
        const auto labels=categoryLabels();
        for(int cat=1;cat<labels.size();++cat){
            QGroupBox *box=nullptr;QVBoxLayout *layout=nullptr;
            for(int index=0;index<choices.size();++index){
                if(category(m_group,index)!=cat)continue;
                if(!box){
                    box=new QGroupBox(labels.at(cat),m_cards);box->setObjectName(QStringLiteral("workshopCard_%1").arg(cat));
                    box->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Maximum);
                    layout=new QVBoxLayout(box);layout->setContentsMargins(8,12,8,8);layout->setSpacing(5);
                    box->setProperty("workshopCategory",cat);
                    m_groups.append(box);m_detailLayout->addWidget(box);
                    int count=0;
                    for(int i=0;i<choices.size();++i)if(category(m_group,i)==cat)++count;
                    auto *selector=new QPushButton(groupIcon(cat),groupButtonTitle(labels.at(cat),count),m_home);
                    selector->setIconSize(QSize(26,26));selector->setAccessibleName(labels.at(cat));
                    selector->setProperty("workshopTestCount",count);
                    selector->setObjectName(QStringLiteral("workshopGroup_%1").arg(cat));
                    selector->setProperty("workshopCategory",cat);
                    selector->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
                    selector->setCheckable(true);
                    selector->setProperty("sessionWorkshopControl",true);selector->setCursor(Qt::PointingHandCursor);
                    selector->setToolTip(QString());
                    connect(selector,&QPushButton::clicked,this,[this,cat](){if(!m_busy)showGroup(cat);});
                    m_groupButtons.append(selector);
                }
                auto *line=new QWidget(box);
                auto *testLayout=new QVBoxLayout(line);testLayout->setContentsMargins(4,4,4,7);testLayout->setSpacing(5);
                auto *row=new QHBoxLayout;row->setContentsMargins(0,0,0,0);row->setSpacing(8);
                const auto full=choices.at(index);const int sep=full.indexOf(QStringLiteral(" — "));
                const auto name=sep<0?full:full.left(sep);
                auto *label=new QLabel(name,line);label->setWordWrap(true);label->setMinimumWidth(60);
                QFont titleFont=label->font();titleFont.setBold(true);label->setFont(titleFont);
                row->addWidget(label,1);testLayout->addLayout(row);
                auto *help=new QPushButton(QIcon(TooltipBubbleManager::helpBubblePixmap(qApp->property("ecuDarkTheme").toBool())),helpText(),line);
                help->setObjectName(QStringLiteral("workshopHelp_%1").arg(index));
                help->setProperty("helpBubbleNoIcon",true);help->setProperty("sessionWorkshopControl",true);help->setMinimumHeight(34);help->setMinimumWidth(76);
                help->setIconSize(QSize(14,14));
                help->setAccessibleName(helpText()+QStringLiteral(" — ")+name);
                connect(help,&QPushButton::clicked,this,[this,index,full](){showHelp(index,full);});
                auto *result=new QPushButton(line);result->setObjectName(QStringLiteral("workshopResult_%1").arg(index));
                result->setMinimumHeight(30);result->setProperty("helpBubbleNoIcon",true);result->setProperty("sessionWorkshopControl",true);
                result->setText(text("Détails","Details","Details","Dettagli","Detalles","Detalhes","Details","詳細"));
                connect(result,&QPushButton::clicked,this,[this,index](){showDetails(index);});
                auto *run=new QPushButton(QStringLiteral("▶ ")+runText(),line);
                run->setMinimumHeight(34);run->setMinimumWidth(150);run->setProperty("sessionWorkshopControl",true);
                run->setObjectName(QStringLiteral("workshopRun_%1").arg(index));run->setProperty("workshopIndex",index);run->setProperty("workshopCategory",cat);
                run->setAccessibleName(runText()+QStringLiteral(" — ")+name);row->addWidget(run);row->addWidget(help);
                auto *statusRow=new QHBoxLayout;statusRow->setSpacing(6);
                auto *lamp=makeLamp(line);lamp->setObjectName(QStringLiteral("workshopLed_%1").arg(index));
                auto *statusLabel=new QLabel(line);statusLabel->setObjectName(QStringLiteral("workshopStatus_%1").arg(index));statusLabel->setWordWrap(true);
                statusRow->addWidget(lamp);statusRow->addWidget(statusLabel,1);statusRow->addWidget(result);testLayout->addLayout(statusRow);
                auto *summary=new QLabel(line);summary->setTextFormat(Qt::PlainText);summary->setWordWrap(true);
                summary->setTextInteractionFlags(Qt::TextSelectableByMouse);summary->hide();testLayout->addWidget(summary);
                connect(run,&QPushButton::clicked,this,[this,index](){
                    const auto group=m_group;const auto origin=EcuCommunicationLog::currentPath();
                    if(m_busy||!m_panel||!m_panel->workshopReady(group))return;
                    if(!sameOrigin(group,origin))return;
                    // Persist an inconclusive checkpoint before issuing commands.
                    // A forced program exit must not leave the previous verdict as the latest.
                    m_states[index]=3;m_details[index]=QStringList{DiagnosticPanel::workshopEvidenceNote(group,index)};m_dates[index]=QDateTime::currentDateTime().toString(Qt::ISODate);
                    saveReport();
                    m_states[index]=1;
                    DiagnosticPanel::WorkshopResult outcome;
                    {QScopedValueRollback<bool> busy(m_busy,true);updateEnabled();outcome=m_panel->runWorkshopTest(group,index);}
                    if(m_origin==origin&&m_resultGroup==group){
                        m_states[index]=int(DiagnosticPanel::finalizeWorkshopState(outcome.state,sameOrigin(group,origin),false));
                        m_details[index]=outcome.details;
                        m_dates[index]=QDateTime::currentDateTime().toString(Qt::ISODate);
                        saveReport();
                    }
                    refresh();
                });
                m_rows.append(Row{index,run,result,summary,lamp,statusLabel,help});layout->addWidget(line);
            }
        }
        applyTheme();arrangeCards();showGroup(m_selectedCategory);updateEnabled();
    }
    void updateEnabled(){
        for(auto *selector:m_groupButtons)selector->setEnabled(!m_busy);
        const bool ready=!m_busy&&m_panel&&m_panel->workshopReady(m_group)&&sameOrigin(m_group,EcuCommunicationLog::currentPath());
        for(const auto &row:m_rows){
            const int state=stateFor(row.index);
            row.run->setEnabled(ready);
            row.result->setEnabled(!m_busy&&state>=2);
            setLamp(row.lamp,state);
            row.status->setText(stateText(state));
            row.lamp->setAccessibleName(stateText(state));
            row.result->setVisible(state>=2);
            const auto details=m_details.value(row.index);
            const QString summary=state>=2?details.join(QStringLiteral("\n")):
                state==1?text("Suivre les instructions de la fenêtre du test. Utiliser sa commande d’arrêt si elle est disponible.","Follow the test window instructions. Use its stop control if available.","Anweisungen im Testfenster befolgen. Falls verfügbar, dort stoppen.","Seguire le istruzioni della finestra del test. Usare il comando di arresto se disponibile.","Siga las instrucciones de la ventana de prueba. Use su control de parada si está disponible.","Siga as instruções da janela de teste. Use o comando de paragem se disponível.","Volg de instructies in het testvenster. Gebruik de stopknop indien beschikbaar.","テスト画面の指示に従い、停止操作がある場合は使用してください。"):QString();
            if(row.summary->text()!=summary)row.summary->setText(summary);
            row.summary->setVisible(!summary.isEmpty());
        }
        m_report->setEnabled(!m_busy&&!m_states.isEmpty()&&m_group==m_resultGroup);
    }
    void showHelp(int index,const QString &full){
        const auto excerpt=helpExcerpt(m_group,index,I18n::language());
        const auto fallback=text("Aide spécifique non encore documentée. Suivre les consignes affichées avant le test ; aucune conclusion n’est déduite d’une procédure incomplète.","Specific help not yet documented. Follow the instructions shown before the test; no conclusion is inferred from an incomplete procedure.","Spezifische Hilfe noch nicht dokumentiert. Anweisungen vor dem Test beachten; keine Schlussfolgerung aus unvollständiger Prüfung.","Guida specifica non ancora documentata. Seguire le istruzioni prima del test; nessuna conclusione da una procedura incompleta.","Ayuda específica aún no documentada. Seguir las instrucciones antes de la prueba; no concluir con una prueba incompleta.","Ajuda específica ainda não documentada. Seguir as instruções antes do teste; sem conclusão de teste incompleto.","Specifieke hulp nog niet gedocumenteerd. Volg de instructies voor de test; geen conclusie bij onvolledige procedure.","個別ヘルプは未整備です。試験前の指示に従い、未完了の手順から判定しません。");
        QDialog dialog(this);dialog.setWindowTitle(full);dialog.resize(720,440);
        auto *layout=new QVBoxLayout(&dialog);
        auto *browser=new QTextBrowser(&dialog);
        browser->setOpenLinks(false);
        browser->setHtml(QStringLiteral("<h3>")+full.toHtmlEscaped()+QStringLiteral("</h3>")+
            (excerpt.isEmpty()?QStringLiteral("<p>")+fallback.toHtmlEscaped()+QStringLiteral("</p>"):excerpt)+QStringLiteral("<p>")+DiagnosticPanel::workshopEvidenceNote(m_group,index).toHtmlEscaped()+QStringLiteral("</p>"));
        layout->addWidget(browser);
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Close,&dialog);connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);layout->addWidget(buttons);dialog.exec();
    }
    void showDetails(int index){
        if(stateFor(index)<2)return;
        const auto catalogue=DiagnosticPanel::workshopCatalog(m_group);
        if(index<0||index>=catalogue.size())return;
        QMessageBox::information(this,catalogue.at(index),stateText(stateFor(index))+QStringLiteral("\n\n")+m_details.value(index).join(QStringLiteral("\n\n")));
    }
    QString reportText()const{
        QStringList lines{m_report->text(),QStringLiteral("MEMS ")+m_resultGroup,m_origin,qualifierText()};
        const auto choices=DiagnosticPanel::workshopCatalog(m_resultGroup);
        for(int i=0;i<choices.size();++i){
            const int state=m_states.value(i,0);
            lines.append(choices.at(i)+QStringLiteral(" — ")+stateText(state==1?3:state)+QStringLiteral("  ")+m_dates.value(i));
            if(state>=2)lines.append(m_details.value(i));
        }
        return lines.join(QLatin1Char('\n'));
    }
    void saveReport(){
        if(m_origin.isEmpty()||m_states.isEmpty())return;
        m_reportPath=EcuCommunicationLog::saveWorkshopReport(m_origin,reportText());
        m_report->setToolTip(m_reportPath.isEmpty()?saveFailure():m_reportPath);
    }
    static QString saveFailure(){
        return text("Enregistrement du rapport impossible. Les résultats restent consultables ; vérifier le dossier de session.","Report could not be saved. Results remain available; check the session folder.","Bericht konnte nicht gespeichert werden. Ergebnisse bleiben abrufbar; Sitzungsordner prüfen.","Impossibile salvare il rapporto. Risultati consultabili; controllare la cartella di sessione.","No se pudo guardar el informe. Resultados disponibles; comprobar la carpeta de sesión.","Não foi possível guardar o relatório. Resultados disponíveis; verificar a pasta da sessão.","Rapport kon niet worden opgeslagen. Resultaten beschikbaar; controleer de sessiemap.","報告を保存できません。結果は参照可能です。セッションフォルダーを確認してください。");
    }
    void showReport(){
        if(m_group!=m_resultGroup||m_states.isEmpty())return;
        saveReport();
        QDialog dialog(this);dialog.setWindowTitle(m_report->text());dialog.resize(720,440);
        auto *layout=new QVBoxLayout(&dialog);
        auto *location=new QLabel(m_reportPath.isEmpty()?saveFailure():m_reportPath,&dialog);
        location->setWordWrap(true);location->setTextInteractionFlags(Qt::TextSelectableByMouse);layout->addWidget(location);
        auto *report=new QPlainTextEdit(&dialog);report->setReadOnly(true);
        report->setPlainText(reportText());layout->addWidget(report);
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Close,&dialog);connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);layout->addWidget(buttons);dialog.exec();
    }
    DiagnosticPanel *m_panel=nullptr;
    QLabel *m_status=nullptr;
    QWidget *m_legend=nullptr;
    QGridLayout *m_legendLayout=nullptr;
    QScrollArea *m_scroll=nullptr;
    QWidget *m_cards=nullptr,*m_home=nullptr;
    QGridLayout *m_grid=nullptr;
    QVBoxLayout *m_detailLayout=nullptr;
    QPushButton *m_report=nullptr;
    QVector<QGroupBox*> m_groups;
    QVector<QPushButton*> m_groupButtons;
    QVector<Row> m_rows;
    QHash<int,int> m_states;
    QHash<int,QString> m_dates;
    QHash<int,QStringList> m_details;
    QString m_group,m_language,m_origin,m_resultGroup,m_reportPath;
    int m_columns=0,m_selectedCategory=0,m_buttonWidth=0,m_buttonHeight=0;
    bool m_busy=false;
};
