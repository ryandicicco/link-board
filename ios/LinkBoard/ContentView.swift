import SwiftUI
import WebKit

// The app is a thin shell around the live board, so board changes show up without reinstalling.
let boardURL = URL(string: "https://ryandicicco.github.io/link-board/?app=ios")!
let versionURL = URL(string: "https://ryandicicco.github.io/link-board/ios-version.json")!

/// Bump this, and "build" in ios-version.json, whenever the Swift code in this folder changes.
/// When the number online is higher than this one, the app shows a "rebuild in Xcode" banner.
let shellBuild = 1

let wood = Color(red: 0x2a / 255, green: 0x1d / 255, blue: 0x14 / 255)
let cream = Color(red: 0xf1 / 255, green: 0xdc / 255, blue: 0xbd / 255)
let ink = Color(red: 0x3b / 255, green: 0x24 / 255, blue: 0x13 / 255)

struct Banner: Identifiable, Equatable {
    let id: String
    let title: String
    let message: String
}

struct ShellVersion: Decodable {
    let build: Int
    let notes: String?
}

@MainActor
final class BoardModel: ObservableObject {
    @Published var banners: [Banner] = []
    @Published var loadFailed = false
    weak var webView: WKWebView?
    private var lastLoad = Date.distantPast

    func reload(fresh: Bool) {
        let policy: URLRequest.CachePolicy = fresh ? .reloadRevalidatingCacheData : .useProtocolCachePolicy
        webView?.load(URLRequest(url: boardURL, cachePolicy: policy))
        lastLoad = Date()
    }

    /// Coming back to the app: pick up any new version of the board, then run the checks.
    func becameActive() {
        if Date().timeIntervalSince(lastLoad) > 5 * 60 { reload(fresh: true) }
        checkForUpdates()
        checkExpiry()
    }

    func show(_ banner: Banner) {
        if let i = banners.firstIndex(where: { $0.id == banner.id }) { banners[i] = banner } else { banners.append(banner) }
    }

    func hide(_ id: String) { banners.removeAll { $0.id == id } }

    /// Is there a newer version of this Swift code? (Board changes don't need this; they load live.)
    func checkForUpdates() {
        Task {
            var parts = URLComponents(url: versionURL, resolvingAgainstBaseURL: false)!
            parts.queryItems = [URLQueryItem(name: "t", value: String(Int(Date().timeIntervalSince1970)))]
            var request = URLRequest(url: parts.url!)
            request.cachePolicy = .reloadIgnoringLocalCacheData
            guard let (data, _) = try? await URLSession.shared.data(for: request),
                  let online = try? JSONDecoder().decode(ShellVersion.self, from: data) else { return }
            if online.build > shellBuild {
                let notes = online.notes.map { "\($0) " } ?? ""
                show(Banner(id: "update", title: "App update available",
                            message: "\(notes)Pull the latest code, open the project in Xcode and press Run to install it."))
            } else {
                hide("update")
            }
        }
    }

    /// Free Apple accounts sign apps for 7 days. Warn before it stops opening.
    func checkExpiry() {
        guard let expires = provisioningExpiry() else { return }
        let days = Calendar.current.dateComponents([.day], from: Date(), to: expires).day ?? 0
        if days <= 2 {
            let when = days <= 0 ? "today" : days == 1 ? "tomorrow" : "in \(days) days"
            show(Banner(id: "expiry", title: "Reinstall soon",
                        message: "This install expires \(when). Plug your phone into your Mac, open the project in Xcode and press Run."))
        } else {
            hide("expiry")
        }
    }

    private func provisioningExpiry() -> Date? {
        guard let url = Bundle.main.url(forResource: "embedded", withExtension: "mobileprovision"),
              let data = try? Data(contentsOf: url),
              let text = String(data: data, encoding: .isoLatin1),
              let start = text.range(of: "<?xml"),
              let end = text.range(of: "</plist>") else { return nil } // no profile, e.g. in the Simulator
        let xml = Data(String(text[start.lowerBound..<end.upperBound]).utf8)
        let plist = try? PropertyListSerialization.propertyList(from: xml, format: nil) as? [String: Any]
        return plist?["ExpirationDate"] as? Date
    }
}

struct ContentView: View {
    @StateObject private var model = BoardModel()
    @Environment(\.scenePhase) private var scenePhase

    var body: some View {
        ZStack(alignment: .top) {
            wood.ignoresSafeArea()
            // Sits between the status bar and the home indicator, so the page's window height is exactly what's visible
            // and its fit-to-screen code can size the map to fill it.
            BoardWebView(model: model)
            if model.loadFailed {
                OfflineView { model.reload(fresh: true) }
            }
            VStack(spacing: 8) {
                ForEach(model.banners) { banner in
                    BannerView(banner: banner) { model.hide(banner.id) }
                }
            }
            .padding(.horizontal, 12)
            .padding(.top, 4)
        }
        .onChange(of: scenePhase) { _, phase in
            if phase == .active { model.becameActive() }
        }
        .onAppear {
            model.checkForUpdates()
            model.checkExpiry()
        }
    }
}

