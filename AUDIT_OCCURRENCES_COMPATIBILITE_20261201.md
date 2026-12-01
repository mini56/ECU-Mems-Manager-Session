# Inventaire mécanique de compatibilité — 01/12/2026

Révision inspectée : 929eafbd680eaff1798fe69852492789ff698a0f. Arbre 22239c9934112b347a0209f7e537677f52e32657.

263/263 sources C/C++ (.c, .cpp, .h, .hpp, .inc, .cc), hors répertoire tools, ont été lues, avec contrôle du SHA de chaque blob par rapport à l'arbre. 485 occurrences textuelles relevées (comprennent protections de longueur, conditions documentaires et tests, pas uniquement des bridages). Les scripts/outils, sources de référence Go, ROM non montées, binaires et workflows ne sont pas inclus dans ce compte. Ce relevé est une recherche transversale reproductible par lignes, pas une preuve d'exhaustivité sémantique ou de compatibilité matérielle. Aucun run ou compilation.

# Relevé statique 1–18
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. Les lignes sont celles des fichiers dont le SHA est indiqué. 18/18 fichiers lus ; 0 occurrences.

## aboutbox.cpp
SHA c4c2c3ddc5a6412eca54b2e6c132da7ff4b210da, 53 lignes, 0 occurrences.


## aboutbox.h
SHA d2208e50ac2afb5f31de2a2d766cdbd8ef538be6, 16 lignes, 0 occurrences.


## analogwidgets/abstractmeter.cpp
SHA 51fa3066eaead186f8593431f46b3e625cbcf3a3, 85 lignes, 0 occurrences.


## analogwidgets/abstractmeter.h
SHA dd898139b1c6b8b641952d542470fc0f4d4ae4a1, 134 lignes, 0 occurrences.


## analogwidgets/abstractmeter100.cpp
SHA 20f4e817c5e8550bf14f27bbda51877979db32ec, 85 lignes, 0 occurrences.


## analogwidgets/abstractmeter100.h
SHA 93bf3b2595b4f6ce53b12b5b7a105b348274e96a, 134 lignes, 0 occurrences.


## analogwidgets/abstractmeter900.cpp
SHA 894725771bb24a24bca58aa14fddd34b11adad4f, 85 lignes, 0 occurrences.


## analogwidgets/abstractmeter900.h
SHA d0411807bcf7bf4fdeb4efb80b95546d4b6d8e4e, 134 lignes, 0 occurrences.


## analogwidgets/functions.cpp
SHA d17824f5cae7a1f9312d9eba1259791d9a1ac0b4, 57 lignes, 0 occurrences.


## analogwidgets/functions.h
SHA a6902bf47d330bee3b7ee1aecc0b4eedca8c2bbc, 111 lignes, 0 occurrences.


## analogwidgets/led.cpp
SHA 9ffbb7accf20d5152fc642a03ed5f0c8977e5615, 124 lignes, 0 occurrences.


## analogwidgets/led.h
SHA 58927f43d416c902007fa00ce56b1565b064b930, 79 lignes, 0 occurrences.


## analogwidgets/manometer.cpp
SHA dbddc9d669799e1a8414ffaac897e70fc0090ee0, 220 lignes, 0 occurrences.


## analogwidgets/manometer.h
SHA 6064838d18008b02e9f285751cecffc3103fd2f3, 39 lignes, 0 occurrences.


## analogwidgets/manometer100.cpp
SHA d5ce739a9327512f663e4dc4a351178bfc742051, 220 lignes, 0 occurrences.


## analogwidgets/manometer100.h
SHA 81929a9bb710dd252c757d744f5235f9088a3d09, 39 lignes, 0 occurrences.


## analogwidgets/manometer900.cpp
SHA d86b035a76324eb1cb323391575c23495ac1c79b, 220 lignes, 0 occurrences.


## analogwidgets/manometer900.h
SHA 21f6f2a9b613564b0c6af232987efd676613f4e3, 39 lignes, 0 occurrences.



---

# Relevé statique 19–36
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 21 occurrences.

## analogwidgets/widgetwithbackground.cpp
SHA f9deae90dd0f61400d92b7f8e1da14f644aab620, 72 lignes, 0 occurrences.


## analogwidgets/widgetwithbackground.h
SHA 9fe7b5f74bc983b256bcb5ac772479a12b684453, 81 lignes, 0 occurrences.


## analysistab_impl_part1.inc
SHA 018bba1671c830842148a1155bde5f54831ecef8, 729 lignes, 4 occurrences.
- L563 : `if(poly.size()==1)painter.drawPoint(poly.first());`
- L564 : `else if(poly.size()>1)painter.drawPolyline(poly);`
- L573 : `if(poly.size()==1)painter.drawPoint(poly.first());`
- L574 : `else if(poly.size()>1)painter.drawPolyline(poly);`

## analysistab_impl_part2.inc
SHA c1a74f417d9cc335f016e913a0eb567f18464a7e, 297 lignes, 3 occurrences.
- L42 : `if(m_time.size()<2){drawEmptyMessage(p,plot,I18n::text(6468));return;}`
- L56 : `auto segment=[&](){if(poly.size()==1)p.drawPoint(poly.first());else if(poly.size()>1)p.drawPolyline(poly);poly.clear();};`
- L70 : `if(s>=m_visible.size()||!m_visible[s]||idx>=m_series[s].size())continue;`

## analysistab_impl_part3.inc
SHA d442e98ddb5bd0daaa64aee85da5bfbe7103fda5, 594 lignes, 12 occurrences.
- L206 : `const bool ordinary=!na.identifiedProfile();`
- L222 : `const bool ordinary=!na->identifiedProfile();`
- L229 : `if(row.numbers.size()!=m_columns.size())return;`
- L289 : `const bool partial=family.endsWith(QStringLiteral("80/7D"));`
- L290 : `const bool is3=family==QStringLiteral("MEMS 3");`
- L333 : `if(values.size()!=m_columns.size())return;`
- L349 : `for(auto it=m_stackedCharts.begin();it!=m_stackedCharts.end();++it){int i=it.key();if(i>=0&&i<m_columns.size())it.value()->setData(m_time,m_columns[i]);}`
- L375 : `if(quoted && i+1<line.size() && line.at(i+1)==QLatin1Char('"')){++i;continue;}`
- L396 : `if(quoted && i+1<line.size() && line.at(i+1)==QLatin1Char('"')){`
- L445 : `if(headers.size()>=2)break;`
- L448 : `if(headers.size()<2){`
- L486 : `if(fields.size()<2)continue;`

## analysistab_impl_part4.inc
SHA 9e2287e88f8230df1e0d366e891b09ff0c97c7c0, 116 lignes, 1 occurrences.
- L24 : `if(index<m_columns.size())chart->setData(m_time,m_columns[index]);`

## analysistab.cpp
SHA 11e95aaafe366df2c343cf8f4d4325d04eed8314, 6 lignes, 0 occurrences.


## analysistab.h
SHA 7ffcaa7a5a1a67a942486f44c5e56dfa68d540e1, 186 lignes, 0 occurrences.


## applicationvisualstyle.h
SHA a0b3c6217d5da82521f0b01317edf8edbd64e115, 58 lignes, 0 occurrences.


## captureviewer.cpp
SHA 56705bf96dde8573da5f6764ddc39666580ccc6b, 116 lignes, 0 occurrences.


## captureviewer.h
SHA 57599204a65257e2efe4c8f3e767769e85972c02, 31 lignes, 0 occurrences.


## commonunits.h
SHA 97c5e747d19279f0006f849e59fbee73f13e2c65, 25 lignes, 0 occurrences.


## darkstyle.cpp
SHA e120dbaffbc90ac260b1102c56406bd21978fea1, 448 lignes, 1 occurrences.
- L73 : `if(cards.size()<6) return;`

## database/DatabaseManager.cpp
SHA d82288b5dd741bc74022666eb6a62be8edaa72aa, 863 lignes, 0 occurrences.


## database/DatabaseManager.h
SHA cfa4d43bb6c50426532029bff8ef25197e812e91, 146 lignes, 0 occurrences.


## database/DatabaseManagerStorageSelfTest.cpp
SHA 522317b57c7ad227aec4d90dec41fcc81d6b5fc0, 143 lignes, 0 occurrences.


## database/DatabaseSeed.cpp
SHA 3bee174e8e2fe8d07280372f497db6c5c02ebf9d, 132 lignes, 0 occurrences.


## database/DatabaseSeed.h
SHA ec53133cf34c8d7b4700b61cd6b387e901023b86, 12 lignes, 0 occurrences.



---

# Relevé statique 37–54
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 22 occurrences.

## database/MemsDatabaseBrowser.cpp
SHA 43fd65b6fb8315493af685c6408d6dbb7ffcc9f7, 385 lignes, 0 occurrences.


## database/MemsDatabaseBrowser.h
SHA 1693f87df60765c371c3c10507ea8406f63e9e08, 58 lignes, 0 occurrences.


## database/MemsDatabaseContentSelfTest.cpp
SHA 87eecfdbb2dcb08bad0f52b13f5eda8e4d41bb4d, 127 lignes, 0 occurrences.


## database/MemsDatabaseExplorerV2.cpp
SHA 06a51ec2734eede39fecaf1630cd3e7fc05fd270, 1458 lignes, 3 occurrences.
- L1204 : `if(needle.size()>=2){`
- L1210 : `if(suggestions.size()>=8) break;`
- L1329 : `if(found.size()==1) return found.first();`

## database/MemsDatabaseExplorerV2.h
SHA f777799d743a0f671a364baf88039742701fecca, 11 lignes, 0 occurrences.


## database/MemsDatabaseUniversalAccess.cpp
SHA 88f5509831874b833463d6929646c7d03fc3e087, 355 lignes, 1 occurrences.
- L28 : `return supported.contains(language)?language:QStringLiteral("en");`

## database/MemsDatabaseUniversalAccess.h
SHA f040d733cd1a7cad25b64c09e4d9a8034d976f1f, 19 lignes, 0 occurrences.


## database/MemsDocumentaryEncryptedPack.cpp
SHA 8c5a9415bf61069f1bbc2740eb24837492da726b, 176 lignes, 3 occurrences.
- L36 : `if(keyMaterial.size()!=32)`
- L59 : `if(BCRYPT_SUCCESS(result) && keyObjectLength>0 &&`
- L132 : `if(encoded.size()!=info.size() ||`

## database/MemsDocumentaryEncryptedPack.h
SHA 18577076850886523bdc7367b046f2b4823a366b, 19 lignes, 0 occurrences.


## database/MemsDocumentaryImageViewer.cpp
SHA 026d46f714266dd19074bfba8595f08347243fef, 68 lignes, 0 occurrences.


## database/MemsDocumentaryImageViewer.h
SHA 21fb33f1bcd32feded650f6abbad9a575a96fb96, 16 lignes, 0 occurrences.


