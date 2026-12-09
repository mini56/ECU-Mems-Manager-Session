    // One left-hand display: original graphs OR the selected-value table.
    // The right-side channel selection panel below is retained as-is.
    m_chartPanel=new QWidget(this);
    m_chartPanel->setObjectName(QStringLiteral("analysisChartsPanel"));
    QVBoxLayout *charts=new QVBoxLayout(m_chartPanel);
    charts->setContentsMargins(0,0,0,0);
    charts->setSpacing(0);
    charts->addWidget(m_stackScrollArea,1);
    m_overlayChart=new ChartWidget(m_chartPanel);
    m_overlayChart->setObjectName(QStringLiteral("analysisOverlayChart"));
    m_overlayChart->hide();
    charts->addWidget(m_overlayChart,1);

    QWidget *leftPanel=new QWidget(this);
    leftPanel->setObjectName(QStringLiteral("analysisLeftPanel"));
    QVBoxLayout *left=new QVBoxLayout(leftPanel);
    left->setContentsMargins(0,0,0,0);
    left->setSpacing(5);
    m_leftStack=new QStackedWidget(leftPanel);
    m_leftStack->setObjectName(QStringLiteral("analysisLeftDisplay"));
    m_leftStack->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    m_leftStack->addWidget(m_chartPanel);
    m_valuesTable=new QTableView(leftPanel);
    m_valuesTable->setObjectName(QStringLiteral("analysisValuesTable"));
    m_valuesTable->setAlternatingRowColors(true);
    m_valuesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_valuesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_valuesTable->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_valuesTable->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_valuesTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_valuesTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    m_valuesTable->verticalHeader()->setDefaultSectionSize(24);
    m_valuesTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_valuesTable->horizontalHeader()->setDefaultSectionSize(155);
    m_valuesTable->horizontalHeader()->setStretchLastSection(false);
    m_valuesModel=new AnalysisValuesTableModel(&m_time,&m_columns,&m_columnNames,
                     &m_originalTimeTexts,&m_originalColumnTexts,this);
    m_valuesTable->setModel(m_valuesModel);
    m_valuesTable->setColumnWidth(0,120);
    m_leftStack->addWidget(m_valuesTable);
    // Third independent view: historic raw TX/RX sessions. Measurements stay
    // in the original curves/columns pages and their importer is unchanged.
    QWidget *communicationPanel=new QWidget(leftPanel);
    communicationPanel->setObjectName(QStringLiteral("analysisCommunicationPanel"));
    QVBoxLayout *communicationLayout=new QVBoxLayout(communicationPanel);
    communicationLayout->setContentsMargins(4,4,4,4);
    QHBoxLayout *communicationToolbar=new QHBoxLayout;
    m_communicationFiles=new QComboBox(communicationPanel);
    m_communicationFiles->setObjectName(QStringLiteral("analysisCommunicationFileList"));
    m_communicationFiles->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
    m_communicationOpenButton=new QPushButton(I18n::text(18027),communicationPanel);
    m_communicationOpenButton->setObjectName(QStringLiteral("analysisCommunicationOpenButton"));
    communicationToolbar->addWidget(m_communicationFiles,1);
    communicationToolbar->addWidget(m_communicationOpenButton);
    communicationLayout->addLayout(communicationToolbar);
    m_communicationText=new QPlainTextEdit(communicationPanel);
    m_communicationText->setObjectName(QStringLiteral("analysisCommunicationText"));
    m_communicationText->setReadOnly(true);
    m_communicationText->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_communicationText->setPlaceholderText(I18n::text(18028));
    m_communicationText->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    configureAnalysisVisibleScroll(m_communicationText,Qt::ScrollBarAsNeeded);
    communicationLayout->addWidget(m_communicationText,1);
    m_leftStack->addWidget(communicationPanel);
    left->addWidget(m_leftStack,1);
    mainRow->addWidget(leftPanel,1);
    connect(m_viewModeButton,&QPushButton::toggled,this,&AnalysisTab::onViewModeToggled);
    connect(m_curvesModeButton,&QPushButton::clicked,this,[this](){
        onViewModeToggled(false);
    });
    connect(m_communicationsModeButton,&QPushButton::clicked,this,[this](){
        refreshCommunicationFiles();
        onViewModeToggled(false);
    });
    connect(m_communicationFiles,QOverload<int>::of(&QComboBox::activated),
            this,[this](int index){
        if(index>=0)showCommunicationFile(m_communicationFiles->itemData(index).toString());
    });
    connect(m_communicationOpenButton,&QPushButton::clicked,this,[this](){
        const QString directory=EcuCommunicationLog::rootDirectory();
        const QString file=QFileDialog::getOpenFileName(this,I18n::text(18029),directory,
                               I18n::text(18030));
        if(!file.isEmpty())showCommunicationFile(file);
    });

    QWidget *rightPanel=new QWidget(this);rightPanel->setObjectName(QStringLiteral("analysisRightPanel"));rightPanel->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Expanding);
    QVBoxLayout *right=new QVBoxLayout(rightPanel);right->setContentsMargins(7,7,7,7);right->setSpacing(5);
    right->addWidget(m_diagnosticLiveButton);
    right->addWidget(m_injectionLiveButton);
    QLabel *channels=new QLabel(I18n::text(6447),rightPanel);channels->setObjectName(QStringLiteral("analysisParametersTitle"));right->addWidget(channels);
    // Only the channels list scrolls: the title, file controls and the
    // selection/overlay buttons stay fixed in the right-hand panel.
    m_checkboxScrollArea=new QScrollArea(rightPanel);
    m_checkboxScrollArea->setObjectName(QStringLiteral("analysisChannelsScroll"));
    m_checkboxScrollArea->setFrameShape(QFrame::NoFrame);
    m_checkboxScrollArea->setWidgetResizable(true);
    m_checkboxScrollArea->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Ignored);
    m_checkboxScrollArea->setMinimumSize(0,0);
    m_checkboxScrollArea->setFocusPolicy(Qt::StrongFocus);
    configureAnalysisVisibleScroll(m_checkboxScrollArea);

    m_checkboxContainer=new QWidget();
    m_checkboxContainer->setObjectName(QStringLiteral("analysisChannelsContent"));
    m_checkboxLayout=new QVBoxLayout(m_checkboxContainer);
    m_checkboxLayout->setContentsMargins(4,4,4,4);
    m_checkboxLayout->setSpacing(2);
    // Without a minimum-size constraint a resizable QScrollArea can fit its
    // content into the viewport and hide rows without producing a scroll range.
    m_checkboxLayout->setSizeConstraint(QLayout::SetMinAndMaxSize);
    m_checkboxLayout->addStretch();
    m_checkboxScrollArea->setWidget(m_checkboxContainer);
    right->addWidget(m_checkboxScrollArea,1);
    QLabel *tools=new QLabel(I18n::text(7100),rightPanel);tools->setObjectName(QStringLiteral("analysisToolsTitle"));right->addWidget(tools);
    QHBoxLayout *selectRow=new QHBoxLayout();selectRow->setSpacing(5);selectRow->addWidget(m_selectAllButton);selectRow->addWidget(m_selectNoneButton);right->addLayout(selectRow);right->addWidget(m_overlayButton);
    mainRow->addWidget(rightPanel,0);

    connect(m_loadButton,&QPushButton::clicked,this,&AnalysisTab::onLoadFileClicked);
    connect(m_selectAllButton,&QPushButton::clicked,this,&AnalysisTab::onSelectAllClicked);
    connect(m_selectNoneButton,&QPushButton::clicked,this,&AnalysisTab::onSelectNoneClicked);
    connect(m_overlayButton,&QPushButton::toggled,this,&AnalysisTab::onOverlayToggled);
    connect(m_diagnosticLiveButton,&QPushButton::clicked,this,&AnalysisTab::onDiagnosticLiveClicked);
    connect(m_injectionLiveButton,&QPushButton::clicked,this,&AnalysisTab::onInjectionLiveClicked);

    setDiagnosticLiveAvailable(false);
    setInjectionRamReadAvailable(false,I18n::text(7922));
}

