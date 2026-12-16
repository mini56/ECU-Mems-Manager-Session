#!/usr/bin/env python3
"""SESSION eight-language UI regression gate; no modification of program data."""
import json
import re
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
langs = ('fr', 'en', 'es', 'it', 'pt', 'de', 'nl', 'ja')
tabs = (1001,7900,2001,4001,3001,7013,7940,7018,7017,7012,5001,7152,6002,19000,16200,16800)
keys = (list(range(2982500,2982534))+list(range(2982400,2982426))+list(range(2982300,2982342))+list(range(2982200,2982238))+list(range(2981000,2981097))+list(range(2982000,2982034))+list(range(2982100,2982163))+list(range(16200,16220))+list(range(16300,16336))+
        list(range(16400,16425))+list(range(16500,16507))+
        list(range(16600,16613))+list(range(16700,16714))+
        list(range(16801,16828))+[16831,16832,16833]+
        list(range(16840,16864))+[16880]+list(range(16890,16898))+
        list(range(16900,16939))+list(range(16940,16972))+[6208,6109,2982600,2982601,2982602])
errors = []
def check(condition, message):
    if not condition: errors.append(message)
def read(path):
    f = root/path
    check(f.is_file(), 'missing file '+path)
    return f.read_text(encoding='utf8') if f.is_file() else ''
all_text = {}
for lang in langs:
    dictionary = {}
    for module in sorted((root/'translations'/lang).glob(lang+'*.json')):
        fragment = json.loads(module.read_text(encoding='utf8'))
        dictionary.update(fragment)
    all_text[lang] = dictionary
    for key in list(tabs)+keys:
        check(bool(dictionary.get(str(key),'').strip()),f'{lang}: missing key {key}')
    help_name = {'fr':'help.html.in','en':'help_en.html.in'}.get(lang,f'help_{lang}.html.in')
    guide = read(help_name)
    check(('Lucas 5AS' in guide or 'Lucas-5AS' in guide) and
          'chapter-19' in guide,
          f'{lang}: short Lucas 5AS guide missing')
    anchors = [int(x) for x in re.findall(r'<h2 id="chapter-(\d+)"',guide)]
    check(anchors == list(range(1,25)), f'{lang}: 24 guide chapters required')
    check(f'lang="{lang}"' in guide and '@APP_VERSION@' in guide,
          f'{lang}: guide language/version missing')
    check('class="warn"' in guide, f'{lang}: safety warning missing')
for key in keys:
    expected = sorted(re.findall(r'%[1-9]',all_text['en'].get(str(key),'')))
    for lang in langs:
        actual = sorted(re.findall(r'%[1-9]',all_text[lang].get(str(key),'')))
        check(actual == expected, f'{lang}: placeholders in {key}')
cmake,qrc,guide = map(read,('CMakeLists.txt','resources.qrc','helpviewer.cpp'))
for lang in ('es','it','pt','de','nl','ja'):
    check(f'help_{lang}.html.in' in cmake and f'<file>help_{lang}.html</file>' in qrc,
          f'{lang}: guide not bundled')
    check(f':/help/help_{lang}.html' in guide, f'{lang}: guide not loaded')
check('I18n::language().left(2).toLower()' in guide,'guide uses wrong language')
# The Options dialog must explicitly draw visible orange dropdown chevrons
# in both selected themes, regardless of the OS' native Qt arrow color.
options=read('optionsdialog.cpp')
check('m_serialDeviceBox->setToolTip(I18n::text(6109));' in options,
      'Serial COM help must use the selected language')
analysis1=read('analysistab_impl_part1.inc')
analysis2=read('analysistab_impl_part2.inc')
check('fileLabel->setToolTip(QString());' in analysis1,
      'CSV/TXT filename HELP bubble must be suppressed')
check('analysisViewModeHelp' not in analysis1 and
      'analysisViewModeHelp' not in analysis2,
      'Redundant Curves/Columns HELP bubble still constructed')