## database/MemsDocumentaryLocalInstaller.cpp
SHA 4593cc2b5c0dd32b78f6573dfea4955305a2452b, 427 lignes, 3 occurrences.
- L30 : `return supported.contains(code) ? code : QString();`
- L221 : `if(!input.isFile() || input.isSymLink() || input.size()<4096 ||`
- L262 : `if(code!=QStringLiteral("en") || installedPaths.size()>1 ||`

## database/MemsDocumentaryLocalInstaller.h
SHA 0411160e6510184a97af438fb024b1516946f024, 31 lignes, 0 occurrences.


## database/MemsDocumentaryMultilingualSelfTest.cpp
SHA 7c1746d2d019e429105beb665795bbb37d2b101f, 227 lignes, 0 occurrences.


## database/MemsDocumentaryNativeIntentSelfTest.cpp
SHA a8d8fbbcc458b6938e4973572051fb752edd4a04, 782 lignes, 10 occurrences.
- L252 : `if(!require(direct.size()>=2,"general topic returns both real operations"))return 1;`
- L310 : `if(!require(injectorTopics.size()==2,`
- L319 : `if(!require(allBrakeTopics.size()>=7,`
- L446 : `if(!require(chosen.size()==2,`
- L487 : `if(!require(grouped.size()==2 &&`
- L496 : `if(!require(retained.size()==5,`
- L608 : `if(!require(repeated.size()==2,"grouping keeps distinct entries"))return 1;`
- L646 : `if(!require(terms.size()==1 && terms.first()==component,`
- L652 : `if(!require(relevant.size()==2,`
- L687 : `if(!require(matching.size()==1 && matching.first().toMap().value(`

## database/MemsDocumentaryPackCatalog.cpp
SHA 8263b3335a4292d42809c5d565ba65f35cc7e71f, 155 lignes, 2 occurrences.
- L22 : `return supported.contains(language) ? language : QStringLiteral("fr");`
- L102 : `if (json.size() > 256 * 1024) {`

## database/MemsDocumentaryPackCatalog.h
SHA 3ff0629e96d67745b3c3924687c7e37a62e5bd68, 33 lignes, 0 occurrences.


## database/MemsDocumentaryPackCatalogSelfTest.cpp
SHA 00990dd7830f04fc9e7e633961b5eaef39c4edc1, 128 lignes, 0 occurrences.



---

# Relevé statique 55–72
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 42 occurrences.

## database/MemsDocumentaryRealCorpusSelfTest.cpp
SHA f8c4f685239ec85736d1d67f2805cbb963386e1a, 86 lignes, 0 occurrences.


## database/MemsDocumentaryRealLanguageSelfTest.cpp
SHA 7ba0003a322fa77224323c23e82b047bc9556583, 123 lignes, 1 occurrences.
- L67 : `if(!expect(reader.search(QString(),3,true,language).size()>0,`

## database/MemsDocumentaryRepository.cpp
SHA b32d22dadeba06670677e73e7f15a78a601d8b53, 2223 lignes, 20 occurrences.
- L53 : `if (token.size() < 3 || stop.contains(token))`
- L113 : `if(conversational.contains(token) || token.size()<3)`
- L863 : `if (name.size() >= 5 && input.contains(name))`
- L873 : `if (matched >= 2 || (matched == 1 && terms.size() == 1 &&`
- L881 : `else if (term.size() > 4 && titleN.contains(term))`
- L904 : `if (matched >= 2 || (matched == 1 && terms.size() == 1 &&`
- L950 : `if (result.size() >= maximum)`
- L987 : `else if (term.size() >= 5 && titleN.contains(term))`
- L1011 : `if (matched>=2 || (matched==1 && terms.size()==1`
- L1050 : `if (result.size()>=maximum) break;`
- L1055 : `if (!allowOcrDiscovery || browse || result.size() >= maximum || terms.isEmpty())`
- L1062 : `if (token.size() >= 3 && token.size() <= 40)`
- L1064 : `if (matchTokens.size() >= 4)`
- L1266 : `if(text.size()<4 || text.size()>80 || text!=text.toUpper())`
- L1404 : `return requested.size()>=4 && candidate.startsWith(requested) &&`
- L1526 : `if(excerpt.size()>650 && !terms.isEmpty()){`
- L1549 : `if(excerpts.size()==2)`
- L1596 : `if(terms.size()==1 && words.size()<=2){`
- L1633 : `if(hasConciseTopicHeading && terms.size()==1){`
- L2172 : `if(sections.size()>=maximum)`

## database/MemsDocumentaryRepository.h
SHA 7eee66aa20c1da8de94baa537ab6dfa79b855a5b, 71 lignes, 0 occurrences.


## database/MemsDocumentaryRepositorySelfTest.cpp
SHA 7c572c03c77865a63f0ba864f02959ac65b245f6, 444 lignes, 1 occurrences.
- L369 : `if (!check(overview.size()==238,`

## database/MemsDocumentaryUpdateDialog.cpp
SHA 308942c09a7a85899645ccb8ab96c985f6d301a1, 554 lignes, 5 occurrences.
- L185 : `if (m_manifestBytes.size() + data.size() > kMaxManifestBytes) {`
- L192 : `if (m_reply != reply)`
- L195 : `if (m_manifestBytes.size() + tail.size() <= kMaxManifestBytes)`
- L400 : `if (!m_target || m_target->size() + data.size() > kMaxEncryptedPackBytes) {`
- L426 : `if (m_reply != reply)`

## database/MemsDocumentaryUpdateDialog.h
SHA 8d2833cefdef16123e0e4eadc486426b1f4c5b57, 60 lignes, 0 occurrences.


## database/MemsDocumentaryWindowsTransport.cpp
SHA 78d3229cf4366565e0af668c20d3f12cb4d57688, 345 lignes, 0 occurrences.


## database/MemsDocumentaryWindowsTransport.h
SHA 78990e74d241fa2b064677d0083c5ba4b3e928b1, 31 lignes, 0 occurrences.


## database/MemsGlobalSearchIndex.cpp
SHA 0fd783e07bf0f62ed7b5e001a77606e853c370ad, 890 lignes, 4 occurrences.
- L220 : `if (!term.isEmpty() && term.size() <= 80)`
- L290 : `if (bytes.size() > 128)`
- L850 : `if (!category.trimmed().isEmpty() || rows.size() < 2)`
- L855 : `if (terms.size() != 1)`

## database/MemsGlobalSearchIndex.h
SHA c1e75b090b55dac1678c0e2e79ea3e8cb53d6ecc, 19 lignes, 0 occurrences.


## database/MemsPreparedReference.h
SHA 3cea797516dca0ce4ee741d45ef68562272e8c0f, 63 lignes, 2 occurrences.
- L19 : `return supported.contains(lang)?lang:QStringLiteral("fr");`
- L40 : `return info.isFile() && info.size()>0 && double(info.size())==sizes.value(name).toDouble(-1);`

## database/MemsReferenceDatabase.cpp
SHA f98dc2e6c8b03b1364daf7db0ce3ff4f6759c7b3, 706 lignes, 8 occurrences.
- L126 : `if(inSingleQuote && i+1<sql.size() && sql.at(i+1)==QLatin1Char('\'')){`
- L134 : `if(inDoubleQuote && i+1<sql.size() && sql.at(i+1)==QLatin1Char('"')){`
- L175 : `if(inSingleQuote && i+1<sql.size() && sql.at(i+1)==QLatin1Char('\'')){`
- L185 : `if(inDoubleQuote && i+1<sql.size() && sql.at(i+1)==QLatin1Char('"')){`
- L640 : `if(systemFamily.contains(QStringLiteral("1.9"))) return QStringLiteral("1.9");`
- L641 : `if(systemFamily.contains(QStringLiteral("1.6"))) return QStringLiteral("1.6");`
- L642 : `if(systemFamily.contains(QStringLiteral("1.3"))) return QStringLiteral("1.3");`
- L643 : `if(systemFamily.contains(QStringLiteral("1.2"))) return QStringLiteral("1.2");`

## database/MemsReferenceDatabase.h
SHA cdf6701b18a0c3182f97c33b75ae02bce1b6fd0f, 60 lignes, 0 occurrences.


## database/MemsReferenceLanguageSync.cpp
SHA 5f98fcae52560441499514f5aaedcfce83e2ecee, 80 lignes, 1 occurrences.
- L18 : `return supported.contains(language)?language:QString();`

## database/MemsReferenceLanguageSync.h
SHA 6218cfd6083e012908debcae92cfed362de5528d, 8 lignes, 0 occurrences.


## database/MemsReferencePackageRefresh.cpp
SHA 824c115d96516780e4ba55f1bf5e8242caeb3531, 178 lignes, 0 occurrences.


## database/MemsReferencePackageRefresh.h
SHA 9632b7229f87590af3168dcfe5cb3402ce995933, 16 lignes, 0 occurrences.



---

# Relevé statique 73–90
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 29 occurrences.

## database/MemsReferenceSheetRenderer.h
SHA c0156b2165c7559f3c4bd12f88dccec53a8fde05, 206 lignes, 2 occurrences.
- L49 : `if (usefulFill(fill) && !result.fills.contains(fill, Qt::CaseInsensitive) && result.fills.size() < 2)`
- L102 : `if(used.size()>=3) break;`

## database/MemsSearchSelfTest.cpp
SHA 78dd86966d6ee75d116affd7c246d76d5312b4b2, 273 lignes, 0 occurrences.


## desktopshortcut.cpp
SHA 4443c6ca2085739db7278c839926451db571678c, 79 lignes, 0 occurrences.


## desktopshortcut.h
SHA 5a5f5844a12ff84365cad679d2db023ff9d8ca48, 13 lignes, 0 occurrences.


## diagnosticpanel.cpp
SHA 418dc219d89f1860e4219b758a56f6b1fc9d4d6d, 918 lignes, 13 occurrences.
- L244 : `if(m_naEvidence.identifiedProfile()) { rebuildNa(d); return; }`
- L487 : `if(m_naEvidence.identifiedProfile())return buildNaReport();`
- L604 : `const bool partial=family.endsWith(QStringLiteral("80/7D"));`
- L609 : `if(family.endsWith(QStringLiteral("80/7D"))){`
- L627 : `.arg(family==QStringLiteral("MEMS 3")?QStringLiteral("Codes DTC"):`
- L634 : `QStringLiteral("Connecté"),family==QStringLiteral("MEMS 3")`
- L651 : `addCheck(family==QStringLiteral("MEMS 3")?QStringLiteral("Defauts 18 00"):`
- L655 : `family==QStringLiteral("MEMS 3")`
- L659 : `addCheck(family==QStringLiteral("MEMS 3")?QStringLiteral("DTC MEMS 3"):`
- L665 : `addCheck(family==QStringLiteral("MEMS 3")?QStringLiteral("DTC MEMS 3"):QStringLiteral("Bits de défaut"),`
- L666 : `family==QStringLiteral("MEMS 3")?I18n::text(2974302):QStringLiteral("Aucun bit reconnu"),`
- L682 : `const auto *p=m_naEvidence.identifiedProfile();`
- L738 : `if(!m_naEvidence.qualifiedPair())incomplete=true;`

