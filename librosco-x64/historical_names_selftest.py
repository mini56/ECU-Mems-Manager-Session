"""Offline tests of historical name preservation, without original binaries."""
from types import SimpleNamespace
from audit_historical_dll_compat import check_historical_names

def run():
    old22=SimpleNamespace(exports={'mems_connect':(1,4096),'mems_reset_ECU':(2,4096)})
    old45=SimpleNamespace(exports={'mems_connect':(44,4096),'mems_reset_ECU':(45,4096),'mems_Save':(9,4096)})
    valid={'mems_connect':(3,4096),'mems_reset_ECU':(17,4096),'mems_Save':(48,4096),'mems_reset_ECU_rosco45':(54,4096),'mems_reset_ECU_leopold':(153,4096)}
    check_historical_names(old22,old45,SimpleNamespace(exports=valid))
    print('PASS: different historical ordinals')
    for name in valid:
        bad=valid.copy();del bad[name]
        try:check_historical_names(old22,old45,SimpleNamespace(exports=bad))
        except (AssertionError,KeyError):print('PASS: missing',name)
        else:raise RuntimeError(name)
    for name in ['mems_reset_ECU','mems_reset_ECU_rosco45','mems_reset_ECU_leopold']:
        bad=valid.copy();bad[name]=(1,4096)
        try:check_historical_names(old22,old45,SimpleNamespace(exports=bad))
        except AssertionError:print('PASS: wrong ordinal',name)
        else:raise RuntimeError(name)
    print('9/9 checks')

if __name__ == '__main__':
    run()
