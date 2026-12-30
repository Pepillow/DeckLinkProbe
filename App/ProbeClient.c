#include "ProbeClient.h"
#include "ProbeProtocol.h"

#include <IOKit/IOKitLib.h>
#include <string.h>

int32_t ProbeScan(ProbeCard *cards, int32_t capacity, int32_t *error)
{
    io_iterator_t iterator = IO_OBJECT_NULL;
    // El servicio se publica con el nombre de la clase del driver.
    kern_return_t ret = IOServiceGetMatchingServices(
        kIOMainPortDefault, IOServiceNameMatching("DeckLinkProbe"), &iterator);
    *error = ret;
    if (ret != KERN_SUCCESS) return -1;

    int32_t count = 0;
    io_service_t service;
    while ((service = IOIteratorNext(iterator)) != IO_OBJECT_NULL) {
        if (count < capacity) {
            ProbeCard *card = &cards[count++];
            memset(card, 0, sizeof(*card));

            io_connect_t connection = IO_OBJECT_NULL;
            card->openStatus = IOServiceOpen(service, mach_task_self(), 0, &connection);
            if (card->openStatus == KERN_SUCCESS) {
                uint32_t valueCount = kProbeValueCount;
                card->callStatus = IOConnectCallScalarMethod(
                    connection, kProbeMethodSnapshot, NULL, 0, card->values, &valueCount);
                IOServiceClose(connection);
            }
        }
        IOObjectRelease(service);
    }
    IOObjectRelease(iterator);
    return count;
}