## diagnosticpanel.h
SHA 7ea01446d9e37842f73775da37a8108b0e9ca40b, 83 lignes, 1 occurrences.
- L33 : `QString naDiagnosticReport() const { return m_coolantFresh.isValid()&&m_coolantFresh.elapsed()<=3000&&m_naEvidence.identifiedProfile()?buildNaReport():QString(); }`

## dialog.h
SHA df6dc74312684470e3447768deadd1251bcc1179, 29 lignes, 0 occurrences.


## ecucommunicationlog.cpp
SHA ff6b12a3890defa0274749f3f21c2de4692261bf, 95 lignes, 0 occurrences.


## ecucommunicationlog.h
SHA e8eb71fdfcc19c6e23ea096812d9c3e293558e63, 16 lignes, 0 occurrences.


## ECUCommunicationLogSelfTest.cpp
SHA 41dade9606953ab5e836e47e607811d00cdbc063, 149 lignes, 4 occurrences.
- L56 : `if(failedAfter.size()!=failedBefore.size()+1)return fail(29,QStringLiteral("Unestablished trace not preserved"));`
- L81 : `if(directory.entryList(QStringList()<<QStringLiteral("*_Connexion_non_etablie*.txt"),QDir::Files).size()!=failedAfter.size()+44)`
- L89 : `if(after.size()!=before.size())`
- L139 : `if(directory.entryList(QStringList()<<QStringLiteral("*Communications_ECU.txt"),QDir::Files).size()!=before.size()+1)`

## ecucommunicationtraceio.h
SHA 594b020ca3733d3bcd21d5c8ddf0fe3ac10e4895, 52 lignes, 0 occurrences.


## ecuidentification.h
SHA 41aac86e4a90e2f0e70e6bdaaec7160235ac925d, 187 lignes, 0 occurrences.


## ecupages.cpp
SHA 9f28135d30ef6eec83fde1be25f10b297b1fbda1, 1271 lignes, 5 occurrences.
- L1022 : `if(evidence->identifiedProfile()){`
- L1028 : `d=Mems16Na::decodeDtcByte(evidence->identifiedProfile(),g,`
- L1032 : `detail=Mems16Na::dtcText(evidence->identifiedProfile(),g,d);`
- L1045 : `if(!evidence->identifiedProfile()&&group<3&&legacy[group]>=0){`
- L1109 : `if(s->identifiedProfile()){`

## ecupages.h
SHA 6320ec168f193c00be51be3fe72761b396375588, 15 lignes, 0 occurrences.


## ecureconnectpolicy.h
SHA 8dbad063fe2f023e9955c108125ca08cb43c5dda, 88 lignes, 0 occurrences.


## expert/ExpertEngine.cpp
SHA d390204ffad236771615d041601b0a9962c9adf1, 352 lignes, 2 occurrences.
- L142 : `if (points.size() >= 2) {`
- L282 : `if (m_samples.size() < qMax(1, rule.minimumSamples))`

## expert/ExpertEngine.h
SHA 97c23f02986fbbb0d920fea702d4b99ade73b197, 46 lignes, 0 occurrences.


## expert/ExpertEngineSelfTest.cpp
SHA d90df2ade55dde0ed0c51135d0a800da34adbd5f, 185 lignes, 2 occurrences.
- L143 : `if (result.contextFacts.size() != 1 || result.contextFacts.first().factKey != QStringLiteral("fact_1")) {`
- L147 : `if (result.hypotheses.size() != 2) {`


---

# Relevé statique 91–108
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 32 occurrences.

## expert/ExpertKnowledgeReader.cpp
SHA bfa1ebec38c3ec281dae503ae2a0aefd75f7f6d2, 624 lignes, 0 occurrences.


## expert/ExpertKnowledgeReader.h
SHA 34b1f84bf23989d2f0ebbb3b22da1053f5ade05a, 49 lignes, 0 occurrences.


## expert/ExpertReferenceIntegrationSelfTest.cpp
SHA 031aeac4f1eb2f48a42e03abb3526a1985020676, 206 lignes, 0 occurrences.


## expert/ExpertRuntimeDatabase.cpp
SHA 13090d133e5ac0aa5929dd2274e8fa99130ef625, 499 lignes, 5 occurrences.
- L82 : `if (inSingleQuote && i + 1 < sql.size() && sql.at(i + 1) == QLatin1Char('\'')) {`
- L90 : `if (inDoubleQuote && i + 1 < sql.size() && sql.at(i + 1) == QLatin1Char('"')) {`
- L144 : `if (inSingleQuote && i + 1 < sql.size() && sql.at(i + 1) == QLatin1Char('\'')) {`
- L155 : `if (inDoubleQuote && i + 1 < sql.size() && sql.at(i + 1) == QLatin1Char('"')) {`
- L451 : `if (packagedInfo.exists() && packagedInfo.isFile() && packagedInfo.size() > 0) {`

## expert/ExpertRuntimeDatabase.h
SHA abee1de23573672509c89786eaf442ea6c97f87a, 27 lignes, 0 occurrences.


## expert/ExpertRuntimeDatabaseSelfTest.cpp
SHA 93c4e85ec8dba490b3e7fe08a5323b4a93eeb0a5, 83 lignes, 1 occurrences.
- L25 : `if (!file.exists() || !file.isFile() || file.size() <= 0) {`

## expert/ExpertTypes.h
SHA c52db1ab5f64e8f2751e8f3e67b1af744a910c5a, 101 lignes, 0 occurrences.


## expert/IaMemsConversationRouting.h
SHA 04291eb2b5dbf57855c8786b2f18f4e081211705, 415 lignes, 1 occurrences.
- L36 : `if(words.size()!=1)`

## expert/IaMemsDiagramCatalog.cpp
SHA 2382145833ca9eb48b5063f5115211782387fe24, 530 lignes, 4 occurrences.
- L85 : `if (word.size() < 2 || ignored.contains(word))`
- L157 : `if (normalizedExpected.size() != 64)`
- L171 : `if (terms.size() != 1)`
- L498 : `if (term.size() < 3 || numeric)`

## expert/IaMemsDiagramCatalog.h
SHA 7a86380047a4c5112ab6583921ca7b5c1ec59059, 32 lignes, 0 occurrences.


## expert/IaMemsDiagramSelfTest.cpp
SHA 0133a52c51566a833499a4262520e1d74f0b1dfa, 338 lignes, 0 occurrences.


## expert/IaMemsDocumentaryPipeline.cpp
SHA 1108a234cdc119b83867715ff0570adb9d678051, 789 lignes, 12 occurrences.
- L105 : `if (word.size() < 3 || stop.contains(word))`
- L115 : `if (qAbs(a.size() - b.size()) > limit)`
- L138 : `if (term.size() < 5)`
- L142 : `if (word.size() < 4)`
- L154 : `if (label.size() > 120)`
- L271 : `if (terms.size() >= 2 && matches * 2 < terms.size())`
- L318 : `if (ranked.size() > maximum)`
- L631 : `if (children.size() == 1) {`
- L635 : `if (children.size() >= 2) {`
- L687 : `if (terms.size() == 1 && choices.first().entityKind == QStringLiteral("section")) {`
- L689 : `if (children.size() == 1) {`
- L693 : `if (children.size() >= 2) {`

## expert/IaMemsDocumentaryPipeline.h
SHA a5c2524c55f0109a944117cc7d84f05a1ff3067f, 15 lignes, 0 occurrences.


## expert/IaMemsEcuReferenceRouting.h
SHA bab438548d604bbf847be413d3f0520523e46c23, 211 lignes, 2 occurrences.
- L63 : `if(words.size()<2 || words.size()>12)`
- L180 : `if(fitments.size()>5)`

## expert/IaMemsEcuReferenceRoutingSelfTest.cpp
SHA a0f4c9130e48df02803e776bfcb99a207540cb18, 134 lignes, 0 occurrences.


## expert/IaMemsLibraryBridge.cpp
SHA 5f3daa2c34c5bda5eded98c98e1c4b2e94491156, 624 lignes, 7 occurrences.
- L128 : `if (value.size() >= 2 && !clean.contains(value, Qt::CaseInsensitive) && clean.size() < 10)`
- L138 : `if (clean.size() >= 3)`
- L140 : `if (clean.size() >= 2)`
- L144 : `if (clean.size() >= 3)`
- L460 : `if (left.rows.size() != right.rows.size())`
- L461 : `return left.rows.size() > right.rows.size();`
- L604 : `if (evidence.size() >= 6)`

## expert/IaMemsLibraryBridge.h
SHA e141bf7103a59831dd1126642f5875c0a26b0dcb, 25 lignes, 0 occurrences.


## expert/IaMemsLibraryBridgeSelfTest.cpp
SHA 2a832a6ae6745e22ac4fa81b19e2e906a53ae767, 213 lignes, 0 occurrences.



---

# Relevé statique 109–126
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 63 occurrences.

## expert/IaMemsLibraryIntegration.cpp
SHA 6c58aca921f681d97ebe5557cc13ee337427b09c, 1275 lignes, 15 occurrences.
- L31 : `if (!clean.isEmpty() && !terms.contains(clean) && terms.size() < 12)`
- L51 : `if (word.size() >= 3 && !stop.contains(word))`
- L53 : `if (terms.size() >= 7)`
- L219 : `if (word.size() >= term.size() && word.startsWith(term)`
- L222 : `if (term.size() >= 4 && word.size() >= 4`
- L246 : `if (!label.isEmpty() && label.size() > 1 && label == label.toUpper()) {`
- L492 : `if (output.size() <= 1)`
- L597 : `if (result.size() > maximum)`
- L631 : `if (terms.size() == 1 && looseTermMatch(topic, terms.first()))`
- L653 : `if (unique.size() >= maximum)`
- L951 : `if(facts.size()>=5)break;`
- L953 : `if(facts.size()>=5)break;`
- L1044 : `if (!operation.isEmpty() && matchingOperationChoices.size() == 1) {`
- L1186 : `if (choices.size() >= 2) {`
- L1201 : `if (choices.size() == 1) {`

## expert/IaMemsNaContext.h
SHA 246639750eb685581da045018812b973d81f0a00, 215 lignes, 2 occurrences.
- L116 : `if(na.identifiedProfile()&&na.identifiedProfile()->repeatedThrottleReference)out<<I18n::text(29042);`
- L139 : `const auto *p=na.identifiedProfile();`

