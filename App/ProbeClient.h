#ifndef ProbeClient_h
#define ProbeClient_h

#include <stdint.h>

#define PROBE_MAX_CARDS 8
#define PROBE_VALUES 16

typedef struct {
    int32_t  openStatus;            // IOServiceOpen
    int32_t  callStatus;            // lectura de la foto
    uint64_t values[PROBE_VALUES];  // ver ProbeProtocol.h
} ProbeCard;

// Rellena `cards` y devuelve cuántas tarjetas hay, o -1 si IOKit falla
// (en ese caso *error lleva el código).
int32_t ProbeScan(ProbeCard *cards, int32_t capacity, int32_t *error);

#endif
