import ctypes as C, re, sys, time
s = open('ps.hlsl', encoding='utf8').read()
if not s: sys.exit()
va = re.findall(r'^static\s+(?:nointerpolation\s+)?(\w+)\s+(_v\w*)\s*=', s, re.M); outs = re.findall(r'^static\s+float4\s+(\w*(?:out|_o_)\w*)', s, re.M)
print('FXC varyings', va[:20], 'outs', outs[:5])
inp = 'struct TRY_INPUT { float4 p : SV_Position; ' + ' '.join(('nointerpolation ' if t.startswith(('int', 'uint')) else '') + f'{t} x{i} : TEXCOORD{i};' for i, (t, _) in enumerate(va)) + ' };\n'
s = s.replace('@@ PIXEL OUTPUT @@', inp + 'struct PS_OUTPUT { float4 o : SV_Target0; };\nPS_OUTPUT generateOutput() { PS_OUTPUT r; r.o = %s; return r; }\n' % (outs[0] if outs else 'float4(0,0,0,0)'))
s = s.replace('@@ PIXEL MAIN PARAMETERS @@', 'TRY_INPUT input').replace('@@ MAIN PROLOGUE @@', ''.join(f'{n} = input.x{i};\n' for i, (_, n) in enumerate(va)))
left = re.findall(r'@@[^@]*@@', s); print('FXC left', left); d = C.WinDLL('d3dcompiler_47'); f = d.D3DCompile; f.restype = C.c_ulong
def text(b):
    if not b: return ''
    v = C.cast(C.cast(b, C.POINTER(C.c_void_p))[0], C.POINTER(C.c_void_p)); P = C.WINFUNCTYPE(C.c_void_p, C.c_void_p)(v[3])(b); return C.string_at(P).decode('latin1')
src = s.encode()
for name, flags in (('default', 0x8000), ('skip optimization', 4 | 0x8000), ('skip validation', 2 | 0x8000)):
    code, err = C.c_void_p(), C.c_void_p(); t = time.time(); r = f(src, C.c_size_t(len(src)), None, None, None, b'main', b'ps_5_0', C.c_uint(flags), 0, C.byref(code), C.byref(err)); print('FXC', name, hex(r), round(time.time() - t, 1), 's', text(err)[:1500], flush=True)
