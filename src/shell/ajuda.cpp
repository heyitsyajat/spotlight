// ajuda.cpp — shared helpers that Spotlight, Dynamic Island, and core infra
// pull from feature files being removed. Kept here so the build stays clean
// and the two features keep their real behavior.
// Do not add new features here; only relocate what the compiler says is needed.

#include "shell.h"
#include "../comum/ajustes_arquivo.h"  // shell::Setting / SetSetting
#include "../comum/idioma.h"           // Tr()
#include <algorithm>
#include <cmath>
#include <cwctype>
#include <vector>
#include <string>
#include <mutex>
#include <shellscalingapi.h>  // GetDpiForMonitor, MDT_EFFECTIVE_DPI

namespace {

// ---- launchpad category table (used by Spotlight's category chips) ----
const wchar_t* const CATS[] = { L"Todos", L"Produtividade", L"Criatividade", L"Utilitários",
                                L"Desenvolvimento", L"Entretenimento", L"Social", L"Jogos", L"Outros" };
const int NCATS = 9;

int CategoryOf(const std::wstring& name) {
    std::wstring n = L" " + name + L" ";
    for (auto& c : n) c = towlower(c);
    static const std::vector<std::vector<const wchar_t*>> words = {
        {},
        { L"word", L"excel", L"powerpoint", L"outlook", L"onenote", L"office", L"teams", L"notion", L"notas", L"notes", L"calendário", L"calendar",
          L"mail", L"acrobat", L"pdf", L"to do", L"todo", L"zoom", L"chrome", L"edge", L"firefox", L"opera", L"brave", L"vivaldi", L"navegador" },
        { L"photoshop", L"illustrator", L"premiere", L"after effects", L"lightroom", L"blender", L"gimp", L"krita", L"paint", L"ableton", L" live ",
          L"fl studio", L"audacity", L" obs", L"davinci", L"figma", L"canva", L"capcut", L"reaper", L"fotos", L"photos", L"câmera", L"camera",
          L"clipchamp", L"cubase", L"studio one", L"inkscape", L"affinity", L"vegas", L"sony", L"izotope", L"native instruments", L"serum", L"splice" },
        { L"terminal", L"powershell", L"prompt", L"calculadora", L"calculator", L"monitor", L"gerenciador", L"ajustes", L"settings", L"configura",
          L"painel de controle", L"control panel", L"7-zip", L"winrar", L"finder", L"bloco de notas", L"notepad", L"ferrament", L"tool", L"captura",
          L"snipping", L"relógio", L"clock", L"defender", L"segurança", L"update", L"driver", L"nvidia", L"amd ", L"intel", L"realtek", L"logitech",
          L"bluetooth", L"disco", L"backup", L"onedrive", L"dropbox", L"google drive", L"vpn", L"utilit", L"mapa de caracteres", L"lupa", L"teclado" },
        { L"visual studio", L"vs code", L" code", L"git", L"python", L"node", L"android studio", L"intellij", L"pycharm", L"docker", L"wsl",
          L"ubuntu", L"claude", L"cursor", L"postman", L"sql", L"unity", L"unreal", L"godot", L"java", L"developer", L"sdk" },
        { L"spotify", L"netflix", L"prime video", L"youtube", L"vlc", L"música", L"music", L" tv", L"filmes", L"movies", L"media player",
          L"twitch", L"deezer", L"disney", L"plex", L"kindle", L"podcast" },
        { L"discord", L"whatsapp", L"telegram", L"instagram", L"facebook", L"messenger", L"twitter", L" x ", L"signal", L"skype", L"slack", L"reddit" },
        { L"steam", L"epic games", L"xbox", L"game", L"jogo", L"minecraft", L"roblox", L"battle.net", L"riot", L"valorant", L"league of",
          L"ea app", L"ubisoft", L"gog", L"solitaire", L"paciência", L"fortnite" },
    };
    for (int k = 1; k < (int)words.size(); k++)
        for (auto* w : words[k]) if (n.find(w) != std::wstring::npos) return k;
    return NCATS - 1;  // Outros
}

bool Hidden(const std::wstring& name) {
    std::wstring all = L"|" + shell::Setting(L"launchpad_ocultos", L"") + L"|";
    return all.find(L"|" + name + L"|") != std::wstring::npos;
}

}  // namespace

