#pragma once
#include "diagnosticpanel.h"
#include "i18n.h"
#include "ecucommunicationlog.h"
#include <QDateTime>
#include <QFile>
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
        return {text("Tous les tests","All tests","Alle Tests","Tutti i test","Todas las pruebas","Todos os testes","Alle tests","全テスト"),
                text("Alimentation et communication","Power and communication","Versorgung und Kommunikation","Alimentazione e comunicazione","Alimentación y comunicación","Alimentação e comunicação","Voeding en communicatie","電源と通信"),
                text("Capteurs","Sensors","Sensoren","Sensori","Sensores","Sensores","Sensoren","センサー"),
                text("Injection et allumage","Injection and ignition","Einspritzung und Zündung","Iniezione e accensione","Inyección y encendido","Injeção e ignição","Injectie en ontsteking","噴射と点火"),
                text("Ralenti et moteur pas-à-pas","Idle and stepper motor","Leerlauf und Schrittmotor","Minimo e motorino passo-passo","Ralentí y motor paso a paso","Ralenti e motor passo a passo","Stationair en stappenmotor","アイドルとステッパー"),
                text("Actionneurs et instruments","Actuators and instruments","Stellglieder und Instrumente","Attuatori e strumenti","Actuadores e instrumentos","Atuadores e instrumentos","Actuatoren en instrumenten","アクチュエーターと計器"),
                text("Diagnostic guidé et références","Guided diagnostics and references","Geführte Diagnose und Referenzen","Diagnosi guidata e riferimenti","Diagnóstico guiado y referencias","Diagnóstico guiado e referências","Begeleide diagnose en referenties","ガイド診断と基準")};
    }
    // Category indices are presentation metadata only; execution uses the
    // stable original catalogue index, never a translated label or filtered row.
    static int category(const QString &group,int index){
        static const int legacy[]={2,1,2,2,2,4,2,2,2,2,2,4,1,5,3,5,4,5,6,5,6,6,6,1,5,1,4};
        static const int twoJ[]={2,2,2,1,3,1,2,4,4,4,3,5,1,2,5,5,5,5,5,5,5,5,5,2,4,6,1,6,6,6,6,6,6,6,6};
        static const int three[]={2,2,2,2,3,2};
        static_assert(sizeof(legacy)/sizeof(legacy[0])==27,"legacy workshop catalogue");
        static_assert(sizeof(twoJ)/sizeof(twoJ[0])==35,"2J workshop catalogue");
        static_assert(sizeof(three)/sizeof(three[0])==6,"3 workshop catalogue");
        if(index<0)return 0;
        if(group==QStringLiteral("legacy")&&index<27)return legacy[index];
        if(group==QStringLiteral("2J")&&index<35)return twoJ[index];
        if(group==QStringLiteral("3")&&index<6)return three[index];
        return 0;
    }
    explicit WorkshopTestPage(DiagnosticPanel *panel,QWidget *parent=nullptr):QWidget(parent),m_panel(panel){
        setObjectName(QStringLiteral("workshop_tests_page"));
        auto *root=new QVBoxLayout(this);root->setContentsMargins(10,8,10,8);root->setSpacing(6);
        m_status=new QLabel(this);m_status->setWordWrap(true);root->addWidget(m_status);
        m_scroll=new QScrollArea(this);m_scroll->setObjectName(QStringLiteral("workshopCardsScroll"));
        m_scroll->setWidgetResizable(true);m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_scroll->setMinimumSize(0,0);
        m_cards=new QWidget(m_scroll);m_grid=new QGridLayout(m_cards);
        m_grid->setContentsMargins(0,0,6,0);m_grid->setSpacing(8);m_grid->setAlignment(Qt::AlignTop);
        m_scroll->setWidget(m_cards);root->addWidget(m_scroll,1);
        m_legend=new QLabel(this);m_legend->setWordWrap(true);root->addWidget(m_legend);
        m_report=new QPushButton(this);m_report->setObjectName(QStringLiteral("workshopReport"));root->addWidget(m_report);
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
        if(!origin.isEmpty()&&(origin!=m_origin||group!=m_resultGroup)){m_states.clear();m_dates.clear();m_details.clear();m_origin=origin;m_resultGroup=group;}
        if(group!=m_group||language!=m_language){
            m_group=group;m_language=language;buildCards();
            m_report->setText(text("Rapport des tests atelier","Workshop test report","Werkstatttestbericht","Rapporto test di officina","Informe de pruebas de taller","Relatório de testes de oficina","Werkplaatstestrapport","整備テスト報告"));
            QStringList legend;
            for(int state=0;state<=4;++state)
                legend.append(QStringLiteral("<span style='color:%1'>●</span> %2").arg(stateColor(state),stateText(state).toHtmlEscaped()));
            m_legend->setTextFormat(Qt::RichText);m_legend->setText(legend.join(QStringLiteral(" &nbsp; ")));
        }
        const bool ready=m_panel&&m_panel->workshopReady(group);
        const auto label=group==QStringLiteral("legacy")?(offline.isEmpty()||!live.isEmpty()?QStringLiteral("MEMS 1.3 / 1.6 / 1.9"):QStringLiteral("MEMS ")+offline):
            group.isEmpty()?QString():QStringLiteral("MEMS ")+group;
        const auto status=ready?text("Données ECU disponibles","ECU data available","ECU-Daten verfügbar","Dati ECU disponibili","Datos ECU disponibles","Dados ECU disponíveis","ECU-gegevens beschikbaar","ECUデータ利用可能"):
            live.isEmpty()?text("Hors connexion — consultation uniquement","Offline — reference only","Offline — nur Ansicht","Offline — sola consultazione","Sin conexión — solo consulta","Offline — só consulta","Offline — alleen raadplegen","未接続・参照のみ"):
            text("Attente des données ECU en mode normal","Waiting for ECU data in normal mode","Warte auf ECU-Daten im Normalmodus","Attesa dati ECU in modalità normale","Espera de datos ECU en modo normal","A aguardar dados ECU em modo normal","Wachten op ECU-gegevens in normale modus","通常モードのECUデータ待機");
        m_status->setText(label.isEmpty()?status:label+QStringLiteral(" — ")+status);
        updateEnabled();
    }
