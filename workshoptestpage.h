#pragma once
#include "diagnosticpanel.h"
#include "i18n.h"
#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QSignalBlocker>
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
        m_category=new QComboBox(this);m_category->setObjectName(QStringLiteral("workshopCategory"));root->addWidget(m_category);
        m_tests=new QListWidget(this);m_tests->setObjectName(QStringLiteral("workshopTestList"));
        m_tests->setWordWrap(true);m_tests->setSelectionMode(QAbstractItemView::SingleSelection);
        m_tests->setMinimumSize(0,0);root->addWidget(m_tests,1);
        m_run=new QPushButton(this);m_run->setObjectName(QStringLiteral("workshopRunTest"));m_run->setEnabled(false);root->addWidget(m_run);
        connect(m_category,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int){fillList();refresh();});
        connect(m_tests,&QListWidget::currentItemChanged,this,[this](QListWidgetItem*,QListWidgetItem*){updateEnabled();});
        connect(m_run,&QPushButton::clicked,this,[this](){
            const auto group=m_group;
            auto *item=m_tests->currentItem();
            if(m_busy||!item||!m_panel||!m_panel->workshopReady(group))return;
            const int index=item->data(Qt::UserRole).toInt();
            {QScopedValueRollback<bool> busy(m_busy,true);updateEnabled();m_panel->runWorkshopTest(group,index);}
            refresh();
        });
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
        if(group!=m_group||language!=m_language){
            const int previous=group==m_group?m_category->currentIndex():0;
            m_group=group;m_language=language;
            const QSignalBlocker blocker(m_category);
            m_category->clear();m_category->addItems(categoryLabels());
            m_category->setCurrentIndex(qBound(0,previous,m_category->count()-1));
            m_run->setText(text("Lancer le test","Run test","Test starten","Avvia test","Iniciar prueba","Iniciar teste","Test starten","テスト開始"));
            fillList();
        }
        const bool ready=m_panel&&m_panel->workshopReady(group);
        const auto label=group==QStringLiteral("legacy")?(offline.isEmpty()?QStringLiteral("MEMS 1.3 / 1.6 / 1.9"):QStringLiteral("MEMS ")+offline):
            group.isEmpty()?QString():QStringLiteral("MEMS ")+group;
        const auto status=ready?text("Données ECU disponibles","ECU data available","ECU-Daten verfügbar","Dati ECU disponibili","Datos ECU disponibles","Dados ECU disponíveis","ECU-gegevens beschikbaar","ECUデータ利用可能"):
            live.isEmpty()?text("Hors connexion — consultation uniquement","Offline — reference only","Offline — nur Ansicht","Offline — sola consultazione","Sin conexión — solo consulta","Offline — só consulta","Offline — alleen raadplegen","未接続・参照のみ"):
            text("Attente des données ECU en mode normal","Waiting for ECU data in normal mode","Warte auf ECU-Daten im Normalmodus","Attesa dati ECU in modalità normale","Esperando datos ECU en modo normal","A aguardar dados ECU em modo normal","Wachten op ECU-gegevens in normale modus","通常モードのECUデータ待機");
        m_status->setText(label.isEmpty()?status:label+QStringLiteral(" — ")+status);
        updateEnabled();
    }
private:
    void fillList(){
        const auto choices=DiagnosticPanel::workshopCatalog(m_group);
        const int filter=m_category->currentIndex();
        m_tests->clear();
        for(int i=0;i<choices.size();++i){
            if(filter>0&&category(m_group,i)!=filter)continue;
            auto *item=new QListWidgetItem(choices.at(i),m_tests);
            item->setData(Qt::UserRole,i);
        }
        if(m_tests->count())m_tests->setCurrentRow(0);
        updateEnabled();
    }
    void updateEnabled(){m_run->setEnabled(!m_busy&&m_tests->currentItem()&&m_panel&&m_panel->workshopReady(m_group));}
    DiagnosticPanel *m_panel=nullptr;
    QLabel *m_status=nullptr;
    QComboBox *m_category=nullptr;
    QListWidget *m_tests=nullptr;
    QPushButton *m_run=nullptr;
    QString m_group,m_language;
    bool m_busy=false;
};
