#include "../i18n.h"
#include "MemsDatabaseUniversalAccess.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QUrl>

namespace {

const int RoleCategory=Qt::UserRole+10;
const int RoleSourceTable=Qt::UserRole+11;
const int RoleSourceKey=Qt::UserRole+12;
const int RoleContent=Qt::UserRole+13;
const int RoleGeneration=Qt::UserRole+14;
const int RoleOriginalTitle=Qt::UserRole+20;

QString activeLanguage()
{
    const QString language=I18n::language().left(2).toLower();
    static const QSet<QString> supported={QStringLiteral("fr"),QStringLiteral("en"),QStringLiteral("es"),
                                           QStringLiteral("it"),QStringLiteral("pt"),QStringLiteral("de"),
                                           QStringLiteral("nl"),QStringLiteral("ja")};
    return supported.contains(language)?language:QStringLiteral("en");
}

QString htmlStyle()
{
    return QStringLiteral(
        "<style>body{background:#0a1015;color:#dce3e8;font-family:'Segoe UI',Arial,sans-serif;font-size:9pt;}"
        "h1{color:#ff9828;font-size:16pt;margin:0 0 6px 0;}"
        "h2{color:#ff9828;font-size:10.5pt;border-bottom:1px solid #34414b;padding-bottom:4px;margin-top:14px;}"
        "p{line-height:1.4;margin:5px 0}.muted{color:#98a5af}"
        "table{border-collapse:collapse;width:100%;margin-top:8px;}"
        "th{color:#ff9828;text-align:left;border-bottom:1px solid #394650;padding:5px;width:34%;}"
        "td{border-bottom:1px solid #26323b;padding:5px;vertical-align:top;}"
        ".resource{background:#0d151b;border:1px solid #34414b;padding:10px;margin:8px 0 12px 0;text-align:center;}"
        ".resource img{max-width:100%;height:auto;}a{color:#ff9828;text-decoration:none;}"
        "pre{white-space:pre-wrap;word-wrap:break-word;background:#0d151b;border:1px solid #34414b;padding:8px;}</style>");
}

QString categoryLabel(const QString &category)
{
    if(category==QStringLiteral("ecu")) return I18n::text(7312);
    if(category==QStringLiteral("vehicle")) return I18n::text(7313);
    if(category==QStringLiteral("dtc")) return I18n::text(7314);
    if(category==QStringLiteral("command")) return I18n::text(7315);
    if(category==QStringLiteral("wiring")) return I18n::text(7316);
    if(category==QStringLiteral("protocol")) return I18n::text(7317);
    if(category==QStringLiteral("documentation")) return I18n::text(7318);
    if(category==QStringLiteral("actuator")) return I18n::text(7319);
    if(category==QStringLiteral("data")) return I18n::text(7320);
    return I18n::text(7326);
}

QString humanField(QString field)
{
    field.replace(QLatin1Char('_'),QLatin1Char(' '));
    if(!field.isEmpty()) field[0]=field.at(0).toUpper();
    return field;
}

int fieldTranslationKey(const QString &field)
{
    const QString f=field.toLower();
    if(f==QStringLiteral("filename") || f.endsWith(QStringLiteral("_file"))) return 7332;
    if(f.contains(QStringLiteral("description"))) return 7334;
    if(f.contains(QStringLiteral("notes")) || f.contains(QStringLiteral("note"))) return 7335;
    if(f.contains(QStringLiteral("function")) || f.contains(QStringLiteral("fonction"))) return 7336;
    if(f==QStringLiteral("code") || f.endsWith(QStringLiteral("_code"))) return 7337;
    if(f.contains(QStringLiteral("command"))) return 7338;
    if(f.contains(QStringLiteral("response"))) return 7339;
    if(f.contains(QStringLiteral("confidence"))) return 7340;
    if(f.contains(QStringLiteral("safety"))) return 7341;
    if(f.contains(QStringLiteral("availability"))) return 7342;
    if(f.contains(QStringLiteral("access_method")) || f==QStringLiteral("access")) return 7343;
    if(f==QStringLiteral("unit") || f.endsWith(QStringLiteral("_unit"))) return 7344;
    if(f.contains(QStringLiteral("formula")) || f.contains(QStringLiteral("decoding"))) return 7345;
    if(f.contains(QStringLiteral("address")) || f.contains(QStringLiteral("offset"))) return 7346;
    if(f==QStringLiteral("size") || f.endsWith(QStringLiteral("_size"))) return 7347;
    if(f.contains(QStringLiteral("source"))) return 7348;
    if(f.contains(QStringLiteral("manufacturer"))) return 7349;
    if(f==QStringLiteral("brand")) return 7350;
    if(f.contains(QStringLiteral("model"))) return 7351;
    if(f.contains(QStringLiteral("engine"))) return 7352;
    if(f.contains(QStringLiteral("market"))) return 7353;
    if(f.contains(QStringLiteral("year"))) return 7354;
    if(f==QStringLiteral("category")) return 7355;
    if(f.contains(QStringLiteral("component"))) return 7356;
    if(f==QStringLiteral("pin") || f.contains(QStringLiteral("pinout")) || f.contains(QStringLiteral("broche"))) return 7357;
    if(f.contains(QStringLiteral("signal"))) return 7358;
    if(f==QStringLiteral("value") || f.endsWith(QStringLiteral("_value"))) return 7359;
    if(f.contains(QStringLiteral("setting")) || f.contains(QStringLiteral("adaptation"))) return 7360;
    if(f==QStringLiteral("file_type")) return 7361;
    if(f==QStringLiteral("relative_path")) return 7362;
    if(f==QStringLiteral("content")) return 7364;
    if(f==QStringLiteral("name") || f.endsWith(QStringLiteral("_name")) || f==QStringLiteral("title")) return 7333;
    return 0;
}

QString translatedFieldLabel(const QString &field)
{
    const int key=fieldTranslationKey(field);
    return key>0?I18n::text(key):humanField(field);
}

struct FieldValue
{
    QString originalName;
    QString value;
};

QHash<QString,FieldValue> parseIndexedContent(const QString &content,QStringList *order=nullptr)
{
    QHash<QString,FieldValue> fields;
    const QStringList lines=content.split(QLatin1Char('\n'),Qt::SkipEmptyParts);
    for(const QString &line:lines){
        const int separator=line.indexOf(QStringLiteral(": "));
        if(separator<=0) continue;
        const QString name=line.left(separator).trimmed();
        const QString value=line.mid(separator+2).trimmed();
        if(name.isEmpty() || value.isEmpty()) continue;
        const QString key=name.toLower();
        fields.insert(key,{name,value});
        if(order && !order->contains(key)) order->append(key);
    }
    return fields;
}

bool splitLanguageField(const QString &field,QString *base,QString *language)
{
    static const QRegularExpression expression(QStringLiteral("^(.+)_(fr|en|es|it|pt|de|nl|ja)$"),QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match=expression.match(field);
    if(!match.hasMatch()) return false;
    if(base) *base=match.captured(1).toLower();
    if(language) *language=match.captured(2).toLower();
    return true;
}

// Prefer a real translation in the selected language. Preserve the existing
// English reference fallback for Dutch/Japanese fields lacking a translation.
QString localizedFieldName(const QHash<QString,FieldValue> &fields,const QString &base,const QString &language)
{
    const QString selected=base+QLatin1Char('_')+language;
    if(fields.contains(selected) && !fields.value(selected).value.isEmpty())return selected;
    if(language==QStringLiteral("nl") || language==QStringLiteral("ja")){
        const QString english=base+QStringLiteral("_en");
        if(fields.contains(english) && !fields.value(english).value.isEmpty())return english;
    }
    return base;
}

QString localizedTitleImpl(const QString &content,const QString &fallback)
{
    const QHash<QString,FieldValue> fields=parseIndexedContent(content);
    if(fields.isEmpty()) return fallback;
    const QString language=activeLanguage();
    const QStringList preferred={
        QStringLiteral("part_number"),QStringLiteral("code"),QStringLiteral("command_hex"),
        QStringLiteral("component_name"),QStringLiteral("field_name"),QStringLiteral("capability"),
        QStringLiteral("setting_name"),QStringLiteral("function_name"),QStringLiteral("function"),
        QStringLiteral("rule_name"),QStringLiteral("protocol_name"),QStringLiteral("parameter"),
        QStringLiteral("subject"),QStringLiteral("topic"),QStringLiteral("source_name"),
        QStringLiteral("title"),QStringLiteral("name"),QStringLiteral("model"),QStringLiteral("filename"),QStringLiteral("system")
    };

    for(const QString &base:preferred){
        const QString localized=localizedFieldName(fields,base,language);
        if(fields.contains(localized) && !fields.value(localized).value.isEmpty()) return fields.value(localized).value;
        if(fields.contains(base) && !fields.value(base).value.isEmpty()) return fields.value(base).value;
    }
    return fallback;
}


QString existingImageFile(QString reference)
{
    reference=reference.trimmed().replace(QLatin1Char('\\'),QLatin1Char('/'));
    const QString prefix=QStringLiteral("database/reference/");
    if(reference.startsWith(prefix,Qt::CaseInsensitive))
        reference.remove(0,prefix.size());
    if(!reference.startsWith(QStringLiteral("images/"),Qt::CaseInsensitive))
        return QString();
    const QStringList segments=reference.split(QLatin1Char('/'));
    if(segments.contains(QStringLiteral("..")) || segments.contains(QStringLiteral(".")))
        return QString();
    const QString relative=QDir::cleanPath(reference);
    const QString root=QCoreApplication::applicationDirPath()+QStringLiteral("/database/reference");
    const QString canonicalRoot=QFileInfo(root).canonicalFilePath();
    const QFileInfo asset(QDir(root).filePath(relative));
    const QString canonical=asset.canonicalFilePath();
    if(canonicalRoot.isEmpty() || !asset.isFile() ||
       !canonical.startsWith(canonicalRoot+QLatin1Char('/'),Qt::CaseInsensitive))
        return QString();

    static const QSet<QString> imageTypes={
        QStringLiteral("png"),QStringLiteral("svg"),QStringLiteral("jpg"),
        QStringLiteral("jpeg"),QStringLiteral("webp"),QStringLiteral("gif")
    };
    return imageTypes.contains(asset.suffix().toLower())?canonical:QString();
}

// References embedded in a technical record used to appear as inert strings
// (e.g. "images/rave/RCL0193FRE_PDF_346.png"). Link only installed,
// canonicalized local images, and tell the user when a referenced file is
// absent instead of silently displaying a dead path.
QString fieldHtmlWithImages(const QString &value)
{
    static const QRegularExpression imageReference(
        QStringLiteral(R"((?:database/reference/)?images/[A-Za-z0-9_./-]+\.(?:png|svg|jpg|jpeg|webp|gif))"),
        QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatchIterator matches=imageReference.globalMatch(value);
    if(!matches.hasNext())
        return value.toHtmlEscaped();

    QString html;
    int cursor=0;
    while(matches.hasNext()){
        const QRegularExpressionMatch match=matches.next();
        html+=value.mid(cursor,match.capturedStart()-cursor).toHtmlEscaped();
        const QString reference=match.captured(0);
        const QString local=existingImageFile(reference);
        html+=reference.toHtmlEscaped();
        if(!local.isEmpty()){
            const QString url=QUrl::fromLocalFile(local).toString(QUrl::FullyEncoded).toHtmlEscaped();
            html+=QStringLiteral(" — <a href='%1'>%2</a>")
                .arg(url,I18n::text(7363).toHtmlEscaped());
        }else{
            const QString message=I18n::text(2982341);
            html+=QStringLiteral(" — <span class='muted'>%1</span>").arg(message.toHtmlEscaped());
        }
        cursor=match.capturedEnd();
    }
    html+=value.mid(cursor).toHtmlEscaped();
    return html;
}

QString localizedContentTable(const QString &content)
{
    QStringList order;
    const QHash<QString,FieldValue> fields=parseIndexedContent(content,&order);
    if(fields.isEmpty()){
        QString plain=fieldHtmlWithImages(content);
        plain.replace(QStringLiteral("\n"),QStringLiteral("<br>"));
        return QStringLiteral("<div>%1</div>").arg(plain);
    }

    const QString language=activeLanguage();
    QString html=QStringLiteral("<table>");
    QSet<QString> emittedBases;
    for(const QString &field:order){
        if(field==QStringLiteral("id") || field==QStringLiteral("keywords")) continue;

        QString base=field;
        QString suffixLanguage;
        const bool languageVariant=splitLanguageField(field,&base,&suffixLanguage);
        const QString selectedField=localizedFieldName(fields,base,language);
        if(languageVariant && field!=selectedField) continue;
        if(!languageVariant && field!=selectedField) continue;
        if(emittedBases.contains(base)) continue;
        if(!fields.contains(selectedField)) continue;

        const QString value=fields.value(selectedField).value.trimmed();
        if(value.isEmpty()) continue;
        emittedBases.insert(base);
        html+=QStringLiteral("<tr><th>%1</th><td>%2</td></tr>")
                  .arg(translatedFieldLabel(base).toHtmlEscaped(),fieldHtmlWithImages(value));
    }
    html+=QStringLiteral("</table>");
    return html;
}

QString fieldValue(const QString &content,const QString &field)
{
    return parseIndexedContent(content).value(field.toLower()).value;
}

bool isAssetTable(const QString &sourceTable)
{
    return sourceTable==QStringLiteral("wiring_assets") || sourceTable==QStringLiteral("document_assets");
}

QString resourcePath(const QString &content)
{
    const QString relative=fieldValue(content,QStringLiteral("relative_path"));
    if(relative.isEmpty()) return QString();
    const QString clean=QDir::cleanPath(relative).replace(QLatin1Char('\\'),QLatin1Char('/'));
    if(clean==QStringLiteral("..") || clean.startsWith(QStringLiteral("../")) || clean.startsWith(QLatin1Char('/'))) return QString();
    return QCoreApplication::applicationDirPath()+QStringLiteral("/database/reference/")+clean;
}

QString assetHtml(const QString &title,const QString &content,const QString &category,const QString &generation)
{
    const QString path=resourcePath(content);
    const QFileInfo info(path);
    QString subtitle=categoryLabel(category).toHtmlEscaped();
    if(!generation.trimmed().isEmpty()) subtitle+=QStringLiteral(" — MEMS ")+generation.toHtmlEscaped();

    QString html=htmlStyle()+QStringLiteral("<h1>%1</h1><p class='muted'>%2</p>")
        .arg(title.toHtmlEscaped(),subtitle);

    if(path.isEmpty() || !info.exists()){
        html+=localizedContentTable(content);
        return html;
    }

    const QString suffix=info.suffix().toLower();
    const QSet<QString> images={QStringLiteral("svg"),QStringLiteral("png"),QStringLiteral("jpg"),QStringLiteral("jpeg"),QStringLiteral("webp"),QStringLiteral("gif")};
    const QString url=QUrl::fromLocalFile(path).toString().toHtmlEscaped();
    if(images.contains(suffix)){
        html+=QStringLiteral("<div class='resource'><img src='%1'></div>").arg(url);
    }else if(suffix==QStringLiteral("txt") || suffix==QStringLiteral("md") || suffix==QStringLiteral("csv") || suffix==QStringLiteral("xml") || suffix==QStringLiteral("html") || suffix==QStringLiteral("htm")){
        QFile file(path);
        if(file.open(QIODevice::ReadOnly|QIODevice::Text)){
            QByteArray bytes=file.read(1024*1024);
            QString text=QString::fromUtf8(bytes).toHtmlEscaped();
            html+=QStringLiteral("<h2>%1</h2><pre>%2</pre>").arg(I18n::text(7364).toHtmlEscaped(),text);
        }
    }

    html+=QStringLiteral("<p><a href='%1'>%2</a></p>").arg(url,I18n::text(7363).toHtmlEscaped());
    html+=localizedContentTable(content);
    return html;
}

} // namespace

namespace MemsDatabaseContent {

QString localImagePath(const QString &reference)
{
    return existingImageFile(reference);
}

QString localizedTitle(const QString &content,const QString &fallback)
{
    return localizedTitleImpl(content,fallback);
}

QString renderResultHtml(const QString &title,const QString &content,
                         const QString &category,const QString &generation,
                         const QString &sourceTable,const QString &diagrams)
{
    if(isAssetTable(sourceTable))
        return assetHtml(title,content,category,generation);

    QString subtitle=categoryLabel(category).toHtmlEscaped();
    if(!generation.trimmed().isEmpty())
        subtitle+=QStringLiteral(" — MEMS ")+generation.toHtmlEscaped();
    return htmlStyle()+
        QStringLiteral("<h1>%1</h1><p class='muted'>%2</p>%3%4")
          .arg(title.toHtmlEscaped(),subtitle,diagrams,localizedContentTable(content));
}

} // namespace MemsDatabaseContent
