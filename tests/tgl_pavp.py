#!/usr/bin/env python3
"""Source contract for the #15 PAVPCommandCallback NULL+0xb8 guard.

The donor sequence is recognized only by kern_tgl_pavp.hpp. The route is
installed only when that sequence is unique, and the wrapper returns
kIOReturnNoDevice before the original whenever the session pointer is NULL.
A present session still calls the original. The route is installed only
with -wex-skip-pavp.
"""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
xe = (root / 'WhateverXe/kern_xe.cpp').read_text()
hpp = (root / 'WhateverXe/kern_xe.hpp').read_text()
header = (root / 'WhateverXe/kern_tgl_pavp.hpp').read_text()

assert '#include "kern_tgl_pavp.hpp"' in xe
assert 'uint32_t tglPavpSessionOffset {};' in hpp
assert 'orgTGLPAVPCommand' in hpp
assert 'wrapTGLPAVPCommand' in hpp
assert 'constexpr uint32_t NoDevice = 0xe00002c0;' in header
assert 'return hits == 1 ? found : 0;' in header

symbol = '"__ZN16IntelAccelerator19PAVPCommandCallbackE22PAVPSessionCommandID_tjPjb"'
install = xe.index(symbol)
window = xe[install:install + 1200]
assert 'TGLPAVP::sessionOffset' in window
assert 'checkKernelArgument("-wex-skip-pavp")' in window
assert 'TGLPAVPSessionGuard' in window
assert 'TGLPAVPSessionRouted' in window
assert window.index('TGLPAVP::sessionOffset') < window.index('wrapTGLPAVPCommand')

wrap = xe.index('uint32_t XE::wrapTGLPAVPCommand(')
body = xe[wrap:xe.index('\nbool XE::wrapTGLAcceleratorEngine(', wrap)]
assert 'TGLPAVP::NoDevice' in body
assert 'TGLPAVPSessionMissing' in body
assert body.index('TGLPAVP::NoDevice') < body.index('orgTGLPAVPCommand'), \
    'null session must return before the donor callback'
assert 'tglPavpSessionOffset' in body

print('tgl_pavp: PASS')