dialog=read('sessioninformationmessage.h')
check('painter.drawLine(QPointF(16.0,15.0),QPointF(16.0,23.0));' in dialog,
      'Program update info icon needs visible letter i')
stepper=read('darkstyle.cpp')
check('m_iacPositionSlider' in stepper and
      stepper.count('QSlider::handle:horizontal{background:#ff8a1c')==2,
      'Actuator slider must stay orange in both themes')
comboArrow='QComboBox::down-arrow{image:url(:/icons/options_combo_chevron.png);'
check(options.count(comboArrow)==2,
      'Options must display the same dropdown chevron in dark and light themes')
check(all(name in options for name in
          ('m_temperatureUnitsBox = new QComboBox',
           'm_themeBox = new QComboBox',
           'm_languageBox = new QComboBox',
           'm_serialDeviceBox = new QComboBox')),
      'Options dropdown selectors were removed')
check('<file>options_combo_chevron.png</file>' in qrc,
      'Orange Options dropdown icon is not embedded in Qt resources')
chevron=root/'options_combo_chevron.png'
check(chevron.is_file() and chevron.read_bytes().startswith(bytes.fromhex('89504e470d0a1a0a')),
      'Orange Options dropdown PNG is missing or invalid')
usb,menu=map(read,('usbcablediagnostictab.h','uishell.cpp'))
check('QLocale().language()' not in usb,'USB tied to Windows language')
# The reorganized shell resolves standard titles from its canonical table.
# Check the actual identity/key mapping AND the shared translated-title path.
tab_table = re.search(r'kTabs\[kFinalTabCount\]\s*=\s*\{(.*?)\};', menu, re.S)
tab_entries = re.findall(r'\{\s*"([^"]+)"\s*,\s*(\d+)\s*\}', tab_table.group(1)) if tab_table else []
check(len(tab_entries)==16 and len(dict(tab_entries))==16 and
      'kFinalTabCount = 16' in menu, 'Official 16-entry menu mapping invalid')
check(dict(tab_entries).get('usb_cable')=='16200','USB tab not translated')
check(dict(tab_entries).get('other_ecus')=='16800','Other ECU tab not translated')
check('return I18n::text(kTabs[rank].translationKey).trimmed();' in menu,
      'Standard menu titles must use the selected language')
check(tab_entries[-1:]==[('connection_tests','0')] and
      'return WorkshopTestPage::connectionTitle();' in menu and
      'return DiagnosticPanel::workshopTitle();' in menu,
      'Grouped workshop or connection title missing')
workshop=read('workshoptestpage.h')
check(all(name in workshop for name in ('repairTitle()','technicalTitle()','connectionTitle()')),
      'Translated grouped section titles missing')
for lang in langs:
    for identity,key in tab_entries:
        if int(key):
            check(bool(all_text[lang].get(key,'').strip()),f'{lang}: missing menu key {identity}/{key}')
other=read('othercontrolunitstab.h')
check('class OtherControlUnitsTab' in other and
      'I18n::text(16801+i)' in other and
      'createPlipPanel(' in other and
      'rc5protocol.h' in other and
      'lucas5asreader.h' in other and
      'connect5As()' in other and
      'read5As()' in other and
      'connectRc5()' in other and
      'clearRc5()' in other and
      'rc5CableInfoButton' in other and
      'immobiliserCableInfoButton' in other and
      'keysCableInfoButton' in other and
      'showCableHelp(int index)' in other,
      'RC5 and 5AS diagnostic pages or cable help buttons missing')
check(all(s in other for s in (
    'lucas5asTestHornButton','lucas5asTestLedButton',
    'lucas5asTestHazardsButton','lucas5asLiveStatusButton',
    'lucas5asSaveLogButton','QMessageBox confirmation',
    'confirmation.setDefaultButton(QMessageBox::Cancel)',
    'm_5asLiveTimer->setInterval(1000)',
    'QMetaObject::invokeMethod(m_5asWorker,"pulseOutput"')),
    'Lucas 5AS output tests must explain risks and require confirmation')