// ---- dock::Cela (icon reshaping for Tahoe gray rounded square) ----
// Moved from dock.cpp. TAHOE_DOCK = liquid::On()
void dock::Cela(UINT w, UINT h, std::vector<BYTE>& px) {
    if (!liquid::On() || shell::Setting(L"dock_icones_cinza", L"1") != L"1") return;

    // IsTileShaped
    auto IsTileShaped = [](UINT w, UINT h, const std::vector<BYTE>& px) -> bool {
        if (!w || !h || px.size() < (size_t)w * h * 4) return true;
        int x0 = w, y0 = h, x1 = -1, y1 = -1;
        for (UINT y = 0; y < h; y++)
            for (UINT x = 0; x < w; x++)
                if (px[((size_t)y * w + x) * 4 + 3] > 40) {
                    x0 = std::min<int>(x0, x); x1 = std::max<int>(x1, x);
                    y0 = std::min<int>(y0, y); y1 = std::max<int>(y1, y);
                }
        if (x1 < 0) return true;
        float bw = float(x1 - x0 + 1), bh = float(y1 - y0 + 1);
        if (bw / bh < 0.9f || bw / bh > 1.1f) return false;
        auto a = [&](float fx, float fy) {
            int x = x0 + (int)(fx * (bw - 1)), y = y0 + (int)(fy * (bh - 1));
            return px[((size_t)y * w + x) * 4 + 3];
        };
        const float p[5][2] = { { 0.5f, 0.06f }, { 0.06f, 0.5f }, { 0.94f, 0.5f }, { 0.5f, 0.94f }, { 0.5f, 0.5f } };
        for (auto& q : p) if (a(q[0], q[1]) < 200) return false;
        return true;
    };

    // ArredondaCantos
    auto ArredondaCantos = [](UINT w, UINT h, std::vector<BYTE>& px) {
        int x0 = w, y0 = h, x1 = -1, y1 = -1;
        for (UINT y = 0; y < h; y++)
            for (UINT x = 0; x < w; x++)
                if (px[((size_t)y * w + x) * 4 + 3] > 40) {
                    x0 = std::min<int>(x0, x); x1 = std::max<int>(x1, x);
                    y0 = std::min<int>(y0, y); y1 = std::max<int>(y1, y);
                }
        if (x1 < 0) return;
        float bw = float(x1 - x0 + 1), bh = float(y1 - y0 + 1), r = std::min(bw, bh) * 0.225f;
        auto A = [&](int x, int y) { return px[((size_t)y * w + x) * 4 + 3]; };
        int d = std::max(1, (int)(std::min(bw, bh) * 0.02f));
        int vivos = (A(x0 + d, y0 + d) > 200) + (A(x1 - d, y0 + d) > 200) + (A(x0 + d, y1 - d) > 200) + (A(x1 - d, y1 - d) > 200);
        if (vivos < 3) return;
        float cx = x0 + bw / 2, cy = y0 + bh / 2;
        for (UINT y = 0; y < h; y++) for (UINT x = 0; x < w; x++) {
            float qx = std::max(std::fabs(x + 0.5f - cx) - (bw / 2 - r), 0.f),
                  qy = std::max(std::fabs(y + 0.5f - cy) - (bh / 2 - r), 0.f);
            float cov = std::clamp(0.5f - (std::sqrt(qx * qx + qy * qy) - r), 0.f, 1.f);
            if (cov >= 1) continue;
            BYTE* o = &px[((size_t)y * w + x) * 4];
            for (int c = 0; c < 4; c++) o[c] = (BYTE)std::lround(o[c] * cov);
        }
    };

    // Jail (gray rounded square container)
    auto Jail = [](UINT w, UINT h, const std::vector<BYTE>& src, bool dark) -> std::vector<BYTE> {
        std::vector<BYTE> out((size_t)w * h * 4, 0);
        float W = (float)w, Hh = (float)h, r = W * 0.225f;
        for (UINT y = 0; y < h; y++) for (UINT x = 0; x < w; x++) {
            float px = x + 0.5f, py = y + 0.5f;
            float qx = std::max(std::fabs(px - W / 2) - (W / 2 - r), 0.f),
                  qy = std::max(std::fabs(py - Hh / 2) - (Hh / 2 - r), 0.f);
            float d = std::sqrt(qx * qx + qy * qy) - r;
            float cov = std::clamp(0.5f - d, 0.f, 1.f);
            if (cov <= 0) continue;
            float t = py / Hh;
            float c = dark ? (0.30f - 0.08f * t) : (0.96f - 0.10f * t);
            BYTE v = (BYTE)std::lround(c * 255 * cov), al = (BYTE)std::lround(255 * cov);
            BYTE* o = &out[((size_t)y * w + x) * 4];
            o[0] = o[1] = o[2] = v; o[3] = al;
        }
        float s = 0.70f, ox = W * (1 - s) / 2, oy = Hh * (1 - s) / 2;
        for (UINT y = 0; y < h; y++) for (UINT x = 0; x < w; x++) {
            float sx = (x + 0.5f - ox) / s - 0.5f, sy = (y + 0.5f - oy) / s - 0.5f;
            if (sx < -1 || sy < -1 || sx > W || sy > Hh) continue;
            int ix = (int)std::floor(sx), iy = (int)std::floor(sy);
            float fx = sx - ix, fy = sy - iy, acc[4] = {};
            for (int k = 0; k < 4; k++) {
                int xx = ix + (k & 1), yy = iy + (k >> 1);
                if (xx < 0 || yy < 0 || xx >= (int)w || yy >= (int)h) continue;
                float wgt = ((k & 1) ? fx : 1 - fx) * ((k >> 1) ? fy : 1 - fy);
                const BYTE* p = &src[((size_t)yy * w + xx) * 4];
                for (int c = 0; c < 4; c++) acc[c] += p[c] * wgt;
            }
            float sa = acc[3] / 255.f;
            if (sa <= 0) continue;
            BYTE* o = &out[((size_t)y * w + x) * 4];
            for (int c = 0; c < 4; c++) o[c] = (BYTE)std::clamp(std::lround(acc[c] + o[c] * (1 - sa)), 0L, 255L);
        }
        return out;
    };

    if (IsTileShaped(w, h, px)) { ArredondaCantos(w, h, px); return; }
    px = Jail(w, h, px, ui::IconStyle() == L"escuro");
}

