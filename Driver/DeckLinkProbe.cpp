#include <os/log.h>
#include <string.h>

#include <DriverKit/IOLib.h>
#include <DriverKit/IOUserClient.h>
#include <DriverKit/OSCollections.h>
#include <PCIDriverKit/PCIDriverKit.h>

#include "DeckLinkProbe.h"
#include "ProbeProtocol.h"

#define Log(fmt, ...) os_log(OS_LOG_DEFAULT, "DeckLinkProbe: " fmt "\n", ##__VA_ARGS__)

struct DeckLinkProbe_IVars {
    uint64_t snapshot[kProbeValueCount];
};

bool DeckLinkProbe::init()
{
    if (!super::init()) return false;
    ivars = IONewZero(DeckLinkProbe_IVars, 1);
    return ivars != nullptr;
}

void DeckLinkProbe::free()
{
    IOSafeDeleteNULL(ivars, DeckLinkProbe_IVars, 1);
    super::free();
}

// Recorre la lista estándar de capacidades PCI hasta la de PCI Express (0x10).
static uint8_t FindPCIeCapability(IOPCIDevice *pci)
{
    uint16_t status = 0;
    pci->ConfigurationRead16(0x06, &status);
    if (status == 0xFFFF || (status & 0x0010) == 0) return 0;

    uint8_t offset = 0;
    pci->ConfigurationRead8(0x34, &offset);
    for (int i = 0; i < 48; i++) {
        offset &= 0xFC;
        if (offset < 0x40) return 0;
        uint16_t header = 0xFFFF;
        pci->ConfigurationRead16(offset, &header);
        if (header == 0xFFFF) return 0;
        if ((header & 0xFF) == 0x10) return offset;
        offset = header >> 8;
    }
    return 0;
}

static void ReadSnapshot(IOPCIDevice *pci, uint64_t *s)
{
    uint32_t v32 = 0;
    pci->ConfigurationRead32(0x00, &v32);  s[kProbeID] = v32;
    v32 = 0;
    pci->ConfigurationRead32(0x2C, &v32);  s[kProbeSubsystem] = v32;
    v32 = 0;
    pci->ConfigurationRead32(0x08, &v32);  s[kProbeClassRev] = v32;

    if (uint8_t cap = FindPCIeCapability(pci)) {
        v32 = 0;
        pci->ConfigurationRead32(cap + 0x0C, &v32);
        s[kProbeLinkCap] = v32;
        uint16_t v16 = 0;
        pci->ConfigurationRead16(cap + 0x12, &v16);
        s[kProbeLinkStatus] = v16;
    }

    uint8_t bus = 0, dev = 0, fn = 0;
    if (pci->GetBusDeviceFunction(&bus, &dev, &fn) == kIOReturnSuccess) {
        s[kProbeLocation] = ((uint64_t)bus << 16) | ((uint64_t)dev << 8) | fn;
    }

    for (uint8_t bar = 0; bar < 6; bar++) {
        uint8_t memoryIndex = 0, type = 0;
        uint64_t size = 0;
        if (pci->GetBARInfo(bar, &memoryIndex, &size, &type) == kIOReturnSuccess) {
            s[kProbeBAR0 + bar] = size;
        }
    }
}

kern_return_t
IMPL(DeckLinkProbe, Start)
{
    kern_return_t ret = Start(provider, SUPERDISPATCH);
    if (ret != kIOReturnSuccess) {
        Log("super::Start ha fallado: 0x%08x", ret);
        return ret;
    }

    IOPCIDevice *pci = OSDynamicCast(IOPCIDevice, provider);
    if (pci == nullptr) {
        Log("el proveedor no es un IOPCIDevice");
        Stop(provider, SUPERDISPATCH);
        return kIOReturnNoDevice;
    }

    uint64_t *s = ivars->snapshot;
    s[kProbeVersion] = kProbeFormatVersion;

    // La sesión PCI se abre solo durante la lectura.
    ret = pci->Open(this, 0);
    s[kProbeOpenResult] = (uint32_t)ret;
    if (ret == kIOReturnSuccess) {
        ReadSnapshot(pci, s);
        pci->Close(this, 0);
        Log("tarjeta detectada, ID 0x%08x", (uint32_t)s[kProbeID]);
    } else {
        Log("Open ha fallado: 0x%08x", ret);
    }

    // Se publica aunque Open falle, para que la app pueda mostrar el error.
    RegisterService();
    return kIOReturnSuccess;
}

kern_return_t
IMPL(DeckLinkProbe, NewUserClient)
{
    IOService *client = nullptr;
    kern_return_t ret = Create(this, "UserClientProperties", &client);
    if (ret != kIOReturnSuccess) {
        Log("no se pudo crear el user client: 0x%08x", ret);
        return ret;
    }
    *userClient = OSDynamicCast(IOUserClient, client);
    if (*userClient == nullptr) {
        client->release();
        return kIOReturnError;
    }
    return kIOReturnSuccess;
}

uint32_t DeckLinkProbe::CopySnapshot(uint64_t *out, uint32_t capacity)
{
    uint32_t count = capacity < kProbeValueCount ? capacity : (uint32_t)kProbeValueCount;
    memcpy(out, ivars->snapshot, count * sizeof(uint64_t));
    return count;
}
