#include "usb_stick.h"
#include "kernel.h"
#include <string.h>

// Inside XAPI's library. The layouts are those of RXDK's xapilib.lib and
// xapilibd.lib; only what is used here is named.

union _URB;

class IUsbDevice
{
  public:
    long SubmitRequest(union _URB *request);
    long CancelRequest(union _URB *request);
};

struct UsbRequest
{
    UCHAR size; // Of this structure: BULK_REQUEST_SIZE or CONTROL_REQUEST_SIZE
    UCHAR function;
    USHORT unused;
    LONG status;
    void(__stdcall *done)(union _URB *request, void *context); // At dispatch level
    void *context;
    ULONG endpoint; // 0 for the control endpoint
    ULONG data_size;
    void *data;
    UCHAR direction;
    UCHAR allow_short;
    UCHAR interrupt_delay;
    UCHAR toggle;
    ULONG controller[2];
    UCHAR setup_type;
    UCHAR setup_request;
    USHORT setup_value;
    USHORT setup_index;
    USHORT setup_length;
};

struct MU_DEVICE_STATE // XAPI's _MU_DEVICE_EXTENSION
{
    ULONG unused1[3];
    ULONG flags;
    ULONG unused2[4];
    ULONG in_endpoint; // Handles, 0 when closed
    ULONG out_endpoint;
};

struct MU_UNIT
{
    IUsbDevice *device; // NULL when nothing is plugged in
    UCHAR interface_number;
    UCHAR in_address;
    UCHAR out_address;
    UCHAR unused;
    MU_DEVICE_STATE *state; // NULL when it isn't open
};

struct MU_DRIVER_EXTENSION
{
    UCHAR unused[0x300C];
    MU_UNIT *units; // By port * 2 + slot
};
extern MU_DRIVER_EXTENSION MU_DriverExtension;

static const ULONG MU_FLAGS_GONE = 6; // Being removed, or was

static const UCHAR BULK_REQUEST_SIZE = 0x28;
static const UCHAR CONTROL_REQUEST_SIZE = 0x30;
static const UCHAR STATE_REQUEST_SIZE = 0x18;
static const UCHAR FUNCTION_SET_ENDPOINT_STATE = 0x05;
static const UCHAR FUNCTION_CONTROL_TRANSFER = 0x40;
static const UCHAR FUNCTION_TRANSFER = 0x41;
static const UCHAR DIRECTION_OUT = 1;
static const UCHAR DIRECTION_IN = 2;
static const ULONG ENDPOINT_RESTART = 4; // No longer halted, and its data toggle starts over
static const LONG STATUS_KIND = 0x0F;
static const LONG STATUS_KIND_STALL = 4;

// The controller's driver only reserves room for this much at a time
static const DWORD CHUNK_SIZE = 1024;
static const int CHUNKS_IN_FLIGHT = 2;

// The bulk-only transport's packets

#pragma pack(push, 1)
struct CommandPacket
{
    DWORD signature;
    DWORD tag;
    DWORD data_size;
    UCHAR flags;
    UCHAR unit;
    UCHAR command_size;
    UCHAR command[16];
};
struct StatusPacket
{
    DWORD signature;
    DWORD tag;
    DWORD residue;
    UCHAR status;
};
#pragma pack(pop)

static const DWORD COMMAND_SIGNATURE = 0x43425355; // "USBC"
static const DWORD STATUS_SIGNATURE = 0x53425355;  // "USBS"
static const UCHAR STATUS_REFUSED = 1;

struct UsbCommand
{
    UCHAR bytes[10];
    int size;
    bool in;
    void *data;
    DWORD data_size;
};

static const DWORD PACKET_TIMEOUT_MS = 3000;
static const DWORD DATA_TIMEOUT_MS = 10000;
static const DWORD CONTROL_TIMEOUT_MS = 1000;
static const DWORD LARGEST_TRANSFER = 64 * 1024; // Some sticks stop at 120 KB
static const int TRIES = 3;