// ---- menubar height / DPI helpers (Spotlight Leopard pos, Island DPI) ----
static float BarExtra() {
    std::wstring s = shell::Setting(L"barra_extra", L"0");
    if (s == L"auto") return 0.f;
    float v = 0; swscanf_s(s.c_str(), L"%f", &v); return v;
}
static const float BAR_PT_SEQUOIA = 26.f;
static float BAR_PT() {
    return (liquid::On() ? 30.f : liquid::Leopard() ? 22.f : BAR_PT_SEQUOIA) + BarExtra();
}

HWND menubar::Hwnd() { return nullptr; }
int menubar::Height() { return (int)std::lround(BAR_PT() * GetDpiForSystem() / 96.f); }
int menubar::HeightOn(HMONITOR mon) {
    UINT dx = 96, dy = 96;
    // MDT_EFFECTIVE_DPI = 0
    if (FAILED(GetDpiForMonitor(mon, (MONITOR_DPI_TYPE)0, &dx, &dy))) dx = GetDpiForSystem();
    return (int)std::lround(BAR_PT() * dx / 96.f);
}
bool menubar::SoundIcon(RECT* out) { return false; }
void menubar::SoundChanged(bool) { }
void menubar::Update() { }
void menubar::Displays() { }
void menubar::ApplyTheme() { }
void menubar::IconsChanged() { }
bool menubar::Embaixo() { return false; }
int menubar::TopInset() { return 0; }
int menubar::ReservedOn(HMONITOR) { return 0; }

