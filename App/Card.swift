import Foundation

struct Card: Identifiable {
    let id: Int
    let title: String
    let ok: Bool
    let rows: [Row]

    struct Row: Identifiable {
        let label: String
        let value: String
        var id: String { label }
    }

    // Solo los modelos que nos interesan; el resto se muestra por su ID.
    private static let models: [UInt64: String] = [
        0xA140: "DeckLink Duo 2",
        0xA14B: "DeckLink 8K Pro",
        0xA13F: "DeckLink Quad 2",
        0xA13D: "DeckLink 4K Pro",
    ]

    init(index: Int, raw: ProbeCard) {
        id = index
        let v = withUnsafeBytes(of: raw.values) { Array($0.bindMemory(to: UInt64.self)) }
        func at(_ i: Int) -> UInt64 { v[i] }

        guard raw.openStatus == 0, raw.callStatus == 0, at(1) == 0 else {
            title = "Tarjeta detectada, pero no se puede leer"
            ok = false
            rows = [
                Row(label: "Conexión con el driver", value: hex(UInt64(UInt32(bitPattern: raw.openStatus)), 8)),
                Row(label: "Lectura", value: hex(UInt64(UInt32(bitPattern: raw.callStatus)), 8)),
                Row(label: "Apertura PCI", value: hex(at(1), 8)),
            ]
            return
        }

        let vendor = at(2) & 0xFFFF
        let device = (at(2) >> 16) & 0xFFFF
        title = Card.models[device] ?? "Dispositivo Blackmagic \(hex(device, 4))"
        ok = vendor == 0xBDBD

        var r = [
            Row(label: "Fabricante / dispositivo", value: "\(hex(vendor, 4)) / \(hex(device, 4))"),
            Row(label: "Subsistema", value: "\(hex(at(3) & 0xFFFF, 4)) / \(hex((at(3) >> 16) & 0xFFFF, 4))"),
            Row(label: "Clase / revisión", value: "\(hex(at(4) >> 8, 6)) / \(hex(at(4) & 0xFF, 2))"),
            Row(label: "Enlace PCIe actual", value: Card.link(at(6))),
            Row(label: "Enlace PCIe máximo", value: Card.link(at(5))),
            Row(label: "Bus:dispositivo.función", value: "\((at(7) >> 16) & 0xFF):\((at(7) >> 8) & 0xFF).\(at(7) & 0xFF)"),
        ]
        for bar in 0..<6 where at(8 + bar) > 0 {
            r.append(Row(label: "BAR\(bar)", value: "\(at(8 + bar) / 1024) KB"))
        }
        rows = r
    }

    private static func link(_ register: UInt64) -> String {
        let generation = register & 0xF
        let width = (register >> 4) & 0x3F
        return generation == 0 ? "No disponible" : "Gen \(generation) x\(width)"
    }

    var report: String {
        ([title] + rows.map { "  \($0.label): \($0.value)" }).joined(separator: "\n")
    }
}

func hex(_ value: UInt64, _ digits: Int) -> String {
    let s = String(value, radix: 16, uppercase: true)
    return "0x" + String(repeating: "0", count: max(0, digits - s.count)) + s
}