## expert/IaMemsService.cpp
SHA 7901c807b2e1d9b089733c737151980e153538ce, 1467 lignes, 29 occurrences.
- L70 : `if (tokenTerms.contains(term) || term.size() <= 3)`
- L121 : `if (!term.isEmpty() && !terms.contains(term) && terms.size() < 12)`
- L143 : `if (word.size() < 3 || stopWords.contains(word))`
- L146 : `if (result.size() >= 7)`
- L486 : `if(const auto *profile=m_naEvidence.identifiedProfile()){`
- L503 : `if(!m_naEvidence.identifiedProfile())return;`
- L519 : `const auto *profile=na.identifiedProfile();`
- L521 : `const bool changed=m_naEvidence.identifiedProfile()!=profile || m_naEvidence.identity()!=na.identity();`
- L540 : `if(m_naHistory.size()>kMaximumSamples)m_naHistory.removeFirst();`
- L550 : `const auto *actual=m_naEvidence.identifiedProfile();`
- L572 : `lines<<I18n::text(29049)+QStringLiteral(" : ")+QString::fromLatin1(m_naEvidence.identifiedProfile()->firmware);`
- L644 : `if(!m_structuredFamily.endsWith(QStringLiteral("80/7D")))return;`
- L654 : `const bool partial=family==QStringLiteral("ROSCO 80/7D")||family==QStringLiteral("MEMS 1.9 80/7D");`
- L655 : `if(!partial&&family!=QStringLiteral("MEMS 2J")&&family!=QStringLiteral("MEMS 3"))return;`
- L657 : `if(m_structuredFamily!=family){`
- L663 : `context.family=partial?(family==QStringLiteral("MEMS 1.9 80/7D")?QStringLiteral("1.9"):QString()):`
- L664 : `family==QStringLiteral("MEMS 2J")?QStringLiteral("2J"):QStringLiteral("3");`
- L685 : `if(m_structuredHistory.size()>kMaximumSamples)m_structuredHistory.removeFirst();`
- L701 : `if((asks2J&&m_structuredFamily!=QStringLiteral("MEMS 2J"))||`
- L702 : `(asks3&&m_structuredFamily!=QStringLiteral("MEMS 3")))return QString();`
- L773 : `if(lines.size()==1)lines<<I18n::text(29000);`
- L787 : `if(m_injectionHistory.size()>kMaximumSamples)m_injectionHistory.removeFirst();`
- L829 : `if(m_naEvidence.identifiedProfile())return;`
- L834 : `if (m_history.size() > kMaximumSamples)`
- L935 : `if(context.family!=m_context.family)context.firmware.clear();`
- L1166 : `if (m_history.size() < 2)`
- L1326 : `&& fact.family.compare(searchContext.family, Qt::CaseInsensitive) == 0)`
- L1329 : `&& fact.firmware.compare(searchContext.firmware, Qt::CaseInsensitive) == 0)`
- L1333 : `if (topic.size() >= 3 && questionText.contains(topic))`

## expert/IaMemsService.h
SHA c879f8aa49e2aefe31f711849ecb812d9c83b52e, 101 lignes, 0 occurrences.


## expert/IaResponseLogic.h
SHA ea0c609ba4e09d17ded36db043f155952d5a9558, 462 lignes, 0 occurrences.


## expert/IaResponseLogicTest.cpp
SHA 8677c8392e78eea9ec735db4dd7b0e44c29b1319, 271 lignes, 0 occurrences.


## expert/LocalAiClient.cpp
SHA 79b500a9c16b95095cada392e5bd5a239f901e2d, 924 lignes, 2 occurrences.
- L57 : `if (!supported.contains(code))`
- L436 : `if (conversation.size() > kMaximumTurns)`

## expert/LocalAiClient.h
SHA 06bc92c392c0b4ae2c61dd5e5dde7de6cb94e7db, 66 lignes, 0 occurrences.


## expert/LocalAiOnnxSelfTest.cpp
SHA ae444209a060cb6c39fcb81b347e856f4c037570, 195 lignes, 0 occurrences.


## helpviewer.cpp
SHA 24713c3524d95e02f0f49dda31d23849df25ac4f, 354 lignes, 0 occurrences.


## helpviewer.h
SHA 3bb5e82912d445ccd920499ef2d8a7f32a6904ea, 39 lignes, 0 occurrences.


## i18n.cpp
SHA 03fa6b3a7153836ddf39705e2194ddcd3490eff8, 214 lignes, 1 occurrences.
- L122 : `if (value.size() < 2 || value.at(0).unicode() != 64) return QString();`

## i18n.h
SHA e0aa21ccbdb52e254034e44b04ba65948f21fda1, 43 lignes, 0 occurrences.


## iamemstab.cpp
SHA ce7279e1ac66c28f62520a9bd4250381e2b4274c, 879 lignes, 5 occurrences.
- L60 : `if (text.size() >= 8 && text.size() % 2 == 0) {`
- L513 : `if (inductions.size() == 1) {`
- L798 : `if(m_mems->ecuFamily()==MemsEcuFamily::Mems2J||m_mems->ecuFamily()==MemsEcuFamily::Mems3)return;`
- L803 : `if (!data || na.identifiedProfile())`
- L852 : `if(MemsExtendedDtc::dtc2Known(firmware)&&dtc2.status!=MemsExtendedDtc::Status::Missing&&dtc2.raw!=255)`

## iamemstab.h
SHA 9d0f05d1e60e6db5275b8e007ad8c89d835d287e, 80 lignes, 0 occurrences.


## injection_mode4_rpm_profile.h
SHA 2113fe30b202c346f9f041ede50abb870200ae84, 46 lignes, 1 occurrences.
- L33 : `if (entry.family==family && std::strcmp(entry.firmware,sessionFirmware)==0)`

## injection_state_gauge_scale.h
SHA 20e65829b452f8fc4a5998e2401ded5c551aad66, 26 lignes, 0 occurrences.


## injectionramtest.cpp
SHA 693571dbae053684bfe5fd80adcc364b34c9633d, 1228 lignes, 8 occurrences.
- L72 : `if (response.size() == 2)`
- L75 : `if (response.size() == 3)`
- L117 : `return Mems80Reply::decode(reinterpret_cast<const std::uint8_t*>(response.constData()),`
- L123 : `if (response.size() == 1)`
- L126 : `if (response.size() == 2)`
- L135 : `return MemsMode4Reply::decode(reinterpret_cast<const std::uint8_t*>(response.constData()),`
- L267 : `if(ecuFamily()!=MemsEcuFamily::Rosco13_16||`
- L359 : `if (write(fd, request.constData(), size_t(request.size())) != requested)`


---

# Relevé statique 127–144
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 28 occurrences.

## injectionramtestlogger.cpp
SHA f566bad264e7d4b33aa0297f2ad240c60b115f5c, 111 lignes, 0 occurrences.


## injectionramtestlogger.h
SHA 022b7aca39bbfa56eac1ca1a64f187cb39b6b298, 23 lignes, 0 occurrences.


## InjectionRamTestLoggerSelfTest.cpp
SHA 9985b85f3c3ed47dbfafe0dc08f1a16deb86639d, 58 lignes, 0 occurrences.


## injectionramtestui.h
SHA 83dd423266e684c1b5d02854bb57c68193dc7afe, 10 lignes, 0 occurrences.


## injectionrapidplan.h
SHA 13242b70dc04e15214ae56ccd7b7f4639bddd790, 18 lignes, 0 occurrences.


## legacyhotidle.h
SHA 15688e34e9af349b4db22b4a8d0e0423915c0ef2, 9 lignes, 0 occurrences.


## librosco-x64/abi_selftest.c
SHA 5d7630016ff98ed1e55d6768a04ccc60b3d280da, 121 lignes, 0 occurrences.


## librosco-x64/protocol.c
SHA c9f033e9ca047e47a314e86892488c49cac2352e, 505 lignes, 0 occurrences.


## librosco-x64/rosco.h
SHA aed62f70f02cbfb6722b1d55258345fa3171980c, 298 lignes, 0 occurrences.


## librosco-x64/setup.c
SHA be2962da3b98a64c0dcc79d1a7d62cace898a80a, 141 lignes, 0 occurrences.


## logger.cpp
SHA 960076f29954fb8094482a18c20ca42d25fee923, 426 lignes, 17 occurrences.
- L55 : `m_recording=na.partialPair()?openStructuredSegment(MemsPartial::logName(family==MemsEcuFamily::Mems19)):`
- L56 : `family==MemsEcuFamily::Mems2J||family==MemsEcuFamily::Mems3`
- L57 : `?openStructuredSegment(family==MemsEcuFamily::Mems3?QStringLiteral("MEMS3"):QStringLiteral("MEMS2J"))`
- L73 : `const auto *profile=na.identifiedProfile();`
- L104 : `if(family.endsWith(QStringLiteral("_PARTIAL")))return MemsPartial::keys();`
- L105 : `if(family==QStringLiteral("MEMS3"))`
- L125 : `if(!family.endsWith(QStringLiteral("_PARTIAL")))m_logFileStream<<",_faults_current,_faults_complete";`
- L137 : `if(!m_logFile.isOpen()||m_structuredFamily!=family){`
- L146 : `const auto now=family.endsWith(QStringLiteral("_PARTIAL"))`
- L151 : `if(!family.endsWith(QStringLiteral("_PARTIAL")))`
- L163 : `if(na.identifiedProfile()||family==MemsEcuFamily::Rosco13_16||family==MemsEcuFamily::Mems19)return openNaSegment(na);`
- L313 : `if(family==MemsEcuFamily::Mems2J||family==MemsEcuFamily::Mems3){`
- L314 : `logStructuredData(m_mems->mems2jValues(),family==MemsEcuFamily::Mems3?QStringLiteral("MEMS3"):QStringLiteral("MEMS2J"));return;`
- L323 : `if(na.partialPair())return logStructuredData(MemsPartial::values(na),MemsPartial::logName(m_mems->ecuFamily()==MemsEcuFamily::Mems19));`
- L325 : `const auto *profile=na.identifiedProfile();`
- L327 : `const bool ordinary=!profile&&(family==MemsEcuFamily::Rosco13_16||family==MemsEcuFamily::Mems19);`
- L331 : `if(!m_logFile.isOpen()||!m_structuredFamily.isEmpty()||ordinary!=m_ordinarySchema||firmware!=m_naFirmware||identity!=m_naIdentity) {`

## logger.h
SHA f31ca771fc85b53661d93072395836b5bb97710c, 49 lignes, 0 occurrences.


## lucas5asplipmonitor_test.cpp
SHA 07bc51461d4dcd3e7cd51e8782f3b27ec453fd87, 31 lignes, 1 occurrences.
- L18 : `if(changed.size()!=2 || changed.at(0)!=2 || changed.at(1)!=4 ||`

## lucas5asplipmonitor.h
SHA 47610217e332479ebb605810e5b64d53c7ebaf22, 54 lignes, 0 occurrences.


## lucas5asprotocol_test.cpp
SHA 6e80690ce7e42a4a6c90802309515492eacaa5f9, 196 lignes, 0 occurrences.


## lucas5asprotocol.h
SHA 5af10c557ddbc9f44d981fdf7088ed5ccee86c06, 196 lignes, 6 occurrences.
- L94 : `return data.indexOf(normalWakeReply()) >= 0;`
- L136 : `if(!out || packet.size() < 2 || packet.size() > kMaxDocumentedPacketBytes)`
- L138 : `if(octet(packet,0) != packet.size())`
- L146 : `if(packet.size() > 19){`
- L150 : `if(packet.size() > 22)`
- L152 : `if(packet.size() > 35){`

