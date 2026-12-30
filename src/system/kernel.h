#ifndef KERNEL_H_
#define KERNEL_H_

// The kernel exports the dashboard uses that the XDK headers don't declare

#include <xtl.h>
#include <string>

typedef LONG NTSTATUS;

#ifdef _XBOX
#define KERNEL_EXPORT __declspec(dllimport)
#else
#define KERNEL_EXPORT // The Windows version has its own, in windows\xbox_kernel.cpp
#endif

struct KernelString
{
    USHORT Length;
    USHORT MaximumLength;
    char *Buffer;
};

struct KernelEvent
{
    ULONG state[4];
};

struct KernelStatus
{
    NTSTATUS Status;
    ULONG_PTR Information;
};

struct KernelObject
{
    HANDLE RootDirectory;
    KernelString *Name;
    ULONG Attributes;
};

struct KernelVersion
{
    USHORT Major;
    USHORT Minor;
    USHORT Build;
    USHORT Qfe;
};

struct KernelHardwareInfo
{
    ULONG Flags;
    UCHAR GpuRevision;
    UCHAR McpRevision;
    UCHAR Reserved[2];
};

extern "C"
{
    KERNEL_EXPORT extern KernelString XeImageFileName;
    KERNEL_EXPORT extern KernelString HalDiskModelNumber;
    KERNEL_EXPORT extern KernelVersion XboxKrnlVersion;
    KERNEL_EXPORT extern KernelHardwareInfo XboxHardwareInfo;
    KERNEL_EXPORT extern const UCHAR XboxHDKey[16];
    KERNEL_EXPORT extern const UCHAR XboxEEPROMKey[16];

    KERNEL_EXPORT NTSTATUS __stdcall IoCreateSymbolicLink(KernelString *link, KernelString *device);
    KERNEL_EXPORT NTSTATUS __stdcall IoDeleteSymbolicLink(KernelString *link);
    KERNEL_EXPORT NTSTATUS __stdcall IoDismountVolumeByName(KernelString *device);

    // The dispatch level keeps everything else on the console waiting
    KERNEL_EXPORT UCHAR __stdcall KeRaiseIrqlToDpcLevel();
    KERNEL_EXPORT void __fastcall KfLowerIrql(UCHAR level);
    KERNEL_EXPORT void __stdcall KeInitializeEvent(KernelEvent *event, int type, BOOLEAN state);
    KERNEL_EXPORT LONG __stdcall KeSetEvent(KernelEvent *event, LONG boost, BOOLEAN wait);
    KERNEL_EXPORT NTSTATUS __stdcall KeWaitForSingleObject(void *object, int reason, int mode, BOOLEAN alertable, LARGE_INTEGER *timeout);

    KERNEL_EXPORT BOOLEAN __stdcall MmIsAddressValid(void *address);

    KERNEL_EXPORT NTSTATUS __stdcall NtOpenFile(HANDLE *file, ULONG access, KernelObject *object, KernelStatus *status, ULONG share, ULONG options);
    KERNEL_EXPORT NTSTATUS __stdcall NtReadFile(HANDLE file, HANDLE event, void *apc, void *context, KernelStatus *status, void *data, ULONG size,
                                                LARGE_INTEGER *offset);
    KERNEL_EXPORT NTSTATUS __stdcall NtWriteFile(HANDLE file, HANDLE event, void *apc, void *context, KernelStatus *status, void *data, ULONG size,
                                                 LARGE_INTEGER *offset);
    KERNEL_EXPORT NTSTATUS __stdcall NtClose(HANDLE handle);

    KERNEL_EXPORT void __stdcall XcHMAC(const UCHAR *key, ULONG key_size, const UCHAR *data, ULONG size, const UCHAR *more, ULONG more_size, UCHAR *digest);
    KERNEL_EXPORT void __stdcall XcDESKeyParity(UCHAR *key, ULONG size);
    KERNEL_EXPORT void __stdcall XcKeyTable(ULONG cipher, UCHAR *table, const UCHAR *key);
    KERNEL_EXPORT void __stdcall XcBlockCryptCBC(ULONG cipher, ULONG size, UCHAR *output, const UCHAR *input, UCHAR *table, ULONG encrypt, UCHAR *feedback);

    KERNEL_EXPORT NTSTATUS __stdcall ExQueryNonVolatileSetting(ULONG setting, ULONG *type, void *value, ULONG size, ULONG *result_size);
    KERNEL_EXPORT NTSTATUS __stdcall ExSaveNonVolatileSetting(ULONG setting, ULONG type, void *value, ULONG size);
    KERNEL_EXPORT NTSTATUS __stdcall NtSetSystemTime(LARGE_INTEGER *time, LARGE_INTEGER *previous);

    KERNEL_EXPORT NTSTATUS __stdcall HalReadSMBusValue(UCHAR address, UCHAR command, BOOLEAN read_word, ULONG *value);
    KERNEL_EXPORT NTSTATUS __stdcall HalWriteSMBusValue(UCHAR address, UCHAR command, BOOLEAN write_word, ULONG value);
    KERNEL_EXPORT NTSTATUS __stdcall HalReadSMCTrayState(ULONG *state, ULONG *change_count);
    KERNEL_EXPORT void __stdcall HalInitiateShutdown();
}

// Points into text
inline KernelString MakeKernelString(const std::string &text)
{
    KernelString string;
    string.Length = (USHORT)text.size();
    string.MaximumLength = (USHORT)(text.size() + 1);
    string.Buffer = const_cast<char *>(text.c_str());
    return string;
}

#endif // KERNEL_H_
