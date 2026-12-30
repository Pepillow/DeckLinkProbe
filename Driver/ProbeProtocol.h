// Compartido por el driver y la app. Todo viaja como 16 valores de 64 bits.
#ifndef ProbeProtocol_h
#define ProbeProtocol_h

enum { kProbeMethodSnapshot = 0 };

enum {
    kProbeVersion = 0,   // versión de este formato
    kProbeOpenResult,    // resultado de IOPCIDevice::Open (0 = correcto)
    kProbeID,            // device ID << 16 | vendor ID
    kProbeSubsystem,     // subsystem ID << 16 | subsystem vendor ID
    kProbeClassRev,      // clase << 8 | revisión
    kProbeLinkCap,       // PCIe Link Capabilities (0 = no encontrado)
    kProbeLinkStatus,    // PCIe Link Status
    kProbeLocation,      // bus << 16 | dispositivo << 8 | función
    kProbeBAR0,          // tamaño en bytes de BAR0...BAR5 (0 = no usado)
    kProbeBAR5 = kProbeBAR0 + 5,
    kProbeReserved0,
    kProbeReserved1,
    kProbeValueCount     // 16, el máximo de escalares de IOKit
};

#define kProbeFormatVersion 1

#endif