protected:
    void resizeEvent(QResizeEvent *event) override {QWidget::resizeEvent(event);arrangeCards();}
private:
    struct Row {int index; QPushButton *run; QPushButton *result;};
    static QString stateText(int state){
        switch(state){
        case 1:return text("Test en cours","Test running","Test läuft","Test in corso","Prueba en curso","Teste em curso","Test bezig","試験中");
        case 2:return text("Conforme au contrôle","Check passed","Prüfung bestanden","Controllo conforme","Control conforme","Control conforme","Controle geslaagd","試験適合");
        case 3:return text("Incomplet / non concluant","Incomplete / inconclusive","Unvollständig","Incompleto","Incompleto","Incompleto","Onvolledig","未完了・判定なし");
        case 4:return text("Anomalie constatée","Fault observed","Fehler festgestellt","Anomalia rilevata","Anomalía detectada","Anomalia detetada","Afwijking vastgesteld","異常検出");
        default:return text("Non testé","Not tested","Nicht geprüft","Non testato","Sin probar","Não testado","Niet getest","未実施");
        }
    }
    static QString stateColor(int state){
        const char *colors[]={"#858b91","#3988dc","#36b66d","#e8a12c","#e35b55"};
        return QString::fromLatin1(colors[qBound(0,state,4)]);
    }
    static QString runText(){return text("Lancer","Run","Starten","Avvia","Iniciar","Iniciar","Starten","開始");}
    static QString qualifierText(){return text("Résultat calculé par la procédure ; un contrôle conforme ne certifie pas tout le système.","Result calculated by the procedure; a passed check does not certify the entire system.","Ergebnis der Prozedur; eine bestandene Prüfung bestätigt nicht das gesamte System.","Risultato della procedura; il controllo non certifica tutto il sistema.","Resultado de la prueba; no certifica todo el sistema.","Resultado do procedimento; não certifica todo o sistema.","Resultaat van de procedure; geen certificering van het hele systeem.","手順による結果。適合はシステム全体の保証ではありません。");}
    int stateFor(int index) const{return m_group==m_resultGroup?m_states.value(index,0):0;}
    bool sameOrigin(const QString &group,const QString &origin) const{
        return !origin.isEmpty()&&m_panel&&m_panel->workshopLiveGroup()==group&&m_group==group&&
               EcuCommunicationLog::currentPath()==origin&&m_origin==origin&&m_resultGroup==group;
    }
    void arrangeCards(){
        if(!m_grid||!m_scroll)return;
        const int columns=m_scroll->viewport()->width()>=880?2:1;
        if(columns==m_columns)return;
        m_columns=columns;
        for(auto *card:m_groups)m_grid->removeWidget(card);
        for(int i=0;i<m_groups.size();++i)m_grid->addWidget(m_groups.at(i),i/columns,i%columns,Qt::AlignTop);
        m_grid->setColumnStretch(0,1);m_grid->setColumnStretch(1,columns==2?1:0);
    }
    void buildCards(){
        m_rows.clear();
        while(auto *item=m_grid->takeAt(0)){delete item->widget();delete item;}
        m_groups.clear();m_columns=0;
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
                    m_groups.append(box);
                }
                auto *line=new QWidget(box);auto *row=new QHBoxLayout(line);row->setContentsMargins(0,0,0,0);row->setSpacing(5);
                const auto full=choices.at(index);const int sep=full.indexOf(QStringLiteral(" — "));
                const auto name=sep<0?full:full.left(sep);
                auto *label=new QLabel(name,line);label->setWordWrap(true);label->setMinimumWidth(60);label->setToolTip(full);row->addWidget(label,1);
                auto *help=new QPushButton(QStringLiteral("?"),line);help->setObjectName(QStringLiteral("workshopHelp_%1").arg(index));help->setFixedWidth(26);
                help->setAccessibleName(full);help->setToolTip(full);row->addWidget(help);
                connect(help,&QPushButton::clicked,this,[this,index,full](){showHelp(index,full);});
                auto *result=new QPushButton(QStringLiteral("●"),line);result->setObjectName(QStringLiteral("workshopResult_%1").arg(index));result->setFixedWidth(30);row->addWidget(result);
                connect(result,&QPushButton::clicked,this,[this,index](){showDetails(index);});
                auto *run=new QPushButton(runText(),line);run->setObjectName(QStringLiteral("workshopRun_%1").arg(index));run->setProperty("workshopIndex",index);run->setProperty("workshopCategory",cat);run->setToolTip(full);run->setAccessibleName(name);row->addWidget(run);
                connect(run,&QPushButton::clicked,this,[this,index](){
                    const auto group=m_group;const auto origin=EcuCommunicationLog::currentPath();
                    if(m_busy||!m_panel||!m_panel->workshopReady(group))return;
                    if(!sameOrigin(group,origin))return;
                    m_states[index]=1;m_details.remove(index);m_dates[index]=QDateTime::currentDateTime().toString(Qt::ISODate);
                    DiagnosticPanel::WorkshopResult outcome;
                    {QScopedValueRollback<bool> busy(m_busy,true);updateEnabled();outcome=m_panel->runWorkshopTest(group,index);}
                    if(m_origin==origin&&m_resultGroup==group){
                        m_states[index]=sameOrigin(group,origin)?int(outcome.state):3;
                        m_details[index]=outcome.details;
                        m_dates[index]=QDateTime::currentDateTime().toString(Qt::ISODate);
                    }
                    refresh();
                });
                m_rows.append(Row{index,run,result});layout->addWidget(line);
            }
        }
        arrangeCards();updateEnabled();
    }
    void updateEnabled(){
        const bool ready=!m_busy&&m_panel&&m_panel->workshopReady(m_group)&&sameOrigin(m_group,EcuCommunicationLog::currentPath());
        for(const auto &row:m_rows){
            const int state=stateFor(row.index);
            row.run->setEnabled(ready);
            row.result->setEnabled(!m_busy&&state>=2);
            row.result->setStyleSheet(QStringLiteral("QPushButton{color:%1;font-weight:bold;}").arg(stateColor(state)));
            row.result->setToolTip(stateText(state)+QStringLiteral(" — ")+qualifierText());
            row.result->setAccessibleName(stateText(state));
        }
        m_report->setEnabled(!m_busy&&!m_states.isEmpty()&&m_group==m_resultGroup);
    }
    void showHelp(int index,const QString &full){
        const auto lang=I18n::language().left(2).toLower();
        const auto file=lang==QStringLiteral("fr")?QStringLiteral(":/help/help.html"):
            QStringLiteral(":/help/help_%1.html").arg(lang);
        QFile source(file);
        QString excerpt;
        if(source.open(QIODevice::ReadOnly)){
            const auto html=QString::fromUtf8(source.readAll());
            const QString familyId=m_group==QStringLiteral("legacy")?QStringLiteral("chapter-testbook-legacy"):
                m_group==QStringLiteral("2J")?QStringLiteral("chapter-testbook-2j"):QStringLiteral("chapter-testbook-mems3");
            const int begin=html.indexOf(QStringLiteral("id=\"")+familyId+QStringLiteral("\""));
            if(begin>=0){
                const int start=html.lastIndexOf(QStringLiteral("<h3"),begin);
                if(start>=0){
                    const QRegularExpression nextFamily(QStringLiteral("<h[23](?:\\s|>)"));
                    const auto next=nextFamily.match(html,begin);
                    const QString section=html.mid(start,next.hasMatch()?next.capturedStart()-start:-1);
                    const QRegularExpression headings(QStringLiteral("<h4(?:\\s[^>]*)?>.*?</h4>"),QRegularExpression::DotMatchesEverythingOption);
                    const QRegularExpression card(QStringLiteral("DDB[CR][0-9]{4}"));
                    const auto code=card.match(full).captured(0);
                    static const char *legacyAnchors[]={"legacy-tps","legacy-battery","legacy-pn","legacy-temperature","legacy-map","legacy-stepper","legacy-recurrence","legacy-lambda","legacy-crank","legacy-ac","legacy-regulation","legacy-idle","legacy-contact","legacy-lamps","legacy-injectors","legacy-current","legacy-hot-adjustment","legacy-lamps"};
                    QString anchor;
                    if(m_group==QStringLiteral("legacy")&&index>=0&&index<int(sizeof(legacyAnchors)/sizeof(legacyAnchors[0])))
                        anchor=QString::fromLatin1(legacyAnchors[index]);
                    if(m_group==QStringLiteral("2J")&&(index==14||(index>=17&&index<=21)))anchor=QStringLiteral("testbook-ddbr6901");
                    auto matches=headings.globalMatch(section);
                    while(matches.hasNext()){
                        const auto heading=matches.next();
                        if((!anchor.isEmpty()&&heading.captured().contains(QStringLiteral("id=\"")+anchor+QStringLiteral("\"")))||
                           (anchor.isEmpty()&&!code.isEmpty()&&heading.captured().contains(code))){
                            const auto end=headings.match(section,heading.capturedEnd());
                            excerpt=section.mid(heading.capturedStart(),end.hasMatch()?end.capturedStart()-heading.capturedStart():-1);
                            break;
                        }
                    }
                    if(excerpt.isEmpty()&&!code.isEmpty()){
                        const QRegularExpression paragraphs(QStringLiteral("<p(?:\\s[^>]*)?>.*?</p>"),QRegularExpression::DotMatchesEverythingOption);
                        auto parts=paragraphs.globalMatch(section);
                        while(parts.hasNext()){const auto p=parts.next().captured();if(p.contains(code))excerpt+=p;}
                    }
                    if(excerpt.isEmpty()&&m_group==QStringLiteral("3"))excerpt=section;
                }
            }
        }
        const auto fallback=text("Aide spécifique non encore documentée. Suivre les consignes affichées avant le test ; aucune conclusion n’est déduite d’une procédure incomplète.","Specific help not yet documented. Follow the instructions shown before the test; no conclusion is inferred from an incomplete procedure.","Spezifische Hilfe noch nicht dokumentiert. Anweisungen vor dem Test beachten; keine Schlussfolgerung aus unvollständiger Prüfung.","Guida specifica non ancora documentata. Seguire le istruzioni prima del test; nessuna conclusione da una procedura incompleta.","Ayuda específica aún no documentada. Seguir las instrucciones antes de la prueba; no concluir con una prueba incompleta.","Ajuda específica ainda não documentada. Seguir as instruções antes do teste; sem conclusão de teste incompleto.","Specifieke hulp nog niet gedocumenteerd. Volg de instructies voor de test; geen conclusie bij onvolledige procedure.","個別ヘルプは未整備です。試験前の指示に従い、未完了の手順から判定しません。");
        QDialog dialog(this);dialog.setWindowTitle(full);dialog.resize(720,440);
        auto *layout=new QVBoxLayout(&dialog);
        auto *browser=new QTextBrowser(&dialog);
        browser->setHtml(QStringLiteral("<h3>")+full.toHtmlEscaped()+QStringLiteral("</h3>")+
            (excerpt.isEmpty()?QStringLiteral("<p>")+fallback.toHtmlEscaped()+QStringLiteral("</p>"):excerpt));
        layout->addWidget(browser);
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Close,&dialog);connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);layout->addWidget(buttons);dialog.exec();
    }
    void showDetails(int index){
        if(stateFor(index)<2)return;
        const auto catalogue=DiagnosticPanel::workshopCatalog(m_group);
        if(index<0||index>=catalogue.size())return;
        QMessageBox::information(this,catalogue.at(index),stateText(stateFor(index))+QStringLiteral("\n\n")+m_details.value(index).join(QStringLiteral("\n\n")));
    }
    void showReport(){
        if(m_group!=m_resultGroup||m_states.isEmpty())return;
        QDialog dialog(this);dialog.setWindowTitle(m_report->text());dialog.resize(720,440);
        auto *layout=new QVBoxLayout(&dialog);
        auto *report=new QPlainTextEdit(&dialog);report->setReadOnly(true);
        QStringList lines{m_report->text(),QStringLiteral("MEMS ")+m_group,m_origin,qualifierText()};
        const auto choices=DiagnosticPanel::workshopCatalog(m_group);
        for(int i=0;i<choices.size();++i){
            lines.append(choices.at(i)+QStringLiteral(" — ")+stateText(stateFor(i))+QStringLiteral("  ")+m_dates.value(i));
            if(stateFor(i)>=2)lines.append(m_details.value(i));
        }
        report->setPlainText(lines.join(QLatin1Char('\n')));layout->addWidget(report);
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Close,&dialog);connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);layout->addWidget(buttons);dialog.exec();
    }
    DiagnosticPanel *m_panel=nullptr;
    QLabel *m_status=nullptr,*m_legend=nullptr;
    QScrollArea *m_scroll=nullptr;
    QWidget *m_cards=nullptr;
    QGridLayout *m_grid=nullptr;
    QPushButton *m_report=nullptr;
    QVector<QGroupBox*> m_groups;
    QVector<Row> m_rows;
    QHash<int,int> m_states;
    QHash<int,QString> m_dates;
    QHash<int,QStringList> m_details;
    QString m_group,m_language,m_origin,m_resultGroup;
    int m_columns=0;
    bool m_busy=false;
};