void AnalysisTab::setLiveButtons(bool diagnostic,bool injection)
{
    const bool exclusive=m_liveButtonGroup->exclusive();m_liveButtonGroup->setExclusive(false);
    {QSignalBlocker b1(m_diagnosticLiveButton);QSignalBlocker b2(m_injectionLiveButton);m_diagnosticLiveButton->setChecked(diagnostic);m_injectionLiveButton->setChecked(injection);}
    m_liveButtonGroup->setExclusive(exclusive);
}

void AnalysisTab::setDiagnosticLiveAvailable(bool available)
{
    m_diagnosticLiveButton->setEnabled(available);
    if(!available){m_naLiveReset=true;resetOrdinaryLiveHistory();}
    if(!available && diagnosticLiveSelected()) setLiveButtons(false,false);
    else if(available && diagnosticLiveSelected()) setLiveButtons(true,false);
}

void AnalysisTab::setInjectionRamReadAvailable(bool available,const QString &reason)
{
    m_injectionLiveButton->setEnabled(available);
    m_injectionLiveButton->setToolTip(available?QString():reason);
    if(!available && injectionLiveSelected()){
        if(m_diagnosticLiveButton->isEnabled()) selectDiagnosticLive(true);
        else setLiveButtons(false,false);
    }
}

void AnalysisTab::selectDiagnosticLive(bool notify)
{
    if(!m_diagnosticLiveButton->isEnabled()) return;
    if(m_liveSource!=DiagnosticLiveSource){
        prepareDiagnosticLive();m_naLiveReset=true;
    }
    m_liveSource=DiagnosticLiveSource;setProperty("analysisSourceFile",QString());setLiveButtons(true,false);
    if(m_naLiveIdentity.isEmpty()||m_naLiveReset){
        m_fileLabel->setText(I18n::text(7918));
        m_fileLabel->setToolTip(QString());
    }
    emit acquisitionSourceChanged();
    if(notify) emit liveSourceRequested(false);
}

void AnalysisTab::selectInjectionLive(bool notify)
{
    if(!m_injectionLiveButton->isEnabled()) return;
    if(m_liveSource!=InjectionLiveSource) prepareInjectionLive();
    m_liveSource=InjectionLiveSource;setProperty("analysisSourceFile",QString());setLiveButtons(false,true);
    m_fileLabel->setText(I18n::text(7919));
    m_fileLabel->setToolTip(QString());
    emit acquisitionSourceChanged();
    if(notify) emit liveSourceRequested(true);
}

void AnalysisTab::onDiagnosticLiveClicked(){selectDiagnosticLive(true);}
void AnalysisTab::onInjectionLiveClicked(){selectInjectionLive(true);}

void AnalysisTab::resetOrdinaryLiveHistory()
{
    m_ordinaryLiveHistories.clear();m_ordinaryLiveSchema.clear();m_ordinaryLiveEvidence.reset();
}

void AnalysisTab::checkOrdinaryLiveIdentity(const Mems16Na::SessionEvidence *evidence)
{
    if(!evidence)return;
    const auto &previous=m_ordinaryLiveEvidence;
    if((previous.hasIdentity()&&evidence->hasIdentity()&&previous.identity()!=evidence->identity())||
       (!previous.firmwareName().empty()&&!evidence->firmwareName().empty()&&previous.firmwareName()!=evidence->firmwareName())){
        resetOrdinaryLiveHistory();m_naLiveReset=true;
    }
    if(evidence->hasIdentity()&&(!m_ordinaryLiveEvidence.hasIdentity()||!evidence->firmwareName().empty()))
        m_ordinaryLiveEvidence=*evidence;
}

void AnalysisTab::saveOrdinaryLiveHistory()
{
    if(m_naLiveReset||m_ordinaryLiveSchema.isEmpty())return;
    LiveHistory history;
    history.time=m_time;history.columns=m_columns;history.rawNames=m_rawColumnNames;
    history.timeTexts=m_originalTimeTexts;history.columnTexts=m_originalColumnTexts;
    history.receipts=m_structuredReceivedAt;history.receiptValues=m_structuredReceivedValues;history.receiptSequences=m_structuredReceivedSequences;history.clock=m_liveClock;
    m_ordinaryLiveHistories.insert(m_ordinaryLiveSchema,history);
}

void AnalysisTab::restoreOrdinaryLiveHistory(const QString &schema)
{
    m_ordinaryLiveSchema=schema;
    const auto it=m_ordinaryLiveHistories.constFind(schema);
    if(it==m_ordinaryLiveHistories.cend()||it->rawNames.size()!=m_rawColumnNames.size())return;
    // Compare the exact schema element by element: Qt 5.15's QList equality
    // uses stdext::make_checked_array_iterator, removed by the current MSVC.
    for(int i=0;i<m_rawColumnNames.size();++i)
        if(it->rawNames.at(i)!=m_rawColumnNames.at(i))return;
    m_time=it->time;m_columns=it->columns;m_originalTimeTexts=it->timeTexts;
    m_originalColumnTexts=it->columnTexts;m_structuredReceivedAt=it->receipts;m_structuredReceivedValues=it->receiptValues;m_structuredReceivedSequences=it->receiptSequences;
    m_liveClock=it->clock;
    m_ordinaryLiveHistories.remove(schema);
    // Keep the original rolling 120-second window and actual time gap.
    const double cutoff=m_liveClock.elapsed()/1000.0-120.0;
    while(!m_time.isEmpty()&&m_time.first()<cutoff){
        m_time.remove(0);for(auto &column:m_columns)if(!column.isEmpty())column.remove(0);
        if(!m_originalTimeTexts.isEmpty())m_originalTimeTexts.removeFirst();
        for(auto &column:m_originalColumnTexts)if(!column.isEmpty())column.removeFirst();
    }
}

void AnalysisTab::prepareDiagnosticLive()
{
    resetOrdinaryLiveHistory();
    m_naLiveIdentity.clear();m_naLiveReset=false;
    if(!m_plotTimes2J.isEmpty())m_overlayChart->clearData();
    m_time.clear();m_columns.clear();m_plotTimes2J.clear();m_plotEpoch2J=0;m_columnNames.clear();
    m_originalTimeTexts.clear();m_originalColumnTexts.clear();
    const QStringList raw=diagnosticRawNames();
    m_rawColumnNames=raw;
    for(const QString &s:raw)m_columnNames<<friendlyColumnName(s);
    m_columns.resize(m_columnNames.size());m_liveClock.restart();rebuildCheckboxes();
}

void AnalysisTab::prepareInjectionLive()
{
    resetOrdinaryLiveHistory();
    m_naLiveIdentity.clear();m_naLiveReset=true;
    if(!m_plotTimes2J.isEmpty())m_overlayChart->clearData();
    m_time.clear();m_columns.clear();m_plotTimes2J.clear();m_plotEpoch2J=0;
    m_originalTimeTexts.clear();m_originalColumnTexts.clear();m_rawColumnNames.clear();
    m_columnNames=QStringList()<<I18n::text(7901)<<I18n::text(7902)<<I18n::text(7903)<<I18n::text(7904)<<I18n::text(7920)<<I18n::text(7921);
    m_columns.resize(m_columnNames.size());m_liveClock.restart();rebuildCheckboxes();
}

