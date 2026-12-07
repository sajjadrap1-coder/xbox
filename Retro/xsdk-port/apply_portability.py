#!/usr/bin/env python3
"""Apply experimental xSDK portability edits AFTER the V3 source patch.
Run with the patched PPSSPP root as argument. No generated dummy SDK headers.
"""
import pathlib, sys
root=pathlib.Path(sys.argv[1])
def edit(path, changes):
    p=root/path
    s=p.read_text(encoding="utf-8")
    for old,new in changes:
        if s.count(old)!=1:
            raise RuntimeError(f"{path}: expected one anchor: {old!r}")
        s=s.replace(old,new,1)
    p.write_text(s,encoding="utf-8")
edit("Core/FileSystems/BlockDevices.h", [
    ("#ifdef _XBOX\n#include <xtl.h>\n#endif", "#if defined(TARASHEH_XSDK)\n#include <mutex>\n#elif defined(_XBOX)\n#include <xtl.h>\n#endif"),
    ("\tCRITICAL_SECTION cacheLock_;", "#ifdef TARASHEH_XSDK\n\tstd::mutex cacheLock_;\n#else\n\tCRITICAL_SECTION cacheLock_;\n#endif"),
])
edit("Core/FileSystems/BlockDevices.cpp", [
    ("#ifdef _XBOX\n\tInitializeCriticalSection(&cacheLock_);\n#endif", "#if defined(_XBOX) && !defined(TARASHEH_XSDK)\n\tInitializeCriticalSection(&cacheLock_);\n#endif"),
    ("#ifdef _XBOX\n\tDeleteCriticalSection(&cacheLock_);\n#endif", "#if defined(_XBOX) && !defined(TARASHEH_XSDK)\n\tDeleteCriticalSection(&cacheLock_);\n#endif"),
    ("\tEnterCriticalSection(&cacheLock_);", "#ifdef TARASHEH_XSDK\n\tstd::lock_guard<std::mutex> guard(cacheLock_);\n#else\n\tEnterCriticalSection(&cacheLock_);\n#endif"),
    ("\tLeaveCriticalSection(&cacheLock_);", "#ifndef TARASHEH_XSDK\n\tLeaveCriticalSection(&cacheLock_);\n#endif"),
])
edit("Common/Atomic_Xbox360.h", [
    ("#include <xtl.h>\n#include <PPCIntrinsics.h>", "#ifndef TARASHEH_XSDK\n#include <xtl.h>\n#include <PPCIntrinsics.h>\n#endif"),
    ("inline void AtomicAdd(volatile u32& target, u32 value) {", """#ifdef TARASHEH_XSDK
inline void AtomicAdd(volatile u32& target, u32 value) { __atomic_fetch_add(&target,value,__ATOMIC_SEQ_CST); }
inline void AtomicAnd(volatile u32& target, u32 value) { __atomic_fetch_and(&target,value,__ATOMIC_SEQ_CST); }
inline void AtomicIncrement(volatile u32& target) { __atomic_fetch_add(&target,1,__ATOMIC_SEQ_CST); }
inline void AtomicDecrement(volatile u32& target) { __atomic_fetch_sub(&target,1,__ATOMIC_SEQ_CST); }
inline u32 AtomicLoad(volatile u32& src) { return __atomic_load_n(&src,__ATOMIC_RELAXED); }
inline u32 AtomicLoadAcquire(volatile u32& src) { return __atomic_load_n(&src,__ATOMIC_ACQUIRE); }
inline void AtomicOr(volatile u32& target, u32 value) { __atomic_fetch_or(&target,value,__ATOMIC_SEQ_CST); }
inline void AtomicStore(volatile u32& dest, u32 value) { __atomic_store_n(&dest,value,__ATOMIC_RELAXED); }
inline void AtomicStoreRelease(volatile u32& dest, u32 value) { __atomic_store_n(&dest,value,__ATOMIC_RELEASE); }
#else
inline void AtomicAdd(volatile u32& target, u32 value) {"""),
    ("\n}\n\n#endif\n", "\n#endif // TARASHEH_XSDK\n}\n\n#endif\n"),
])
edit("native/base/logging.h", [
    ("#ifdef _XBOX\n#include <xtl.h>\n#endif", "#if defined(_XBOX) && !defined(TARASHEH_XSDK)\n#include <xtl.h>\n#endif"),
    ("#if defined(ARM) || defined(MIPS)\ninline void Crash()", "#if defined(TARASHEH_XSDK)\n#include <stdlib.h>\ninline void Crash() { abort(); }\n#elif defined(ARM) || defined(MIPS)\ninline void Crash()"),
])
print("Applied xSDK portability edits to 4 actual source files; Direct3D backend unchanged.")
