import ctypes,sys
class U(ctypes.Structure): _fields_=[(n,ctypes.c_uint32) for n in 'id priority state options variant kind payload operation'.split()]
class C(ctypes.Structure): _fields_=[('id',ctypes.c_uint32),('state',ctypes.c_uint32),('payload',ctypes.c_uint32)]
nt=ctypes.WinDLL('ntdll')
for x in map(int,sys.argv[1:]):
    for kind in(1,):
        u=U(x,8,2,1,0,0,0,1); st=ctypes.c_uint64(0); r=nt.RtlSetFeatureConfigurations(ctypes.byref(st),kind,ctypes.byref(u),ctypes.c_size_t(1))
        c=C(); q=nt.RtlQueryFeatureConfiguration(x,1,ctypes.byref(st),ctypes.byref(c)); print('SET',x,hex(r&0xffffffff),'state',(c.state>>4)&3 if not q else 'none')