void AnalysisTab::prepareNaLive(const Mems16Na::SessionEvidence &na)
{
    if(!m_plotTimes2J.isEmpty())m_overlayChart->clearData();
    m_time.clear();m_columns.clear();m_plotTimes2J.clear();m_plotEpoch2J=0;m_columnNames.clear();
    m_originalTimeTexts.clear();m_originalColumnTexts.clear();
    const bool ordinary=Mems217::ordinary19(na)||!na.identifiedProfile();
    m_rawColumnNames=Mems16Na::Analysis::keys(ordinary);
    for(const QString &s:m_rawColumnNames)m_columnNames<<friendlyColumnName(s);
    m_columns.resize(m_columnNames.size());
    m_originalColumnTexts.resize(m_columnNames.size());
    m_naLiveIdentity=QString::fromLatin1(na.firmwareName().data(),int(na.firmwareName().size()))+QStringLiteral(" / ")+
        (na.hasIdentity()?QString::fromStdString(Mems16Na::LogV2::hex(na.identity().data(),na.identity().size())):QString());
    m_naLiveReset=false;m_liveClock.restart();
    m_structuredReceivedAt.clear();m_structuredReceivedValues.clear();m_structuredReceivedSequences.clear();
    restoreOrdinaryLiveHistory(ordinary?QStringLiteral("complete-ordinary"):QStringLiteral("complete-na"));
    rebuildCheckboxes();
    m_fileLabel->setText(I18n::text(7918)+QStringLiteral(" — ")+m_naLiveIdentity);
    m_fileLabel->setToolTip(I18n::text(ordinary?29070:29050));
}

void AnalysisTab::appendDiagnosticData(const mems_data *data,const Mems16Na::SessionEvidence *na,qint64 receivedAt)
{
    if(m_liveSource!=DiagnosticLiveSource||!data)return;
    if(na) {
        checkOrdinaryLiveIdentity(na);
        const bool ordinary=Mems217::ordinary19(*na)||!na->identifiedProfile();
        const QString schema=ordinary?QStringLiteral("complete-ordinary"):QStringLiteral("complete-na");
        const QString id=QString::fromLatin1(na->firmwareName().data(),int(na->firmwareName().size()))+QStringLiteral(" / ")+
            (na->hasIdentity()?QString::fromStdString(Mems16Na::LogV2::hex(na->identity().data(),na->identity().size())):QString());
        if(m_naLiveReset||id!=m_naLiveIdentity||m_ordinaryLiveSchema!=schema){
            saveOrdinaryLiveHistory();
            prepareNaLive(*na);
        }
        const QDateTime now=receivedAt>0?QDateTime::fromMSecsSinceEpoch(receivedAt):QDateTime::currentDateTime();
        const QString stamp=now.toOffsetFromUtc(now.offsetFromUtc()).toString(Qt::ISODateWithMs);
        const auto row=Mems16Na::Analysis::row(*na,stamp,data,ordinary);
        if(row.numbers.size()!=m_columns.size())return;
        m_originalTimeTexts<<stamp;
        for(int i=0;i<row.texts.size();++i)m_originalColumnTexts[i]<<row.texts[i];
        appendLiveRow(row.numbers);
        return;
    }
    if(m_naLiveReset||!m_naLiveIdentity.isEmpty()) {
        prepareDiagnosticLive();m_fileLabel->setText(I18n::text(7918));
        m_fileLabel->setToolTip(I18n::text(29070));
    }
    // Legacy session remains on its original channel layout.
    appendLiveRow(diagnosticValues(data));
}