static const int SENSE_NOT_READY = 2;
static const int SENSE_MEDIUM_ERROR = 3;
static const int SENSE_DEVICE_ERROR = 4;
static const int SENSE_ATTENTION = 6;
static const int SENSE_WRITE_PROTECTED = 7;
static const int CODE_MEDIUM_CHANGED = 0x28;
static const int CODE_NO_MEDIUM = 0x3A;

static MU_UNIT &unit_at(int unit)
{
    return MU_DriverExtension.units[unit];
}

// Only at dispatch level is the answer still true a moment later
static bool is_open(const MU_UNIT &unit)
{
    return unit.device != NULL && unit.state != NULL && (unit.state->flags & MU_FLAGS_GONE) == 0 && unit.state->in_endpoint != 0 &&
           unit.state->out_endpoint != 0;
}

// Requests on their way

struct UsbTransfer
{
    MU_UNIT *unit;
    bool in;
    UCHAR *data;
    DWORD size;
    DWORD queued;
    int in_flight;
    LONG error; // The first bad status, 0 if there is none
    UsbRequest requests[CHUNKS_IN_FLIGHT];
    bool is_active[CHUNKS_IN_FLIGHT];
    KernelEvent finished;
};

static void __stdcall transfer_done(union _URB *urb, void *context);

// At dispatch level. The controller's driver calls transfer_done() for every
// request, also for those it refuses.
static void submit_chunk(UsbTransfer &transfer, int index)
{
    const DWORD left = transfer.size - transfer.queued;
    UsbRequest &request = transfer.requests[index];
    memset(&request, 0, sizeof(request));
    request.size = BULK_REQUEST_SIZE;
    request.function = FUNCTION_TRANSFER;
    request.done = transfer_done;
    request.context = &transfer;
    request.endpoint = transfer.in ? transfer.unit->state->in_endpoint : transfer.unit->state->out_endpoint;
    request.data = transfer.data + transfer.queued;
    request.data_size = (left < CHUNK_SIZE) ? left : CHUNK_SIZE;
    request.direction = transfer.in ? DIRECTION_IN : DIRECTION_OUT;
    // With a second chunk queued, a short one must stop the endpoint, or the
    // next packet would end up in the wrong place
    request.allow_short = (transfer.size <= CHUNK_SIZE) ? 1 : 0;
    transfer.queued += request.data_size;
    transfer.is_active[index] = true;
    transfer.in_flight++;
    transfer.unit->device->SubmitRequest((union _URB *)&request);
}

static void cancel_chunks(UsbTransfer &transfer)
{
    for (int i = 0; i < CHUNKS_IN_FLIGHT; i++)
    {
        if (transfer.is_active[i] && is_open(*transfer.unit))
        {
            transfer.unit->device->CancelRequest((union _URB *)&transfer.requests[i]);
        }
    }
}

static void __stdcall transfer_done(union _URB *urb, void *context)
{
    UsbTransfer &transfer = *(UsbTransfer *)context;
    const UsbRequest &request = *(const UsbRequest *)urb;
    const int index = (int)(&request - transfer.requests);
    transfer.is_active[index] = false;
    transfer.in_flight--;
    if (request.status < 0)
    {
        if (transfer.error == 0)
        {
            transfer.error = request.status;
            cancel_chunks(transfer);
        }
    }
    else if (transfer.error == 0 && transfer.queued < transfer.size && is_open(*transfer.unit))
    {
        submit_chunk(transfer, index);
    }
    if (transfer.in_flight == 0)
    {
        KeSetEvent(&transfer.finished, 0, FALSE);
    }
}

static bool wait_for(KernelEvent &event, DWORD timeout_ms)
{
    LARGE_INTEGER timeout;
    timeout.QuadPart = -(LONGLONG)timeout_ms * 10000;
    return KeWaitForSingleObject(&event, 0, 0, FALSE, &timeout) == 0;
}

