#include "legacyhotidle.h"
#include <QDir>
#include <QDateTime>
#include "ecucommunicationlog.h"
#include "logger.h"
#include "mems16na_log_schema.h"
#include "mems_partial_values.h"
#include "mems_structured_sample_qt.h"
#include <QFileInfo>

/**
 * Constructor. Sets the interface class pointer as
 * well as log directory and log file extension.
 */
Logger::Logger(MEMSInterface* memsiface):
m_logExtension(".txt")
{
  m_mems = memsiface;
  // Recording paths are selected from the current real connection, never at startup.
}

/**
 * Gets EcuId
 */
/* void Logger::EcuIdTransmitted(uint8_t* id)
{
	char idString[20];
	sprintf(idString, " %02X %02X %02X %02X", id[0], id[1], id[2], id[3]);
	ecuid = idString;
} */
bool Logger::EcuIdTransmitted(QString id)
{
	ecuid = id;
	return true;
}

/**
 * Attempts to open a log file with the name specified.
 * @return True on success, false otherwise
 */
bool Logger::openLog(QString fileName,bool defaultName)
{
  if(m_recording)return false;
  // A blank or path-like name must not select a file outside the log folder.
  m_requestedName=QFileInfo(fileName.trimmed()).fileName();
  m_defaultName=defaultName||m_requestedName.isEmpty()||m_requestedName==QStringLiteral(".")||m_requestedName==QStringLiteral("..");
  if(m_requestedName.isEmpty()||m_requestedName==QStringLiteral(".")||m_requestedName==QStringLiteral(".."))
    m_requestedName=QStringLiteral("Mesures_")+QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss_zzz"));
  m_forceUnique=false;
  m_logDir=EcuCommunicationLog::currentDirectory();
  if(m_logDir.isEmpty()){
    m_recording=!m_mems->isConnected();
    return m_recording;
  }
  Mems16Na::SessionEvidence na;
  m_mems->getData(&na);
  const auto family=m_mems->ecuFamily();
  m_recording=na.incompleteReceipt()?openStructuredSegment(MemsPartial::logName(family==MemsEcuFamily::Mems19)):
      family==MemsEcuFamily::Mems2J||family==MemsEcuFamily::Mems3
      ?openStructuredSegment(family==MemsEcuFamily::Mems3?QStringLiteral("MEMS3"):QStringLiteral("MEMS2J"))
      :openSegment(na,family);
  return m_recording;
}

bool Logger::syncSessionDirectory()
{
  const QString current=EcuCommunicationLog::currentDirectory();
  if(current.isEmpty())return false;
  if(current!=m_logDir){
    m_logFileStream.flush();m_logFile.close();
    if(!drainSegments())return false;
    m_logDir=current;m_forceUnique=true;
    m_naFirmware.clear();m_naIdentity.clear();m_structuredFamily.clear();
  }
  return true;
}

QString Logger::uniqueLogPath(const QString &stem) const
{
  const QDir dir(m_logDir);
  QString path=dir.filePath(stem+m_logExtension);
  for(int i=1;QFileInfo::exists(path);++i)
    path=dir.filePath(stem+QStringLiteral("_%1").arg(i)+m_logExtension);
  return path;
}