void AnalysisTab::appendStructuredDiagnosticData(const QVariantMap &values,const QString &family,
                                                  const Mems16Na::SessionEvidence *ordinary)
{
    const bool injection2J=m_liveSource==InjectionLiveSource&&family==QStringLiteral("MEMS 2J");
    if(m_liveSource!=DiagnosticLiveSource&&!injection2J)return;
    const QString schema=injection2J?family+QStringLiteral(" / injection"):family;
    struct Field { const char *key; int label; const char *unit; const char *description=nullptr; };
    static const Field fields2J[]={
        {"rpm",29120,"tr/min"},{"coolant_c",29121,"°C"},{"intake_c",29122,"°C"},{"oil_c",29123,"°C"},
        {"map_kpa",29124,"kPa"},{"throttle_deg",29125,"°"},{"battery_v",29126,"V"},
        {"lambda_feedback_percent",29127,"%"},{"lambda_o2_raw",29128,""},{"fuel_raw",29129,""},
        {"idle_steps",29130,""},{"idle_target_rpm",29131,"tr/min"},{"idle_offset_raw10",29132,""},
        {"rpm_error",29133,"tr/min"},{"speed_raw",29134,""},{"coil1_raw",29135,""},{"coil2_raw",29136,""},
        {"injector1_raw",29137,""},{"injector2_raw",29138,""},{"injector3_raw",29139,""},{"injector4_raw",29140,""},
        {"ignition_on",29141,""},{"throttle_closed",29142,""},{"ac_requested",29143,""},
        {"primary_sync",29144,""},{"secondary_sync",29145,""},{"closed_loop",29146,""},{"cam_raw",29147,""}
    };
    static const Field fields3[]={
        {"rpm",29120,"tr/min"},{"coolant_c",29121,"°C"},{"oil_c",29123,"°C"},{"intake_c",29122,"°C"},
        {"map_kpa",29124,"kPa"},{"throttle_mv",29151,"mV"},{"lambda_feedback_percent",29127,"%"},
        {"lambda_mv",29152,"mV"},{"coil1_us",29153,"µs"},{"coil2_us",29154,"µs"},{"rpm_deviation_raw",29155,""}
    };
    static const Field fieldsPartial[]={
        {"rpm",29120,"tr/min"},{"coolant_c",29121,"°C"},{"intake_c",29122,"°C"},
        {"map_kpa",29124,"kPa"},{"battery_v",29126,"V"},{"throttle_deg",29125,"°"},
        {"lambda_mv",29152,"mV"},{"idle_steps",29130,""},{"coil1_us",29153,"µs"},
        {"ignition_advance_deg",6621,"°"},{"ignition_adjustment_deg",6643,"°"},
        {"ignition_adjustment_raw",2971909,""},{"fan_request_raw",0,""},
        {"ignition_on",2972303,""},{"fan_request",2972304,""},
        {"idle_amplitude_rpm",29056,"RPM"},{"idle_signed_rpm",29024,"RPM"},{"idle_error_rpm",29031,"RPM"},
        {"tps_ref1",0,"TPS"},{"tps_ref2",0,"TPS"},{"tps_ref3",0,"TPS"},{"tps_ref4",0,"TPS"},
        {"coolant_raw",29006,""},
        {"intake_raw",29007,""},
        {"ambient_raw",0,""},{"fuel_temp_raw",0,""},{"throttle_angle_raw",2971907,""},
        {"ambient_c",29046,"°C"},{"fuel_temp_c",29047,"°C"},
        {"throttle_pot_raw",29027,""},
        {"idle_switch_raw",5149,""},
        {"input_80_0B_raw",0,""},
        {"input_80_0C_raw",0,""},
        {"input_80_1B_raw",0,""},
        {"lambda_status_raw",6634,""},
        {"loop_status_raw",5040,""},
        {"closed_loop",29146,""},{"throttle_closed",29142,""},
        {"lambda_fault",29058,""},{"injection_time_us",29029,"µs"},
        {"lambda_correction_percent",6429,"%"},{"pn_input",2972301,""},
        {"injection_correction_raw",0,""},
        {"lambda_correction_raw",0,""},
        {"hot_idle_raw",0,""},
        {"idle_correction_raw",0,""},
        {"learn_count_raw",0,""},
        {"dtc_indirect_raw",0,""},
        {"dtc0_raw",5161,""},
        {"dtc1_raw",5165,""},
        {"dtc2_raw",5022,""},
        {"dtc3_raw",5056,""},
        {"dtc4_raw",5067,""},
        {"dtc5_raw",5082,""}
    };
    const bool partial=family.endsWith(QStringLiteral("80/7D"));
    const bool is3=family==QStringLiteral("MEMS 3");
    const Field *fields=partial?fieldsPartial:is3?fields3:fields2J;
    int count=partial?int(sizeof(fieldsPartial)/sizeof(fieldsPartial[0])):is3?int(sizeof(fields3)/sizeof(fields3[0])):int(sizeof(fields2J)/sizeof(fields2J[0]));
    QVector<Field> expanded;
    if(!partial&&!is3){
        // The shared field catalogue provides actual 2J physical names and
        // units. Retain the former raw fields separately below.
        for(const auto list:{MemsStructuredDisplay::fields(false),MemsStructuredDisplay::additional2JFields()}){
            for(int i=0;i<list.count;++i){
                const auto &f=list.rows[i];
                const QString key=QString::fromLatin1(f.key);
                if(key==QStringLiteral("faults_raw")||key.startsWith(QStringLiteral("DATA_"))||
                   key==QStringLiteral("cpu32_stack_word0_raw")||key==QStringLiteral("cpu32_stack_word1_raw")||
                   MemsStructuredSample::ecuSelfTest2JRamField(key)||
                   (injection2J&&!MemsStructuredSample::injectionField2J(key)))continue;
                bool present=false;
                for(const auto &prior:expanded)if(key==QString::fromLatin1(prior.key)){present=true;break;}
                if(!present)expanded.append(Field{f.key,f.label,f.unit,f.rawLabel});
            }
        }
        for(int i=0;i<count;++i){
            const auto &f=fields[i];const QString key=QString::fromLatin1(f.key);
            if(injection2J&&!MemsStructuredSample::injectionField2J(key))continue;
            bool present=false;
            for(const auto &prior:expanded)if(key==QString::fromLatin1(prior.key)){present=true;break;}
            if(!present)expanded.append(Field{f.key,0,"",f.key});
        }
        fields=expanded.constData();count=expanded.size();
    }
    if(partial)checkOrdinaryLiveIdentity(ordinary);
    else resetOrdinaryLiveHistory();
    if(m_naLiveReset||m_naLiveIdentity!=schema){
        if(partial)saveOrdinaryLiveHistory();
        if(!m_plotTimes2J.isEmpty()||(!partial&&!is3))m_overlayChart->clearData();
        m_time.clear();m_columns.clear();m_plotTimes2J.clear();m_plotEpoch2J=0;m_columnNames.clear();m_rawColumnNames.clear();
        m_originalTimeTexts.clear();m_originalColumnTexts.clear();
        for(int i=0;i<count;++i){
            m_rawColumnNames<<QString::fromLatin1(fields[i].key);
            QString name=fields[i].description?QString::fromUtf8(fields[i].description):
                fields[i].label?I18n::text(fields[i].label):QString::fromLatin1(fields[i].key);
            if(!partial&&!is3)
                name=analysis2JLabel(QString::fromLatin1(fields[i].key),fields[i].label,fields[i].description);
            const bool outputRequest2J=!partial&&!is3&&QString::fromLatin1(fields[i].key).startsWith(QStringLiteral("output_request_"));
            if(*fields[i].unit&&!(outputRequest2J&&QString::fromLatin1(fields[i].unit)==QStringLiteral("0/1")))name+=QStringLiteral(" (")+QString::fromUtf8(fields[i].unit)+QLatin1Char(')');
            m_columnNames<<name;
        }
        m_columns.resize(count);m_liveClock.restart();m_naLiveIdentity=schema;m_naLiveReset=false;
        if(!partial&&!is3){m_plotEpoch2J=QDateTime::currentMSecsSinceEpoch();m_plotTimes2J.resize(count);}
        m_structuredReceivedAt.clear();m_structuredReceivedValues.clear();m_structuredReceivedSequences.clear();
        if(partial)restoreOrdinaryLiveHistory(family);
        rebuildCheckboxes();m_fileLabel->setText(I18n::text(injection2J?7919:7918)+QStringLiteral(" — ")+family);
        m_fileLabel->setToolTip(QString());
    }
    const QVariantMap times=values.value(QStringLiteral("_received_at")).toMap();
    const auto availability=values.value(QStringLiteral("_measurement_available")).toMap();
    const bool is2J=!partial&&!is3;
    QVector<double> row;row.reserve(count);
    QVector<qint64> receiptTimes;
    if(is2J)receiptTimes.reserve(count);
    bool anyMeasurement=false,any2JGap=false;
    for(int i=0;i<count;++i){
        const QString key=QString::fromLatin1(fields[i].key);
        bool ok=false;const double v=values.value(key).toDouble(&ok);
        const qint64 stamp=times.value(key).toLongLong();
        const bool changed=m_structuredReceivedValues.contains(key)&&m_structuredReceivedValues.value(key).toDouble()!=v;
        const auto sequence=MemsStructuredSample::fieldReceiptSequence(values,key);
        const bool received=MemsStructuredSample::newFieldReceipt(stamp,m_structuredReceivedAt.value(key).toLongLong(),changed,
            sequence,m_structuredReceivedSequences.value(key).toULongLong());
        const bool complementaryCurrent=!MemsStructuredSample::complementaryDiagnostic2JField(key)||
            MemsStructuredSample::currentComplementaryDiagnostic2J(values,key,QDateTime::currentMSecsSinceEpoch());
        const bool variantCurrent=!MemsStructuredSample::variantLambda2JField(key)||
            MemsStructuredSample::currentVariantLambda2J(values,key,QDateTime::currentMSecsSinceEpoch());
        const bool valid=ok&&qIsFinite(v)&&complementaryCurrent&&variantCurrent;
        if(is2J){
            const auto priorStamp=m_structuredReceivedAt.value(key).toLongLong();
            const auto priorSequence=m_structuredReceivedSequences.value(key).toULongLong();
            const bool current=MemsStructuredSample::fieldAvailableForDisplay(values,key,QDateTime::currentMSecsSinceEpoch());
            const bool same=availability.contains(key)&&availability.value(key).toBool()&&
                MemsStructuredSample::plotCacheUnchanged(stamp,priorStamp,changed,sequence,priorSequence);
            const double point=MemsStructuredSample::plotReceipt2J(v,valid,current,received,same);
            row<<point;receiptTimes<<stamp;
            if(qIsFinite(point))anyMeasurement=true;
            else if(!MemsStructuredSample::isNoNewPlotReceipt(point)&&priorStamp>0)any2JGap=true;
            if(!qIsFinite(point))continue;
        }else{
            if(!valid||!received){row<<std::numeric_limits<double>::quiet_NaN();continue;}
            row<<v;anyMeasurement=true;
        }
        m_structuredReceivedAt.insert(key,stamp);m_structuredReceivedValues.insert(key,v);
        m_structuredReceivedSequences.insert(key,QVariant::fromValue(sequence));
    }
    if(anyMeasurement||any2JGap)appendLiveRow(row,receiptTimes);
}

void AnalysisTab::appendInjectionSample(double finalMs,double baseMs,double transientMs,
                                        quint16 baseRaw,quint16 transientRaw,bool transientActive,
                                        bool transientRawReceived,bool stateKnown)
{
    if(m_liveSource!=InjectionLiveSource)return;
    QVector<double> v;v<<finalMs<<baseMs<<transientMs<<(stateKnown?double(transientActive):qQNaN())<<double(baseRaw)<<(transientRawReceived?double(transientRaw):qQNaN());appendLiveRow(v);
}

const QVector<double> &AnalysisTab::plotTimeForColumn(int index) const
{
    return index>=0&&index<m_plotTimes2J.size()?m_plotTimes2J[index]:m_time;
}