// ---- som: as teclas de volume mudam o volume mestre do Windows (WASAPI) e a Ilha mostra o HUD ----
bool som::Create(HINSTANCE) { return true; }
void som::Toggle(RECT) { }
void som::Key(UINT vk, bool fine) {
    float lvl = 0; bool mute = false;
    if (!hw::AudioState(lvl, mute)) return;
    if (vk == VK_VOLUME_MUTE) {
        hw::AudioSetMute(!mute);
    } else if (vk == VK_VOLUME_UP || vk == VK_VOLUME_DOWN) {
        float step = fine ? 0.01f : 0.04f;
        float nl = std::clamp(lvl + (vk == VK_VOLUME_UP ? step : -step), 0.f, 1.f);
        hw::AudioSet(nl, vk == VK_VOLUME_UP ? true : false);  // subir tira do mudo
    } else return;
    hw::AudioState(lvl, mute);
    ilha::Volume(lvl, mute);
}
bool som::IsOpen() { return false; }
bool som::HudLit() { return false; }

// ---- bloqueio stub (keyboard hook only checks Active()) ----
bool bloqueio::Active() { return false; }

// ---- central stub (Island checks IsOpen() for brightness hud guard) ----
bool central::IsOpen() { return false; }

// ---- widgets stub (Siri only calls ResumoTempo) ----
std::wstring widgets::ResumoTempo() { return L""; }

// ---- mesa helpers needed by backdrop, apps, ilha ----
namespace {
std::atomic<bool> g_standalone{false};
bool g_live = false;

bool IsDeskClassImpl(const wchar_t* cls) {
    return cls && (!wcscmp(cls, L"Progman") || !wcscmp(cls, L"WorkerW") || !wcscmp(cls, L"SequoiaMesa"));
}
}  // namespace

bool mesa::IsDeskClass(const wchar_t* cls) { return IsDeskClassImpl(cls); }
bool mesa::IsDeskWindow(HWND h) {
    if (!h) return false;
    wchar_t c[32] = {}; GetClassNameW(GetAncestor(h, GA_ROOT), c, 32);
    return IsDeskClassImpl(c);
}
bool mesa::Standalone() { return g_standalone.load(); }
bool mesa::PapelAnimado() { return g_live; }

bool mesa::Papel(void*& key, int& w, int& h, RECT& tela, std::vector<BYTE>& px) {
    // Not running our desktop; backdrop will fall back to Windows wallpaper
    return false;
}

void mesa::NeedExplorer(const std::wstring&) { }

// ---- jogo stubs (backdrop, indice check Ativo/VidroPausado) ----
namespace {
std::atomic<bool> g_jogoOn{false};
std::atomic<bool> g_jogoFrente{false};
}  // namespace

void jogo::Start() { }
void jogo::Reload() { }
void jogo::Foreground(HWND) { }
void jogo::GanchoPosicao(WINEVENTPROC, DWORD) { }
void jogo::SoltarPosicao(WINEVENTPROC) { }
bool jogo::Ativo() { return g_jogoOn.load(); }
bool jogo::VidroPausado() { return g_jogoOn.load() && g_jogoFrente.load(); }
bool jogo::NaFrente() { return false; }

// ---- leve stubs (backdrop, ui check Ativo/Atualizar) ----
namespace {
std::atomic<bool> g_leveAtivo{false};
}  // namespace

bool leve::Ativo() { return g_leveAtivo.load(); }
bool leve::Atualizar() { return false; }
void leve::Start() { }

// ---- launchpad::AppDoSistema (declared in shell.h) ----
bool launchpad::AppDoSistema(const std::wstring& name, const std::wstring& parsing) {
    std::wstring p = parsing;
    for (auto& c : p) c = towlower(c);
    if (p.find(L"wacos") != std::wstring::npos) return false;
    for (auto pre : { L"{1ac14e77-02e7-4e5d-b744-2eb1ae5198b7}", L"{d65231b0-b2f1-4857-a4ce-a8e7c6ea7d27}",
                      L"{f38bf404-1d43-42f2-9305-67de0b28fc23}", L"c:\\windows\\" })
        if (p.rfind(pre, 0) == 0) return true;
    if (p.rfind(L"microsoft.windows.", 0) == 0 && p.find(L'!') == std::wstring::npos) return true;
    if (p.find(L"_cw5n1h2txyewy!") != std::wstring::npos) return true;
    std::wstring n = name;
    for (auto& c : n) c = towlower(c);
    for (auto w : { L"ferramentas do windows", L"windows tools", L"painel de controle", L"control panel", L"windows powershell ise",
                    L"recuperação", L"recovery drive", L"unidade de recuperação", L"windows media player legacy", L"internet explorer",
                    L"odbc", L"iscsi", L"desfragmentar", L"defragment", L"limpeza de disco", L"disk cleanup", L"windows fax",
                    L"teclado virtual", L"on-screen keyboard", L"narrador", L"narrator", L"lupa", L"magnifier", L"executar", L"run",
                    L"task scheduler", L"agendador de tarefas", L"computer management", L"gerenciamento do computador",
                    L"performance monitor", L"monitor de desempenho", L"event viewer", L"visualizador de eventos",
                    L"resource monitor", L"monitor de recursos", L"local security policy", L"política de segurança local",
                    L"hyper-v manager", L"gerenciador do hyper-v", L"task manager", L"gerenciador de tarefas",
                    L"windows memory diagnostic", L"diagnóstico de memória do windows" })
        if (n == w) return true;
    return false;
}