// False if it failed. A device that says no stalls the endpoint.
bool UsbStick::Transfer(bool in, void *data, DWORD size, DWORD timeout_ms, bool &stalled)
{
    UsbTransfer transfer;
    memset(&transfer, 0, sizeof(transfer));
    transfer.unit = &unit_at(m_unit);
    transfer.in = in;
    transfer.data = (UCHAR *)data;
    transfer.size = size;
    KeInitializeEvent(&transfer.finished, 0, FALSE);
    stalled = false;

    const UCHAR old_level = KeRaiseIrqlToDpcLevel();
    for (int i = 0; i < CHUNKS_IN_FLIGHT; i++)
    {
        if (transfer.error == 0 && transfer.queued < size && is_open(*transfer.unit))
        {
            submit_chunk(transfer, i);
        }
    }
    const bool submitted = transfer.queued > 0;
    KfLowerIrql(old_level);
    if (!submitted)
    {
        return false;
    }
    if (!wait_for(transfer.finished, timeout_ms))
    {
        const UCHAR level = KeRaiseIrqlToDpcLevel();
        transfer.error = -1;
        cancel_chunks(transfer);
        KfLowerIrql(level);
        // The requests are on this stack: they must be over
        KeWaitForSingleObject(&transfer.finished, 0, 0, FALSE, NULL);
        return false;
    }
    stalled = transfer.error != 0 && (transfer.error & STATUS_KIND) == STATUS_KIND_STALL;
    return transfer.error == 0;
}

struct ControlTransfer
{
    UsbRequest request;
    KernelEvent finished;
};

static void __stdcall control_done(union _URB *, void *context)
{
    KeSetEvent(&((ControlTransfer *)context)->finished, 0, FALSE);
}

// A control request without data
bool UsbStick::Control(int type, int request, int index)
{
    ControlTransfer control;
    memset(&control, 0, sizeof(control));
    KeInitializeEvent(&control.finished, 0, FALSE);
    control.request.size = CONTROL_REQUEST_SIZE;
    control.request.function = FUNCTION_CONTROL_TRANSFER;
    control.request.done = control_done;
    control.request.context = &control;
    control.request.setup_type = (UCHAR)type;
    control.request.setup_request = (UCHAR)request;
    control.request.setup_index = (USHORT)index;

    MU_UNIT &unit = unit_at(m_unit);
    UCHAR level = KeRaiseIrqlToDpcLevel();
    const bool open = is_open(unit);
    if (open)
    {
        unit.device->SubmitRequest((union _URB *)&control.request);
    }
    KfLowerIrql(level);
    if (!open)
    {
        return false;
    }
    if (!wait_for(control.finished, CONTROL_TIMEOUT_MS))
    {
        level = KeRaiseIrqlToDpcLevel();
        if (is_open(unit))
        {
            unit.device->CancelRequest((union _URB *)&control.request);
        }
        KfLowerIrql(level);
        KeWaitForSingleObject(&control.finished, 0, 0, FALSE, NULL);
        return false;
    }
    return control.request.status >= 0;
}

// On both ends: the controller's endpoint, then the device's
bool UsbStick::ClearHalt(bool in)
{
    static const int CLEAR_FEATURE = 1;
    static const int TO_ENDPOINT = 2;
    MU_UNIT &unit = unit_at(m_unit);
    UsbRequest request;
    memset(&request, 0, sizeof(request));
    request.size = STATE_REQUEST_SIZE;
    request.function = FUNCTION_SET_ENDPOINT_STATE;
    request.data_size = ENDPOINT_RESTART;

    const UCHAR level = KeRaiseIrqlToDpcLevel();
    const bool open = is_open(unit);
    if (open)
    {
        request.endpoint = in ? unit.state->in_endpoint : unit.state->out_endpoint;
        unit.device->SubmitRequest((union _URB *)&request);
    }
    KfLowerIrql(level);
    return open && Control(TO_ENDPOINT, CLEAR_FEATURE, in ? unit.in_address : unit.out_address);
}

// The transport's reset: the device forgets the command it was at
void UsbStick::Recover()
{
    static const int MASS_STORAGE_RESET = 0xFF;
    static const int CLASS_TO_INTERFACE = 0x21;
    Control(CLASS_TO_INTERFACE, MASS_STORAGE_RESET, unit_at(m_unit).interface_number);
    ClearHalt(true);
    ClearHalt(false);
}