void AnalysisTab::appendLiveRow(const QVector<double> &values,const QVector<qint64> &receiptTimes)
{
    if(values.size()!=m_columns.size())return;
    if(!m_liveClock.isValid())m_liveClock.start();
    const double now=m_liveClock.elapsed()/1000.0;m_time.append(now);
    const bool timed=m_plotEpoch2J>0&&receiptTimes.size()==values.size()&&m_plotTimes2J.size()==values.size();
    const double observed=timed?(QDateTime::currentMSecsSinceEpoch()-m_plotEpoch2J)/1000.0:now;
    for(int i=0;i<values.size();++i){
        m_columns[i].append(values[i]);
        if(timed){
            auto &times=m_plotTimes2J[i];
            times.append(MemsStructuredSample::plotEventTime2J(values[i],receiptTimes[i],m_plotEpoch2J,
                observed,times.isEmpty()?observed:times.last()));
        }
    }
    const double cutoff=now-120.0;
    while(!m_time.isEmpty()&&m_time.first()<cutoff){
        m_time.remove(0);for(QVector<double> &c:m_columns)if(!c.isEmpty())c.remove(0);
        for(auto &c:m_plotTimes2J)if(!c.isEmpty())c.remove(0);
        if(!m_originalTimeTexts.isEmpty())m_originalTimeTexts.removeFirst();
        for(QStringList &c:m_originalColumnTexts)if(!c.isEmpty())c.removeFirst();
    }
    refreshLiveCharts();
}

void AnalysisTab::refreshLiveCharts()
{
    m_overlayChart->setData(m_time,m_columns,m_columnNames,m_colors,m_plotTimes2J);
    for(auto it=m_stackedCharts.begin();it!=m_stackedCharts.end();++it){int i=it.key();if(i>=0&&i<m_columns.size())it.value()->setData(plotTimeForColumn(i),m_columns[i]);}
    updateChartVisibility();
    if(m_viewModeButton->isChecked())m_valuesModel->dataUpdated();
}

void AnalysisTab::loadFile(const QString &path){parseCsv(path);}

// Parse normal CSV, quoted fields, French semicolon-separated exports and tabs.
// The historic SESSION logger uses a separate ECU-identification line followed
// by "#time,<channels>"; an ordinary CSV starts directly with its header.
static QChar analysisCsvSeparator(const QString &line)
{
    int comma=0,semicolon=0,tab=0;
    bool quoted=false;
    for(int i=0;i<line.size();++i){
        const QChar c=line.at(i);
        if(c==QLatin1Char('"')){
            if(quoted && i+1<line.size() && line.at(i+1)==QLatin1Char('"')){++i;continue;}
            quoted=!quoted;
        }else if(!quoted){
            if(c==QLatin1Char(','))++comma;
            else if(c==QLatin1Char(';'))++semicolon;
            else if(c==QLatin1Char('\t'))++tab;
        }
    }
    if(semicolon>comma && semicolon>=tab)return QLatin1Char(';');
    if(tab>comma && tab>semicolon)return QLatin1Char('\t');
    return QLatin1Char(',');
}

static QStringList analysisCsvFields(const QString &line,QChar delimiter)
{
    QStringList fields;
    QString current;
    bool quoted=false;
    for(int i=0;i<line.size();++i){
        const QChar c=line.at(i);
        if(c==QLatin1Char('"')){
            if(quoted && i+1<line.size() && line.at(i+1)==QLatin1Char('"')){
                current.append(QLatin1Char('"'));++i;
            }else quoted=!quoted;
        }else if(c==delimiter && !quoted){
            fields.append(current.trimmed());current.clear();
        }else current.append(c);
    }
    fields.append(current.trimmed());
    return fields;
}

// Identify the measurement header and a first data row without reading
// the whole session. Custom/legacy imports remain available via the other
// existing filters; this check is not an authorization gate in parseCsv.
bool AnalysisTab::isMeasurementFile(const QString &path)
{
    const QFileInfo info(path);
    if(!info.isFile()||info.isSymLink())return false;
    const QString suffix=info.suffix().toLower();
    if(suffix!=QStringLiteral("txt")&&suffix!=QStringLiteral("csv"))return false;
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly|QIODevice::Text))return false;
    QChar separator=QLatin1Char(',');
    int timeColumn=-1;
    for(int lineNumber=0;lineNumber<32&&!file.atEnd();++lineNumber){
        const QByteArray bytes=file.readLine(256*1024);
        if(!bytes.endsWith('\n')&&!file.atEnd())return false;
        QString line=QString::fromUtf8(bytes).trimmed();
        if(line.startsWith(QChar::ByteOrderMark))line.remove(0,1);
        if(line.isEmpty())continue;
        if(timeColumn<0){
            if(line.startsWith(QLatin1Char('#')))line=line.mid(1).trimmed();
            const auto delim=analysisCsvSeparator(line);
            const auto fields=analysisCsvFields(line,delim);
            if(fields.size()<2)continue;
            const QString first=fields.first().toLower();
            const int naTime=fields.indexOf(QStringLiteral("na_timestamp"));
            if(naTime>=0&&fields.contains(QStringLiteral("time")))timeColumn=naTime;
            else if(first.startsWith(QStringLiteral("time"))||first.startsWith(QStringLiteral("temps"))||
                    first.startsWith(QStringLiteral("heure"))||first.startsWith(QStringLiteral("date")))
                timeColumn=0;
            if(timeColumn>=0)separator=delim;
            continue;
        }
        if(line.startsWith(QLatin1Char('#')))continue;
        const auto fields=analysisCsvFields(line,separator);
        if(fields.size()<2||timeColumn>=fields.size())return false;
        const QString stamp=fields.at(timeColumn);
        bool numeric=false;stamp.toDouble(&numeric);
        return (numeric&&!stamp.isEmpty())||QDateTime::fromString(stamp,Qt::ISODateWithMs).isValid()||
            QTime::fromString(stamp,QStringLiteral("hh:mm:ss.zzz")).isValid()||
            QTime::fromString(stamp,QStringLiteral("hh:mm:ss")).isValid();
    }
    return false;
}

QString AnalysisTab::latestMeasurementDirectory(const QFileInfoList &newestFirst,const QString &fallback)
{
    for(const auto &file:newestFirst)
        if(isMeasurementFile(file.absoluteFilePath()))return file.absolutePath();
    return fallback;
}

namespace {
class AnalysisMeasurementFileFilter final : public QSortFilterProxyModel
{
public:
    explicit AnalysisMeasurementFileFilter(QObject *parent):QSortFilterProxyModel(parent){}
    void setMeasurementsOnly(bool active){if(active!=m_measurementsOnly){m_measurementsOnly=active;invalidateFilter();}}
protected:
    bool filterAcceptsRow(int row,const QModelIndex &parent) const override{
        if(!m_measurementsOnly)return true;
        const auto *files=qobject_cast<const QFileSystemModel*>(sourceModel());
        if(!files)return true;
        const auto info=files->fileInfo(files->index(row,0,parent));
        return info.isDir()||AnalysisTab::isMeasurementFile(info.absoluteFilePath());
    }
private:
    bool m_measurementsOnly=true;
};
}

void AnalysisTab::onLoadFileClicked()
{
    const QString root=EcuCommunicationLog::rootDirectory();
    const QStringList extensions{QStringLiteral("*.csv"),QStringLiteral("*.txt")};
    const auto sessions=EcuCommunicationLog::sessionFiles(extensions);
    QString directory=latestMeasurementDirectory(sessions,QString());
    if(directory.isEmpty()){
        const auto legacy=QDir(EcuCommunicationLog::legacyDirectory()).entryInfoList(
            extensions,QDir::Files|QDir::NoSymLinks,QDir::Time);
        directory=latestMeasurementDirectory(legacy,root);
    }
    QFileDialog dialog(this);
    // Qt's native dialog cannot install a content filter. Retain the
    // existing translated filters, with the first one measurement-only.
    dialog.setOption(QFileDialog::DontUseNativeDialog,true);
    dialog.setWindowTitle(I18n::text(6448));
    dialog.setFileMode(QFileDialog::ExistingFile);
    dialog.setAcceptMode(QFileDialog::AcceptOpen);
    dialog.setDirectory(directory);
    const QStringList filters=I18n::text(6449).split(QStringLiteral(";;"));
    dialog.setNameFilters(filters);
    if(!filters.isEmpty())dialog.selectNameFilter(filters.first());
    auto *proxy=new AnalysisMeasurementFileFilter(&dialog);
    dialog.setProxyModel(proxy);
    connect(&dialog,&QFileDialog::filterSelected,proxy,[proxy,filters](const QString &filter){
        proxy->setMeasurementsOnly(!filters.isEmpty()&&filter==filters.first());
    });
    if(dialog.exec()==QDialog::Accepted&&!dialog.selectedFiles().isEmpty())
        loadFile(dialog.selectedFiles().first());
}