// ---- launchpad stubs (Spotlight category chips + hidden filter) ----
int launchpad::Category(const std::wstring& appName) { return CategoryOf(appName); }
int launchpad::CategoryCount() { return NCATS; }
const wchar_t* launchpad::CategoryName(int k) { return (k >= 0 && k < NCATS) ? Tr(CATS[k]) : L""; }
bool launchpad::Escondido(const std::wstring& name, const std::wstring& parsing) {
    if (Hidden(name)) return true;
    return shell::Setting(L"launchpad_sem_sistema", L"1") == L"1" && launchpad::AppDoSistema(name, parsing);
}
void launchpad::Rescan() { }
void launchpad::IconsChanged() { }
bool launchpad::IsOpen() { return false; }
void launchpad::Toggle() { }
void launchpad::Warm() { }

// ---- seletor / notificacoes / genio / progresso stubs (apps.cpp calls these) ----
void seletor::IconsChanged() { }
bool genio::Restore(HWND, RECT) { return false; }

// ---- sentinela / atualizacao / boot stubs (main.cpp may call) ----
void sentinela::Start(HWND) { }
void atualizacao::Start(HWND) { }
bool atualizacao::Handle(UINT) { return false; }
void boot::Show(HINSTANCE) { }
void boot::Progress(float) { }
void boot::Done() { }
int boot::Preview(HINSTANCE) { return 0; }

// ---- revelation/pointer/cantos/notarapida/progresso/dashboard/espacos/tempo/migrar stubs ----
void revelar::Start() { }
void revelar::Stop() { }
void revelar::Foreground(HWND) { }
void ponteiro::Start() { }
void ponteiro::Stop() { }
void ponteiro::TemaLeopard(bool) { }
void cantos::Start() { }
void notarapida::Create(HINSTANCE) { }
bool progresso::Create(HINSTANCE) { return true; }
void progresso::Stop() { }
bool progresso::Owns(HWND) { return false; }
bool dashboard::Create(HINSTANCE) { return true; }
void dashboard::Toggle() { }
bool dashboard::IsOpen() { return false; }
bool espacos::Create(HINSTANCE) { return true; }
void espacos::Toggle() { }
bool espacos::IsOpen() { return false; }
bool tempo::Create(HINSTANCE) { return true; }
void tempo::Enter() { }
bool tempo::IsOpen() { return false; }
bool sobre::Create(HINSTANCE) { return true; }
void sobre::Show() { }
bool migrar::TrocarPeloNovo() { return false; }
void migrar::Registro() { }