struct BannerView: View {
    let banner: Banner
    let onClose: () -> Void

    var body: some View {
        HStack(alignment: .top, spacing: 10) {
            VStack(alignment: .leading, spacing: 3) {
                Text(banner.title).font(.headline)
                Text(banner.message).font(.subheadline)
            }
            Spacer(minLength: 0)
            Button(action: onClose) {
                Image(systemName: "xmark").font(.subheadline.weight(.bold)).padding(6)
            }
            .accessibilityLabel("Dismiss")
        }
        .foregroundStyle(ink)
        .padding(12)
        .background(cream, in: RoundedRectangle(cornerRadius: 12))
        .overlay(RoundedRectangle(cornerRadius: 12).stroke(ink.opacity(0.6), lineWidth: 2))
        .shadow(radius: 6, y: 3)
    }
}

struct OfflineView: View {
    let retry: () -> Void

    var body: some View {
        VStack(spacing: 14) {
            Image(systemName: "tram.fill").font(.system(size: 40))
            Text("Can't reach the board").font(.title3.bold())
            Text("Check your connection, then try again.").font(.subheadline).opacity(0.8)
            Button("Try again", action: retry)
                .buttonStyle(.borderedProminent)
                .tint(cream)
                .foregroundStyle(ink)
        }
        .foregroundStyle(cream)
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .background(wood)
    }
}

struct BoardWebView: UIViewRepresentable {
    let model: BoardModel

    func makeCoordinator() -> Coordinator { Coordinator(model: model) }

    func makeUIView(context: Context) -> WKWebView {
        let config = WKWebViewConfiguration()
        config.allowsInlineMediaPlayback = true
        // Lets the board ask the app to keep the screen awake (Settings > Keep screen awake).
        config.userContentController.add(context.coordinator, name: "linkboard")

        let webView = WKWebView(frame: .zero, configuration: config)
        webView.isOpaque = false
        webView.backgroundColor = .clear
        webView.scrollView.backgroundColor = .clear
        webView.scrollView.contentInsetAdjustmentBehavior = .never // no extra padding; SwiftUI already keeps it clear of the notch and home bar
        webView.navigationDelegate = context.coordinator
        webView.uiDelegate = context.coordinator

        let refresh = UIRefreshControl()
        refresh.addTarget(context.coordinator, action: #selector(Coordinator.pulledToRefresh(_:)), for: .valueChanged)
        webView.scrollView.refreshControl = refresh

        model.webView = webView
        model.reload(fresh: false)
        return webView
    }

    func updateUIView(_ webView: WKWebView, context: Context) {}

    @MainActor
    final class Coordinator: NSObject, WKNavigationDelegate, WKUIDelegate, WKScriptMessageHandler {
        let model: BoardModel
        init(model: BoardModel) { self.model = model }

        @objc func pulledToRefresh(_ sender: UIRefreshControl) {
            model.reload(fresh: true)
        }

        // Keep the board in the app; send everything else (GitHub, alert links, GoodMaps, App Store) to Safari.
        func webView(_ webView: WKWebView, decidePolicyFor navigationAction: WKNavigationAction) async -> WKNavigationActionPolicy {
            guard let url = navigationAction.request.url else { return .allow }
            if navigationAction.targetFrame?.isMainFrame == false { return .allow } // embedded station maps
            if url.scheme == "about" || url.host == boardURL.host { return .allow }
            _ = await UIApplication.shared.open(url)
            return .cancel
        }

        // Links that open a new tab (target="_blank") go to Safari too.
        func webView(_ webView: WKWebView, createWebViewWith configuration: WKWebViewConfiguration,
                     for navigationAction: WKNavigationAction, windowFeatures: WKWindowFeatures) -> WKWebView? {
            if let url = navigationAction.request.url { UIApplication.shared.open(url) }
            return nil
        }

        func webView(_ webView: WKWebView, didFinish navigation: WKNavigation!) {
            model.loadFailed = false
            webView.scrollView.refreshControl?.endRefreshing()
        }

        func webView(_ webView: WKWebView, didFail navigation: WKNavigation!, withError error: Error) {
            failed(webView, error)
        }

        func webView(_ webView: WKWebView, didFailProvisionalNavigation navigation: WKNavigation!, withError error: Error) {
            failed(webView, error)
        }

        private func failed(_ webView: WKWebView, _ error: Error) {
            webView.scrollView.refreshControl?.endRefreshing()
            if (error as NSError).code == NSURLErrorCancelled { return }
            model.loadFailed = true
        }

        func userContentController(_ controller: WKUserContentController, didReceive message: WKScriptMessage) {
            if let body = message.body as? [String: Any], let awake = body["awake"] as? Bool {
                UIApplication.shared.isIdleTimerDisabled = awake
            }
        }
    }
}