void AnalysisTab::parseCsv(const QString &path)
{
    QFile file(path);
    if(!file.open(QFile::ReadOnly|QFile::Text)){
        QMessageBox::warning(this,I18n::text(6450),I18n::text(6451).arg(path));
        return;
    }
    QTextStream stream(&file);
    QStringList headers;
    bool naV2=false,ordinaryV3=false,structured=false,ordinary19Transport=false,ordinaryTransportKnown=false;
    QString firmware,ecuId,started,structuredFamily;
    QChar separator=QLatin1Char(',');
    // Ignore optional ECU identifier / comments but never discard the actual
    // first CSV header. The old reader unconditionally skipped one line.
    while(!stream.atEnd()){
        QString line=stream.readLine().trimmed();
        if(!line.isEmpty() && line.at(0)==QChar::ByteOrderMark)
            line.remove(0,1);
        if(line.isEmpty())continue;
        if(line==QStringLiteral("# MEMS16NA_SCHEMA=2")){naV2=true;continue;}
        if(line==QStringLiteral("# MEMS80_7D_SCHEMA=3")){naV2=true;ordinaryV3=true;continue;}
        if(ordinaryV3&&line.startsWith(QStringLiteral("# FIRMWARE_HEX="))){
            const QByteArray bytes=Mems16Na::Analysis::exactHex(line.mid(15),8);
            firmware=QString::fromLatin1(bytes.constData(),bytes.size());continue;
        }
        if(ordinaryV3&&line==QStringLiteral("# FAMILY=MEMS19")){ordinary19Transport=true;ordinaryTransportKnown=true;continue;}
        if(ordinaryV3&&line==QStringLiteral("# FAMILY=ROSCO")){ordinary19Transport=false;ordinaryTransportKnown=true;continue;}
        if(line==QStringLiteral("# STRUCTURED_SCHEMA=1")){structured=true;continue;}
        if(structured&&line.startsWith(QStringLiteral("# FAMILY="))){structuredFamily=line.mid(9);continue;}
        if(naV2&&line.startsWith(QStringLiteral("# ECU_ID="))){ecuId=line.mid(9);continue;}
        if(naV2&&line.startsWith(QStringLiteral("# FIRMWARE="))){firmware=line.mid(11);continue;}
        if(naV2&&line.startsWith(QStringLiteral("# STARTED="))){started=line.mid(10);continue;}
        if(naV2&&line.startsWith(QLatin1Char('#'))){
            const QString candidate=line.mid(1).trimmed();
            const QChar delimiter=analysisCsvSeparator(candidate);
            const QStringList named=analysisCsvFields(candidate,delimiter);
            // The schema header may itself be a comment, with time in a
            // different position. Do not confuse it with metadata comments.
            if(named.contains(QStringLiteral("time"))&&named.contains(QStringLiteral("na_timestamp"))){
                headers=named;separator=delimiter;break;
            }
        }
        if(line.startsWith(QLatin1Char('#'))){
            const QString prefix=line.mid(1).trimmed().toLower();
            if(!prefix.startsWith(QStringLiteral("time")) &&
               !prefix.startsWith(QStringLiteral("temps")) &&
               !prefix.startsWith(QStringLiteral("heure")) &&
               !prefix.startsWith(QStringLiteral("date")))
                continue;
        }
        separator=analysisCsvSeparator(line);
        headers=analysisCsvFields(line,separator);
        if(headers.size()>=2)break;
        headers.clear();
    }
    if(headers.size()<2){
        QMessageBox::warning(this,I18n::text(6454),I18n::text(6455));return;
    }
    if(!headers.isEmpty() && headers[0].startsWith(QLatin1Char('#')))
        headers[0]=headers[0].mid(1).trimmed();
    auto identity=Mems16Na::Analysis::identity(firmware,ecuId);
    if(ordinaryTransportKnown)identity.setOrdinary19Transport(ordinary19Transport);
    QVector<int> replayOrder;
    QStringList inputHeaders=headers;
    if(naV2) {
        replayOrder=Mems16Na::Analysis::replayColumnOrder(inputHeaders,ordinaryV3);
        if(replayOrder.isEmpty()){
            QMessageBox::warning(this,I18n::text(6454),I18n::text(29071));return;
        }
        // Keep the existing canonical display schema. Missing optional
        // columns produce gaps; an intact raw pair is still decoded.
        headers=QStringList()<<QStringLiteral("time")<<Mems16Na::Analysis::keys(ordinaryV3);
    }
    // Older partial CSVs did not list all independently received fields.
    // Append only the affected channels; original columns and their order
    // are preserved. Reconstruct them from the saved frames, not rounded data.
    const bool partialReplay=structured&&(structuredFamily==QStringLiteral("MEMS19_PARTIAL")||
        structuredFamily==QStringLiteral("ROSCO_PARTIAL"))&&
        (headers.contains(QStringLiteral("frame80_raw"))||headers.contains(QStringLiteral("frame7d_raw")));
    const QStringList partialDerived=QStringLiteral("closed_loop,throttle_closed,lambda_fault,injection_time_us,lambda_correction_percent,pn_input,throttle_deg,throttle_angle_raw,ambient_raw,fuel_temp_raw").split(QLatin1Char(','));
    if(partialReplay)for(const auto &key:partialDerived){
        if(!headers.contains(key))headers<<key;
        if(!headers.contains(key+QStringLiteral("_received_at")))headers<<key+QStringLiteral("_received_at");
    }
    // Recover additional numeric 2J fields from older RECEIVED_JSON
    // records as well as from new explicit CSV columns.
    if(structured&&structuredFamily==QStringLiteral("MEMS2J")){
        for(const auto list:{MemsStructuredDisplay::fields(false),MemsStructuredDisplay::additional2JFields()})
            for(int i=0;i<list.count;++i){
                const QString key=QString::fromLatin1(list.rows[i].key);
                if(key==QStringLiteral("faults_raw")||key.startsWith(QStringLiteral("DATA_")))continue;
                if(!headers.contains(key))headers<<key;
                if(!headers.contains(key+QStringLiteral("_received_at")))headers<<key+QStringLiteral("_received_at");
            }
    }
    const int count=headers.size()-1;
    QStringList names,originalNames,timeTexts;
    for(int i=1;i<headers.size();++i){
        const QString raw=headers.at(i).trimmed();
        originalNames.append(raw);
        QString display;
        if(structured&&structuredFamily==QStringLiteral("MEMS2J")){
            for(const auto list:{MemsStructuredDisplay::fields(false),MemsStructuredDisplay::additional2JFields()})
                for(int j=0;j<list.count;++j){
                    const auto &f=list.rows[j];
                    if(raw!=QString::fromLatin1(f.key))continue;
                    display=analysis2JLabel(raw,f.label,f.rawLabel);
                    if(*f.unit&&QString::fromLatin1(f.unit)!=QStringLiteral("0/1"))
                        display+=QStringLiteral(" (")+QString::fromUtf8(f.unit)+QLatin1Char(')');
                }
            if(display.isEmpty()&&raw.endsWith(QStringLiteral("_received_at")))
                display=I18n::text(297419623).arg(analysis2JLabel(raw.chopped(12)));
            else if(display.isEmpty())display=analysis2JLabel(raw);
        }
        names.append(display.isEmpty()?friendlyColumnName(raw.isEmpty()
            ?QStringLiteral("Col %1").arg(i):raw):display);
    }
    QVector<double> times;
    QVector<QVector<double>> values(count);
    const bool timed2J=structured&&structuredFamily==QStringLiteral("MEMS2J");
    QVector<QVector<double>> plotTimes(timed2J?count:0);
    QVector<QStringList> originals(count);
    QTime firstTime;
    QDateTime firstStamp;
    QHash<QString,qint64> previousStructuredTimes;
    QHash<QString,double> previousStructuredValues;
    QHash<QString,qulonglong> previousStructuredSequences;
    QHash<QString,int> structuredTimeColumns;
    if(structured)for(int i=1;i<headers.size();++i)
        if(headers.at(i).endsWith(QStringLiteral("_received_at")))
            structuredTimeColumns.insert(headers.at(i).chopped(12),i);
    int lines=0;
    QVariantMap pendingEvidence;
    while(!stream.atEnd()){
        const QString line=stream.readLine();
        const QString trimmed=line.trimmed();
        if(structured&&trimmed.startsWith(QStringLiteral("# RECEIVED_JSON="))){
            pendingEvidence=MemsStructuredSample::readReceivedEvidenceJson(trimmed.mid(16).toUtf8());
            continue;
        }
        if(trimmed.isEmpty()||trimmed.startsWith(QLatin1Char('#')))continue;
        QStringList fields=analysisCsvFields(line,separator);
        QVariantMap rowEvidence;
        if(structured){
            // A comment belongs to exactly the following CSV record, not
            // any later row. Only recover already existing schema columns.
            rowEvidence=pendingEvidence;
            // The appended 2J columns are backed by the same recorded JSON.
            const bool replay2J=structuredFamily==QStringLiteral("MEMS2J");
            if(replay2J&&!inputHeaders.contains(QStringLiteral("lambda_sensor_estimated_mv")))
                rowEvidence=MemsStructuredSample::withLegacyLambdaEstimate2J(rowEvidence);
            fields=MemsStructuredSample::restoreRecordedFields(replay2J?headers:inputHeaders,fields,rowEvidence);
            pendingEvidence.clear();
            if(partialReplay&&fields.size()<=inputHeaders.size()){
                while(fields.size()<headers.size())fields<<QString();
                const QString ahex=fields.value(inputHeaders.indexOf(QStringLiteral("frame80_raw")));
                const QString bhex=fields.value(inputHeaders.indexOf(QStringLiteral("frame7d_raw")));
                bool aTimeOk=false,bTimeOk=false;
                const qint64 aTime=fields.value(inputHeaders.indexOf(QStringLiteral("frame80_raw_received_at"))).toLongLong(&aTimeOk);
                const qint64 bTime=fields.value(inputHeaders.indexOf(QStringLiteral("frame7d_raw_received_at"))).toLongLong(&bTimeOk);
                const QString idHex=rowEvidence.value(QStringLiteral("_ecu_id_hex")).toString();
                const QByteArray firmware=Mems16Na::Analysis::exactHex(rowEvidence.value(QStringLiteral("_firmware_hex")).toString(),8);
                auto identity=Mems16Na::Analysis::identity(QString::fromLatin1(firmware),idHex);
                identity.setOrdinary19Transport(structuredFamily==QStringLiteral("MEMS19_PARTIAL"));
                const auto receipts=Mems16Na::Analysis::replayTimedReceipts(identity,
                    ahex,aTimeOk?aTime:0,bhex,bTimeOk?bTime:0);
                for(const auto &e:receipts){
                    if(e.incompleteReceipt()){
                        const bool single=!e.rawPairValid();
                        const qint64 at=e.rawPairReceivedAt();
                        const auto decoded=MemsPartial::values(e);
                        for(const auto &key:partialDerived){
                            if(!decoded.contains(key))continue;
                            // ROSCO can contain a specialised NA layout, but
                            // old partial files do not record its D1 identity.
                            // Preserve existing qualified values and never
                            // replace an NA angle by a generic legacy scale.
                            if(structuredFamily==QStringLiteral("ROSCO_PARTIAL")&&
                               (!fields.value(headers.indexOf(key)).isEmpty()||key==QStringLiteral("throttle_deg")))continue;
                            // For a terminal isolated frame, only recover
                            // missing cells; never replace a recorded value.
                            if(single&&(!fields.value(headers.indexOf(key)).isEmpty()||
                                (!fields.value(headers.indexOf(key+QStringLiteral("_received_at"))).isEmpty()&&
                                 fields.value(headers.indexOf(key+QStringLiteral("_received_at")))!=QString::number(at))))continue;
                            fields[headers.indexOf(key)]=decoded.value(key).toString();
                            fields[headers.indexOf(key+QStringLiteral("_received_at"))]=QString::number(at);
                        }
                    }
                }
            }
        }
        if(naV2){
            if(fields.size()>inputHeaders.size())continue;
            fields=Mems16Na::Analysis::replayOrderedFields(fields,replayOrder);
        }
        if(fields.size()<2)continue;
        const QString first=fields.at(0).trimmed();
        if(naV2) {
            const QString stamp=fields.value(1);
            const QDateTime iso=QDateTime::fromString(stamp,Qt::ISODateWithMs);
            // Preserve absolute time across midnight; corrupt timestamps do not create invented times.
            if(!iso.isValid())continue;
            if(!firstStamp.isValid())firstStamp=iso;
            const double sec=firstStamp.msecsTo(iso)/1000.0;
            // Keep the original instant and acquisition order even if the
            // system clock moved backwards. Both charts handle discontinuities.
            const auto evidence=fields.size()==headers.size()?Mems16Na::Analysis::replay(identity,fields.value(2),fields.value(3),fields.value(4)):Mems16Na::Analysis::replay(identity,QString(),QString(),QString());
            // All physical values are derived once from the complete original frames.
            // Never multiply a value that was already stored in volts or mV.
            const auto row=fields.size()==headers.size()&&fields.value(2)==QStringLiteral("0")&&
                fields.value(3).isEmpty()&&fields.value(4).isEmpty()
                ?Mems16Na::Analysis::rowFromRecordedComplete(evidence,stamp,fields.mid(1),ordinaryV3)
                :Mems16Na::Analysis::row(evidence,stamp,nullptr,ordinaryV3);
            times<<sec;timeTexts<<stamp;
            for(int col=0;col<count;++col){values[col]<<row.numbers.at(col);originals[col]<<row.texts.at(col);}
            ++lines;continue;
        }
        QTime t=QTime::fromString(first,QStringLiteral("hh:mm:ss"));
        if(!t.isValid())t=QTime::fromString(first,QStringLiteral("hh:mm:ss.zzz"));
        double sec=lines;
        if(t.isValid()){
            if(!firstTime.isValid())firstTime=t;
            sec=firstTime.msecsTo(t)/1000.0;
            if(sec<0)sec+=86400.0;
        }
        if(structured){
            const QDateTime iso=QDateTime::fromString(first,Qt::ISODateWithMs);
            if(iso.isValid()){
                if(!firstStamp.isValid())firstStamp=iso;
                sec=firstStamp.msecsTo(iso)/1000.0;
            }else if(!t.isValid())continue;
            // Keep the original instant and acquisition order even if the
            // system clock moved backwards. Both charts handle discontinuities.
        }
        times.append(sec);
        timeTexts.append(first);
        for(int col=0;col<count;++col){
            const QString original=col+1<fields.size()?fields.at(col+1).trimmed():QString();
            originals[col].append(original);
            bool numericOk=false;
            double numeric=original.toDouble(&numericOk);
            if(!numericOk && original.contains(QLatin1Char(','))){
                QString normalized=original;normalized.replace(QLatin1Char(','),QLatin1Char('.'));
                numeric=normalized.toDouble(&numericOk);
            }
            bool skipRepeated2J=false;
            qint64 fieldReceiptTime=0;
            if(structured&&structuredTimeColumns.contains(originalNames.at(col))){
                const QString key=originalNames.at(col);
                const QString stamp=fields.value(structuredTimeColumns.value(key)).trimmed();
                bool valid=false;const qint64 received=stamp.toLongLong(&valid);
                if(valid)fieldReceiptTime=received;
                const bool changed=previousStructuredValues.contains(key)&&previousStructuredValues.value(key)!=numeric;
                const bool is2JReplay=structuredFamily==QStringLiteral("MEMS2J");
                const auto proof=is2JReplay?MemsStructuredSample::recordedPlotEvidence2J(rowEvidence,key,original,received):
                    MemsStructuredSample::RecordedPlotEvidence2J::Absent;
                // Use a sequence only for the same actual recorded field.
                // Preserve the old CSV-only path, not a contradictory pair.
                const bool matching=is2JReplay?proof==MemsStructuredSample::RecordedPlotEvidence2J::Matching:
                    rowEvidence.contains(key)&&rowEvidence.value(key).toString()==original&&
                    MemsStructuredSample::receivedAt(rowEvidence,key)==received;
                const auto sequence=matching?MemsStructuredSample::fieldReceiptSequence(rowEvidence,key):qulonglong(0);
                // Old or pre-clear supplemental diagnostic bytes stay in the
                // original record, but are never restored as a new plot point.
                const bool complementaryCurrent=structuredFamily!=QStringLiteral("MEMS2J")||
                    !MemsStructuredSample::complementaryDiagnostic2JField(key)||
                    (matching&&MemsStructuredSample::currentComplementaryDiagnostic2J(rowEvidence,key,received));
                const bool variantCurrent=structuredFamily!=QStringLiteral("MEMS2J")||
                    !MemsStructuredSample::variantLambda2JField(key)||
                    (matching&&MemsStructuredSample::currentVariantLambda2J(rowEvidence,key,received));
                const bool newReceipt=MemsStructuredSample::newFieldReceipt(received,previousStructuredTimes.value(key),changed,
                    sequence,previousStructuredSequences.value(key));
                const auto availability=rowEvidence.value(QStringLiteral("_measurement_available")).toMap();
                const bool current=proof!=MemsStructuredSample::RecordedPlotEvidence2J::Conflict&&
                    (!is2JReplay||!matching||MemsStructuredSample::fieldLastAttemptAccepted(rowEvidence,key));
                if(is2JReplay&&current&&matching&&availability.contains(key)&&availability.value(key).toBool()&&
                   variantCurrent&&complementaryCurrent&&valid&&numericOk&&qIsFinite(numeric)&&!newReceipt&&
                   MemsStructuredSample::plotCacheUnchanged(received,previousStructuredTimes.value(key),changed,
                       sequence,previousStructuredSequences.value(key)))
                    skipRepeated2J=true;
                if(!current||!variantCurrent||!complementaryCurrent||!valid||!newReceipt)
                    numericOk=false;
                else if(numericOk&&qIsFinite(numeric)&&MemsStructuredSample::plotColumn(key.toStdString())){
                    previousStructuredTimes.insert(key,received);
                    previousStructuredValues.insert(key,numeric);
                    if(sequence>0)previousStructuredSequences.insert(key,sequence);
                }
            }
            // Preserve the original text for the table/export, but never
            // interpret packet hex or epoch metadata as a measured quantity.
            if(!MemsStructuredSample::plotColumn(originalNames.at(col).toStdString())){numericOk=false;skipRepeated2J=false;}
            const double point=skipRepeated2J?MemsStructuredSample::noNewPlotReceipt():
                numericOk&&qIsFinite(numeric)?numeric:std::numeric_limits<double>::quiet_NaN();
            values[col].append(point);
            if(timed2J){
                auto &fieldTimes=plotTimes[col];
                // A legacy time-of-day row has no provable absolute epoch.
                const qint64 origin=firstStamp.isValid()&&!t.isValid()?firstStamp.toMSecsSinceEpoch():0;
                fieldTimes.append(MemsStructuredSample::plotEventTime2J(point,fieldReceiptTime,origin,sec,
                    fieldTimes.isEmpty()?sec:fieldTimes.last()));
            }
        }
        ++lines;
    }
    file.close();
    if(!lines){
        QMessageBox::warning(this,I18n::text(6456),I18n::text(6457));return;
    }
    m_time=std::move(times);
    m_plotTimes2J=std::move(plotTimes);m_plotEpoch2J=0;
    m_columns=std::move(values);
    m_columnNames=names;
    m_rawColumnNames=originalNames;
    m_originalTimeTexts=timeTexts;
    m_originalColumnTexts=std::move(originals);
    m_liveSource=FileSource;
    resetOrdinaryLiveHistory();
    m_naLiveIdentity.clear();m_naLiveReset=true;
    setProperty("analysisSourceFile",QFileInfo(path).fileName());
    setLiveButtons(false,false);
    emit acquisitionSourceChanged();
    emit liveSourceRequested(false);
    m_fileLabel->setText(QFileInfo(path).fileName()+
        QStringLiteral(" (%1 points)").arg(lines));
    if(naV2) {
        m_fileLabel->setToolTip(I18n::text(29050)+QStringLiteral("\n")+firmware+
            QStringLiteral(" / ")+ecuId+QStringLiteral("\n")+started+QStringLiteral("\n")+I18n::text(29072));
    } else if(headers.contains(QStringLiteral("80x01-02_engine-rpm")))
        m_fileLabel->setToolTip(I18n::text(29070));
    else m_fileLabel->setToolTip(QString());
    m_overlayChart->setData(m_time,m_columns,m_columnNames,m_colors,m_plotTimes2J);
    rebuildCheckboxes();
    m_valuesModel->dataUpdated();
}