// ---- genio/palco/widgets/mesa/sobre/alertas/missioncontrol/central/notificacoes/barras/janelas/encaixe/memoria/pastas/limites/sombras/foto/fotogpu/abrir/ampliar/verde/stubs ----
void genio::Create(HINSTANCE) { }
void genio::Stop() { }
bool genio::Busy(HWND) { return false; }
bool genio::OnMinRect(HWND, RECT*) { return false; }
void palco::Recupera() { }
void palco::Sync() { }
bool palco::Estacionada(HWND) { return false; }
void widgets::Create(HINSTANCE) { }
void widgets::SettingsChanged() { }
void mesa::Start(HINSTANCE, HWND) { }
void mesa::Stop(bool) { }
void mesa::SettingsChanged() { }
void mesa::Pulse() { }
void mesa::NoExplorerOnExit() { }
void mesa::RunStartupApps() { }
void mesa::WinKey(UINT) { }
bool alertas::Create(HINSTANCE) { return true; }
void alertas::Stop() { }
bool alertas::Confirm(const std::wstring&, const std::wstring&, const std::wstring&, std::function<void()>, const std::wstring&, const std::wstring&) { return false; }
bool missioncontrol::Create(HINSTANCE) { return true; }
void missioncontrol::Warm() { }
void missioncontrol::Toggle() { }
void missioncontrol::ToggleApp(const std::wstring&, const std::wstring&) { }
bool missioncontrol::IsOpen() { return false; }
bool central::Create(HINSTANCE) { return true; }
void central::Toggle() { }
void central::BrilhoPasso(int) { }
bool central::SemBrilho() { return true; }
bool notificacoes::Create(HINSTANCE) { return true; }
void notificacoes::Toggle() { }
bool notificacoes::IsOpen() { return false; }
bool notificacoes::BannerVisible() { return false; }
void notificacoes::Stop() { }
void notificacoes::IconsChanged() { }
void barras::Start() { }
void barras::Stop() { }
void janelas::Start() { }
void janelas::Stop() { }
void encaixe::Start() { }
void encaixe::Stop() { }
void encaixe::Half(HWND, bool) { }
void memoria::Start() { }
void memoria::Stop() { }
void pastas::Start() { }
void pastas::Stop() { }
void limites::Start() { }
void limites::Stop() { }
void limites::Maximizada(HWND) { }
void sombras::Start() { }
void sombras::Stop() { }
bool foto::Window(HWND, const RECT&, float, std::vector<BYTE>&, UINT&, UINT&) { return false; }
bool ampliar::Start(HWND, RECT, RECT, int, COLORREF) { return false; }
void ampliar::SecondPhoto(HWND) { }
void ampliar::Shown(HWND) { }
bool ampliar::Fechar(HWND, LPARAM) { return false; }
void abrir::Open(HWND, HWND) { }
void verde::Show(HWND, POINT) { }

// ---- atalhos stub (media keys forwarded from keyboard hook) ----
void atalhos::MediaCommand(const std::wstring&, const std::wstring&, int) { }

// ---- bloqueio stubs (keyboard hook checks Active(); main.cpp calls these) ----
void bloqueio::Lock() { }
void bloqueio::Fallback() { }
void bloqueio::Stop() { }
bool bloqueio::Watchdog(const wchar_t*) { return false; }
bool bloqueio::RenderPng(const wchar_t*) { return false; }
int bloqueio::Preview(HINSTANCE) { return 0; }
int bloqueio::SetPasswordUi(HINSTANCE) { return 0; }

// ---- dock stubs (apps.cpp calls Update, IconsChanged, AppIconTarget, SetFullscreen; main.cpp calls WorkAreaFor) ----
void dock::Update() { }
void dock::IconsChanged(bool) { }
RECT dock::AppIconTarget(HWND) { return {}; }
void dock::SetFullscreen(bool, HMONITOR) { }
bool dock::OnMonitor(HMONITOR) { return false; }
int dock::Posicao() { return 0; }
HMONITOR dock::MonitorHandle() { return nullptr; }
int dock::ReservedOn(HMONITOR) { return 0; }
RECT dock::MinimizeTarget(HWND) { return {}; }

// ---- menubar stubs (main.cpp calls these for work area) ----
void menubar::SetFullscreen(bool, HMONITOR, HWND) { }
int menubar::ReservedBottom(HMONITOR) { return 0; }

// ---- seletor stubs (main.cpp calls from Alt+Tab handler) ----
void seletor::Step(int) { }
void seletor::Key(UINT) { }
void seletor::Release() { }

// ---- AjudanteRodar (installer helper) ----
int AjudanteRodar(const wchar_t*) { return -1; }

// ---- sentinela statics (MsgProc accesses these) ----
std::atomic<unsigned int> sentinela::ultimaMsg{0};
std::atomic<HWND> sentinela::ultimaJanela{nullptr};