check(all(x in other for x in
          ('lucas5asPlipControlButton','lucas5asPlipResetButton',
           'recordPlipSnapshot(fields)','m_5asLiveActive || m_plipMonitoring',
           'lucas5asplipmonitor.h',
           'lucas5asPlipLearnStartButton','lucas5asPlipLearnStopButton',
           'QMetaObject::invokeMethod(m_5asWorker,"startFobLearning"',
           'QMetaObject::invokeMethod(m_5asWorker,"finishFobLearning"')) and
      'lucas5as_plip_selftest' in cmake,
      'PLIP monitor and key learning must share the authenticated 5AS transport')
for lang in langs:
    help_catalog = json.loads(read(f'translations/{lang}/{lang}_other_ecus.json'))
    for key in (16892,16894,16896):
        help_text = help_catalog.get(str(key),'')
        # Japanese expresses the same information with fewer characters.
        # Count CJK characters as two units for the existing length heuristic,
        # and require the complete section/paragraph structure in every language.
        cjk = len(re.findall(r'[\u3040-\u30ff\u3400-\u9fff]', help_text)) if lang == 'ja' else 0
        paragraphs, sections = {16892:(10,5), 16894:(17,14), 16896:(8,4)}[key]
        check(help_text.startswith('<html><body>') and
              help_text.endswith('</body></html>') and
              len(help_text)+cjk>900 and
              help_text.count('<p>') >= paragraphs and
              help_text.count('</p>') == help_text.count('<p>') and
              help_text.count('<b>') >= sections and
              help_text.count('</b>') == help_text.count('<b>'),
              f'{lang}: missing substantive offline cable text {key}')
    rc5_help=help_catalog.get('16892','')
    five_help=help_catalog.get('16894','')
    keys_help=help_catalog.get('16896','')
    check(all(fragment in rc5_help for fragment in ('7','13','KKL')),
          f'{lang}: RC5 DIY OBD pin 7 to pin 13 instructions missing')
    check(all(fragment in five_help for fragment in
              ('FT232R','CH340G','FT_PROG','Invert RXD','15','16','1','3','7')),
          f'{lang}: FTDI/CH340G and 5AS DIY cable instructions missing')
    check(all(fragment in keys_help for fragment in ('Pektron','10AS','5AS')),
          f'{lang}: PLIP DIY cable guidance or variants missing')
sources = {
    'usbcablediagnostictab.h':range(16201,16220),
    'database/MemsDocumentaryUpdateDialog.cpp':range(16300,16336),
    'iamemstab.cpp':range(16400,16425),
    'database/MemsDocumentaryImageViewer.cpp':range(16500,16504),
    'helpviewer.cpp':range(16504,16507),
    'expert/IaMemsService.cpp':range(16600,16603),
    'expert/LocalAiClient.cpp':range(16603,16612),
    'expert/IaMemsDocumentaryPipeline.cpp':range(16700,16714),
}
for filename,range_ in sources.items():
    content=read(filename)
    for key in range_:
        check(f'I18n::text({key})' in content or
              (filename=='iamemstab.cpp' and key==16415 and 'I18n::text(16415)' in content),
              f'{filename}: missing text {key}')
check('emit systemMessage(I18n::text(16612));' in read('expert/IaMemsService.cpp'),
      'IA MEMS knowledge-ready system message must use its translated key')
updater=read('database/MemsDocumentaryUpdateDialog.cpp')
check('new ui(' not in updater and ';ui(' not in updater,'updater corrupted')
check('MemsDocumentaryUpdateDialog::ui(' not in updater and 'documentaryErrorText(error)' in updater,
      'updater must use all six catalogues and localize displayed errors')
if errors:
    for problem in errors: print('I18N_AUDIT_FAILED:',problem,file=sys.stderr)
    sys.exit(1)
print('SESSION_UI_I18N_AUDIT_OK','languages=8','tabs=16',
      f'new_keys={len(keys)}','guide_chapters=24')