## lucas5asreader.h
SHA 469ff534b564c85e5986bede2822103a661acf68, 397 lignes, 2 occurrences.
- L214 : `if(wake.size()>48)`
- L240 : `if(m_received.size()>256)return false;`

## main.cpp
SHA 383782b37520775b0db7877c099dda6c1e5c4b4d, 603 lignes, 2 occurrences.
- L328 : `if(args.size()!=4)return 20;`
- L586 : `if(marker.write(payload)==payload.size())marker.commit();`


---

# Relevé statique 145–162
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 60 occurrences.

## mainwindow.cpp
SHA ba037bd9324bd147061af74d713250eec2e5c7ef, 3771 lignes, 30 occurrences.
- L1061 : `if(id.size()!=4)return;`
- L1306 : `if(!frame.bytes||!frame.size||frame.bytes[0]!=frame.size)continue;`
- L1362 : `if (m_mems->ecuFamily()==MemsEcuFamily::Mems2J ||`
- L1541 : `if(!m_logger->logStructuredData(values,family==QStringLiteral("MEMS 3")?QStringLiteral("MEMS3"):QStringLiteral("MEMS2J"))){`
- L1590 : `if(!naEvidence.identifiedProfile()&&MemsExtendedDtc::short13(naEvidence.firmwareName().c_str())&&b.size()==14){`
- L1600 : `setPartialLamp(m_ui->m_LambdaSensor,MemsPartial::lambdaFault(b,naEvidence.identifiedProfile()!=nullptr));`
- L1605 : `const bool learnQualified=naEvidence.identifiedProfile()||Mems220::profile19(naEvidence);`
- L1612 : `if(MemsPartial::recordedIacMinimum(a,naEvidence.identifiedProfile()!=nullptr))emit IACMinOnce();`
- L1614 : `m_ui->m_throttle_pos->setValue(round(Mems219::throttleVoltagePercent(a[9],naEvidence.identifiedProfile()!=nullptr)));`
- L1615 : `if(a.size()>18){`
- L1669 : `if(!(n.startsWith(QStringLiteral("m_80_"))||n.startsWith(QStringLiteral("m_7D_")))||n.size()!=7)continue;`
- L1691 : `if(MemsPartial::present(a,9))m_ui->r_80_09->setText(QString::number(Mems219::throttleVoltage(a[9],naEvidence.identifiedProfile()!=nullptr),'f',2)+QStringLiteral(" V"));`
- L1720 : `const bool naIdentified=naEvidence.identifiedProfile()!=nullptr;`
- L1726 : `QByteArray(naEvidence.identifiedProfile()->firmware,8)+`
- L1790 : `if(m_mems->ecuFamily()==MemsEcuFamily::Rosco13_16) {`
- L1796 : `I18n::text(29049)+QStringLiteral(" : ")+QString::fromLatin1(naEvidence.identifiedProfile()->firmware)+`
- L1840 : `if(short13Dtc2&&i<2)continue; // stable labels even when fault is absent`
- L1962 : `if(!naIdentified&&!Mems220::profile19(naEvidence)){`
- L2128 : `injectionProfile && (!naIdentified || !naEvidence.identifiedProfile()->alternateTransmission));`
- L2130 : `if(injectionProfile) {`
- L2161 : `if(MemsExtendedDtc::short13(naEvidence.firmwareName().c_str())){`
- L2618 : `if(family==MemsEcuFamily::Mems19)`
- L2620 : `else if(family==MemsEcuFamily::Rosco13_16)`
- L2623 : `else if(family==MemsEcuFamily::Mems2J)`
- L2625 : `else if(family==MemsEcuFamily::Mems3)`
- L2627 : `const bool roscoCommands=family==MemsEcuFamily::Rosco13_16 ||`
- L2628 : `family==MemsEcuFamily::Mems19;`
- L3158 : `if(m_mems->ecuFamily()==MemsEcuFamily::Mems2J||m_mems->ecuFamily()==MemsEcuFamily::Mems3){`
- L3579 : `const Profile *p=na.identifiedProfile();`
- L3668 : `m_ui->m_engineerrorLabel->setToolTip(na.qualifiedPair()?I18n::text(29021):I18n::text(29048));`

## mainwindow.h
SHA a874b12cbf5857815db9d24fdd0e225967374847, 347 lignes, 0 occurrences.


## mappedinjection_helpers.inc
SHA cd67cc5ec1b092b1bda0c7137b5f97efcbd3ff7d, 355 lignes, 7 occurrences.
- L8 : `if (response.size() == 2)`
- L10 : `if (response.size() == 3)`
- L34 : `if (response.size() == 1)`
- L36 : `if (response.size() == 2)`
- L50 : `return MemsMode4Reply::decode(reinterpret_cast<const std::uint8_t*>(response.constData()),`
- L229 : `if (response.size() == expected)`
- L264 : `if (response.size() == expected)`

## mappedinjection_maps.inc
SHA d345344050435b6619e652d7a8d424873ffa4d59, 107 lignes, 0 occurrences.


## mappedinjection_profiles_extra.inc
SHA 013e69f1529fa3625d765927dee15e42d26ebfa3, 249 lignes, 1 occurrences.
- L17 : `if (validatedInjectionProfileForFirmwareExisting(firmware, profile))`

## mappedinjection_profiles_mems13.inc
SHA fa209617056d91ddf72edf83ec10d21b4cb120ca, 60 lignes, 1 occurrences.
- L19 : `if (validatedInjectionProfileForFirmware16(firmware, profile))`

## mappedinjection_profiles_mems19_batch5.inc
SHA 7ab77a015aa18c03bdcdd4f438c398396ef29dbd, 54 lignes, 1 occurrences.
- L9 : `if (validatedInjectionProfileForFirmwareMems19B4(firmware, profile)) return true;`

## mappedinjection_profiles_mems19_batch6.inc
SHA 7d59d0cd27cb0e6a952713f4563c7381b439e12d, 55 lignes, 1 occurrences.
- L10 : `if (validatedInjectionProfileForFirmwareMems19B5(firmware, profile)) return true;`

## mappedinjection_profiles_mems19_batch7.inc
SHA 34f6e7b81f9943cdd4d4c35f8c654731754c7e6f, 43 lignes, 1 occurrences.
- L10 : `if (validatedInjectionProfileForFirmwareMems19B6(firmware, profile)) return true;`

## mappedinjection_profiles_mems19_tbp7f015.inc
SHA 921179fed6892e5bf3c59a45e67dc7a036dd4644, 25 lignes, 1 occurrences.
- L12 : `if (validatedInjectionProfileForFirmwareMems19B7(firmware, profile)) return true;`

## mappedinjection_profiles_mems19.inc
SHA 0771a9b5234dc94c67c47663b27b43360badeff7, 128 lignes, 1 occurrences.
- L10 : `if (validatedInjectionProfileForFirmware13(firmware, profile)) return true;`

## mappedinjection_profiles_turbo.inc
SHA 6a05a61c81aec850696fe43eca92a13cb645f040, 42 lignes, 1 occurrences.
- L19 : `if (validatedInjectionProfileForFirmwareNa(firmware, profile))`

## mappedinjection_profiles.inc
SHA 501076bc8ae73db7a003e6426e99cf902bdd9475, 498 lignes, 0 occurrences.


## mappedinjection_runtime_part1.inc
SHA 73464caec174d477759a1aed121da5025b9b6f87, 115 lignes, 1 occurrences.
- L74 : `if(m_time.size()<2||m_values.size()<2){p.setPen(darkTheme?QColor("#8a93a6"):QColor("#475564"));p.drawText(plot,Qt::AlignCenter,I18n::text(6440));return;}`

## mappedinjection_runtime_part2.inc
SHA 733e14ab170910423d47405848bf634aae616454, 286 lignes, 5 occurrences.
- L9 : `if(m_firmwareId!=firmware||m_baseAddr!=baseAddr||m_transientAddr!=transientAddr||m_counterAddr!=counterAddr){`
- L179 : `if(family==MemsEcuFamily::Mems2J||family==MemsEcuFamily::Mems3){`
- L181 : `family==MemsEcuFamily::Mems3?QStringLiteral("MEMS 3"):QStringLiteral("MEMS 2J"));`
- L188 : `m_analysis->appendStructuredDiagnosticData(values,MemsPartial::name(family==MemsEcuFamily::Mems19));`
- L281 : `m_analysis->setInjectionRamReadAvailable(m_ecuConnected&&(family==MemsEcuFamily::Rosco13_16||family==MemsEcuFamily::Mems19),QString());`

## mappedinjection_runtime_part3.inc
SHA e9ff350b52e18658752a296593ba273b01ae5876, 117 lignes, 1 occurrences.
- L110 : `(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)||`

## mappedinjection_runtime_part4.inc
SHA 611ee9dacfb8380b36b1d617d733f18fbbf2ba3e, 386 lignes, 8 occurrences.
- L23 : `const bool mems13ConditionalRead=(firmwareId==QStringLiteral("KBE6R003")||firmwareId==QStringLiteral("MGE7R002"));`
- L31 : `const bool mems19Tbp7f015ScheduledRead=(firmwareId==QStringLiteral("TBP7F015")&&`
- L42 : `MappedSerialContext transport(&m_memsinfo,family==MemsEcuFamily::Mems19&&m_kline19LocalEcho,`
- L43 : `family==MemsEcuFamily::Mems19);`
- L237 : `(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)||`
- L272 : `(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)||`
- L293 : `MappedSerialContext transport(&m_memsinfo,family==MemsEcuFamily::Mems19&&m_kline19LocalEcho,true);`
- L339 : `const bool stateWord=firmware==QStringLiteral("KBE6R003")||firmware==QStringLiteral("MGE7R002");`

## mappedinjection_runtime.inc
SHA c5a3ef5f03daae7bc78dcb470c1ea98d0ff723e0, 5 lignes, 0 occurrences.



---

# Relevé statique 163–180
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 45 occurrences.

## mappedinjection.cpp
SHA 9c5ded803609f1dea396e23bede46bcf96e60837, 95 lignes, 1 occurrences.
- L82 : `if(!validatedInjectionProfileForFirmware(firmware,&p))return false;`

## mems_mode4_word_reply.h
SHA 50ddd66a6eb665c7a77ead2e37d58c950f7c0aed, 14 lignes, 1 occurrences.
- L8 : `if(!bytes||!value||size!=payload+2u||bytes[0]!=command||`

## mems_partial_state.h
SHA fef23c33e2ab1cd56b4ab7cbb22026e412d711b5, 60 lignes, 5 occurrences.
- L14 : `if(packet.empty()||packet[0]!=packet.size()||index>=packet.size())return Lamp::Unknown;`
- L15 : `return ((packet[index]>=threshold)!=inverse)?Lamp::On:Lamp::Off;`
- L23 : `return !p.empty()&&p[0]==p.size()&&i<p.size();`
- L45 : `if(p.empty()||p[0]!=p.size()||off>=p.size())return {};`
- L47 : `if(s.identifiedProfile()||group<2){`

