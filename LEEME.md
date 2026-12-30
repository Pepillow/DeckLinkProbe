# DeckLink Probe: ¿ve tu iPad la DeckLink?

Un driver mínimo para iPadOS y una app que muestra si la tarjeta aparece por Thunderbolt.
**No da vídeo.** Solo lee la identificación PCI de la tarjeta; no cambia su firmware ni sus ajustes.

## Necesitas

- iPad Pro con chip M y Thunderbolt, con iPadOS 17 o posterior.
- Mac con Xcode 16 o posterior.
- Cuenta de pago del Apple Developer Program (la gratuita no permite drivers).
- DeckLink en una caja Thunderbolt con alimentación propia y un cable Thunderbolt.

## 1. Comprueba el hardware en el Mac

Conecta la caja al Mac y ejecuta en Terminal:

    system_profiler SPPCIDataType SPThunderboltDataType

Debe aparecer la tarjeta (fabricante `0xbdbd`). Si no aparece ahí, tampoco lo hará en el iPad.

## 2. Configura el proyecto

1. Abre `Config.xcconfig` y cambia las dos líneas: tu Team ID y tu identificador.
2. Abre `DeckLinkProbe.xcodeproj`.
3. En **Signing & Capabilities** revisa los dos targets:
   - `DeckLinkProbe`: capacidad **Communicates with Drivers**.
   - `DeckLinkProbeDriver`: capacidades **DriverKit** y **DriverKit PCI (development)**.

Si Xcode dice que el perfil no coincide con los permisos del driver, borra el contenido de
`Driver/Driver.entitlements` (deja `<dict></dict>`) y vuelve a añadir esas dos capacidades con **+ Capability**.

## 3. Instala y prueba

1. Conecta el iPad al Mac, activa el **Modo de desarrollador** en el iPad si te lo pide y elige el iPad como destino.
2. Pulsa **Run** con el esquema `DeckLinkProbe`.
3. En el iPad, abre **Ajustes > DeckLink Probe > Drivers** (o **Ajustes > General > Drivers**) y activa el driver.
4. Desconecta el iPad del Mac. Enciende la caja y conéctala al iPad.
5. Abre la app. Busca la tarjeta cada 2 segundos.

## Qué significa el resultado

| Pantalla | Significado |
|---|---|
| Verde, con el nombre de la tarjeta | El iPad la ve y puede leerla. Pulsa **Compartir informe** y adjúntalo a la petición a Blackmagic. |
| Naranja, con códigos de error | La tarjeta aparece, pero algo impide leerla. Guarda los códigos. |
| No se detecta ninguna tarjeta | Driver sin activar, caja sin corriente, cable que no es Thunderbolt, o iPadOS no carga el driver. |

Para ver los mensajes del driver: app **Consola** del Mac, selecciona el iPad y filtra por `DeckLinkProbe`.
