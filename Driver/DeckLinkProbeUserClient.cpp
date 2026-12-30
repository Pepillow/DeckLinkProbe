#include <DriverKit/IOLib.h>
#include <DriverKit/IOUserClient.h>

#include "DeckLinkProbe.h"
#include "DeckLinkProbeUserClient.h"
#include "ProbeProtocol.h"

struct DeckLinkProbeUserClient_IVars {
    DeckLinkProbe *driver;
};

bool DeckLinkProbeUserClient::init()
{
    if (!super::init()) return false;
    ivars = IONewZero(DeckLinkProbeUserClient_IVars, 1);
    return ivars != nullptr;
}

void DeckLinkProbeUserClient::free()
{
    if (ivars != nullptr) {
        OSSafeReleaseNULL(ivars->driver);
    }
    IOSafeDeleteNULL(ivars, DeckLinkProbeUserClient_IVars, 1);
    super::free();
}

kern_return_t
IMPL(DeckLinkProbeUserClient, Start)
{
    kern_return_t ret = Start(provider, SUPERDISPATCH);
    if (ret != kIOReturnSuccess) return ret;

    DeckLinkProbe *driver = OSDynamicCast(DeckLinkProbe, provider);
    if (driver == nullptr) {
        Stop(provider, SUPERDISPATCH);
        return kIOReturnBadArgument;
    }
    driver->retain();
    ivars->driver = driver;
    return kIOReturnSuccess;
}

kern_return_t
IMPL(DeckLinkProbeUserClient, Stop)
{
    return Stop(provider, SUPERDISPATCH);
}

kern_return_t
DeckLinkProbeUserClient::ExternalMethod(uint64_t selector,
                                        IOUserClientMethodArguments *arguments,
                                        const IOUserClientMethodDispatch *dispatch,
                                        OSObject *target,
                                        void *reference)
{
    if (selector != kProbeMethodSnapshot) return kIOReturnUnsupported;
    if (ivars->driver == nullptr) return kIOReturnNotAttached;
    if (arguments == nullptr || arguments->scalarOutput == nullptr ||
        arguments->scalarOutputCount < kProbeValueCount) {
        return kIOReturnBadArgument;
    }
    arguments->scalarOutputCount =
        ivars->driver->CopySnapshot(arguments->scalarOutput, arguments->scalarOutputCount);
    return kIOReturnSuccess;
}