## mems_partial_values.h
SHA 7ef4ad4f4393567420a2126322cfc9ebf26e6802, 75 lignes, 2 occurrences.
- L33 : `if(present(b,2))add("throttle_deg",b[2],throttleDegrees(b[2],s.identifiedProfile()!=nullptr));`
- L61 : `if(!s.identifiedProfile()&&g>=2)`

## mems_raw_decode.h
SHA 516a7b333af15ddb3fa0de98811ed3d6c61a5f26, 107 lignes, 0 occurrences.


## mems_sample_availability.h
SHA 745d29b273e89860239eb1395906316927d0d2ec, 11 lignes, 0 occurrences.


## mems_structured_display.h
SHA 0c5a63795ef2768f867f8296b807b195ae87eccc, 64 lignes, 0 occurrences.


## mems_structured_sample_qt.h
SHA c2064b9f2c4bebeade4dfb872ee39e070fe82acd, 34 lignes, 0 occurrences.


## mems_structured_sample.h
SHA 230106bf0ad37d513cef84b03b49e541593bdb1c, 18 lignes, 0 occurrences.


## mems16na_analysis.h
SHA a485f327a2c35a9614958f690a11417f45fab0c7, 285 lignes, 9 occurrences.
- L45 : `if(s.identifiedProfile()&&recorded==QStringLiteral("unverified"))`
- L126 : `const auto detail=!s.identifiedProfile()&&i>=2&&d.availability!=Availability::Missing?`
- L127 : `MemsExtendedDtc::text(&s,i,d.raw):dtcText(s.identifiedProfile(),dtcGroup(i),d);`
- L142 : `if(stored.size()!=int(fields.size())||stored.value(1)!=QStringLiteral("0")||`
- L252 : `if(text.size()!=bytes*2)return {};`
- L255 : `if(raw.size()!=bytes||raw.toHex().toUpper()!=ascii.toUpper())return {};`
- L265 : `if(id.size()!=4)return s;`
- L268 : `observe(s,0xd0,id);if(name.size()==8)observe(s,0xd1,name+id);`
- L276 : `if(frame80.size()<30||frame80.size()>510||frame80.size()%2||`

## mems16na_decoder.h
SHA 71bbd3dfa141475ca85a5ec9c4de4b14b2c54732, 247 lignes, 3 occurrences.
- L74 : `return f.bytes && f.size==expected && f.bytes[0]==expected;`
- L139 : `auto present=[](Frame f,unsigned i){return f.bytes&&f.size>i&&f.bytes[0]==f.size;};`
- L241 : `if(!f.bytes||f.size<=offset||f.bytes[0]!=f.size)`

## mems16na_live_trace.h
SHA 55b4994141171c33900084eb0a9cd13d6d331310, 86 lignes, 9 occurrences.
- L10 : `if(trace.empty() || trace.size()>8192 || trace.back()!='\n') return false;`
- L27 : `if(token.size()!=2 || token.find_first_not_of("0123456789ABCDEFabcdef")!=std::string::npos)return false;`
- L32 : `if(bytes.size()!=1 || phase>=2 || bytes[0]!=(phase==0?0x80:0x7D))return false;`
- L53 : `if(trace.empty()||trace.size()>8192||trace.back()!='\n')return false;`
- L63 : `while(words>>token){if(token.size()!=2||token.find_first_not_of("0123456789ABCDEFabcdef")!=std::string::npos)return false;bytes.push_back(static_cast<std::uint8_t>(std::stoul(token,nullptr,16)));}`
- L65 : `if(direction=="TX"){if(phase>=2||bytes.size()!=1||bytes[0]!=(phase==0?0x80:0x7D))return false;++phase;}`
- L73 : `if(rx[i].size()<=prefix||rx[i][0]!=cmd||(localEcho&&rx[i][1]!=cmd)||rx[i][prefix]!=rx[i].size()-prefix)return false;`
- L78 : `if(rx[0].size()<15||rx[1].size()<14||`
- L82 : `if(v.first<rx[1].size()&&rx[1][v.first]!=v.second)return false;`

## mems16na_log_schema.h
SHA 9b1ac6a61761078479147d59eec368494a4a726a, 164 lignes, 1 occurrences.
- L42 : `const auto has=[](Frame frame,unsigned i){return frame.bytes&&frame.size>i&&frame.bytes[0]==frame.size;};`

## mems16na_presentation.h
SHA 1c402d95e454dcf08dcab546ca7e2823d5206638, 159 lignes, 1 occurrences.
- L43 : `if(((key>=3003&&key<=3026)||key==29253)&&name.size()>=4&&name.at(2)==QLatin1Char(' ')&&name.at(3)==QLatin1Char('-'))`

## mems16na_profiles.inc
SHA 2f83d9b2a08a33837306415c23c5e8ca4a912ed1, 126 lignes, 0 occurrences.


## mems16na_received.h
SHA ebb32bf72bb0680d285ec5662a6af92035e4715c, 61 lignes, 4 occurrences.
- L12 : `m=qualifyMeasurements(s.identifiedProfile(),m);`
- L13 : `if(s.identifiedProfile())return m;`
- L18 : `if(has(m.injectionTime)&&Mems217::injectionConversionProfile(s))`
- L20 : `if(Mems220::profile19(s)){`

## mems16na_session_evidence.h
SHA 706768c0807be2a4ea55c146a79d2dd98f1f9fe2, 260 lignes, 9 occurrences.
- L28 : `return haveCoolantBaseline_||(frame80().bytes&&frame80().size>13)||`
- L40 : `if(extended80_.size()<=13||extended80_[0]!=extended80_.size()||extended80_[13]!=dllDtc0)return;`
- L91 : `if(bytes.size()>limit || reply_.size()>limit-bytes.size()) {`
- L110 : `if(echo && haveIdentity_ && reply_.size()>=13 && reply_.size()<=37 &&`
- L177 : `return extended80_.size()>=15 && extended80_.size()<=255 &&`
- L187 : `const Profile* identifiedProfile() const { return profile_; }`
- L203 : `bool qualifiedPair() const {`
- L204 : `return ready() && profile_ && frame80().size>=28 && frame7d().size>=32;`
- L233 : `return !bytes.empty() && bytes.size()<=255 && bytes[0]==bytes.size()`

## mems19protocol_test.cpp
SHA 572ff07c07e875821a0f280cf11dda814c351356, 95 lignes, 0 occurrences.



---

# Relevé statique 181–198
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 85 occurrences.

## mems19protocol.h
SHA 7173af8792146b5d229c75bd69cc54dcba3c614a, 68 lignes, 1 occurrences.
- L48 : `if (cableEcho && received.size() > 1 &&`

## mems19testtab.h
SHA 63fccfcac2677102835a1563e420ff3acf95b28a, 852 lignes, 1 occurrences.
- L226 : `if (raw.size()!=4) return;`

## mems217_passive.h
SHA b304e2274079a6aba886c47e98cec69a748304d7, 82 lignes, 6 occurrences.
- L10 : `return s.equivalentOrdinary19();`
- L17 : `return s.identifiedProfile() || equivalent19(s) || v001;`
- L21 : `return injectionProfile(s)||s.fieldCompatible010();`
- L26 : `return f.bytes && f.size>i && f.bytes[0]==f.size;`
- L32 : `inline bool passiveProfile(const Mems16Na::SessionEvidence &s){return s.identifiedProfile()!=nullptr || equivalent19(s);}`
- L34 : `return raw<=1 || (s.identifiedProfile() && raw<=255);`

## mems218_tests.h
SHA 2e27d7bcc91bb5b1fb14e788582f9977f0b92b0c, 176 lignes, 7 occurrences.
- L34 : `return s.identifiedProfile()!=nullptr && gaugePathDocumented(s.firmwareName());`
- L35 : `if(action!=InstrumentAction::Tachometer||s.identifiedProfile()!=nullptr)return false;`
- L82 : `return action==InstrumentAction::Tachometer ? family==MemsEcuFamily::Mems19 :`
- L83 : `(action==InstrumentAction::GaugeMin||action==InstrumentAction::GaugeMax)&&family==MemsEcuFamily::Rosco13_16;`
- L95 : `return (!(family==MemsEcuFamily::Mems19&&b.bytes[1]==64)&&!s.identifiedProfile())||`
- L113 : `(family==MemsEcuFamily::Mems19&&ignition==64&&haveOff&&ignitionOff==0);`
- L115 : `if(s.identifiedProfile()&&(!haveOff||ignitionOff!=0))return false;`

## mems219_units.h
SHA 0b09e12580c010d1c1d31e324394f036e290e1cc, 74 lignes, 4 occurrences.
- L16 : `return Mems217::injectionProfile(s)&&(!s.identifiedProfile()||!s.identifiedProfile()->alternateTransmission)`
- L20 : `return Mems217::injectionConversionProfile(s)&&Mems217::present(Mems217::frame7d(s),11);`
- L39 : `if(lambda&&s.identifiedProfile()&&s.identifiedProfile()->alternateTransmission)`
- L43 : `if(lambda?Mems217::injectionProfile(s):Mems217::injectionConversionProfile(s))`

## mems220_measurements.h
SHA e87ad03565de2981b84c63679ab9d8871fc99f7c, 97 lignes, 0 occurrences.


## mems220_presentation.h
SHA 70bd38e53b625958bb1e272847ab0fa0d272f13d, 15 lignes, 0 occurrences.


## mems222_sensor_observation.h
SHA 9fc0995dfb70c0605cc147f94b4ca383fd3ef8d7, 76 lignes, 1 occurrences.
- L15 : `const bool na=s.identifiedProfile()!=nullptr;`

## mems2jprotocol_test.cpp
SHA ad81cc944039b3d408732f01b62f3711709fef43, 103 lignes, 0 occurrences.