void AnalysisTab::rebuildCheckboxes()
{
    for(QCheckBox *cb:m_checkboxes)if(cb){m_checkboxLayout->removeWidget(cb);delete cb;}
    m_checkboxes.clear();
    qDeleteAll(m_stackedCharts);m_stackedCharts.clear();
    QLayoutItem *stretch=nullptr;if(m_checkboxLayout->count()>0)stretch=m_checkboxLayout->takeAt(m_checkboxLayout->count()-1);
    const bool replay2J=m_liveSource==FileSource&&!m_plotTimes2J.isEmpty();
    for(int i=0;i<m_columnNames.size();++i){
        const QString raw=i<m_rawColumnNames.size()?m_rawColumnNames[i]:QString();
        // In 2J replay the parser already rejects metadata as plot points.
        // Do not offer those columns as selectable curves. Keep the original
        // index (including holes), exact text, receipt evidence and times.
        if(replay2J&&!MemsStructuredSample::plotColumn(raw.toStdString())){
            m_checkboxes.append(nullptr);continue;
        }
        QCheckBox *cb=new QCheckBox(m_columnNames[i],m_checkboxContainer);const QColor c=m_colors[i%m_colors.size()];
        // Full name and original CSV identifier are readable on hover,
        // without modifying the existing right-side layout or checkbox text.
        cb->setToolTip(raw.isEmpty() || raw==m_columnNames[i]
            ?m_columnNames[i]:(m_columnNames[i]+QStringLiteral("\n[")+raw+QStringLiteral("]")));
        cb->setAccessibleName(m_columnNames[i]);
        cb->setStyleSheet(QString((qApp && qApp->property("ecuDarkTheme").toBool()) ? "QCheckBox{padding:3px 0;}QCheckBox::indicator{width:13px;height:13px;border:1px solid %1;border-radius:2px;background:#0b1015;}QCheckBox::indicator:checked{background:%1;}" : "QCheckBox{padding:3px 0;}QCheckBox::indicator{width:13px;height:13px;border:1px solid %1;border-radius:2px;background:#ffffff;}QCheckBox::indicator:checked{background:%1;}").arg(c.name()));
        bool checked=false;
        if(m_liveSource==InjectionLiveSource)checked=(i<3);
        else checked=m_columnNames[i].contains(I18n::text(6458),Qt::CaseInsensitive)||m_columnNames[i].contains(I18n::text(6459),Qt::CaseInsensitive)||m_columnNames[i].contains(I18n::text(6460),Qt::CaseInsensitive);