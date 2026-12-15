from pathlib import Path
from html.parser import HTMLParser
import re

class Guide(HTMLParser):
    def __init__(self):
        super().__init__()
        self.ids=[]
        self.links=[]
        self.images=[]
    def handle_starttag(self, tag, attrs):
        a=dict(attrs)
        if 'id' in a: self.ids.append(a['id'])
        if tag=='a' and a.get('href','').startswith('#'): self.links.append(a['href'][1:])
        if tag=='img': self.images.append(a.get('src',''))

for lang in ('fr','en','de','es','it','pt'):
    p=Path('help.html.in' if lang=='fr' else f'help_{lang}.html.in')
    html=p.read_text(encoding='utf-8')
    guide=Guide();guide.feed(html)
    assert len(guide.ids)==len(set(guide.ids)),lang
    assert guide.ids.count('chapter-mems16na')==1,lang
    assert guide.links.count('chapter-mems16na')==4,lang
    assert guide.images.count(':/icons/helpbubble.png')==1,lang
    assert len([x for x in guide.images if x.startswith(':/help/images/')])==12,lang
    assert all(x.startswith(':/help/images/') or x==':/icons/helpbubble.png' for x in guide.images),lang
    assert not any('(910).png' in x for x in guide.images),lang
    assert not re.search(r'(?i)mems_manager_x64\.dll|\bK-Line\b|SESSION 18[478]|7D\s+(?:et|and|und|y|e)\s+80',html),lang
    assert all(x in guide.ids for x in ('chapter-3','chapter-9','chapter-ecu19','chapter-mems2j','chapter-12','chapter-18')),lang
    section=html.split('<h2 id="chapter-mems16na">',1)[1].split('<h2 id="chapter-9">',1)[0]
    for token in ('µs','TPS','DTC 0','DTC 1','DTC 2','DTC 3, 4, 5','RPM'):
        assert token in section,(lang,token)
    assert section.count('<tr>')==22,(lang,section.count('<tr>'))
    # The public help must not contain internal formulas, field mapping,
    # protocol bytes or the former detailed firmware examples.
    forbidden=r'(?i)(?:\b(?:AANMP002|EKDMF00[023]|MEMS16NA_SCHEMA|32768|8E1|XOR)\b|\b(?:7D|80)/[0-9A-F]{2}\b|\b31 CB\b|\b71 CB\b|\bB8 13 F7\b|\b14 00 00\b|\b54 00 00\b|×\s*\d|/\s*256\b)'
    assert not re.search(forbidden,html),(lang,'technical implementation in help')
print('MEMS16NA_HELP_OK: six offline guides, 16 measurement rows, four DTC rows, anchors, images and presentation confidentiality')

# The new guided tests must remain documented in all eight embedded guides.
for lang in ('fr','en','de','it','es','pt','nl','ja'):
    p=Path('help.html.in' if lang=='fr' else f'help_{lang}.html.in')
    html=p.read_text(encoding='utf-8')
    guide=Guide();guide.feed(html)
    assert len(guide.ids)==len(set(guide.ids)),lang
    for anchor in ["chapter-testbook-legacy","legacy-tps","legacy-battery","legacy-pn","legacy-temperature","legacy-map","legacy-stepper","legacy-recurrence","legacy-lambda","legacy-crank","chapter-testbook-mems3","chapter-testbook-2j"]:
        assert guide.ids.count(anchor)==1,(lang,anchor)
    legacy=html.split('id="chapter-testbook-legacy"',1)[1].split('id="chapter-testbook-mems3"',1)[0]
    for token in ('DDBC5704','DDBC3907','DDBC5703','DDBC5301','DDBC5101','DAVP0011','11–16 V','R17LTI20_T200PS','37–52','33–38'):
        assert token in legacy,(lang,token)
    mems3=html.split('id="chapter-testbook-mems3"',1)[1].split('id="chapter-testbook-2j"',1)[0]
    for token in ('mV','kPa','µs','%'):
        assert token in mems3,(lang,token)
print('GUIDED_TEST_HELP_EIGHT_LANGUAGES_PASS')
