#ifndef MEMS2JFIRMWAREBACKUP_H
#define MEMS2JFIRMWAREBACKUP_H
#include <QByteArray>
#include <QCryptographicHash>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
// Diagnostic-visible code/calibration region only (Lot 137). This is not
// a bootloader/EEPROM image and is not authorization for programming.
namespace Mems2JFirmwareBackup {
inline constexpr quint32 regionBase(){return 0x100000u;}
inline constexpr int regionSize(){return 128*1024;}
inline constexpr int blockSize(){return 32;}
inline constexpr int totalReadBytes(){return 2*regionSize();}
inline constexpr int maxFileSize(){return 256*1024;}
inline QByteArray digest(const QByteArray &image){
    return QCryptographicHash::hash(image,QCryptographicHash::Sha256).toHex();
}
// Each pass must acquire all blocks in address order from a fresh exchange.
// Never publish a partial image or retry an ambiguous reply.
template<class Read,class Stop,class Progress>
inline bool readVerified(Read read,Stop stop,Progress progress,QByteArray *image,QString *state){
    if(!image||!state)return false;
    image->clear();
    QByteArray first;
    first.reserve(regionSize());
    for(int pass=0;pass<2;++pass){
        for(int offset=0;offset<regionSize();offset+=blockSize()){
            if(stop()){*state=QStringLiteral("interrupted");return false;}
            const QByteArray block=read(offset,blockSize());
            if(stop()){*state=QStringLiteral("interrupted");return false;}
            if(block.size()!=blockSize()){*state=QStringLiteral("read_failed");return false;}
            if(pass==0)first.append(block);
            else if(first.mid(offset,blockSize())!=block){
                *state=QStringLiteral("mismatch");return false;
            }
            const int done=pass*regionSize()+offset+blockSize();
            if(done%4096==0||done==totalReadBytes())progress(done,totalReadBytes());
        }
    }
    if(stop()){*state=QStringLiteral("interrupted");return false;}
    if(first.size()!=regionSize()){*state=QStringLiteral("read_failed");return false;}
    *image=first;*state=QStringLiteral("verified");
    return true;
}
inline QByteArray encode(const QByteArray &image,const QString &identity){
    if(image.size()!=regionSize())return {};
    const QJsonObject object{
        {QStringLiteral("format"),QStringLiteral("mems2j-diagnostic-region-v1")},
        {QStringLiteral("region"),QStringLiteral("code_calibration_128k")},
        {QStringLiteral("size"),regionSize()},
        {QStringLiteral("identity"),identity},
        {QStringLiteral("created_utc"),QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
        {QStringLiteral("sha256"),QString::fromLatin1(digest(image))},
        {QStringLiteral("data"),QString::fromLatin1(image.toBase64())}};
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}
// SHA-256 verifies accidental damage, not the authenticity of arbitrary files.
inline bool decode(const QByteArray &file,QByteArray *image,QString *identity){
    if(!image||!identity)return false;
    image->clear();identity->clear();
    if(file.isEmpty()||file.size()>maxFileSize())return false;
    QJsonParseError error;
    const auto doc=QJsonDocument::fromJson(file,&error);
    if(error.error!=QJsonParseError::NoError||!doc.isObject())return false;
    const auto object=doc.object();
    const auto data=object.value(QStringLiteral("data"));
    const auto hash=object.value(QStringLiteral("sha256"));
    const auto id=object.value(QStringLiteral("identity"));
    if(object.value(QStringLiteral("format"))!=QJsonValue(QStringLiteral("mems2j-diagnostic-region-v1"))||
       object.value(QStringLiteral("region"))!=QJsonValue(QStringLiteral("code_calibration_128k"))||
       object.value(QStringLiteral("size"))!=QJsonValue(regionSize())||
       !data.isString()||!hash.isString()||!id.isString())return false;
    const QByteArray base64=data.toString().toLatin1();
    const QByteArray bytes=QByteArray::fromBase64(base64);
    if(bytes.size()!=regionSize()||bytes.toBase64()!=base64||
       digest(bytes)!=hash.toString().toLatin1())return false;
    *image=bytes;*identity=id.toString();return true;
}
}
#endif