UsbStick::UsbStick() : m_unit(0), m_tag(0), m_sector_size(0), m_sector_count(0), m_write_protected(false), m_has_lost_medium(false)
{
}

void UsbStick::Attach(int port, int slot)
{
    m_unit = port * 2 + slot;
    m_sector_size = 0;
    m_sector_count = 0;
    m_write_protected = false;
}

bool UsbStick::IsPresent() const
{
    return is_open(unit_at(m_unit));
}

bool UsbStick::ReadStatus(bool &refused)
{
    StatusPacket status;
    memset(&status, 0, sizeof(status));
    bool stalled;
    if (!Transfer(true, &status, sizeof(status), DATA_TIMEOUT_MS, stalled))
    {
        // It may stall this once
        if (!stalled || !ClearHalt(true) || !Transfer(true, &status, sizeof(status), DATA_TIMEOUT_MS, stalled))
        {
            return false;
        }
    }
    refused = (status.status == STATUS_REFUSED);
    return status.signature == STATUS_SIGNATURE && status.tag == m_tag && status.status <= STATUS_REFUSED;
}

UsbStick::Result UsbStick::Run(const UsbCommand &command)
{
    CommandPacket packet;
    memset(&packet, 0, sizeof(packet));
    packet.signature = COMMAND_SIGNATURE;
    packet.tag = ++m_tag;
    packet.data_size = command.data_size;
    packet.flags = command.in ? 0x80 : 0;
    packet.command_size = (UCHAR)command.size;
    memcpy(packet.command, command.bytes, command.size);

    bool stalled = false;
    bool ok = Transfer(false, &packet, sizeof(packet), PACKET_TIMEOUT_MS, stalled);
    bool data_ok = true;
    if (ok && command.data_size > 0)
    {
        data_ok = Transfer(command.in, command.data, command.data_size, DATA_TIMEOUT_MS, stalled);
        ok = data_ok || (stalled && ClearHalt(command.in));
    }
    bool refused = false;
    if (!ok || !ReadStatus(refused))
    {
        Recover();
        return COMMAND_BROKEN;
    }
    return (refused || !data_ok) ? COMMAND_REFUSED : COMMAND_DONE;
}

static UsbCommand make_command(int code, int size, bool in, void *data, DWORD data_size)
{
    UsbCommand command;
    memset(&command, 0, sizeof(command));
    command.bytes[0] = (UCHAR)code;
    command.size = size;
    command.in = in;
    command.data = data;
    command.data_size = data_size;
    return command;
}

static void put_big_endian(UCHAR *bytes, DWORD value, int size)
{
    for (int i = 0; i < size; i++)
    {
        bytes[i] = (UCHAR)(value >> (8 * (size - 1 - i)));
    }
}

static DWORD get_big_endian(const UCHAR *bytes)
{
    return ((DWORD)bytes[0] << 24) | ((DWORD)bytes[1] << 16) | ((DWORD)bytes[2] << 8) | bytes[3];
}

bool UsbStick::ReadSense(int &key, int &code)
{
    static const int REQUEST_SENSE = 0x03;
    UCHAR sense[18] = {0};
    UsbCommand command = make_command(REQUEST_SENSE, 6, true, sense, sizeof(sense));
    command.bytes[4] = sizeof(sense);
    if (Run(command) != COMMAND_DONE)
    {
        return false;
    }
    key = sense[2] & 0x0F;
    code = sense[12];
    return true;
}

int UsbStick::ReadRefusal()
{
    int key = 0;
    int code = 0;
    if (!ReadSense(key, code))
    {
        return -1;
    }
    const bool is_changed = key == SENSE_ATTENTION && code == CODE_MEDIUM_CHANGED;
    const bool is_missing = key == SENSE_NOT_READY && code == CODE_NO_MEDIUM;
    m_has_lost_medium = m_has_lost_medium || is_changed || is_missing;
    m_write_protected = m_write_protected || key == SENSE_WRITE_PROTECTED;
    return key;
}

