#!/usr/bin/env python3
"""Source contract for the #15 startGraphicsEngine +0x1258 follow-up.

The donor gap after the PAVP return is recognized only by kern_tgl_engine.hpp.
The route is installed only when that scan returns one call, and only with
-wex-skip-pavp. A non-zero encodeFailureStack after the empty PAVP session
must not call the donor: that is the photographed mailbox freeze. Reason 0
still calls the donor. A live +0x1258 pointer is passed through.
"""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
xe = (root / 'WhateverXe/kern_xe.cpp').read_text()
header = (root / 'WhateverXe/kern_tgl_engine.hpp').read_text()

assert '#include "kern_tgl_engine.hpp"' in xe
assert 'constexpr uint32_t Field = 0x1258;' in header
assert 'constexpr uint32_t Window = 0xC12;' in header
assert 'constexpr uint32_t WindowEnd = 0xC90;' in header
assert 'return hits == 1 ? found : none;' in header
assert 'TGLEngine::find' in xe

anchor = xe.index('setProperty("TGLPAVPSessionRouted"')
call = xe[anchor:anchor + 700]
assert 'tglInstallEngine1258(' in call

install = xe.index('void tglInstallEngine1258(')
body = xe[install:xe.index('\nbool XE::finishTGLAccelerator(', install)]
assert 'checkKernelArgument("-wex-skip-pavp")' in body
assert 'TGLEngine::find' in body
assert body.index('TGLEngine::find') < body.index('routeFunction')
assert body.index('TGLEngine::find') < body.index('routeBlock')
assert 'TGLEngineGuard' in body and 'TGLEngineRouted' in body
assert '0x55,0x48,0x89,0xE5' in body
assert 'tglEngine1258Gate' in body and 'tglEngine1258Bridge' in body
# The hook is armed only after the scan, and a direct callee is routed only
# once its prologue is the ordinary frame.
assert body.index('checkKernelArgument("-wex-skip-pavp")') < body.index('TGLEngine::find')
assert body.index('prologue') < body.index('routeFunction')

assert 'tglEngine1258Missing' in xe and 'TGLEngineMissing' in xe
assert 'testq %rdi, %rdi' in xe
assert 'jmpq *_tglEngine1258Org(%rip)' in xe
assert 'jmpq *_tglEngine1258Resume(%rip)' in xe

fail = xe.index('void XE::wrapTGLAcceleratorFailure(')
fail_body = xe[fail:xe.index('\nbool XE::wrapTGLAcceleratorRegister(', fail)]
assert 'reason && tglPavpSessionWasMissing' in fail_body
assert 'TGLFailureStackSkipped' in fail_body
assert 'TGLEngine::Field' in fail_body
assert fail_body.index('tglPavpSessionWasMissing') < fail_body.index('orgTGLAcceleratorFailure')
assert fail_body.index('return;') < fail_body.index('orgTGLAcceleratorFailure'), \
    'the skip must return before the donor failure stack'

wrap = xe.index('uint32_t XE::wrapTGLPAVPCommand(')
pavp = xe[wrap:xe.index('\nbool XE::wrapTGLAcceleratorEngine(', wrap)]
assert 'tglPavpSessionWasMissing=true' in pavp
assert pavp.index('tglPavpSessionWasMissing=true') < pavp.index('return TGLPAVP::NoDevice')
assert pavp.index('return TGLPAVP::NoDevice') < pavp.index('orgTGLPAVPCommand')
assert '+0x1258=%llx' in pavp and '0x1308' in pavp

print('tgl_engine: PASS')
