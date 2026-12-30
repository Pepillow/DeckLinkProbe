import SwiftUI
import UIKit

@main
struct DeckLinkProbeApp: App {
    var body: some Scene {
        WindowGroup { ContentView() }
    }
}

struct ContentView: View {
    @State private var cards: [Card] = []
    @State private var scanError: String?
    @Environment(\.openURL) private var openURL
    private let timer = Timer.publish(every: 2, on: .main, in: .common).autoconnect()

    var body: some View {
        NavigationStack {
            List {
                if let scanError {
                    Section("Error de IOKit") { Text(scanError) }
                }
                if cards.isEmpty {
                    Section {
                        Label("No se detecta ninguna tarjeta", systemImage: "cable.connector.slash")
                            .font(.headline)
                        Text("1. Activa el driver en Ajustes.\n2. Enciende la caja Thunderbolt.\n3. Desconecta y vuelve a conectar el cable.")
                        Button("Abrir Ajustes") {
                            if let url = URL(string: UIApplication.openSettingsURLString) { openURL(url) }
                        }
                    }
                }
                ForEach(cards) { card in
                    Section {
                        Label(card.title, systemImage: card.ok ? "checkmark.circle.fill" : "exclamationmark.triangle.fill")
                            .font(.headline)
                            .foregroundStyle(card.ok ? .green : .orange)
                        ForEach(card.rows) { row in
                            LabeledContent(row.label, value: row.value)
                        }
                    }
                }
            }
            .navigationTitle("DeckLink Probe")
            .toolbar {
                ShareLink("Compartir informe", item: report)
            }
        }
        .onAppear(perform: scan)
        .onReceive(timer) { _ in scan() }
    }

    private func scan() {
        var raw = [ProbeCard](repeating: ProbeCard(), count: Int(PROBE_MAX_CARDS))
        var error: Int32 = 0
        let count = ProbeScan(&raw, PROBE_MAX_CARDS, &error)
        scanError = count < 0 ? hex(UInt64(UInt32(bitPattern: error)), 8) : nil
        cards = raw.prefix(Int(max(count, 0))).enumerated().map { Card(index: $0.offset, raw: $0.element) }
    }

    private var report: String {
        let device = UIDevice.current
        let header = "DeckLink Probe\n\(device.model), \(device.systemName) \(device.systemVersion)"
        let body = cards.isEmpty ? "Ninguna tarjeta detectada" : cards.map(\.report).joined(separator: "\n\n")
        return [header, scanError.map { "Error de IOKit: \($0)" }, body].compactMap { $0 }.joined(separator: "\n\n")
    }
}
