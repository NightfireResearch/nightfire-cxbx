#ifndef DRIVING_PLATFORM_CRUNTIMEINTERNAL_H_
#define DRIVING_PLATFORM_CRUNTIMEINTERNAL_H_

#include <stdint.h>

#include "CRuntime.h"
#include "../../common/xbeClass.h"   // LAYOUT_32

// What the C runtime's own files share and nothing else uses: the per-thread block, the character classes, and
// the floating-point conversions of CRuntimeFloat.cpp behind printf's %e/%f/%g and scanf's, atof's and strtod's
// parsing.

namespace Crt {

// ---- the per-thread block (_tiddata), 0x84 bytes, made by XboxStartup.cpp's Xbox_getptd with the game's calloc

struct PerThreadData {
    uint32_t threadId;
    uint32_t threadHandle;
    int errorNumber;       // errno
    uint32_t dosError;     // _doserrno
    uint32_t fpds;
    uint32_t randomSeed;   // rand's: 1 when the block is made
    uint8_t unknown18[0x3c];
    const void *exceptionActions;   // +0x54 _pxcptacttab: the runtime's table when the block is made
    uint8_t unknown58[0x24];
    int processingThrow;   // +0x7c _ProcessingThrow: a thrown object is on its way to a handler
    uint32_t unknown80;
};
LAYOUT_32(sizeof(PerThreadData) == 0x84, "_tiddata");

// ---- what each engine's runtime stands on (the driving engine's in CRuntime.cpp, the action engine's in
//      src/action/engine/CRuntime.cpp): the per-thread block, XAPI's process heap (RtlAllocateHeap and the rest on
//      GetProcessHeap()), the kernel's critical sections and bug check, and the debugger's output

PerThreadData* PerThread();

const uint32_t kHeapZeroMemory = 8;   // HEAP_ZERO_MEMORY
void* ProcessHeapAlloc(uint32_t flags, size_t size);
void ProcessHeapFree(void *block);
void* ProcessHeapReAlloc(void *block, size_t size);
size_t ProcessHeapSize(void *block);


// _XcptActTab: what the runtime's exception filter does for each exception (the signal raised and its action, 0
// for the default). Only that filter and the per-thread block's release read it, and nothing runs either.
struct ExceptionAction {
    uint32_t code;
    int signal;
    void (*action)(int);
};
extern ExceptionAction ExceptionActions[10];

// The runtime's locks (CRuntimeCore.cpp): 36 slots of a critical section and whether _mtinitlocks points it at one of
// the static sections; the others are made on first use. The sections are the Xbox's 28-byte ones.
struct CriticalSection {
    uint8_t bytes[0x1c];
};
struct LockSlot {
    CriticalSection *section;
    int preallocated;
};
const int kLockCount = 36;
const int kPreallocatedLocks = 14;
enum {
    kExitLock = 8,
    kLockTableLock = 10
};
extern LockSlot LockTable[kLockCount];
extern CriticalSection StaticLocks[kPreallocatedLocks];

void InitialiseSection(CriticalSection *section);   // RtlInitializeCriticalSection
void EnterSection(CriticalSection *section);
void LeaveSection(CriticalSection *section);
void BugCheck(uint32_t code);                       // KeBugCheck, which does not return
void DebugOutput(const char *text);                 // OutputDebugStringA

// The exit list (CRuntime.cpp), for the shadow test.
extern AtExitFn *OnExitBegin;
extern AtExitFn *OnExitEnd;

// errno values the runtime sets.
enum {
    kNoMemory = 12,       // ENOMEM
    kDomainError = 33,    // EDOM
    kRangeError = 34,     // ERANGE
    kIllegalSequence = 42 // EILSEQ
};

// ---- the character classes

// The runtime's _pctype points one entry into its C-locale table (the entry before is EOF's), and every class test
// indexes it with whatever int it is given: signed chars read what the original reads, and outside -128..255 (the
// block) ours answers 0 where the original reads on. __mb_cur_max is 1
// and nothing in the game changes the locale, so the multibyte branch each test also has is never taken.
extern const unsigned short *CtypeTable;                   // _pctype (CRuntime.cpp)

// _pctype's table as one block with the 127 words before it, which negative signed chars read: in the original the
// C++ library's strings, vtables and vbtables, two of which the streams use (CRuntimeStd.cpp).
struct CtypeBlock {
    unsigned short before[33];
    unsigned short ostreamVbtable[4];      // 0x001a322c
    unsigned short between[2];
    unsigned short ostrstreamVbtable[4];   // 0x001a3238
    unsigned short after[84];
    unsigned short eof;
    unsigned short classes[256];
};
static_assert(sizeof(CtypeBlock) == 0x300, "the C locale's class block");
extern const CtypeBlock CLocaleCtype;
extern const char DecimalPoint;                            // __decimal_point (CRuntime.cpp)

enum CtypeClass {
    kUpper = 0x1,
    kLower = 0x2,
    kDigit = 0x4,
    kSpace = 0x8,
    kPunct = 0x10,
    kControl = 0x20,
    kBlank = 0x40,
    kHexDigit = 0x80,
    kAlpha = 0x103,       // _ALPHA with _UPPER and _LOWER
    kLeadByte = 0x8000
};

// The C locale's classes of a character, as its table has them.
constexpr unsigned short CLocaleClass(int c) {
    unsigned short classes = 0;
    if (c < 0x20 || c == 0x7f)
        classes |= kControl;
    if (c >= '\t' && c <= '\r')
        classes |= kSpace;
    if (c == ' ')
        classes |= kSpace | kBlank;
    if (c >= '0' && c <= '9')
        classes |= kDigit | kHexDigit;
    else if (c >= 'A' && c <= 'Z')
        classes |= kUpper | (c <= 'F' ? kHexDigit : 0);
    else if (c >= 'a' && c <= 'z')
        classes |= kLower | (c <= 'f' ? kHexDigit : 0);
    else if (c > ' ' && c < 0x7f)
        classes |= kPunct;
    return classes;
}

inline int Ctype(int c) {
    return c >= -128 && c <= 255 ? CtypeTable[c] : 0;   // ours: the original reads outside the block
}

int isspace(int c);                                                          // 0x001339c6

// ---- floating point (CRuntimeFloat.cpp)

// printf's %e, %f and %g of *value into buffer, precision digits; caps for 'E'.
void FormatFloat(const double *value, char *buffer, int format, int precision, int caps);   // _cfltcvt
// %g's trailing zeros removed (without the '#' flag), and the point forced in (%e/%f/%g with '#' at precision 0).
void CropZeros(char *buffer);                                                             // _cropzeros
void ForceDecimalPoint(char *buffer);                                                     // _forcdecpt
// scanf's store of a parsed float: a double where asDouble is non-zero, a float otherwise.
void AssignFloat(int asDouble, void *argument, const char *number);                       // _fassign

// _fltin2's result: what the parse found, how far it read, and the value.
struct FloatIn {
    int flags;            // kFloatOverflow, kFloatUnderflow, kFloatNoDigits
    int length;
    long unused;
    double value;
};
enum {
    kFloatOverflow = 0x80,
    kFloatUnderflow = 0x100,
    kFloatNoDigits = 0x200
};
FloatIn* ParseFloat(FloatIn *result, const char *text);                                   // _fltin2

} // namespace Crt

#endif // DRIVING_PLATFORM_CRUNTIMEINTERNAL_H_