## mems2jprotocol.h
SHA e81f39af90bd9d82161b4d1c64be0a76fd2498b5, 448 lignes, 28 occurrences.
- L30 : `if (payload.isEmpty() || payload.size() > 96)`
- L43 : `if (packet.size() < 3)`
- L46 : `if (size < 1 || size > 96 || packet.size() != size + 2)`
- L83 : `if (p.size() < 2 || byte(p,0) != 0x61 || byte(p,1) != 0x19)`
- L134 : `if (p.size() > b.index && (byte(p,b.index) & b.mask))`
- L158 : `if (!out || p.size() < 2 || byte(p,0)!=0x61 || byte(p,1)!=id)`
- L178 : `if (p.size()<4) return false;`
- L182 : `case 0x05: if (p.size()<4) return false; set("fuel_raw",u16(p,2),u16(p,2)); return true;`
- L183 : `case 0x07: if (p.size()<4) return false; set("map_kpa",u16(p,2)/100.0,u16(p,2)); return true;`
- L184 : `case 0x08: if (p.size()<4) return false; set("throttle_deg",u16(p,2)/100.0,u16(p,2)); return true;`
- L185 : `case 0x09: if (p.size()<4) return false; set("rpm",u16(p,2),u16(p,2)); return true;`
- L187 : `if (p.size()<6) return false;`
- L192 : `if (p.size()<4) return false;`
- L196 : `if (p.size()<6) return false;`
- L206 : `case 0x0D: if (p.size()<3) return false; set("speed_raw",byte(p,2),byte(p,2)); return true;`
- L208 : `if (p.size()<3) return false;`
- L213 : `case 0x10: if (p.size()<6) return false; set("battery_v",u16(p,4)/1000.0,u16(p,4)); return true;`
- L215 : `if (p.size()<3) return false;`
- L219 : `case 0x12: if (p.size()<4) return false; set("idle_steps",u16(p,2)/2.0,u16(p,2)); return true;`
- L220 : `case 0x13: if (p.size()<3) return false; set("closed_loop",(byte(p,2)&1u)?1:0,byte(p,2)); return true;`
- L222 : `if (p.size()<4) return false;`
- L225 : `case 0x25: if (p.size()<4) return false; set("cam_raw",u16(p,2),u16(p,2)); return true;`
- L227 : `if (p.size()<6) return false;`
- L264 : `if (receive(QByteArray::fromHex("c1d58f"),0x81,1200,cancelled,&reply) != Positive ||`
- L273 : `if (exchange(sendKey,QByteArray::fromHex("6702"),900,cancelled,&reply) != Positive)`
- L410 : `if (m_receive.size()<n+2) break;`
- L419 : `if (payload.size()>=3 && byte(payload,0)==0x7F &&`
- L422 : `if (byte(payload,2)==0x78) continue; // response pending`

## mems3protocol_test.cpp
SHA 0022289e113b865fdf00b3e0e8e63228c09137ff, 64 lignes, 0 occurrences.


## mems3protocol.h
SHA 756b52c3c2da8ee311dcb6888a44c8d3cbfa8f54, 311 lignes, 17 occurrences.
- L26 : `if (payload.isEmpty() || payload.size()>96) return QByteArray();`
- L37 : `if (packet.size()<6) return false;`
- L39 : `if (count<1 || count>96 || packet.size()!=count+5) return false;`
- L48 : `if (!values || p.size()<2 || byte(p,0)!=0x61 || byte(p,1)!=id) return false;`
- L60 : `if (p.size()<12) return false;`
- L66 : `if (p.size()<12) return false;`
- L72 : `if (p.size()<6) return false;`
- L77 : `if (p.size()<6) return false;`
- L81 : `if (p.size()<4) return false;`
- L127 : `if (p.size()<2 || byte(p,0)!=0x58) return faults;`
- L166 : `if (exchange(response,QByteArray::fromHex("6702"),900,cancelled,&reply)!=Positive)`
- L192 : `if(exchange(request,positive,450,cancelled,&reply)!=Positive){`
- L273 : `if(m_receive.size()<5)break;`
- L276 : `if(m_receive.size()<count+5)break;`
- L281 : `if(packet==m_lastSent)continue;`
- L286 : `if(payload.size()>=3 && byte(payload,0)==0x7f &&`
- L288 : `if(byte(payload,2)==0x78)continue; // Response pending.`

## mems80_reply.h
SHA ce8d73fa0e89ccee2f208567c92661782cb5e416, 21 lignes, 0 occurrences.


## memscorrection_presentation.h
SHA ff42e9e44b88574e2f37fc8d9c875ec5873a65b7, 28 lignes, 0 occurrences.


## memsextendeddtc_presentation.h
SHA fb1683f61e4ce906f91a96341d5a654dbb40b765, 74 lignes, 3 occurrences.
- L9 : `if(g==2&&dtc2Known(f)){if(bit==4)return 29017;if(bit==0x10)return 29018;if(bit==0x20)return 29251;if(bit==0x80)return 29252;}`
- L10 : `if(g==2&&short13(f)){if(bit==1)return 2972401;if(bit==2)return 2972402;}`
- L38 : `if(diagnosticDtc2FrameAvailable(s)&&r.raw==0&&s&&dtc2Known(s->firmwareName().c_str()))return I18n::text(29003);`

## memsextendeddtc_test.cpp
SHA 2f31c88a1e737ab81ccd384cc8b70ebc2194261d, 113 lignes, 1 occurrences.
- L107 : `require(session.firmwareName().empty()&&!session.identifiedProfile());`

## memsextendeddtc.h
SHA 3d2a273ad11a843782ee44d06d49622f744b7a55, 85 lignes, 5 occurrences.
- L20 : `return short13(f)&&b&&n==14&&b[0]==14&&b[3]<=159;`
- L32 : `return pressurePipeFaultKnown(f)?29253:documentedUnused?29255:29254;`
- L56 : `if(group>=3&&group<=5&&short13(f))return {Status::Unverified,r,0,0,r};`
- L59 : `if(group==2&&dtc2Known(f)){faults=0xB4;possible=0xF4;}`
- L61 : `if(group==2&&short13(f)&&n==14){faults=3;possible=3;}`

## memsinterface_dispatch.cpp
SHA a431b2f81821e8356dd31fd02cb94bde40703b8b, 862 lignes, 11 occurrences.
- L65 : `if (ecuFamily() == MemsEcuFamily::Mems19)`
- L71 : `if(quint8(cmd)==0xf4&&ok&&observedReply==0&&diagnosticMode()==MemsDiagnosticMode::Normal)`
- L84 : `if (ecuFamily() == MemsEcuFamily::Mems19)`
- L103 : `if (family==MemsEcuFamily::Mems2J || family==MemsEcuFamily::Mems3) {`
- L104 : `const bool ok=family==MemsEcuFamily::Mems2J`
- L109 : `m_mems2jValues=family==MemsEcuFamily::Mems2J?m_mems2j->values():m_mems3->values();`
- L110 : `m_mems2jFaults=family==MemsEcuFamily::Mems2J?m_mems2j->faults():m_mems3->faults();`
- L117 : `if (ecuFamily() == MemsEcuFamily::Mems19)`
- L132 : `if (ecuFamily() == MemsEcuFamily::Mems19)`
- L147 : `if (ecuFamily() == MemsEcuFamily::Mems19)`
- L750 : `if(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;`


---

# Relevé statique 199–216
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 32 occurrences.

## memsinterface.cpp
SHA b455592c0c37dbca95ac67018df236f11dd229d5, 1251 lignes, 26 occurrences.
- L78 : `if (family != MemsEcuFamily::Rosco13_16 && family != MemsEcuFamily::Mems19) {`
- L87 : `if (family == MemsEcuFamily::Mems19) {`
- L88 : `if (guardedMemsTestActuator(saveAdjustments, &reply) && reply == 0x00)`
- L126 : `if (received && reply == 0x00) {`
- L297 : `if ((ecuFamily()==MemsEcuFamily::Rosco13_16 || ecuFamily()==MemsEcuFamily::Mems19) && connected)`
- L302 : `if((family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)||`
- L313 : `(family!=MemsEcuFamily::Mems2J&&family!=MemsEcuFamily::Mems3)){`
- L359 : `bool connected = family==MemsEcuFamily::Mems2J`
- L361 : `: (family==MemsEcuFamily::Mems3`
- L372 : `if (connected && (family==MemsEcuFamily::Rosco13_16 || family==MemsEcuFamily::Mems19) &&`
- L381 : `if (ecuFamily()==MemsEcuFamily::Mems2J ||`
- L389 : `const bool ok=(family==MemsEcuFamily::Mems2J)`
- L406 : `m_mems2jValues=family==MemsEcuFamily::Mems2J`
- L408 : `m_mems2jFaults=family==MemsEcuFamily::Mems2J`
- L433 : `if (family==MemsEcuFamily::Rosco13_16 || family==MemsEcuFamily::Mems19) {`
- L450 : `const bool kline=family==MemsEcuFamily::Mems19;`
- L492 : `if(bytes.size()==count &&`
- L493 : `Mems16Na::consumeExtendedPair(m_naSession,bytes.toStdString(),family==MemsEcuFamily::Mems19 && m_kline19LocalEcho,`
- L500 : `return offset<f.size&&f.bytes[offset]!=value;`
- L576 : `if (connected && (family==MemsEcuFamily::Rosco13_16 ||`
- L577 : `family==MemsEcuFamily::Mems19))`
- L659 : `if(!guardedMemsTestActuator(MEMS_AllActuatorsOff,&reply)||reply!=0||instrumentOtherForced()){`
- L674 : `if(!guardedMemsTestActuator(static_cast<actuator_cmd>(command),&reply)||reply!=0){`
- L1076 : `if (!guardedMemsTestActuator(MEMS_AllActuatorsOff, &reply) || reply!=0)`
- L1192 : `if (ecuFamily() == MemsEcuFamily::Mems19)`
- L1238 : `if ((ecuFamily()==MemsEcuFamily::Rosco13_16 || ecuFamily()==MemsEcuFamily::Mems19) && (command==0xD0 || command==0xD1)) {`

## memsinterface.h
SHA 319c1ff85afa8145dd747037d66ba6889d461596, 249 lignes, 0 occurrences.


## memslibrary/include/MEMSLibrary.h
SHA 579d1606a93a5df651500267b3c250731d27cee4, 96 lignes, 0 occurrences.


## memslogic.cpp
SHA 0c8e3651026919138e8a6e7528562d78b6740f12, 43 lignes, 0 occurrences.


## memslogic.h
SHA dd452df301b952bc616c9ba3038140f4a1a048d6, 27 lignes, 0 occurrences.


## nativewindowstyle.cpp
SHA 6073a3834bb87a27d2dba3d612b521503335da58, 39 lignes, 0 occurrences.


## nativewindowstyle.h
SHA eba54e122e6ad552cb16c49e3f92ff5612ad56c2, 6 lignes, 0 occurrences.


## optionsdialog.cpp
SHA b0b268e6d187cedfd4fc787c37fd97a8b40ee705, 439 lignes, 0 occurrences.


## optionsdialog.h
SHA 20b989dde51aa734243539aa77ffb063ea55103e, 97 lignes, 0 occurrences.


## othercontrolunitstab.h
SHA 15e6ac098e782879304fb4b0732712750f082022, 1185 lignes, 0 occurrences.


## overviewpage.cpp
SHA ad867dd2652a16137b81fc02a39b0dc7d12c4d18, 617 lignes, 1 occurrences.
- L61 : `if(m_history.size()>600) m_history.remove(0,m_history.size()-600);`

## overviewpage.h
SHA 191101f193eeefdda86a3f712064b6936d5124f2, 14 lignes, 0 occurrences.


## overviewramlive.cpp
SHA 0567c34dee0dfdcf26219a7dd361beaed7e9d6a1, 103 lignes, 2 occurrences.
- L48 : `if(family==MemsEcuFamily::Mems2J||family==MemsEcuFamily::Mems3){`
- L50 : `const bool available=family==MemsEcuFamily::Mems3&&`