// Never on another card than the one that was started: what is written belongs
// to the file system of the old one
bool UsbStick::RunWithRetries(const UsbCommand &command)
{
    for (int i = 0; i < TRIES && IsPresent() && !m_has_lost_medium; i++)
    {
        const Result result = Run(command);
        if (result == COMMAND_DONE)
        {
            return true;
        }
        if (result == COMMAND_REFUSED && ReadRefusal() == SENSE_WRITE_PROTECTED)
        {
            return false;
        }
    }
    return false;
}

bool UsbStick::ReadCapacity()
{
    static const int READ_CAPACITY = 0x25;
    UCHAR capacity[8] = {0};
    if (!RunWithRetries(make_command(READ_CAPACITY, 10, true, capacity, sizeof(capacity))))
    {
        return false;
    }
    const DWORD last_sector = get_big_endian(capacity);
    m_sector_size = get_big_endian(capacity + 4);
    m_sector_count = (unsigned long long)last_sector + 1;
    // Over 2 TB it can't be told with this command
    return last_sector != 0xFFFFFFFF && m_sector_size >= 512 && m_sector_size <= 4096 && (m_sector_size & (m_sector_size - 1)) == 0;
}

// The first commands after plugging in are often refused with an "attention"
UsbStick::State UsbStick::Start()
{
    static const int TEST_UNIT_READY = 0x00;
    static const int ATTENTIONS = 5;
    m_has_lost_medium = false;
    for (int i = 0; i < ATTENTIONS && IsPresent(); i++)
    {
        const Result result = Run(make_command(TEST_UNIT_READY, 6, false, NULL, 0));
        if (result == COMMAND_DONE)
        {
            return ReadCapacity() ? READY : m_has_lost_medium ? STARTING : UNUSABLE;
        }
        int key = SENSE_ATTENTION;
        int code = 0;
        if (result == COMMAND_REFUSED && ReadSense(key, code) && key == SENSE_NOT_READY)
        {
            return STARTING;
        }
    }
    return IsPresent() ? STARTING : UNUSABLE;
}

bool UsbStick::MoveSectors(bool in, unsigned long long sector, unsigned int count, unsigned char *data)
{
    static const int READ_SECTORS = 0x28;
    static const int WRITE_SECTORS = 0x2A;
    if (m_sector_size == 0 || sector + count > m_sector_count)
    {
        return false;
    }
    const unsigned int most = LARGEST_TRANSFER / m_sector_size;
    while (count > 0)
    {
        const unsigned int now = (count < most) ? count : most;
        UsbCommand command = make_command(in ? READ_SECTORS : WRITE_SECTORS, 10, in, data, now * m_sector_size);
        put_big_endian(command.bytes + 2, (DWORD)sector, 4);
        put_big_endian(command.bytes + 7, now, 2);
        if (!RunWithRetries(command))
        {
            return false;
        }
        sector += now;
        count -= now;
        data += now * m_sector_size;
    }
    return true;
}

bool UsbStick::Read(unsigned long long sector, unsigned int count, void *data)
{
    return MoveSectors(true, sector, count, (unsigned char *)data);
}

bool UsbStick::Write(unsigned long long sector, unsigned int count, const void *data)
{
    return MoveSectors(false, sector, count, (unsigned char *)const_cast<void *>(data));
}

// Devices without a cache may refuse it, which is as good, unless they say that
// something went wrong
bool UsbStick::Flush()
{
    static const int SYNCHRONIZE_CACHE = 0x35;
    const Result result = m_has_lost_medium ? COMMAND_BROKEN : Run(make_command(SYNCHRONIZE_CACHE, 10, false, NULL, 0));
    if (result != COMMAND_REFUSED)
    {
        return result == COMMAND_DONE;
    }
    const int key = ReadRefusal();
    return !m_has_lost_medium && key != SENSE_MEDIUM_ERROR && key != SENSE_DEVICE_ERROR;
}
