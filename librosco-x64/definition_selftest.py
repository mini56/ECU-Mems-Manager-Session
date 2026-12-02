"""Test the actual .def parser, even with Python -O."""
from pathlib import Path
import tempfile
from validate_session264_binaries import definition, ROOT, RETIRED_ORDINALS

valid = 'LIBRARY mems_manager_x64\n; comment\nEXPORTS\n mems_init @1\n mems_connect @2\n'
cases = [(valid, True), (valid+' mems_init @1\n', False),
         (valid+' mems_cleanup @2\n', False), (valid+' mems_cleanup @4\n', False),
         (valid+' mems_cleanup @0\n', False), (valid+' mems_cleanup @65536\n', False),
         (valid+' mems_cleanup @3 NONAME\n', False), (valid.replace('EXPORTS\n',''), False),
         (valid.replace('@2','@3'), False), (valid.replace('@2','@1'), False),
         (valid.replace('@2','@2 ; trailing comment'), True), ('EXPORTS\n', False),
         (valid.replace('mems_init','méms_init'), False)]
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)/'test.def'
    passed = 0
    for s, wanted in cases:
        path.write_text(s, encoding='utf-8')
        try:
            result = definition(path)
            ok = result == {'mems_init':1,'mems_connect':2}
            accepted = bool(result)
        except AssertionError:
            accepted = False
            ok = False
        passed += accepted == wanted and (not wanted or ok)
    print(f'{passed}/{len(cases)}')
    if passed != len(cases):
        raise SystemExit(1)
reference = definition(ROOT / 'reference-session264/mems_manager_x64.def')
actual = definition(ROOT / 'mems_manager_x64.def', RETIRED_ORDINALS)
if len(reference) != 54 or len(actual) != 234 or any(actual.get(n) != o for n,o in reference.items()):
    raise AssertionError('Current export contract differs')
print('Current .def tables: 54/234')