## overviewramlive.h
SHA 4f2ce546b385d0d8e67d10a51972aadafa202c24, 10 lignes, 0 occurrences.


## protocolcontext_test.cpp
SHA 7862e01aca70d8e006f8c9be7d39a4d17b5c5957, 90 lignes, 0 occurrences.


## protocolcontext.h
SHA 988add4448ae3732e0781f2f97802a0c2cb25faa, 120 lignes, 3 occurrences.
- L41 : `return family != MemsEcuFamily::Unknown;`
- L105 : `if (family == MemsEcuFamily::Mems19)`
- L108 : `if (family != MemsEcuFamily::Rosco13_16)`

## qledindicator/qledindicator.cpp
SHA 800da7d7e1a28e4c7f6498f0857ab1aa6414d7be, 126 lignes, 0 occurrences.


## qledindicator/qledindicator.h
SHA 37368fed56ed6728bc7f464c14b2493c9b960aec, 61 lignes, 0 occurrences.



---

# Relevé statique 217–234
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 4 occurrences.

## rawpage.cpp
SHA 31023ac679dc59dd899e97405ede4e197ca60085, 108 lignes, 0 occurrences.


## rawpage.h
SHA d1525791f2a2785050feb9036fb2f9f0e8d01f4d, 7 lignes, 0 occurrences.


## rc5protocol_test.cpp
SHA 7587038739e6650f69a9a110cca1796830aa1f80, 102 lignes, 0 occurrences.


## rc5protocol.h
SHA 20523293ae2757d5269c5c7c6dffa6e0707c6987, 302 lignes, 4 occurrences.
- L33 : `if(p.isEmpty() || packetLength(byte(p,0))!=p.size())return false;`
- L64 : `if(!faults || !validPacket(p) || (byte(p,0)&0xC0u)!=0xC0u ||`
- L164 : `if(m_rx.size()>96)m_rx.remove(0,m_rx.size()-96);`
- L189 : `if(m_rx.size()<n)break;`

## rosco.h
SHA 549b5607afb55a09dff6153ff5bd300bb973ae3c, 336 lignes, 0 occurrences.


## scr/ecu/ecudatabase.cpp
SHA 0269f1ac0634d142e76a51d20561edd7a2a3b1f4, 164 lignes, 0 occurrences.


## scr/ecu/ecudatabase.h
SHA 6882fd5d06c481a7b620573640aeff50c6fb2b69, 55 lignes, 0 occurrences.


## scr/ecu/ecudescription.h
SHA 8768e7e027f335150659d25c45feaf65630e9ee9, 68 lignes, 0 occurrences.


## scr/ecu/ecufactory.cpp
SHA c585b5e0224360b8bc6d8d62e8584de597d5d735, 80 lignes, 0 occurrences.


## scr/ecu/ecufactory.h
SHA 8ad7c7eff22f203e19d7b58cca66c0b578a44b5b, 31 lignes, 0 occurrences.


## scr/ecu/ecuinterface.cpp
SHA 19d30a9502799ac510908017a0be8e1fe0bfb3bf, 10 lignes, 0 occurrences.


## scr/ecu/ecuinterface.h
SHA 6a10fe5ad439b0c48980bd035ec52f5894448eae, 62 lignes, 0 occurrences.


## scr/ecu/ecumanager.cpp
SHA 52d082fb531cae55079a48d013d019408c0b9a66, 95 lignes, 0 occurrences.


## scr/ecu/ecumanager.h
SHA 01ef9ddba38adb099b77ef5bc25d162df118044c, 63 lignes, 0 occurrences.


## scr/ecu/mems12ecu.cpp
SHA fd1da2b2b39ffafa655be9533475151caa88b35d, 66 lignes, 0 occurrences.


## scr/ecu/mems12ecu.h
SHA cfdab67343b8312b66752490c30ca44fb9c350c0, 39 lignes, 0 occurrences.


## scr/ecu/mems13ecu.cpp
SHA b473300cbbe4b712e87113b7d2b9a84f24088397, 78 lignes, 0 occurrences.


## scr/ecu/mems13ecu.h
SHA d31f63bea1cbef4a142da61ddfc3554dd1041374, 44 lignes, 0 occurrences.



---

# Relevé statique 235–252
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 18/18 fichiers lus ; 13 occurrences.

## scr/ecu/mems13interface.cpp
SHA 7b4200d91a969826c2bb08ff84107cc39cfcf2a2, 110 lignes, 0 occurrences.


## scr/ecu/mems13interface.h
SHA 6dab9ec0653dd8b994a0a867852253ca84ab31da, 51 lignes, 0 occurrences.


## scr/ecu/mems16ecu.cpp
SHA 7ef8bc1f6a389eed2133f83490de53b0e13946eb, 72 lignes, 0 occurrences.


## scr/ecu/mems16ecu.h
SHA 617e4a01a76d1589e97b1fad9fdd4e26738c86f5, 41 lignes, 0 occurrences.


## serialadapterdetector.h
SHA b89548792e529b8e16a37039d7332d96658b5b10, 132 lignes, 0 occurrences.


## serialdevenumerator.cpp
SHA 648fd6984845744c73bee5dc5050cd982b7e1dfc, 155 lignes, 0 occurrences.


## serialdevenumerator.h
SHA 827247c07773297661cee76453302f861d24b27c, 15 lignes, 0 occurrences.


## sessioninformationmessage.h
SHA 65130ec11046a975dbd5431f1173474efbbc2b50, 88 lignes, 0 occurrences.


## sessionprogramupdate.cpp
SHA 118b3a8b69d69e3e73bb4891dc069f2e29b84c55, 155 lignes, 0 occurrences.


## sessionprogramupdate.h
SHA 49a673087d9979f32f6c7aaac16697a32897ae3c, 24 lignes, 0 occurrences.


## settingspage.cpp
SHA 78e1f699262c85a16bb8b0d2f939722a11c3cfd1, 1132 lignes, 2 occurrences.
- L697 : `if(auto *states=page->findChild<QFrame*>(QStringLiteral("settingsStates"))){`
- L1112 : `if(auto *side=window->findChild<QFrame*>(QString::fromLatin1(name))){`

## settingspage.h
SHA ac46a7dba8f75b9076dd5fa10b29c3d3c68469f5, 11 lignes, 0 occurrences.


## singleinstance.cpp
SHA 46146904b421b20a240e916b4af2afb2f80bc936, 209 lignes, 0 occurrences.


## singleinstance.h
SHA 15671b7c800f5e79ff4275b35e260f66bb8af37a, 9 lignes, 0 occurrences.


## splashprogress.cpp
SHA c7f02135f46ad8dda9f5752e25e62e6ae93ed2fb, 4 lignes, 0 occurrences.


## splashprogress.h
SHA ff03dbb2ab920cb1d1d71d54f6cb76df7f35295f, 11 lignes, 0 occurrences.


## styles.h
SHA 297c5e7b4c3dd63bf86c66a1df00fbaa1cad916b, 326 lignes, 0 occurrences.


## summarytab.cpp
SHA 62c0cbab101f3f8c341f56134b7cecae3bda69c0, 959 lignes, 11 occurrences.
- L319 : `if(!na||!MemsExtendedDtc::short13(na->firmwareName().c_str()))clear13Analogue();`
- L320 : `if(!na||na->identifiedProfile()||!Mems220::hasReceivedFields(*na,data))clear220Presentation();`
- L321 : `if (!na || !na->identifiedProfile())clearNaPresentation();`
- L372 : `QString::number(Mems219::throttleVoltage(data->throttle_pot,na&&na->identifiedProfile()), 'f', 2) + " V");`
- L433 : `if(na&&MemsExtendedDtc::short13(na->firmwareName().c_str())){`
- L531 : `if(na && na->identifiedProfile())applyNaPresentation(*na,false,data);`
- L537 : `if(na&&!na->identifiedProfile()&&Mems220::hasReceivedFields(*na,data))apply220Presentation(*na,data);`
- L601 : `if(pair.size()==2){`
- L654 : `const bool partial=family.endsWith(QStringLiteral("80/7D"));`
- L655 : `const bool is3=family==QStringLiteral("MEMS 3");`
- L867 : `const auto *p=na.identifiedProfile();`


---

# Relevé statique 253–263
Révision 929eafbd680eaff1798fe69852492789ff698a0f, arbre 22239c9934112b347a0209f7e537677f52e32657. Recherche textuelle (identités, familles, profils, tailles et conditions apparentées), non certification sémantique. 11/11 fichiers lus ; 9 occurrences.

## summarytab.h
SHA 9fb0a8a978bbdd21cbd6bd76d4fad417fd68adef, 80 lignes, 0 occurrences.


## taskbarautohide.cpp
SHA 4710799fd8ab8f388fcd69a510a49fd5d13c4226, 187 lignes, 0 occurrences.


## taskbarautohide.h
SHA 2a2feed6b17d9efcf51a321ccdd7ef27692208f8, 17 lignes, 0 occurrences.


## tooltipbubblemanager.cpp
SHA e5daba43df21b8befb1e26b0d2ef5dbe2abf2540, 295 lignes, 1 occurrences.
- L98 : `if(title.size()>100)title.clear(); // do not turn long explanatory labels into headings`

## tooltipbubblemanager.h
SHA bfa32b585df507f607e2cf302ebb0de2c7269a70, 26 lignes, 0 occurrences.


## uishell.cpp
SHA b8476cab58d0a37f11b9c92740297418415fedb3, 1222 lignes, 4 occurrences.
- L579 : `if(window->findChild<QFrame*>(QStringLiteral("darkSidebar"))){`
- L1010 : `if(QFrame *header=window->findChild<QFrame*>(QStringLiteral("uiRebuildHeader")))`
- L1038 : `if(QFrame *status=window->findChild<QFrame*>(QStringLiteral("uiRebuildStatus")))`
- L1117 : `if(QFrame *header=buildHeader(window,legacy))root->insertWidget(0,header);`

## uishell.h
SHA baa2ffb6b2c1773a9a2e32afcf0dc99770ca055d, 13 lignes, 0 occurrences.


## uishellsmoketest.cpp
SHA 771d76d9ef35a0059446af1a6d38affac9707a1a, 2129 lignes, 2 occurrences.
- L936 : `if(helpMenu.size()==aboutMenu.size()){`
- L976 : `if(settingsIcon.size()==pinIcon.size()){`

## uishellsmoketest.h
SHA 6a4acb3fc9bb82b4d9a196e5e992c10a6f68836c, 10 lignes, 0 occurrences.


## uninstaller.cpp
SHA dd7a8972144cdc9c89a38dc6bd6c95473f87a733, 269 lignes, 2 occurrences.
- L83 : `return a.size() > b.size();`
- L189 : `if (!supported.contains(language))`

## usbcablediagnostictab.h
SHA eb213640121112627f9f4f2411a74b33654da5df, 201 lignes, 0 occurrences.