bool Logger::openNaSegment(const Mems16Na::SessionEvidence &na,MemsEcuFamily family)
{
  const auto *profile=na.identifiedProfile();
  if(!QDir().mkpath(m_logDir))return false;
  const bool ordinary=Mems217::ordinary19(na)||!profile;
  const QString firmware=QString::fromLatin1(na.firmwareName().data(),int(na.firmwareName().size()));
  const QString identity=na.hasIdentity()?QString::fromStdString(Mems16Na::LogV2::hex(na.identity().data(),na.identity().size())):QString();
  const QDateTime now=QDateTime::currentDateTime();
  // Generic firmware names may contain punctuation: only safe hexadecimal
  // identity is used in their filename. The name itself remains in metadata.
  m_lastAttemptedLog=uniqueLogPath(m_requestedName+(ordinary?QStringLiteral("_MEMS80_7D_")+identity:QStringLiteral("_MEMS16NA_")+firmware)+
      QStringLiteral("_")+now.toString(QStringLiteral("yyyyMMdd_HHmmss_zzz")));
  m_logFile.setFileName(m_lastAttemptedLog);
  // Exclusive creation: even another process cannot cause an old file to be appended.
  if(!m_logFile.open(QIODevice::WriteOnly|QIODevice::NewOnly))return false;
  m_segmentPaths.append(m_lastAttemptedLog);
    m_logFileStream.setDevice(&m_logFile);
  m_logFileStream.resetStatus();
  m_naFirmware=firmware;m_naIdentity=identity;m_ordinarySchema=ordinary;
  bool printable=true;
  for(unsigned char byte:na.firmwareName())if(byte<0x20||byte>0x7e)printable=false;
  m_logFileStream<<QString::fromLatin1(Mems16Na::LogV2::marker(ordinary))<<"\n"
    <<"# ECU_ID="<<identity<<"\n"
    <<"# FIRMWARE="<<(printable?firmware:QString())<<"\n";
  if(ordinary){
    m_logFileStream<<"# FIRMWARE_HEX="<<firmware.toLatin1().toHex().toUpper()<<"\n";
    // Additive metadata, not a change to the historical CSV columns.
    if(family==MemsEcuFamily::Mems19)m_logFileStream<<"# FAMILY=MEMS19\n";
    else if(family==MemsEcuFamily::Rosco13_16)m_logFileStream<<"# FAMILY=ROSCO\n";
    else if(Mems217::ordinary19(na))m_logFileStream<<"# FAMILY=MEMS19\n";
  }
  m_logFileStream<<"# STARTED="<<now.toOffsetFromUtc(now.offsetFromUtc()).toString(Qt::ISODateWithMs)<<"\n"
    <<QString::fromStdString(Mems16Na::LogV2::header(ordinary))<<endl;
  if(m_logFileStream.status()!=QTextStream::Ok || !m_logFile.flush()) {
    m_logFile.close();m_naFirmware.clear();m_naIdentity.clear();return false;
  }
  return true;
}

