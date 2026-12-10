from pathlib import Path
import json, re
root=Path(__file__).resolve().parents[1]
dashboard=(root/'mappedinjection_runtime_part2.inc').read_text(encoding='utf-8').split('static bool responseMode')[0]
status=(root/'mappedinjection_runtime_part3.inc').read_text(encoding='utf-8')
assert 'hexAddress(' not in dashboard
for id, value, flag in ((7913,'m_baseRawValue','m_rawSampleReceived'),(7914,'m_transientRawValue','m_transientRawReceived'),(7915,'m_counterValue','m_stateReceived')):
    assert f'I18n::text({id}).arg({flag}?QString::number({value}):QStringLiteral("--"))' in dashboard
assert 'm_rawSampleReceived=false;' in dashboard
assert 'm_counter->setAvailable(false);' in dashboard
assert 'QStringLiteral("statusFile")' not in status
assert 'findChild<QLineEdit*>(QStringLiteral("m_logFileNameBox"))' in status
assert 'statusRefreshTimer' in status
for lang in ('fr','en','de','es','it','pt'):
    j=json.loads((root/'translations'/lang/f'{lang}_zz_injection.json').read_text(encoding='utf-8'))
    for id in (7907,7908,7910,7911,7913,7914,7915,7917,7918,7919,7922,7923,7924,7925,7927,7928,7929):
        assert not re.search(r'0x|7D/80|\bRAM\b|\bROM\b|(?:Mode|Modo|Modus|Modalità)\s*[34]', j[str(id)],re.I),(lang,id)
    for id in (7913,7914,7915):
        assert j[str(id)].count('%1')==1 and '%2' not in j[str(id)]
print('INJECTION_PRESENTATION_CONTRACT_OK')

worker=(root/'mappedinjection_runtime_part4.inc').read_text(encoding='utf-8')
analysis=(root/'analysistab_impl_part3.inc').read_text(encoding='utf-8')
assert 'quint16 transientRaw=0,baseRaw=0,stateRaw=0' in worker
assert 'stateRaw=counter;' in worker
assert 'profile.counterPolicy!=InjectionCounterPolicy::IncrementEvent||havePreviousCounter' in worker
assert 'm_counter->setAvailable(stateReceived);m_counter->setValue(stateRaw);' in dashboard
assert 'm_counter->setValue(transientActive?1:0)' not in dashboard
card=(root/'mappedinjection_runtime_part1.inc').read_text(encoding='utf-8')
assert 'm_counter=new InjectionGaugeCard(I18n::text(7904),QString(),0,40,this);' in card
assert 'const int majorIntervals=4;' in card
assert 'QStringLiteral("0 / 1")' not in card
assert '(stateKnown?double(transientActive):qQNaN())' in analysis
assert 'injectionStateGaugeMaximum(stateRaw,m_counterMaximum)' in dashboard
assert 'if(stateReceived){' in dashboard
assert 'm_counter->setRange(0,m_counterMaximum)' in dashboard
# Verify the reset semantics, not obsolete adjacent source formatting.
reset=dashboard.split('void clearValues()',1)[1].split('// RAM remains readable',1)[0]
reset_steps=('clearCurrentValues(false);','resetCounterScale();','m_time.clear();',
             'm_finalHistory.clear();','m_structuredHistory.reset();',
             'm_history->setData(m_time,m_finalHistory);')
assert all(reset.count(step)==1 for step in reset_steps)
assert [reset.index(step) for step in reset_steps]==sorted(reset.index(step) for step in reset_steps)
assert 'if(m_structuredPresentation)resetStructured2JScales();' in reset
assert 'm_structuredHistory.observe(values,now,m_clock.elapsed()/1000.0)' in dashboard
assert 'm_history->setData(m_structuredHistory.time,m_structuredHistory.points,true);' in dashboard
assert 'const double maxContinuousGapSeconds=0.5;' in card
assert 'm_counterMaximum=40u;' in dashboard
assert 'm_transient->setAvailable(injectionTransientGaugeAvailable(stateReceived,stateKnown));' in dashboard
controller=(root/'mappedinjection_runtime_part2.inc').read_text(encoding='utf-8').split('static bool responseMode',1)[1]
assert 'm_dashboard->appendSample(finalMs,baseMs,transientMs,baseRaw,transientRaw,stateRaw,transientRawReceived,stateReceived,stateKnown);' in controller

# P09: native 2J labels, unchanged percentage/byte semantics.
for key in (297419624, 297419625, 7904):
    assert f'setTitle(I18n::text({key}))' in dashboard
for key in (297419626, 297419627, 297419628):
    assert f'I18n::text({key})' in dashboard
assert 'correctionDetails<<I18n::mems2JFieldLabel(key,f.label,f.rawLabel)' in dashboard
assert 'm_transient->setUnit(QStringLiteral("%"));' in dashboard
assert 'm_counter->setRange(0,255);' in dashboard
for lang in ('fr','en','de','es','it','pt'):
    j=json.loads((root/'translations'/lang/f'{lang}_analysis_2j_196.json').read_text(encoding='utf-8'))
    for key in range(297419624,297419629):
        assert j[str(key)].strip()
    assert re.findall(r'%[12]',j['297419626'])==['%1','%2']
    assert re.findall(r'%[12]',j['297419628'])==['%1']
    for key in (297419624,297419625,297419627):
        assert not re.search(r'%[12]',j[str(key)])
    if lang=='fr':
        assert [j[str(key)] for key in range(297419624,297419629)]==["Injection calculée","Correction transitoire","Correction transitoire : %1 % (0x%2)","Correction transitoire : --","État transitoire : %1"]

# The single-value gauge titles are unnumbered in all six languages.
expected_titles = {
    'fr': ('Injection calculée', 'Injection calculée', 'Tension sonde lambda'),
    'en': ('Calculated injection', 'Calculated injection', 'Lambda sensor voltage'),
    'de': ('Berechnete Einspritzzeit', 'Berechnete Einspritzung', 'Lambdasondenspannung'),
    'es': ('Tiempo de inyección calculado', 'Inyección calculada', 'Tensión sonda lambda'),
    'it': ('Tempo di iniezione calcolato', 'Iniezione calcolata', 'Tensione sonda lambda'),
    'pt': ('Tempo de injeção calculado', 'Injeção calculada', 'Tensão sonda lambda'),
}
for lang, (overview, injection, lambda_title) in expected_titles.items():
    folder = root/'translations'/lang
    o = json.loads((folder/f'{lang}_session163_overview.json').read_text(encoding='utf-8'))
    j = json.loads((folder/f'{lang}_analysis_2j_196.json').read_text(encoding='utf-8'))
    assert o['297416301'] == overview, lang
    assert j['297419624'] == injection, lang
    assert o['297416302'] == lambda_title, lang
print('GAUGE_TITLES_SIX_LANGUAGES_PASS')