namespace {
QStringList structuredLogKeys(const QString &family)
{
    if(family.endsWith(QStringLiteral("_PARTIAL")))return MemsPartial::keys();
    if(family==QStringLiteral("MEMS3"))
        return QStringLiteral("rpm,coolant_c,oil_c,intake_c,map_kpa,throttle_mv,lambda_feedback_percent,lambda_mv,coil1_us,coil2_us,rpm_deviation_raw,faults_raw").split(QLatin1Char(','));
    static const auto baseKeys=QStringLiteral("rpm,coolant_c,intake_c,oil_c,map_kpa,throttle_deg,battery_v,lambda_feedback_percent,lambda_o2_raw,fuel_raw,idle_steps,idle_target_rpm,idle_offset_raw10,rpm_error,speed_raw,coil1_raw,coil2_raw,injector1_raw,injector2_raw,injector3_raw,injector4_raw,ignition_on,throttle_closed,ac_requested,primary_sync,secondary_sync,closed_loop,cam_raw,faults_raw,DATA_00_RAW,DATA_06_RAW").split(QLatin1Char(','));
    if(family!=QStringLiteral("MEMS2J"))return baseKeys;
    // The catalogue is immutable. Build the identical ordered column list
    // once, rather than performing repeated linear searches on each sample.
    static const auto keys2J=[]{
        auto keys=baseKeys;
        for(const auto list:{MemsStructuredDisplay::fields(false),MemsStructuredDisplay::additional2JFields()})
            for(int i=0;i<list.count;++i){
                const QString key=QString::fromLatin1(list.rows[i].key);
                if(!keys.contains(key))keys<<key;
            }
        return keys;
    }();
    return keys2J;
}
}
bool Logger::openStructuredSegment(const QString &family)
{
    m_last2JJournalRecord.clear();
    if(!QDir().mkpath(m_logDir))return false;
    const auto now=QDateTime::currentDateTime();
    const QString stem=family==QStringLiteral("MEMS2J")?
        MemsStructuredSample::logStem2J(m_requestedName,m_defaultName,now.toString(QStringLiteral("yyyyMMdd_HHmmss_zzz"))):
        m_requestedName+QStringLiteral("_")+family+QStringLiteral("_")+now.toString(QStringLiteral("yyyyMMdd_HHmmss_zzz"));
    m_lastAttemptedLog=uniqueLogPath(stem);
    m_logFile.setFileName(m_lastAttemptedLog);
    if(!m_logFile.open(QIODevice::WriteOnly|QIODevice::NewOnly))return false;
    m_segmentPaths.append(m_lastAttemptedLog);
    m_logFileStream.setDevice(&m_logFile);m_logFileStream.resetStatus();
    m_naFirmware.clear();m_naIdentity.clear();m_structuredFamily=family;
    if(family==QStringLiteral("MEMS2J"))
        MemsStructuredSample::configureJournalStream2J(m_logFileStream);
    const QStringList keys=structuredLogKeys(family);
    m_logFileStream<<"# STRUCTURED_SCHEMA=1\n# FAMILY="<<family
        <<"\n# STARTED="<<now.toOffsetFromUtc(now.offsetFromUtc()).toString(Qt::ISODateWithMs)
        <<"\n#time,"<<keys.join(QLatin1Char(','));
    for(const auto &key:keys)m_logFileStream<<","<<key<<"_received_at";
    if(!family.endsWith(QStringLiteral("_PARTIAL")))m_logFileStream<<",_faults_current,_faults_complete";
    m_logFileStream<<endl;
    if(m_logFileStream.status()!=QTextStream::Ok||!m_logFile.flush()){
        m_logFile.close();m_structuredFamily.clear();return false;
    }
    return true;
}
bool Logger::openMode4EvidenceSegment()
{
    if(!QDir().mkpath(m_logDir))return false;
    m_lastAttemptedLog=uniqueLogPath(m_requestedName+QStringLiteral("_MODE4_")+
        QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss_zzz")));
    m_logFile.setFileName(m_lastAttemptedLog);
    if(!m_logFile.open(QIODevice::WriteOnly|QIODevice::NewOnly))return false;
    m_segmentPaths.append(m_lastAttemptedLog);
    m_logFileStream.setDevice(&m_logFile);m_logFileStream.resetStatus();
    m_naFirmware.clear();m_naIdentity.clear();m_structuredFamily=QStringLiteral("MODE4");
    m_forceUnique=true;
    // A standalone evidence segment contains comments only, never fake
    // normal-mode measurements or a guessed ECU identity.
    m_logFileStream<<"# FAMILY=MODE4\n";
    return true;
}

bool Logger::logMode4Receipt(const QVariantMap &values)
{
    if(!m_recording)return true;
    if(!syncSessionDirectory())return !m_mems->isConnected();
    if(!MemsStructuredSample::hasRecordedReceipt(values))return true;
    if(!m_logFile.isOpen()&&!openMode4EvidenceSegment()){closeLog();return false;}
    m_last2JJournalRecord.clear(); // a Mode-4 record is a separate observation
    // Keep the existing CSV columns and time series unchanged. The address
    // receipt is a separate comment, never a normal-mode measurement row.
    m_logFileStream<<"# MODE4_RECEIVED_JSON="<<QString::fromUtf8(MemsStructuredSample::receivedEvidenceJson(values))<<"\n";
    m_logFileStream.flush();
    if(m_logFileStream.status()!=QTextStream::Ok||!m_logFile.flush()){closeLog();return false;}
    return true;
}
bool Logger::logStructuredData(const QVariantMap &values,const QString &family)
{
    if(!m_recording)return true;
    if(!syncSessionDirectory())return !m_mems->isConnected();
    const qint64 received=MemsStructuredSample::latestJournalEvidence(values);
    if(received<=0)return true; // No received data or acknowledgement: do not invent a log row.
    if(!m_logFile.isOpen()||m_structuredFamily!=family){
        m_logFileStream.flush();m_logFile.close();m_forceUnique=true;
        if(!openStructuredSegment(family)){closeLog();return false;}
    }
    const QStringList keys=structuredLogKeys(family);
    const QVariantMap times=values.value(QStringLiteral("_received_at")).toMap();
    // Structured caches can lose their newest field after a clear-DTC
    // acknowledgement. Keep row time distinct from each field's receipt.
    // A partial 80/7D pair, by contrast, has one shared receipt time.
    const qint64 rowTime=MemsStructuredSample::recordTime(values,family,QDateTime::currentMSecsSinceEpoch());
    const auto now=QDateTime::fromMSecsSinceEpoch(rowTime);
    if(family==QStringLiteral("MEMS2J")){
        // Keep the legacy schema and full proof on every distinct record.
        // Only a byte-equivalent repeat of the same numbered cycle is
        // redundant; equal physical values alone are never sufficient.
        const QString record=MemsStructuredSample::journalRecord2J(values,keys,
            now.toOffsetFromUtc(now.offsetFromUtc()).toString(Qt::ISODateWithMs));
        if(MemsStructuredSample::duplicateJournalCycle2J(values,rowTime,record,m_last2JJournalRecord))return true;
        m_logFileStream<<record;
        m_logFileStream.flush();
        if(m_logFileStream.status()!=QTextStream::Ok||!m_logFile.flush()){closeLog();return false;}
        m_last2JJournalRecord=record;
        return true;
    }
    // Store the complete receipt independently of the fixed display schema.
    // The reader can recover existing missing cells from this same record;
    // additional fields and original packets also remain in the source log.
    m_logFileStream<<"# RECEIVED_JSON="<<QString::fromUtf8(MemsStructuredSample::receivedEvidenceJson(values))<<"\n";
    m_logFileStream<<now.toOffsetFromUtc(now.offsetFromUtc()).toString(Qt::ISODateWithMs);
    for(const auto &key:keys)m_logFileStream<<","<<values.value(key).toString();
    for(const auto &key:keys)m_logFileStream<<","<<times.value(key).toString();
    if(!family.endsWith(QStringLiteral("_PARTIAL")))
        m_logFileStream<<","<<(values.value(QStringLiteral("_faults_current")).toBool()?1:0)
                      <<","<<(values.value(QStringLiteral("_faults_complete")).toBool()?1:0);
    m_logFileStream<<endl;
    if(m_logFileStream.status()!=QTextStream::Ok||!m_logFile.flush()){closeLog();return false;}
    return true;
}
bool Logger::openSegment(const Mems16Na::SessionEvidence &na,MemsEcuFamily family)
{
  m_naFirmware.clear();m_naIdentity.clear();m_structuredFamily.clear();
  m_ordinarySchema=false;
  if(Mems217::ordinary19(na)||na.identifiedProfile()||family==MemsEcuFamily::Rosco13_16||family==MemsEcuFamily::Mems19)return openNaSegment(na,family);
  static const char header[] = "#time,"
                          "80x01-02_engine-rpm,"
                          "80x03_coolant_temp,"
                          "80x04_ambient_temp,"
                          "80x05_intake_air_temp,"
                          "80x06_fuel_temp,"
                          "80x07_map_kpa,"
                          "80x08_battery_voltage,"
                          "80x09_throttle_pot,"
                          "80x0A_idle_switch,"
                          "80x0B_uk1,"
                          "80x0C_park_neutral_switch,"
                          "80x0D-0E_fault_codes,"
                          "80x0F_idle_set_point,"
                          "80x10_idle_hot,"
                          "80x11_uk2,"
                          "80x12_iac_position,"
                          "80x13-14_idle_error,"
                          "80x15_ignition_advance_offset,"
                          "80x16_ignition_advance,"
                          "80x17-18_coil_time,"
                          "80x19_crankshaft_position_sensor,"
                          "80x1A_uk4,"
                          "80x1B_uk5,"
                          "7dx01_ignition_switch,"
                          "7dx02_throttle_angle,"
                          "7dx03_uk6,"
                          "7dx04_air_fuel_ratio,"
                          "7dx05_dtc2,"
                          "7dx06_lambda_voltage,"
                          "7dx07_lambda_sensor_frequency,"
                          "7dx08_lambda_sensor_dutycycle,"
                          "7dx09_lambda_sensor_status,"
                          "7dx0A_closed_loop,"
                          "7dx0B_long_term_fuel_trim,"
                          "7dx0C_short_term_fuel_trim,"
                          "7dx0D_carbon_canister_dutycycle,"
                          "7dx0E_dtc3,"
                          "7dx0F_idle_base_pos,"
                          "7dx10_uk7,"
                          "7dx11_dtc4,"
                          "7dx12_ignition_advance2,"
                          "7dx13_idle_speed_offset,"
                          "7dx14-15_idle_error_hot_corrected,"
                          "7dx14-15_raw,"
                          "7dx16_dtc5,"
                          "7dx17_uk11,"
                          "7dx18_uk12,"
                          "7dx19_uk13,"
                          "7dx1A_uk14,"
                          "7dx1B_uk15,"
                          "7dx1C_uk16,"
                          "7dx1D_uk17,"
                          "7dx1E_uk18,"
                          "7dx1F_uk19,frame80_raw,frame7d_raw";
  // Preserve explicit append only for a compatible legacy log.
  // An unknown identity, different ECU, schema or incomplete last row
  // requires a new segment rather than modifying the previous recording.
  if(!m_forceUnique) {
    QFile existing(QDir(m_logDir).filePath(m_requestedName+m_logExtension));
    if(existing.exists()){
      bool compatible=false;
      if(existing.open(QIODevice::ReadOnly)){
        const QByteArray previousId=existing.readLine().trimmed();
        const QByteArray previousHeader=existing.readLine().trimmed();
        compatible=!ecuid.trimmed().isEmpty() &&
          previousId==ecuid.trimmed().toUtf8() &&
          previousHeader==QByteArray(header) &&
          existing.size()>0 && existing.seek(existing.size()-1) &&
          existing.read(1)==QByteArray("\n");
      }
      if(!compatible)m_forceUnique=true;
    }
  }
  const QString stem=m_forceUnique?m_requestedName+QStringLiteral("_")+QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss_zzz")):m_requestedName;
  m_lastAttemptedLog=m_forceUnique?uniqueLogPath(stem):QDir(m_logDir).filePath(stem+m_logExtension);
  if(m_logFile.isOpen()||!QDir().mkpath(m_logDir))return false;
  const bool alreadyExists=!m_forceUnique&&QFileInfo::exists(m_lastAttemptedLog);
  m_logFile.setFileName(m_lastAttemptedLog);
  if(!m_logFile.open(alreadyExists?(QIODevice::WriteOnly|QIODevice::Append):(QIODevice::WriteOnly|QIODevice::NewOnly)))return false;
  m_segmentPaths.append(m_lastAttemptedLog);
    m_logFileStream.setDevice(&m_logFile);
  m_logFileStream.resetStatus();
  if(!alreadyExists)m_logFileStream<<ecuid<<"\n"<<header<<endl;
  m_logFileStream.flush();
  if(m_logFileStream.status()!=QTextStream::Ok||!m_logFile.flush()){
    m_logFile.close();return false;
  }
  return true;
}

/**
 * Close the log file.
 */
bool Logger::drainSegments()
{
  const bool saved=SessionBufferedWriter::instance().drainFiles(m_segmentPaths);
  m_segmentPaths.clear();
  return saved;
}
bool Logger::closeLog()
{
  m_logFileStream.flush();
  const bool streamOk=!m_logFile.isOpen()||m_logFileStream.status()==QTextStream::Ok;
  m_logFile.close();
  const bool saved=drainSegments();
  m_recording=false;
  m_last2JJournalRecord.clear();
  m_naFirmware.clear();m_naIdentity.clear();m_structuredFamily.clear();
  return streamOk&&saved;
}

bool Logger::endNaSession()
{
  if(!m_recording)return true;
  const bool saved=closeLog();
  m_forceUnique=true;m_logDir.clear();
  // Retain the existing recording request; a later session gets a new file.
  m_recording=true;
  return saved;
}

/**
 * Converts degrees F to degrees C if necessary
 */
/* uint8_t Logger::convertTemp(uint8_t degrees)
{
  if (m_tempUnits == Celsius)
  {
    return ((degrees - 32) / 1.8);
  }
  else
  {
    return degrees;
  }
} */

/**
 * Converts lambda signal to mV
 */
/* uint8_t Logger::convertLambda(uint8_t mV)
{
  if (m_LScale == _4mV_steps)
  {
    return (mV * 4);
  }
  else
  {
    return (mV * 5);
  }
} */

/**
 * Commands the logger to query the interface for the currently
 * buffered data, and write it to the file.
 */
void Logger::logData()
{
  Mems16Na::SessionEvidence na;
  const auto family=m_mems->ecuFamily();
  if(family==MemsEcuFamily::Mems2J||family==MemsEcuFamily::Mems3){
    logStructuredData(m_mems->mems2jValues(),family==MemsEcuFamily::Mems3?QStringLiteral("MEMS3"):QStringLiteral("MEMS2J"));return;
  }
  const mems_data *data=m_mems->getData(&na);
  logData(data,na);
}

bool Logger::logData(const mems_data *data,const Mems16Na::SessionEvidence &na)
{
  return logData(data,na,m_mems->ecuFamily(),na.rawPairReceivedAt());
}

bool Logger::logData(const mems_data *data,const Mems16Na::SessionEvidence &na,MemsEcuFamily family,qint64 receivedAt)
{
  if(!m_recording)return true;
  if(!syncSessionDirectory())return !m_mems->isConnected();
  if(na.incompleteReceipt())return logStructuredData(MemsPartial::values(na),MemsPartial::logName(family==MemsEcuFamily::Mems19));
  if(!data)return true;
  const auto *profile=na.identifiedProfile();
  const bool ordinary=Mems217::ordinary19(na)||(!profile&&(family==MemsEcuFamily::Rosco13_16||family==MemsEcuFamily::Mems19));
  const bool enriched=profile||ordinary;
  const QString firmware=enriched?QString::fromLatin1(na.firmwareName().data(),int(na.firmwareName().size())):QString();
  const QString identity=enriched&&na.hasIdentity()?QString::fromStdString(Mems16Na::LogV2::hex(na.identity().data(),na.identity().size())):QString();
  if(!m_logFile.isOpen()||!m_structuredFamily.isEmpty()||ordinary!=m_ordinarySchema||firmware!=m_naFirmware||identity!=m_naIdentity) {
    m_logFileStream.flush();m_logFile.close();m_forceUnique=true;
    if(!openSegment(na,family)){closeLog();return false;}
  }
  const qint64 received=na.rawPairReceivedAt()>0?na.rawPairReceivedAt():receivedAt;
  const auto now=received>0?QDateTime::fromMSecsSinceEpoch(received):QDateTime::currentDateTime();
  if(enriched) {
    const auto fields=Mems16Na::LogV2::fields(na,now.toOffsetFromUtc(now.offsetFromUtc()).toString(Qt::ISODateWithMs).toStdString(),data,ordinary);
    m_logFileStream<<now.toString(QStringLiteral("hh:mm:ss.zzz"))
      <<QString::fromStdString(Mems16Na::LogV2::csv(fields,false))<<endl;
  } else writeLegacyRow(data,now.toString(QStringLiteral("hh:mm:ss")),na);
  if(m_logFileStream.status()!=QTextStream::Ok||!m_logFile.flush()) {closeLog();return false;}
  return true;
}

void Logger::writeLegacyRow(const mems_data *data,const QString &timestamp,const Mems16Na::SessionEvidence &evidence)
{
  if (m_logFile.isOpen() && (m_logFileStream.status() == QTextStream::Ok))
      {
        m_logFileStream << timestamp << "," <<
      data->engine_rpm << "," <<
/*    convertTemp(data->coolant_temp) << "," <<
      convertTemp(data->ambient_temp)<< "," <<
      convertTemp(data->intake_air_temp)<< "," <<
      convertTemp(data->fuel_temp)<< "," << */
	  data->coolant_temp - 55<< "," <<
      data->ambient_temp - 55<< "," <<
      data->intake_air_temp - 55<< "," <<
      data->fuel_temp - 55<< "," <<
      data->map_kpa<< "," <<
      data->battery_voltage / 10.0<< "," <<
      data->throttle_pot * 0.02<< "," <<
      data->idle_switch<< "," <<
      data->uk1<< "," <<
      data->park_neutral_switch<< "," <<
      // data->fault_codes<< "," <<
/*    data->dtc0<< "," <<
	  data->dtc1<< "," << */
	  (((uint16_t)data->dtc1 << 8 ) | data->dtc0)<< "," <<
	  data->idle_set_point<< "," <<
      data->idle_hot<< "," <<
      data->uk2<< "," <<
      data->iac_position<< "," <<
      data->idle_error<< "," <<
      data->ignition_advance_offset<< "," <<
      (data->ignition_advance * 0.5) - 24<< "," <<
      data->coil_time * 0.002<< "," <<
      data->uk3<< "," <<
      data->uk4<< "," <<
      data->uk5<< "," <<
      data->ignition_switch<< "," <<
      data->throttle_angle<< "," <<
      data->uk6<< "," <<
      data->air_fuel_ratio<< "," <<
      data->dtc2<< "," <<
      // convertLambda(data->lambda_voltage)<< "," <<
	  data->lambda_voltage * 5<< "," <<
      data->lambda_sensor_frequency<< "," <<
      data->lambda_sensor_dutycycle<< "," <<
      data->lambda_sensor_status<< "," <<
      data->closed_loop<< "," <<
      data->long_term_fuel_trim<< "," <<
      data->short_term_fuel_trim<< "," <<
      data->carbon_canister_dutycycle<< "," <<
      data->dtc3<< "," <<
      data->idle_base_pos<< "," <<
      data->uk7<< "," <<
      data->dtc4<< "," <<
      data->ignition_advance2<< "," <<
      data->idle_speed_offset<< "," <<
      (Mems217::ordinary19(evidence)?LegacyHotIdle::raw(data->idle_error2,data->uk10)-32768:
          LegacyHotIdle::corrected(LegacyHotIdle::raw(data->idle_error2,data->uk10),data->idle_hot))<< "," <<
      LegacyHotIdle::raw(data->idle_error2,data->uk10)<< "," <<
      data->dtc5<< "," <<
      data->uk11<< "," <<
      data->uk12<< "," <<
      data->uk13<< "," <<
      data->uk14<< "," <<
      data->uk15<< "," <<
      data->uk16<< "," <<
      data->uk1A<< "," <<
      data->uk1B<< "," <<
      data->uk1C;
       const auto &a=evidence.extended80(),&b=evidence.extended7d();
       m_logFileStream<<","<<QString::fromStdString(Mems16Na::LogV2::hex(a.data(),a.size()))
                      <<","<<QString::fromStdString(Mems16Na::LogV2::hex(b.data(),b.size()))<<endl;
    }
}
/**
 * Returns the full path to the last log that we attempted to open.
 * @return Full path to last log file
 */
   QString Logger::getLogPath()
 {
   return m_lastAttemptedLog;
 }
