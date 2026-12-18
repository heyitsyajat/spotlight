// Shell.exe: barra de menus + Dock + bandeja no estilo do macOS Sequoia, por cima do Explorador.
// Enquanto roda, esconde a barra de tarefas do Windows e ajusta a área de trabalho; ao sair
// (menu do logo → Sair do Shell, Ctrl+Alt+Shift+F12, ou erro), devolve tudo como estava.
#include "shell.h"
#include "../comum/simbolos.h"
#include "../comum/ajustes_arquivo.h"
#include "../comum/atalho.h"
#include "../comum/idioma.h"
#include "../comum/nuvem.h"
#include "../menu/context_menu.h"
#include <shlobj.h>
#include <propkey.h>
#include <dwmapi.h>
#include <share.h>
#include <cstdarg>
#include <map>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <mmsystem.h>
#include <tlhelp32.h>
#pragma comment(lib, "winmm.lib")

// File watch para ajustes.txt — recarrega configurações quando o arquivo muda externamente
static HANDLE g_ajWatchDir = nullptr;
static HANDLE g_ajWatchThread = nullptr;
static std::wstring g_ajWatchPath;
static void StartAjustesFileWatch();
static void StopAjustesFileWatch();

HINSTANCE shell::inst;
std::wstring shell::dir;
bool shell::nativo;

DWORD shell::SemProprio() { return nativo ? 0 : WINEVENT_SKIPOWNPROCESS; }

// Gancho global (WH_MOUSE_LL / WH_KEYBOARD_LL): o Windows segura cada tecla e cada clique do PC INTEIRO até a thread do
// gancho responder. Numa CPU fraca e ocupada (i3, notebook na bateria) uma thread de prioridade normal esperava a vez
// atrás do resto e o ponteiro/teclado engasgavam (issues #10 e #33). No modo jogo o processo vai para o EcoQoS (núcleos
// lentos, jogo.cpp): a thread do gancho fica fora dele, senão cada tecla do jogo esperava um núcleo de eficiência acordar.
void shell::ThreadDeGancho() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    THREAD_POWER_THROTTLING_STATE s{ THREAD_POWER_THROTTLING_CURRENT_VERSION, THREAD_POWER_THROTTLING_EXECUTION_SPEED, 0 };
    SetThreadInformation(GetCurrentThread(), ThreadPowerThrottling, &s, sizeof(s));
}

// Janela do próprio Shell. Fora do modo nativo: qualquer janela deste processo. No nativo o processo é o
// explorer.exe: as janelas dele (pastas, Executar, avisos de copiar/apagar) são de app; nossas são só as
// criadas com o módulo do Shell (a MacBarra.dll).
bool shell::Nossa(HWND h) {
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId()) return false;
    if (!nativo) return true;
    return (HINSTANCE)GetWindowLongPtrW(h, GWLP_HINSTANCE) == inst || apps::IsShellWindow(h);
}

static FILE* g_log;
static HWND g_msg;
static UINT WM_SHELLHOOK;
static std::vector<HWND> g_hiddenBars;
static std::map<std::wstring, std::wstring> g_settings;
static bool g_quitting;
static bool g_crashed, g_sessionEnding;  // Restore() sem abrir o Explorador (o vigia ou o logoff cuidam)

// ---- tecla Windows: sozinha abre o Launchpad; com outra tecla (Win+E, Win+D, Win+L...) segue para o
// Windows normalmente. O gancho roda numa thread própria para nunca atrasar o teclado.
const ULONG_PTR KEY_MARK = 0x53484C4C;  // teclas que nós mesmos injetamos
const UINT WM_APP_LAUNCHPAD = WM_APP + 30, WM_APP_SETTINGS = WM_APP + 31, WM_APP_MISSION = WM_APP + 32, WM_APP_SNAP = WM_APP + 33, WM_APP_SPOTLIGHT = WM_APP + 34, WM_APP_MONITOR = WM_APP + 35, WM_APP_SWITCH = WM_APP + 36, WM_APP_SWITCH_KEY = WM_APP + 37, WM_APP_SWITCH_END = WM_APP + 38;
static std::atomic<bool> g_altTab;  // seletor de apps aberto (Alt seguro desde o primeiro Tab)
static HHOOK g_kbHook;
static bool g_winDown, g_winCombo, g_winEaten, g_spaceHeld, g_tabHeld;  // eaten: a combinação foi nossa (Win+I)
static DWORD g_winVk, g_winAt;  // At: quando a tecla Win desceu (ms do gancho)
static bool g_winPassed;        // uma tecla de combinação foi para o Windows (Win+V, Win+.): ele não abre o Iniciar ao soltar


static void Inject(DWORD vk, bool up) {
    INPUT in{ INPUT_KEYBOARD };
    in.ki.wVk = (WORD)vk;
    in.ki.dwFlags = (up ? KEYEVENTF_KEYUP : 0) | (vk == VK_LWIN || vk == VK_RWIN ? KEYEVENTF_EXTENDEDKEY : 0);
    in.ki.dwExtraInfo = KEY_MARK;
    SendInput(1, &in, sizeof(in));
}

const UINT WM_APP_LOCK = WM_APP + 39, WM_APP_WINKEY = WM_APP + 40, WM_APP_CAPTURA = WM_APP + 41;
static bool g_capturaExe;   // WacOSScreenshot.exe existe: Win+Shift+3/4/5/S são dela
// Win+Q / Win+H / Win+W = Cmd+Q / Cmd+H / Cmd+W do Mac (encerrar o app, ocultar, fechar a janela).
// Ajustes > Teclado > "Atalhos do Mac para apps" (atalhos_mac); desligado, os atalhos voltam ao Windows
const UINT WM_APP_MACKEY = WM_APP + 43;
const UINT WM_APP_EXPOSE = WM_APP + 44;  // Ctrl+Win+↓: Exposé do app da frente (Ctrl+↓ no Mac)
static volatile bool g_macKeys = true;
// issue #64: Win+H no Windows é a digitação por voz; com os atalhos do Mac ele ocultava o app (Cmd+H). atalho_win_h=voz
// deixa o Win+H para o Windows (Ajustes > Teclado), mantendo Win+Q e Win+W.
static volatile bool g_winHVoz = false;
// issue #91: Ajustes > Teclado > "Alt+Tab: seletor de apps do Mac" (seletor_mac=1 liga; 0 ou ausente deixa o Alt+Tab para o Windows)
// Padrão desligado: nesta build o seletor foi retirado (seletor::Step/etc. são stubs) — consumindo o Alt+Tab o
// Alternar Tarefas do Windows não saía mais. Para ligar de novo, seletor_mac=1 (e recriar o seletor).
static volatile bool g_seletorMac = false;
// Atalho do Spotlight: modificadores + Espaço (padrão Alt+Espaço). Só esta combinação é consumida.
static std::wstring g_spotSpec = L"alt";
static int g_spotMods = atalho::Alt;
static bool g_spotSegura;  // o Espaço do atalho apertado (a repetição e o soltar também são nossos)
static void ReloadShortcut() {
    g_spotSpec = shell::Setting(L"atalho_spotlight", L"alt");
    g_spotMods = atalho::Parse(g_spotSpec);
}
static bool SpotsOn() { return shell::Setting(L"spotlight_ativo", L"1") != L"0"; }
static bool IlhaOn() { return shell::Setting(L"ilha", L"1") != L"0"; }
static DWORD g_macKeyVk;    // a tecla do atalho: soltar também é nosso (o app não vê uma letra solta)
static DWORD g_capKey;      // tecla do atalho da Captura de Tela ainda segurada
static bool g_fullHook = true;  // false: o gancho só existe para a tela de bloqueio (tecla Windows do Launchpad desligada)
const UINT WM_APP_VOLUME = WM_APP + 42;
const UINT WM_APP_SIRI = WM_APP + 45;  // Win+S
static bool g_volumeKeys = true;  // ajuste volume_mac: teclas de volume com o aviso do Mac (0 = o Windows trata)

static std::atomic_bool g_swapLeftModifiers, g_macSpaceKeys, g_stopOtherMappings, g_remapBlocked;
static bool g_swappedAlt, g_swappedCtrl, g_remapSpaceHeld;

static void UpdateKeyboardRemap() {
    g_swapLeftModifiers = shell::Setting(L"trocar_alt_ctrl_esquerdos", L"0") == L"1";
    g_macSpaceKeys = shell::Setting(L"atalhos_espaco_mac", L"0") == L"1";
    g_stopOtherMappings = shell::Setting(L"parar_mapeamentos_externos", L"0") == L"1";
    if (!g_stopOtherMappings) {
        g_remapBlocked = false;
        return;
    }
    bool blocked = false;
    DWORD session = 0;
    if (!ProcessIdToSessionId(GetCurrentProcessId(), &session)) { g_remapBlocked = true; return; }
    HANDLE processes = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (processes == INVALID_HANDLE_VALUE) { g_remapBlocked = true; return; }
    PROCESSENTRY32W entry{ sizeof(entry) };
    if (Process32FirstW(processes, &entry)) do {
        if (_wcsicmp(entry.szExeFile, L"PowerToys.KeyboardManagerEngine.exe") != 0 &&
            _wcsnicmp(entry.szExeFile, L"AutoHotkey", 10) != 0) continue;
        DWORD otherSession = 0;
        if (!ProcessIdToSessionId(entry.th32ProcessID, &otherSession) || otherSession != session) continue;
        blocked = true;
        if (_wcsicmp(entry.szExeFile, L"PowerToys.KeyboardManagerEngine.exe") == 0) {
            // Evento de saída usado pelo próprio módulo. Os outros PowerToys continuam rodando.
            if (HANDLE stop = OpenEventW(EVENT_MODIFY_STATE, FALSE, L"Local\\TerminateKBMSharedEvent-a787c967-55b6-47de-94d9-56f39fed839e")) {
                SetEvent(stop);
                CloseHandle(stop);
            }
        }
    } while (Process32NextW(processes, &entry));
    CloseHandle(processes);
    g_remapBlocked = blocked;
}

static bool RemapMacKeyboard(const KBDLLHOOKSTRUCT& key, WPARAM message) {
    if ((key.flags & LLKHF_INJECTED) || key.dwExtraInfo == KEY_MARK) return false;
    const bool down = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
    const bool active = !g_remapBlocked && !bloqueio::Active();
    if (key.vkCode == VK_SPACE) {
        if (g_remapSpaceHeld) {
            if (!down) g_remapSpaceHeld = false;
            return true;
        }
        if (!down || !active || !g_macSpaceKeys || GetAsyncKeyState(VK_SHIFT) < 0 ||
            GetAsyncKeyState(VK_RMENU) < 0 || GetAsyncKeyState(VK_RCONTROL) < 0 ||
            GetAsyncKeyState(VK_LWIN) < 0 || GetAsyncKeyState(VK_RWIN) < 0) return false;
        const bool heldCtrl = GetAsyncKeyState(VK_LCONTROL) < 0;
        const bool heldAlt = GetAsyncKeyState(VK_LMENU) < 0;
        const bool physicalCtrl = g_swappedCtrl || (heldCtrl && !g_swappedAlt);
        const bool physicalAlt = g_swappedAlt || (heldAlt && !g_swappedCtrl);
        if (physicalCtrl == physicalAlt) return false;
        g_remapSpaceHeld = true;
        if (physicalAlt) {
            if (heldAlt) { Inject(0xE8, false); Inject(0xE8, true); }
            PostMessageW(g_msg, WM_APP_SPOTLIGHT, 0, 0);
        } else {
            const DWORD modifier = g_swappedCtrl ? VK_LMENU : VK_LCONTROL;
            Inject(modifier, true);
            Inject(VK_LWIN, false);
            Inject(VK_SPACE, false);
            Inject(VK_SPACE, true);
            Inject(VK_LWIN, true);
            Inject(modifier, false);
        }
        return true;
    }
    if (key.vkCode != VK_LMENU && key.vkCode != VK_LCONTROL) return false;

    // Check if any other modifier is held (Shift, Win, Right Alt/Ctrl) - if so, let the combination pass through
    bool otherModifiers = GetAsyncKeyState(VK_SHIFT) < 0 ||
                          GetAsyncKeyState(VK_LWIN) < 0 || GetAsyncKeyState(VK_RWIN) < 0 ||
                          GetAsyncKeyState(VK_RMENU) < 0 || GetAsyncKeyState(VK_RCONTROL) < 0;

    // If other modifiers are held (e.g., Alt+Tab, Ctrl+Alt+Del), don't intercept - let Windows handle it
    if (otherModifiers) return false;

    bool& swapped = key.vkCode == VK_LMENU ? g_swappedAlt : g_swappedCtrl;
    if (!swapped && (!down || !active || !g_swapLeftModifiers)) return false;
    Inject(key.vkCode == VK_LMENU ? VK_LCONTROL : VK_LMENU, !down);
    swapped = down;
    return true;
}

static bool SpotlightShortcutHeld() {
    if (!SpotsOn() || bloqueio::Active()) return false;
    return atalho::Matches(g_spotMods,
        GetAsyncKeyState(VK_MENU) < 0,
        GetAsyncKeyState(VK_CONTROL) < 0,
        GetAsyncKeyState(VK_SHIFT) < 0,
        GetAsyncKeyState(VK_LWIN) < 0 || GetAsyncKeyState(VK_RWIN) < 0);
}

// Gancho mínimo: o Windows entrega todas as teclas e recebe de volta todas elas, menos o Espaço
// da combinação registrada para o Spotlight. Alt, Win, Alt+Tab, Win+Tab e os atalhos nativos
// nunca são consumidos — era o gancho antigo comendo o Win/Alt que quebrava o teclado.
static LRESULT CALLBACK KeyHook(int code, WPARAM w, LPARAM l) {
    if (code != HC_ACTION) return CallNextHookEx(g_kbHook, code, w, l);
    auto* k = reinterpret_cast<KBDLLHOOKSTRUCT*>(l);
    if (k->dwExtraInfo == KEY_MARK) return CallNextHookEx(g_kbHook, code, w, l);
    const bool down = w == WM_KEYDOWN || w == WM_SYSKEYDOWN;
    const bool up = w == WM_KEYUP || w == WM_SYSKEYUP;

    // Reconfiguração de teclado opcional (desligada por padrão).
    if ((g_swapLeftModifiers || g_macSpaceKeys) && RemapMacKeyboard(*k, w)) return 1;

    // Atalho registrado do Spotlight: consome só o Espaço. Os modificadores seguem para o
    // Windows; a tecla inerte 0xE8 impede que o Alt/Win remanescente abra menu/Iniciar.
    if (k->vkCode == VK_SPACE && SpotlightShortcutHeld()) {
        if (down && !g_spotSegura) {
            Inject(0xE8, false); Inject(0xE8, true);
            PostMessageW(g_msg, WM_APP_SPOTLIGHT, 0, 0);
        }
        g_spotSegura = down;
        return 1;
    }
    if (up) g_spotSegura = false;

    // Dynamic Island: avisos de Caps Lock, volume, mídia e brilho. Quando a Ilha está
    // desligada essas teclas voltam intactas para o Windows.
    if (IlhaOn() && !bloqueio::Active()) {
        if (k->vkCode == VK_CAPITAL && down) ilha::CapsLock();
        if (g_volumeKeys && (k->vkCode == VK_F14 || k->vkCode == VK_F15) && !central::SemBrilho()) {
            if (down) PostMessageW(g_msg, WM_APP_VOLUME, k->vkCode, 0);
            return 1;
        }
        if (g_volumeKeys && (k->vkCode == VK_VOLUME_UP || k->vkCode == VK_VOLUME_DOWN || k->vkCode == VK_VOLUME_MUTE)) {
            if (down) {
                bool fine = GetAsyncKeyState(VK_SHIFT) < 0 && GetAsyncKeyState(VK_MENU) < 0;
                PostMessageW(g_msg, WM_APP_VOLUME, k->vkCode, fine);
            }
            return 1;
        }
        if (k->vkCode == VK_MEDIA_PLAY_PAUSE || k->vkCode == VK_MEDIA_NEXT_TRACK ||
            k->vkCode == VK_MEDIA_PREV_TRACK || k->vkCode == VK_MEDIA_STOP) {
            if (down) PostMessageW(g_msg, WM_APP_VOLUME, k->vkCode, 0);
            return 1;
        }
    }
    return CallNextHookEx(g_kbHook, code, w, l);
}

static void KeyThread() {
    shell::ThreadDeGancho();
    g_kbHook = SetWindowsHookExW(WH_KEYBOARD_LL, KeyHook, GetModuleHandleW(nullptr), 0);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0)) {}
    if (g_kbHook) UnhookWindowsHookEx(g_kbHook);
}

static void EnsureKeyThread(bool needed) {
    static bool started;
    if (!needed || started) return;
    started = true;
    std::thread(KeyThread).detach();
}

// O log vai para o disco numa thread própria. Gravando direto (fwprintf + fflush a cada linha), a thread da interface
// ficava presa no WriteFile quando o disco demorava (torrent, antivírus, agente de monitoramento): o vigia via o Shell
// sem responder por 5 s e o reiniciava, várias vezes seguidas (22/11/2026: as duas pilhas tiradas no travamento
// estavam no Log -> fflush -> WriteFile, chamado pelo vidro real).
static std::mutex g_logMx, g_logDisco;
static std::condition_variable g_logCv;
static std::wstring g_logFila;
static void LogGrava() {  // o que está na fila vai para o arquivo (só uma thread grava de cada vez)
    std::wstring s;
    { std::lock_guard<std::mutex> l(g_logMx); s.swap(g_logFila); }
    if (s.empty() || !g_log) return;
    std::lock_guard<std::mutex> d(g_logDisco);
    fputws(s.c_str(), g_log); fflush(g_log);
}
static void EsperaAjustes();
static void LogDescarrega() { EsperaAjustes(); LogGrava(); }  // fim do Shell: o que faltou vai junto (log e ajustes.txt)

void Log(const wchar_t* fmt, ...) {
    if (!g_log) return;
    SYSTEMTIME st; GetLocalTime(&st);
    wchar_t pre[16]; swprintf_s(pre, L"%02d:%02d:%02d ", st.wHour, st.wMinute, st.wSecond);
    va_list a; va_start(a, fmt);
    va_list b; va_copy(b, a);
    int n = _vscwprintf(fmt, a);
    std::wstring linha;
    if (n > 0) { linha.resize((size_t)n + 1); vswprintf_s(linha.data(), linha.size(), fmt, b); linha.resize((size_t)n); }
    va_end(b); va_end(a);
    static std::once_flag once;
    std::call_once(once, [] {
        std::thread([] {
            for (;;) {
                { std::unique_lock<std::mutex> l(g_logMx); g_logCv.wait(l, [] { return !g_logFila.empty(); }); }
                LogGrava();
            }
        }).detach();
    });
    {
        std::lock_guard<std::mutex> l(g_logMx);
        if (g_logFila.size() < 4 * 1024 * 1024) { g_logFila += pre; g_logFila += linha; g_logFila += L'\n'; }  // disco parado de vez: não cresce sem fim
    }
    g_logCv.notify_one();
}

// g_settings é lido de várias threads (vidro, índice, ilha, widgets...) enquanto a interface relê o arquivo
// (LoadSettings troca o mapa inteiro): sem trava, a leitura podia pegar o mapa no meio da troca e derrubar o Shell
static SRWLOCK g_settingsLock = SRWLOCK_INIT;
std::wstring shell::Setting(const wchar_t* key, const wchar_t* def) {
    AcquireSRWLockShared(&g_settingsLock);
    auto it = g_settings.find(key);
    std::wstring r = it != g_settings.end() ? it->second : (def ? def : L"");
    ReleaseSRWLockShared(&g_settingsLock);
    return r;
}

static std::wstring SettingsPath() {
    PWSTR p = nullptr;
    std::wstring f;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &p))) { f = std::wstring(p) + L"\\Shell"; CoTaskMemFree(p); }
    CreateDirectoryW(f.c_str(), nullptr);
    return f + L"\\ajustes.txt";
}

// O ajustes.txt vai para o disco numa thread (como o log). Gravando aqui, cada mudança (Dock, Central de Controle,
// Launchpad, widgets...) esperava o disco na thread da interface: num HD com o antivírus olhando, 20 a 200 ms de tela
// parada a cada clique (issue #10, Core i3 com HD). O valor vale na hora (g_settings); o arquivo segue logo depois, e
// várias mudanças seguidas viram uma gravação só. Quem relê o arquivo (LoadSettings) e a saída do Shell esperam a fila.
static std::mutex g_ajMx;
static std::condition_variable g_ajCv;
// só as chaves mudadas (issue #258): a gravação relê o arquivo e aplica as mudanças por cima. Gravar o mapa inteiro da
// memória apagava as linhas postas no arquivo depois de o Shell ler (à mão, por outro app ou por uma versão mais nova)
static std::map<std::wstring, std::wstring> g_ajMapa;
static bool g_ajTem = false, g_ajOcupado = false;
static void EsperaAjustes() {
    std::unique_lock<std::mutex> l(g_ajMx);
    g_ajCv.wait_for(l, std::chrono::seconds(3), [] { return !g_ajTem && !g_ajOcupado; });
}
void shell::SetSetting(const wchar_t* key, const std::wstring& value) {
    AcquireSRWLockExclusive(&g_settingsLock);
    g_settings[key] = value;
    ReleaseSRWLockExclusive(&g_settingsLock);
    // na thread de gravação, atômico (.tmp + troca): quem lê no meio não vê o arquivo vazio
    { std::lock_guard<std::mutex> l(g_ajMx); g_ajMapa[key] = value; g_ajTem = true; }
    static std::once_flag umaVez;
    std::call_once(umaVez, [] {
        std::thread([] {
            for (;;) {
                std::map<std::wstring, std::wstring> m;
                {
                    std::unique_lock<std::mutex> l(g_ajMx);
                    g_ajCv.wait(l, [] { return g_ajTem; });
                    m.swap(g_ajMapa); g_ajTem = false; g_ajOcupado = true;
                }
                std::map<std::wstring, std::wstring> tudo;
                if (!ajarq::Ler(SettingsPath(), tudo)) { AcquireSRWLockShared(&g_settingsLock); tudo = g_settings; ReleaseSRWLockShared(&g_settingsLock); }
                for (auto& kv : m) tudo[kv.first] = kv.second;
                ajarq::Gravar(SettingsPath(), tudo);
                { std::lock_guard<std::mutex> l(g_ajMx); g_ajOcupado = false; }
                g_ajCv.notify_all();
            }
        }).detach();
    });
    g_ajCv.notify_all();
}

// Calculadora (Calculadora.exe) no lugar da Calculadora do Windows: Launchpad, Spotlight e Dock passam
// o alvo (AUMID, atalho ou .exe) por aqui. Sem o Calculadora.exe, segue a do Windows (devolve false).
bool shell::OpenCalculator(const std::wstring& target) {
    std::wstring t = target;
    for (auto& c : t) c = towlower(c);
    auto ends = [&](const wchar_t* s) { size_t n = wcslen(s); return t.size() >= n && t.compare(t.size() - n, n, s) == 0; };
    bool calc = t.find(L"microsoft.windowscalculator") != std::wstring::npos || t == L"calc.exe" || t == L"calc" ||
                ends(L"\\calc.exe") || ends(L"calculatorapp.exe") || ends(L"\\calculadora.exe") || ends(L"\\wacoscalculator.exe");
    if (!calc) return false;
    std::wstring exe = shell::dir + L"\\" EXE_CALCULATOR;
    if (GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES) return false;
    shell::Abrir(L"open", exe.c_str());
    return true;
}

// Monitor de Atividade (MonitorAtividade.exe); sem ele, o Gerenciador de Tarefas do Windows
void shell::OpenMonitor() {
    std::wstring exe = shell::dir + L"\\" EXE_MONITOR;
    if (GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES) exe = L"taskmgr.exe";
    shell::Abrir(L"open", exe.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

// Forçar Encerrar Aplicativos (WacOSForceQuit.exe); sem ele, o Monitor de Atividade
void shell::OpenForceQuit(bool memory) {
    std::wstring exe = shell::dir + L"\\" EXE_FORCEQUIT;
    if (GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES) { shell::OpenMonitor(); return; }
    AllowSetForegroundWindow(ASFW_ANY);  // aberta pela pressão de memória, sem clique: precisa vir para a frente
    shell::Abrir(L"open", exe.c_str(), memory ? L"--memoria" : nullptr, nullptr, SW_SHOWNORMAL);
}

bool shell::PastaProtegida(const std::wstring& path0) {
    std::wstring p = path0;
    while (p.size() > 3 && (p.back() == L'\\' || p.back() == L'/')) p.pop_back();
    if (p.size() <= 3) return true;  // "C:\\", "C:" ou vazio
    for (const KNOWNFOLDERID* id : { &FOLDERID_Profile, &FOLDERID_Desktop, &FOLDERID_Documents, &FOLDERID_Downloads, &FOLDERID_Pictures,
                                     &FOLDERID_Music, &FOLDERID_Videos, &FOLDERID_SkyDrive, &FOLDERID_Public, &FOLDERID_PublicDesktop,
                                     &FOLDERID_PublicDocuments, &FOLDERID_PublicDownloads, &FOLDERID_RoamingAppData, &FOLDERID_LocalAppData,
                                     &FOLDERID_Windows, &FOLDERID_ProgramFiles, &FOLDERID_ProgramFilesX86, &FOLDERID_UserProfiles }) {
        PWSTR k = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(*id, 0, nullptr, &k)) && k) {
            bool igual = !_wcsicmp(k, p.c_str());
            CoTaskMemFree(k);
            if (igual) return true;
        }
    }
    for (auto& c : nuvem::PastasOneDrive()) if (!_wcsicmp(c.caminho.c_str(), p.c_str())) return true;
    return false;
}

void shell::Sound(const wchar_t* name) {
    std::wstring root = shell::dir.substr(0, shell::dir.find_last_of(L'\\'));  // a pasta do projeto (bin fica dentro dela)
    PlaySoundW((root + L"\\sons\\mac\\" + name + L".wav").c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
}

// No build de desenvolvimento o WacOSSettings.exe fica ao lado do Shell (bin); instalado, o instalador o põe em
// "bin" e deixa o Shell na pasta de cima. Antes só se olhava ao lado, então no app instalado os botões de Ajustes
// da Ilha (engrenagem, monitor/saída de som) não abriam nada.
std::wstring shell::AjustesExe() {
    std::wstring lado = shell::dir + L"\\" EXE_SETTINGS;
    if (GetFileAttributesW(lado.c_str()) != INVALID_FILE_ATTRIBUTES) return lado;
    std::wstring bin = shell::dir + L"\\bin\\" EXE_SETTINGS;
    if (GetFileAttributesW(bin.c_str()) != INVALID_FILE_ATTRIBUTES) return bin;
    return lado;  // não achou: tenta o caminho de sempre (o ShellExecute registra o erro no log)
}

void shell::OpenSettings(const std::wstring& page) {
    std::wstring args = page.empty() ? L"" : (page.rfind(L"ms-settings:", 0) == 0 ? page : L"--pagina=" + page);
    shell::Abrir(L"open", shell::AjustesExe().c_str(), args.c_str());
}

// ShellExecute numa thread: na thread da interface ele chegou a segurar o Shell 3,2 s (abrir o Ajustes pela Ilha com o
// disco ocupado; pilha de 22/11/2026 19:54, issue #32). A thread espera o ShellExecute terminar (SEE_MASK_NOASYNC).
std::wstring shell::PastaDoApp(const std::wstring& alvo) {
    auto pastaDoExe = [](std::wstring p) -> std::wstring {
        if (p.size() > 1 && p.front() == L'"') p = p.substr(1, p.find(L'"', 1) - 1);
        if (p.size() < 5 || _wcsicmp(p.c_str() + p.size() - 4, L".exe") || p.find(L":\\") == std::wstring::npos) return L"";
        size_t b = p.find_last_of(L'\\');
        return b == std::wstring::npos ? L"" : p.substr(0, b);
    };
    if (std::wstring d = pastaDoExe(alvo); !d.empty()) return d;
    // item da pasta Aplicativos ou atalho: o caminho do programa que ele abre (System.Link.TargetParsingPath)
    std::wstring r;
    IShellItem2* it = nullptr;
    if (SUCCEEDED(SHCreateItemFromParsingName(alvo.c_str(), nullptr, IID_PPV_ARGS(&it)))) {
        PWSTR t = nullptr;
        if (SUCCEEDED(it->GetString(PKEY_Link_TargetParsingPath, &t)) && t) { r = pastaDoExe(t); CoTaskMemFree(t); }
        it->Release();
    }
    return r;
}

void shell::Abrir(const wchar_t* verb, const wchar_t* file, const wchar_t* args, const wchar_t* dir, int show) {
    if (!file) return;
    AllowSetForegroundWindow(ASFW_ANY);  // o app aberto pela thread vem para a frente como antes
    std::wstring v = verb ? verb : L"", f = file, a = args ? args : L"", d = dir ? dir : L"";
    if (d.empty() && f.size() > 4 && !_wcsicmp(f.c_str() + f.size() - 4, L".exe")) d = shell::PastaDoApp(f);  // a pasta do programa (issue #38)
    bool temVerbo = verb != nullptr;
    std::thread([v, f, a, d, show, temVerbo] {
        HRESULT ci = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        SHELLEXECUTEINFOW se{ sizeof(se) };
        se.fMask = SEE_MASK_NOASYNC;
        se.lpVerb = temVerbo ? v.c_str() : nullptr;
        se.lpFile = f.c_str();
        se.lpParameters = a.empty() ? nullptr : a.c_str();
        se.lpDirectory = d.empty() ? nullptr : d.c_str();
        se.nShow = show;
        if (!ShellExecuteExW(&se)) Log(L"abrir: não abriu %ls (%lu)", f.c_str(), GetLastError());
        if (SUCCEEDED(ci)) CoUninitialize();
    }).detach();
}

// trabalho feito numa thread devolve o resultado para a interface (dock: a Lixeira cheia ou vazia)
static const UINT WM_NA_INTERFACE = WM_APP + 60;
void shell::NaInterface(std::function<void()> f) {
    auto* p = new std::function<void()>(std::move(f));
    if (!g_msg || !PostMessageW(g_msg, WM_NA_INTERFACE, 0, (LPARAM)p)) delete p;
}

static void LoadSettings() {
    EsperaAjustes();  // uma gravação nossa ainda na fila: ela vai antes (senão a releitura traria o valor antigo)
    PWSTR p = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &p))) return;
    std::wstring f = std::wstring(p) + L"\\Shell\\ajustes.txt";
    CoTaskMemFree(p);
    // Do zero a cada leitura: uma linha tirada do arquivo (ajuste de volta ao padrão) continuava valendo com o valor
    // antigo até reiniciar o Shell (23/11/2026: ocultar=1 apagado deixava o Dock sem reserva na área de trabalho).
    // Linhas de qualquer tamanho (apps_ordem passava de 512 caracteres e era cortada).
    std::map<std::wstring, std::wstring> novo;
    if (!ajarq::Ler(f, novo)) return;
    AcquireSRWLockExclusive(&g_settingsLock);
    g_settings.swap(novo);
    ReleaseSRWLockExclusive(&g_settingsLock);
    backdrop::Reload();  // Transparência e Efeitos (Liquid Glass, reduzir transparência, tinta)
    anim::reduceMotion = shell::Setting(L"reduzir_movimento", L"0") == L"1";
}

// File watch thread para ajustes.txt
static void AjustesFileWatchThread() {
    BYTE buffer[1024];
    DWORD bytesReturned;
    while (g_ajWatchDir) {
        if (ReadDirectoryChangesW(
                g_ajWatchDir,
                buffer,
                sizeof(buffer),
                FALSE,  // não recursivo
                FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_SIZE,
                &bytesReturned,
                nullptr,
                nullptr)) {
            // Arquivo mudou — recarregar configurações
            LoadSettings();
            // Notificar Island/Spotlight/etc que as configurações mudaram
            static UINT reload = RegisterWindowMessageW(L"ShellAjustesMudaram");
            PostMessageW(g_msg, reload, 0, 0);
        } else {
            DWORD err = GetLastError();
            if (err == ERROR_OPERATION_ABORTED || err == ERROR_INVALID_HANDLE) break;
            Sleep(1000);  // evitar loop apertado em erro
        }
    }
}

static void StartAjustesFileWatch() {
    PWSTR p = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &p))) return;
    g_ajWatchPath = std::wstring(p) + L"\\Shell";
    CoTaskMemFree(p);

    g_ajWatchDir = CreateFileW(
        g_ajWatchPath.c_str(),
        FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED,
        nullptr);

    if (g_ajWatchDir == INVALID_HANDLE_VALUE) {
        g_ajWatchDir = nullptr;
        return;
    }

    g_ajWatchThread = CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)AjustesFileWatchThread, nullptr, 0, nullptr);
}

static void StopAjustesFileWatch() {
    if (g_ajWatchDir) {
        CloseHandle(g_ajWatchDir);
        g_ajWatchDir = nullptr;
    }
    if (g_ajWatchThread) {
        WaitForSingleObject(g_ajWatchThread, 2000);
        CloseHandle(g_ajWatchThread);
        g_ajWatchThread = nullptr;
    }
}

// ---- barra de tarefas do Windows: escondida enquanto o shell roda
static void HideTaskbars() {
    if (shell::nativo) return;  // nativo: a barra do Windows é o próprio Shell (a MacBarra a mantém escondida)
    EnumWindows([](HWND h, LPARAM) -> BOOL {
        wchar_t c[64]; GetClassNameW(h, c, 64);
        if ((!wcscmp(c, L"Shell_TrayWnd") || !wcscmp(c, L"Shell_SecondaryTrayWnd")) && !apps::IsShellWindow(h)) {
            // sem esperar o Explorador: travado ou ainda subindo, ele segurava o Shell aqui (o vigia reiniciava o
            // Shell em ciclo, 09/11/2026)
            if (IsWindowVisible(h)) ShowWindowAsync(h, SW_HIDE);
            if (std::find(g_hiddenBars.begin(), g_hiddenBars.end(), h) == g_hiddenBars.end()) g_hiddenBars.push_back(h);
        }
        return TRUE;
    }, 0);
}

// A barra do Explorador que ele mostra de novo (Win, notificação, Explorador reiniciado) some na hora. Antes só o tique de
// 1 s a escondia: ela "aparecia às vezes" por até um segundo (issue #40)
static void CALLBACK OnBarraWindows(HWINEVENTHOOK, DWORD, HWND h, LONG obj, LONG child, DWORD, DWORD) {
    if (obj != OBJID_WINDOW || child != CHILDID_SELF || g_quitting || shell::nativo || !h) return;
    wchar_t c[32] = {}; GetClassNameW(h, c, 32);
    if (wcscmp(c, L"Shell_TrayWnd") && wcscmp(c, L"Shell_SecondaryTrayWnd")) return;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    if (pid == GetCurrentProcessId() || apps::IsShellWindow(h)) return;
    ShowWindowAsync(h, SW_HIDE);
    if (std::find(g_hiddenBars.begin(), g_hiddenBars.end(), h) == g_hiddenBars.end()) g_hiddenBars.push_back(h);
}

static void ShowTaskbars() {
    // Só volta a barra que o Shell escondeu (nesta build nenhuma: a Ilha é sobreposição). A barra do Explorador que
    // está escondida pelo ocultar automático do usuário NÃO é mexida: mostrá-la aqui (o bloco do issue #37, de quando
    // o Shell escondia a barra) deixava ela à mostra depois de cada saída/reinício do Shell, até o usuário mexer no
    // mouse — era o "ocultar automático parou de funcionar".
    for (HWND h : g_hiddenBars) if (IsWindow(h)) ShowWindowAsync(h, SW_SHOWNOACTIVATE);
    g_hiddenBars.clear();
}

// A barra do Windows e as preferências dela são do usuário: o Spotlight/Ilha não mexem no ocultar automático
// nem no MMTaskbarEnabled. (Antes o Shell desligava o ocultar automático e a barra dos outros monitores enquanto
// rodava; com a Ilha como sobreposição isso deixou de ser necessário e quebrava o ocultar automático do usuário.)

// Área de trabalho de cada monitor: a do Windows, sem reserva nenhuma do Shell. A Ilha Dinâmica é uma
// sobreposição (sempre no topo, fora do layout), então não ocupa espaço e não muda a área de trabalho.
std::vector<HWND> shell::AlheiasNoTopo() {
    std::vector<HWND> v;  // de cima para baixo
    DWORD eu = GetCurrentProcessId();
    for (HWND w = GetTopWindow(nullptr); w && v.size() < 32; w = GetWindow(w, GW_HWNDNEXT)) {
        if (!(GetWindowLongW(w, GWL_EXSTYLE) & WS_EX_TOPMOST)) break;  // acabou a faixa das "sempre por cima"
        if (!IsWindowVisible(w)) continue;
        DWORD pid = 0; GetWindowThreadProcessId(w, &pid);
        if (pid == eu) break;  // daqui para baixo já estavam abaixo das nossas
        DWORD cloak = 0; DwmGetWindowAttribute(w, DWMWA_CLOAKED, &cloak, sizeof(cloak));
        if (cloak) continue;
        wchar_t c[64] = {}; GetClassNameW(w, c, 64);
        if (!wcscmp(c, L"tooltips_class32") || !wcscmp(c, L"#32768") || !wcscmp(c, L"Shell_TrayWnd") || !wcscmp(c, L"Shell_SecondaryTrayWnd")) continue;
        RECT r; if (!GetWindowRect(w, &r) || r.right - r.left < 2 || r.bottom - r.top < 2) continue;
        v.push_back(w);
    }
    return v;
}

void shell::DevolveAlheias(const std::vector<HWND>& v) {
    for (auto it = v.rbegin(); it != v.rend(); ++it)  // de baixo para cima: a de cima termina por cima
        if (IsWindow(*it) && IsWindowVisible(*it))
            SetWindowPos(*it, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_ASYNCWINDOWPOS);
}

RECT shell::WorkAreaFor(HMONITOR hm) {
    // A área de trabalho é a do Windows: já desconta a barra dele e as AppBar de outros programas. O Shell não
    // reserva nada (esta build não tem barra de menus nem Dock; a Ilha Dinâmica é sobreposição, não layout).
    MONITORINFO mi{ sizeof(mi) };
    if (!GetMonitorInfoW(hm, &mi)) return {};
    return mi.rcWork;
}

static void Restore() {
    if (g_quitting) return;
    g_quitting = true;
    StopAjustesFileWatch();  // parar file watch antes de sair
    tray::Stop();
    bloqueio::Stop();   // Win+L volta para o Windows (política apagada)
    ShowTaskbars();
    // A área de trabalho nunca foi nossa: nada a devolver (SPI_SETWORKAREA daqui pisava na barra do usuário).
    Log(L"saindo: barra do Windows devolvida");
}

// Saindo de verdade: encerra limpo
static void SaiPorInteiro() {
    static UINT capMsg = RegisterWindowMessageW(L"SequoiaCaptura");
    if (HWND w = FindWindowW(L"SequoiaCapturaMsg", nullptr)) PostMessageW(w, capMsg, 0, 0);  // wParam 0 = sair
}

void shell::Quit(const wchar_t* why) {
    Log(L"pedido para sair: %ls", why);
    if (wcscmp(why, L"reiniciar")) SaiPorInteiro();
    bloqueio::Fallback();  // saiu com a tela travada (ex.: Ctrl+Alt+Shift+F12): o Windows bloqueia
    Restore();
    PostQuitMessage(0);
}

static LONG WINAPI OnCrash(EXCEPTION_POINTERS* ep) {
    HMODULE mod = nullptr;
    void* at = ep->ExceptionRecord->ExceptionAddress;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)at, &mod);
    wchar_t name[MAX_PATH] = L"?"; if (mod) GetModuleFileNameW(mod, name, MAX_PATH);
    Log(L"ERRO 0x%08X em %ls+0x%llX", ep->ExceptionRecord->ExceptionCode, name, (unsigned long long)((BYTE*)at - (BYTE*)mod));
    bloqueio::Fallback();  // caiu com a tela travada: o Windows bloqueia de verdade
    g_crashed = true;
    Restore();  // nunca deixar o usuário sem barra de tarefas
    return EXCEPTION_CONTINUE_SEARCH;
}

// Finder reserva: um Arquivos.exe já inicializado e escondido. Abrir uma pasta, o Win+E ou a janela
// de Abrir/Salvar entregam o pedido a ele (aparece na hora); quando é usado, preparamos outro.
// Captura de Tela (WacOSScreenshot.exe) sempre aberta e escondida: a mira do Win+Shift+4 aparece na hora
bool shell::SoDock() { static int v = -1; if (v < 0) v = shell::Setting(L"modo", L"completo") == L"dock" ? 1 : 0; return v == 1; }

static void EnsureScreenshot() {
    static DWORD lastSpawn;
    if (g_quitting || !g_capturaExe || FindWindowW(L"SequoiaCapturaMsg", nullptr)) return;
    if (lastSpawn && GetTickCount() - lastSpawn < 10000) return;
    lastSpawn = GetTickCount();
    std::wstring cmd = L"\"" + shell::dir + L"\\" EXE_SCREENSHOT L"\" /residente";
    STARTUPINFOW si{ sizeof(si) };
    PROCESS_INFORMATION pi{};
    std::thread([cmd, si, pi]() mutable {  // como o Finder reserva: abrir programa espera o disco
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
            Log(L"Captura de Tela residente aberta");
        }
    }).detach();
}

// pedido do atalho: 3 tela inteira, 4 região/janela, 5 barra de ferramentas; clip = Ctrl seguro
static void Screenshot(int kind, bool clip) {
    static UINT msg = RegisterWindowMessageW(L"SequoiaCaptura");
    if (HWND w = FindWindowW(L"SequoiaCapturaMsg", nullptr)) {
        DWORD pid = 0; GetWindowThreadProcessId(w, &pid);
        AllowSetForegroundWindow(pid);
        PostMessageW(w, msg, kind, clip ? 1 : 0);
        return;
    }
    std::wstring args = L"/" + std::to_wstring(kind) + (clip ? L" /c" : L"");
    shell::Abrir(L"open", (shell::dir + L"\\" EXE_SCREENSHOT).c_str(), args.c_str(), nullptr, SW_SHOWNORMAL);
    Log(L"Captura de Tela aberta agora (%ls)", args.c_str());
}

void shell::AbrirFinder(const std::wstring& args) {
    if (shell::nativo) {
        HMODULE m = GetModuleHandleW(L"MacFinder.dll");
        auto pedir = m ? (BOOL(WINAPI*)(const wchar_t*))GetProcAddress(m, "FinderPedir") : nullptr;
        if (pedir && pedir(args.c_str())) { Log(L"Finder (nativo): %ls", args.c_str()); return; }
        Log(L"Finder nativo indisponível, abrindo o exe: %ls", args.c_str());
    }
    shell::Abrir(L"open", (shell::dir + L"\\" EXE_FINDER).c_str(), args.c_str(), nullptr, SW_SHOWNORMAL);
}

static void EnsureReserve() {
    if (shell::nativo) return;  // no nativo a reserva é a janela do Finder dentro do explorer (MacFinder.dll)
    static DWORD lastSpawn;
    if (g_quitting || FindWindowW(L"ArquivosJanela", L"​ArquivosReserva")) return;
    if (lastSpawn && GetTickCount() - lastSpawn < 4000) return;  // um por vez
    lastSpawn = GetTickCount();
    std::wstring cmd = L"\"" + shell::dir + L"\\" EXE_FINDER L"\" --reserva";
    STARTUPINFOW si{ sizeof(si) };
    si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi{};
    // numa thread: com o disco cheio o CreateProcess levou 2,9 s e a interface esperava (pilha de 22/11/2026, 15:25)
    std::thread([cmd, si, pi]() mutable {
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
            Log(L"Finder reserva preparado");
        }
    }).detach();
}

// Pré-carga: lê os .exe dos outros apps do projeto para o cache de arquivos do Windows (memória de
// espera, que o sistema devolve quando precisa). Assim o primeiro clique abre como se já tivesse sido
// aberto antes, sem deixar nenhum processo rodando. Prioridade de fundo, depois que o Shell está pronto.
// os painéis que montam coisa cara na primeira abertura: prepara com o Shell já parado, na thread
// principal (o compositor e a GPU são dela)
static void CALLBACK WarmPanels(HWND, UINT, UINT_PTR id, DWORD) {
    KillTimer(nullptr, id);
    missioncontrol::Warm();
    launchpad::Warm();
}

static void PreloadApps() {
    SetTimer(nullptr, 0, 4000, WarmPanels);
    std::thread([] {
        SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
        Sleep(3000);
        static const wchar_t* files[] = { EXE_SETTINGS, EXE_NOTES, EXE_CALCULATOR, EXE_TERMINAL, EXE_MONITOR, DLL_WINDOW32 };
        std::vector<char> buf(1 << 20);
        size_t total = 0;
        for (auto* f : files) {
            HANDLE h = CreateFileW((shell::dir + L"\\" + f).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                                   OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
            if (h == INVALID_HANDLE_VALUE) continue;
            DWORD got = 0;
            while (ReadFile(h, buf.data(), (DWORD)buf.size(), &got, nullptr) && got) total += got;
            CloseHandle(h);
        }
        Log(L"pré-carga: %zu KB dos apps no cache", total / 1024);
        SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_END);
    }).detach();
}

// App da frente cobrindo o monitor inteiro (vídeo, jogo, F11): Dock e barra de menus somem, como no Mac.
static bool IsFullscreen(HWND fg) {
    if (!fg || !IsWindowVisible(fg) || IsIconic(fg) || apps::IsShellWindow(fg)) return false;
    // Trocadores de papel de parede com transição (YASB, Lively...) põem a janela da animação DENTRO da mesa do Windows
    // (filha da WorkerW/Progman) e ela fica sendo a "janela da frente". Cobrindo o monitor, parecia um app em tela
    // cheia: o Dock e a barra de menus sumiam e o vidro ficava sem fundo, e como o YASB mantém a janela viva depois da
    // transição, ficava assim até reiniciar o WacOS (Reddit, 23/11/2026; reproduzido com o mesmo truque do YASB).
    // Janela filha conta pela de topo dela: sendo a mesa, não é tela cheia.
    if (HWND root = GetAncestor(fg, GA_ROOT); root && root != fg) {
        wchar_t rc[64] = {}; GetClassNameW(root, rc, 64);
        if (mesa::IsDeskClass(rc)) return false;
        fg = root;
        if (!IsWindowVisible(fg) || IsIconic(fg) || apps::IsShellWindow(fg)) return false;
    }
    wchar_t cls[64] = {}; GetClassNameW(fg, cls, 64);
    if (mesa::IsDeskClass(cls) || !wcscmp(cls, L"Shell_TrayWnd")) return false;
    DWORD cloak = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(fg, DWMWA_CLOAKED, &cloak, sizeof(cloak))) && cloak) return false;
    if (GetPropW(fg, L"MacJanelaAmpliada")) return false;
    MONITORINFO mi{ sizeof(mi) };
    HMONITOR monitor = MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST);
    if (!GetMonitorInfoW(monitor, &mi)) return false;
    RECT r{};
    POINT origin{};
    if (!GetClientRect(fg, &r) || !ClientToScreen(fg, &origin)) return false;
    OffsetRect(&r, origin.x, origin.y);
    const RECT& screen = mi.rcMonitor;
    bool coversMonitor = r.left <= screen.left && r.top <= screen.top && r.right >= screen.right && r.bottom >= screen.bottom;
    if (!coversMonitor) return false;
    if (!IsZoomed(fg)) return true;
    RECT usable = shell::WorkAreaFor(monitor);
    return !IsRectEmpty(&usable) && !EqualRect(&usable, &screen);
}

// Jogo/vídeo em tela cheia no monitor `mon` (ou o Windows em modo "não incomodar": Direct3D exclusivo,
// apresentação): os banners de notificação não aparecem, só vão para a Central. Uma janela "sempre no topo" por cima
// do jogo tirava ele da tela cheia (17/11/2026, Fortnite caindo a cada notificação).
bool shell::NaoIncomodar(HMONITOR mon) {
    QUERY_USER_NOTIFICATION_STATE q{};
    if (SUCCEEDED(SHQueryUserNotificationState(&q)) && (q == QUNS_RUNNING_D3D_FULL_SCREEN || q == QUNS_PRESENTATION_MODE || q == QUNS_BUSY))
        return true;
    HWND fg = GetForegroundWindow();
    if (!IsFullscreen(fg)) return false;
    return !mon || MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST) == mon;
}

// Com mais de um monitor, só some o que está no monitor do app em tela cheia (a barra daquele monitor; o Dock
// se ele estiver lá). Tela travada: tudo some.
// Issue #126: the fullscreen window stays fullscreen when the user clicks an app on another monitor. It is no longer
// the foreground window, but its monitor keeps its menu bar (and the Dock, if it is there) hidden until something on
// that same monitor takes the foreground or the window leaves fullscreen.
static HWND g_fsJanela;
static void CheckFullscreen() {
    HWND fg = GetForegroundWindow();
    bool locked = bloqueio::Active();
    bool fs = !locked && IsFullscreen(fg);
    if (fs) g_fsJanela = fg;
    else if (!locked && g_fsJanela && fg != g_fsJanela && IsWindow(g_fsJanela) && IsFullscreen(g_fsJanela)
             && (!fg || MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST) != MonitorFromWindow(g_fsJanela, MONITOR_DEFAULTTONEAREST))) {
        fg = g_fsJanela; fs = true;  // foreground is on another monitor: the fullscreen app is still there
    }
    else g_fsJanela = nullptr;
    HMONITOR fm = fs ? MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST) : nullptr;
    {   // registro: quem fez o Dock e a barra de menus sumirem (uma vez por janela)
        static HWND visto;
        if (fs && fg != visto) {
            wchar_t c[80] = {}, t[80] = {}; GetClassNameW(fg, c, 80); GetWindowTextW(fg, t, 80);
            DWORD pid = 0; GetWindowThreadProcessId(fg, &pid);
            Log(L"tela cheia: janela %p classe '%ls' título '%ls' pid %lu estilo %08lX ex %08lX", fg, c, t, pid, GetWindowLongW(fg, GWL_STYLE), GetWindowLongW(fg, GWL_EXSTYLE));
        }
        visto = fs ? fg : nullptr;
    }
    dock::SetFullscreen(locked || fs, locked ? nullptr : fm);
    menubar::SetFullscreen(locked || fs, fm, fs ? fg : nullptr);
    // A Ilha some na tela cheia do monitor dela: a exclusiva (Direct3D/apresentação, conferida na própria Ilha) e a
    // sem borda — F11, YouTube, vídeo, jogo em janela (issue: esses apps não entravam em tela cheia e a barra do
    // Windows ficava à mostra, porque uma janela "sempre no topo" em cima do app tira ele da tela cheia).
    ilha::SetFullscreen(locked, !locked && fs && fm == MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY));
}

static void CALLBACK OnWinEvent(HWINEVENTHOOK, DWORD ev, HWND h, LONG obj, LONG, DWORD, DWORD) {
    // maximizada por cima da barra/do Dock (issue #24): qualquer janela de topo (a conferência é barata e sai cedo)
    if (ev == EVENT_OBJECT_LOCATIONCHANGE && obj == OBJID_WINDOW && !shell::nativo && h && GetAncestor(h, GA_ROOT) == h) limites::Maximizada(h);
    if (ev == EVENT_OBJECT_LOCATIONCHANGE && (obj != OBJID_WINDOW || (h != GetForegroundWindow() && h != g_fsJanela))) return;
    if (ev == EVENT_SYSTEM_FOREGROUND) { revelar::Foreground(h); jogo::Foreground(h); }
    CheckFullscreen();
}

static void Changed() {
    if (apps::Refresh()) dock::Update();
    menubar::Update();
}

// Aparência "Automático" (Ajustes do Sistema): claro das 7h às 19h, escuro no resto do dia.
static void AutoAppearance() {
    if (shell::Setting(L"aparencia_auto", L"0") != L"1") return;
    SYSTEMTIME st; GetLocalTime(&st);
    DWORD want = st.wHour >= 7 && st.wHour < 19 ? 1 : 0, cur = 1, cb = sizeof(cur);
    const wchar_t* key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
    RegGetValueW(HKEY_CURRENT_USER, key, L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &cur, &cb);
    if (cur == want) return;
    RegSetKeyValueW(HKEY_CURRENT_USER, key, L"AppsUseLightTheme", REG_DWORD, &want, sizeof(want));
    RegSetKeyValueW(HKEY_CURRENT_USER, key, L"SystemUsesLightTheme", REG_DWORD, &want, sizeof(want));
    Log(L"aparência automática: %ls", want ? L"clara" : L"escura");
    // numa thread, como na Central (central.cpp): para todas as janelas, o limite de 200 ms vale para CADA uma ocupada,
    // e a interface do Shell ficava parada esse tempo todo
    std::thread([] { SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"ImmersiveColorSet", SMTO_ABORTIFHUNG, 200, nullptr); }).detach();
}

static LRESULT CALLBACK MsgProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_NA_INTERFACE) { auto* p = (std::function<void()>*)l; if (p) { (*p)(); delete p; } return 0; }
    // A área de trabalho é do Windows: o Shell não reage a SPI_SETWORKAREA (não reserva espaço, então também não
    // precisa desfazer o que o Explorador ou a barra do usuário façam com ela).
    static UINT reload = RegisterWindowMessageW(L"ShellAjustesMudaram");
    static UINT restart = RegisterWindowMessageW(L"ShellReiniciar");    // reiniciar: sai sem abrir o Explorador e abre o Shell de novo
    if (m == restart && restart) {
        // o Shell novo abre já (no mesmo caminho: depois de compilar, é a versão nova) e espera este sair
        wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
        std::wstring dir = exe; dir = dir.substr(0, dir.find_last_of(L'\\'));
        std::wstring cmd = std::wstring(L"\"") + exe + L"\" --depois-de " + std::to_wstring(GetCurrentProcessId());
        STARTUPINFOW si{ sizeof(si) }; PROCESS_INFORMATION pi{};
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, dir.c_str(), &si, &pi)) { CloseHandle(pi.hThread); CloseHandle(pi.hProcess); }
        else Log(L"reiniciar: não abriu o Shell novo (%lu)", GetLastError());
        tray::SemAvisoAoSair();
        shell::Quit(L"reiniciar");
        return 0;
    }
    static UINT openSP = RegisterWindowMessageW(L"ShellAbrirSpotlight");  // abre/fecha o Spotlight de fora (como o Win+Espaço)
    if (m == openSP && openSP) { PostMessageW(h, WM_APP_SPOTLIGHT, 0, 0); return 0; }
    if (atualizacao::Handle(m)) return 0;
    // Ajustes > Aparência > "Reiniciar o Liquid Glass": refaz o vidro real do zero (se ele desistiu ou travou)
    static UINT redoGlass = RegisterWindowMessageW(L"ShellReiniciarVidro");
    if (m == redoGlass && redoGlass) { backdrop::Restart(); return 1; }
    static UINT capVis = RegisterWindowMessageW(L"ShellCapturaVisivel");  // a Captura de Tela vai tirar a foto
    if (m == capVis && capVis) { backdrop::CaptureVisible(w != 0); return 1; }
    static UINT capDone = RegisterWindowMessageW(L"ShellCapturaFeita");  // a Captura salvou (0) ou copiou (1): aviso na ilha
    if (m == capDone && capDone) { ilha::Captura(w != 0); return 0; }
    // 'SIRI': pergunta à Siri (texto UTF-16) vinda de fora (atalhos, scripts, testes); 'BRIL': mostra o brilho n (0-100)
    // na Ilha como se a tela tivesse mudado (teste do aviso num PC de mesa, que não manda o evento do WMI)
    if (m == WM_COPYDATA && l && (((COPYDATASTRUCT*)l)->dwData == 0x49524953 /*'SIRI'*/ || ((COPYDATASTRUCT*)l)->dwData == 0x54524953 /*'SIRT': teste, sem pegar a frente*/ || ((COPYDATASTRUCT*)l)->dwData == 0x41524953 /*'SIRA': abre o campo (teste)*/ || ((COPYDATASTRUCT*)l)->dwData == 0x4C495242 /*'BRIL'*/)) {
        auto* cd = (COPYDATASTRUCT*)l;
        if (!cd->lpData || cd->cbData < sizeof(wchar_t) || cd->cbData > 16384) return FALSE;
        std::wstring t((const wchar_t*)cd->lpData, cd->cbData / sizeof(wchar_t));
        while (!t.empty() && !t.back()) t.pop_back();
        if (cd->dwData == 0x4C495242) { ilha::Brilho(_wtoi(t.c_str())); return TRUE; }
        if (cd->dwData == 0x41524953) { PostMessageW(h, WM_APP + 79, 0, 0); return TRUE; }
        PostMessageW(h, WM_APP + 78, cd->dwData == 0x54524953, (LPARAM)new std::wstring(t));  // depois de responder: quem mandou não fica esperando
        return TRUE;
    }
    if (m == WM_APP + 79) { siri::Abrir(true); return 0; }
    if (m == WM_APP + 78 && l) { std::unique_ptr<std::wstring> q((std::wstring*)l); siri::Perguntar(*q, w != 0); return 0; }
    if (m == WM_COPYDATA && l && ((COPYDATASTRUCT*)l)->dwData == 0x414D504C /*'AMPL'*/) {  // MacJanela.dll: ampliar animado
        struct Msg { unsigned long long hwnd; RECT from, to; int flags; COLORREF cap; };
        auto* cd = (COPYDATASTRUCT*)l;
        if (cd->cbData != sizeof(Msg) || !cd->lpData) return FALSE;
        auto* mm = (Msg*)cd->lpData;
        if (shell::nativo && (mm->flags & 8)) return FALSE;
        return ampliar::Start((HWND)(UINT_PTR)mm->hwnd, mm->from, mm->to, mm->flags, mm->cap) ? TRUE : FALSE;
    }
    static UINT ampFoto = RegisterWindowMessageW(L"ShellAmpliarFoto");  // MacJanela.dll: a janela já mudou de tamanho
    if (m == ampFoto && ampFoto) { ampliar::SecondPhoto((HWND)w); return 0; }
    static UINT iconeMudou = RegisterWindowMessageW(L"ShellIconeMudou");  // ícone próprio de um app escolhido/restaurado (apps.cpp)
    if (m == iconeMudou && iconeMudou) { apps::ReloadIcons(); Log(L"ícone próprio: apps recarregados"); return 0; }
    static UINT ampPronto = RegisterWindowMessageW(L"ShellAmpliarPronto");  // a janela já reapareceu
    if (m == ampPronto && ampPronto) { ampliar::Shown((HWND)w); return 0; }
    static UINT menuVerde = RegisterWindowMessageW(L"ShellMenuVerde");  // ponteiro parado no botão verde (DLL ou app nosso)
    if (m == menuVerde && menuVerde) { verde::Show((HWND)w, POINT{ (short)LOWORD(l), (short)HIWORD(l) }); return 0; }
    static UINT jAbrir = RegisterWindowMessageW(L"ShellJanelaAbrir");    // WacOSWindow.dll: janela nova, escondida e pintada
    if (m == jAbrir && jAbrir) { abrir::Open((HWND)w, (HWND)l); return 0; }
    static UINT jFechar = RegisterWindowMessageW(L"ShellJanelaFechar");  // WacOSWindow.dll: a janela vai sumir agora
    if (m == jFechar && jFechar) return ampliar::Fechar((HWND)w, l) ? 1 : 0;
    if (m == WM_COPYDATA && l) {  // o Ajustes do Sistema manda "chave=valor": o Shell grava no arquivo que ele mesmo lê
        // (o Ajustes pode estar num contêiner que desvia o %APPDATA% dele para outra cópia do ajustes.txt)
        auto* cd = (COPYDATASTRUCT*)l;
        if (cd->dwData == 0x534A5354 /*'SJST'*/ && cd->lpData && cd->cbData >= sizeof(wchar_t)) {
            std::wstring kv((const wchar_t*)cd->lpData, cd->cbData / sizeof(wchar_t));
            while (!kv.empty() && !kv.back()) kv.pop_back();
            size_t eq = kv.find(L'=');
            if (eq != std::wstring::npos && eq > 0 && eq < 128 && kv.find(L'\n') == std::wstring::npos) {
                shell::SetSetting(kv.substr(0, eq).c_str(), kv.substr(eq + 1));
                PostMessageW(h, reload, 0, 0);
            }
            return TRUE;
        }
    }
    if (m == reload && reload) {  // o Spotlight Settings gravou ajustes.txt
        ReloadShortcut(); UpdateKeyboardRemap();
        g_volumeKeys = shell::Setting(L"volume_mac", L"1") == L"1";
        EnsureKeyThread(g_spotMods != 0 || g_volumeKeys || g_swapLeftModifiers || g_macSpaceKeys);
        static int lastLiquid = -1;
        if (lastLiquid < 0) lastLiquid = liquid::Leopard() ? 3 : liquid::Golden() ? 2 : liquid::On();
        static int lastTheme = -1;  // 0 Sequoia, 1 Tahoe, 2 Golden Gate, 3 Leopard
        auto themeNow = [] { return liquid::Leopard() ? 3 : liquid::Golden() ? 2 : (int)liquid::On(); };
        if (lastTheme < 0) lastTheme = themeNow();
        LoadSettings();
        ilha::Reload();
        {   // efeito gênio ligado/desligado no Ajustes: vale na hora (antes só depois de reiniciar o Shell, #404 #448)
            static std::wstring lastGenio = L"?";
            std::wstring genioAgora = shell::Setting(L"genio", L"1");
            if (lastGenio != L"?" && genioAgora != lastGenio) {
                if (genioAgora == L"1") genio::Create(GetModuleHandleW(nullptr)); else genio::Stop();
                Log(L"gênio: %ls pelo Ajustes", genioAgora == L"1" ? L"ligado" : L"desligado");
            }
            lastGenio = genioAgora;
        }
        static int lastLang = -1;
        if (lastLang < 0) lastLang = idioma::Current();
        if (int lang = idioma::FromCode(shell::Setting(L"idioma", L"en")); lang != lastLang) {  // Ajustes > Geral > Idioma
            lastLang = lang;
            idioma::Set(lang);
            apps::Relabel();
            Log(L"idioma: %ls", idioma::Code());
        }
        if ((liquid::Leopard() ? 3 : liquid::Golden() ? 2 : (int)liquid::On()) != lastLiquid) {  // tema Sequoia/Tahoe/Golden Gate/Leopard: outro pacote de ícones
            lastLiquid = liquid::Leopard() ? 3 : liquid::Golden() ? 2 : liquid::On();
            for (auto& a : apps::list) { a.icon.clear(); a.iw = a.ih = 0; a.mac = false; }
            Log(L"tema mudou: ícones dos apps recarregados");
        }
        if (themeNow() != lastTheme) {
            lastTheme = themeNow();
            EnumWindows([](HWND w, LPARAM msg) -> BOOL {
                if (GetPropW(w, L"MacJanela")) PostMessageW(w, (UINT)msg, 0, 0);
                return TRUE;
            }, (LPARAM)reload);
            Log(L"tema: %d (janelas avisadas)", lastTheme);
        }
        jogo::Reload();  // modo_jogo e jogos.txt
        return 0;
    }
    if (m == WM_SHELLHOOK && WM_SHELLHOOK) {
        switch (w & 0x7FFF) {
        case HSHELL_WINDOWCREATED: case HSHELL_WINDOWDESTROYED: case HSHELL_WINDOWACTIVATED: case HSHELL_REDRAW:
            Changed();
            if ((w & 0x7FFF) == HSHELL_REDRAW && (w & 0x8000)) {  // HSHELL_FLASH: app pedindo atenção
                apps::Refresh();
                if (App* a = apps::OfWindow((HWND)l))
                    if (shell::Setting(L"pulo_notificacao", L"1") == L"1" && (!a->attentionAt || GetTickCount() - a->attentionAt > 30000)) {
                        a->attentionAt = GetTickCount();
                    }
            }
            break;
        case HSHELL_GETMINRECT: {  // para onde a janela encolhe ao minimizar: o Dock, antes da Lixeira
            auto* shi = (SHELLHOOKINFO*)l;
            RECT r{};
            if (shi && genio::OnMinRect(shi->hwnd, &r)) { shi->rc = r; return TRUE; }
            r = dock::MinimizeTarget(shi ? shi->hwnd : nullptr);
            if (shi && r.right > r.left) { shi->rc = r; SetTimer(g_msg, 7, 450, nullptr); return TRUE; }
            break;
        }
        }
        return 0;
    }
    switch (m) {
    case WM_TIMER:
        if (w == 7) { KillTimer(g_msg, 7); Changed(); return 0; }
        if (w == 1) {
            if (g_stopOtherMappings && (g_swapLeftModifiers || g_macSpaceKeys)) UpdateKeyboardRemap();
            {   // issue #335: a Economia de energia liga e desliga sem aviso nos ajustes: o vidro é refeito quando muda
                static int semT = -1;
                int st = backdrop::SemTransparencia() ? 1 : 0;
                if (semT >= 0 && st != semT) backdrop::Reload();
                semT = st;
            }
            static int ticks;
            if (ticks++ % 60 == 0) AutoAppearance();
            Changed(); CheckFullscreen();
        }
        if (w == 2) tray::Keepalive();
        if (w == 9) {  // extensões do menu de contexto carregadas cedo: o 1º botão direito na mesa/Spotlight/Launchpad sai rápido
            KillTimer(g_msg, 9);
            wchar_t* p = nullptr; std::wstring desk;
            if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &p))) { desk = p; CoTaskMemFree(p); }
            std::wstring file;
            WIN32_FIND_DATAW fd; HANDLE fh = desk.empty() ? INVALID_HANDLE_VALUE : FindFirstFileW((desk + L"\\*").c_str(), &fd);
            if (fh != INVALID_HANDLE_VALUE) {
                do if (!(fd.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN))) { file = desk + L"\\" + fd.cFileName; break; }
                while (FindNextFileW(fh, &fd));
                FindClose(fh);
            }
            if (!desk.empty()) ctxmenu::WarmupAsync(desk, file);
        }
        return 0;
    case WM_HOTKEY: shell::Quit(L"atalho Ctrl+Alt+Shift+F12"); return 0;
    case WM_APP_SETTINGS: shell::OpenSettings(L""); return 0;
    case WM_APP_SNAP: {
        HWND fg = GetForegroundWindow();
        if (!fg) return 0;
        if (w == VK_LEFT || w == VK_RIGHT) {
            HWND root = GetAncestor(fg, GA_ROOT);
            if (root && !apps::IsShellWindow(root) && (GetWindowLongW(root, GWL_STYLE) & WS_THICKFRAME)) encaixe::Half(root, w == VK_RIGHT);
            return 0;
        }
        static UINT zoom = RegisterWindowMessageW(L"MacJanelaAmpliar");
        bool ampliada = GetPropW(fg, L"MacJanelaAmpliada") != nullptr;
        if (w == VK_UP) { if (!ampliada) PostMessageW(fg, zoom, 0, 0); }
        else if (ampliada) PostMessageW(fg, zoom, 0, 0);
        else ShowWindowAsync(fg, SW_MINIMIZE);
        return 0;
    }
    case WM_APP_MISSION:
        if (launchpad::IsOpen()) launchpad::Toggle();
        shell::LiberaFrente();
        missioncontrol::Toggle();
        return 0;
    case WM_APP_EXPOSE: {
        HWND fg = GetForegroundWindow();
        HWND root = fg ? GetAncestor(fg, GA_ROOTOWNER) : nullptr;
        apps::Refresh();
        App* a = root && !apps::IsShellWindow(root) ? apps::OfWindow(root) : nullptr;
        if (!a) { Log(L"Exposé do app: a janela da frente não é de um app do Dock"); return 0; }
        if (launchpad::IsOpen()) launchpad::Toggle();
        shell::LiberaFrente();
        missioncontrol::ToggleApp(apps::ExposeId(a->id, a->exe), a->name);
        return 0;
    }
    case WM_APP_MACKEY: {
        HWND fg = GetForegroundWindow();
        HWND root = fg ? GetAncestor(fg, GA_ROOT) : nullptr;
        if (!root || apps::IsShellWindow(root) || apps::IsShellWindow(GetAncestor(root, GA_ROOTOWNER))) return 0;  // Dock, mesa, painéis
        if (w == 'W') {  // fecha só a janela da frente (o app continua aberto)
            Log(L"atalho Win+W: fechando a janela %p", root);
            PostMessageW(root, WM_SYSCOMMAND, SC_CLOSE, 0);
            return 0;
        }
        apps::Refresh();
        App* a = apps::OfWindow(GetAncestor(root, GA_ROOTOWNER));
        if (!a) a = apps::OfWindow(root);
        if (!a) { Log(L"atalho Win+%lc: janela da frente sem app no Dock", (wchar_t)w); return 0; }
        if (w == 'Q') {
            if (a->finder) return 0;  // como no Mac: o Finder não se encerra
            Log(L"atalho Win+Q: encerrando %ls", a->name.c_str());
            apps::Quit(*a);
        } else {
            Log(L"atalho Win+H: ocultando %ls", a->name.c_str());
            apps::Hide(*a);
        }
        dock::Update();
        return 0;
    }
    case WM_APP_LOCK:
        bloqueio::Lock();
        return 0;
    case WM_APP_MONITOR:
        apps::EsperaAbrir();
        if (w == 1) shell::OpenForceQuit(false); else shell::OpenMonitor();
        return 0;
    case WM_APP_SWITCH: seletor::Step((int)(INT_PTR)w); return 0;
    case WM_APP_SWITCH_KEY: seletor::Key((UINT)w); return 0;
    case WM_APP_SWITCH_END: seletor::Release(); return 0;
    case WM_APP_SIRI:
        if (launchpad::IsOpen()) launchpad::Toggle();
        if (spotlight::IsOpen()) spotlight::Toggle();
        shell::LiberaFrente();
        siri::Abrir();
        return 0;
    case WM_APP_SPOTLIGHT:
        if (!SpotsOn()) return 0;
        if (launchpad::IsOpen()) launchpad::Toggle();
        shell::LiberaFrente();  // permite ao Spotlight vir para a frente e receber o teclado
        spotlight::Toggle();
        return 0;
    case WM_APP_LAUNCHPAD:
        shell::LiberaFrente();
        launchpad::Toggle();
        return 0;
    case WM_APP_WINKEY: mesa::WinKey((UINT)w); return 0;
    case WM_APP_CAPTURA: Screenshot((int)w, l != 0); return 0;
    case WM_APP_VOLUME:
        if (w == VK_F14 || w == VK_F15) { central::BrilhoPasso(w == VK_F15 ? 1 : -1); return 0; }  // brilho (issue #38)
        if (w == VK_MEDIA_PLAY_PAUSE || w == VK_MEDIA_NEXT_TRACK || w == VK_MEDIA_PREV_TRACK || w == VK_MEDIA_STOP) {  // issue #37
            atalhos::MediaCommand(L"", L"", w == VK_MEDIA_NEXT_TRACK ? 1 : w == VK_MEDIA_PREV_TRACK ? 2 : w == VK_MEDIA_STOP ? 3 : 0);
            return 0;
        }
        som::Key((UINT)w, l != 0); return 0;
    case WM_SYSCOMMAND:
        if ((w & 0xFFF0) == SC_TASKLIST) {  // Ctrl+Esc com o Shell como Taskman (sem Explorador): Launchpad
            shell::LiberaFrente();
            launchpad::Toggle();
            return 0;
        }
        break;
    case WM_CLOSE: shell::Quit(L"fechar"); return 0;
    case WM_QUERYENDSESSION: return TRUE;
    case WM_ENDSESSION: if (w) { Log(L"fim da sessão do Windows"); g_sessionEnding = true; Restore(); } return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int AjudanteRodar(const wchar_t* cmd);  // ajudante.cpp: --sair, --aplicar-cursor... (para os scripts do instalador)

// Aviso do BETA-TEST (pedido do usuário, 27/11/2026): na primeira vez que esta versão abre (depois de atualizar),
// um alerta do Mac no idioma do WacOS (o mesmo do Dock e da barra) conta que a edição em Rust pode ser testada em
// Ajustes do Sistema > Experimental. Uma vez só (aviso_beta_rust=1). Espera: nada de jogo, tela cheia de outro
// programa ou outro alerta na frente (tenta de novo a cada 30 s). Não aparece se a troca não existe nesta
// instalação (sem WacOSTroca.exe) nem para quem já usou o beta (%APPDATA%\Shell\beta.txt).
void CALLBACK AvisoBetaRust(HWND, UINT, UINT_PTR id, DWORD) {
    if (shell::Setting(L"aviso_beta_rust", L"0") == L"1") { KillTimer(nullptr, id); return; }
    wchar_t ad[MAX_PATH] = {};
    GetEnvironmentVariableW(L"APPDATA", ad, MAX_PATH);
    bool jaUsou = ad[0] && GetFileAttributesW((std::wstring(ad) + L"\\Shell\\beta.txt").c_str()) != INVALID_FILE_ATTRIBUTES;
    bool temTroca = GetFileAttributesW((shell::dir + L"\\WacOSTroca.exe").c_str()) != INVALID_FILE_ATTRIBUTES;
    if (jaUsou || !temTroca) { KillTimer(nullptr, id); shell::SetSetting(L"aviso_beta_rust", L"1"); return; }
    KillTimer(nullptr, id);
    SetTimer(nullptr, 0, 30000, AvisoBetaRust);  // a próxima tentativa, se esta não puder mostrar
    if (jogo::Ativo()) return;
    if (HWND fg = GetForegroundWindow()) {
        DWORD pid = 0; GetWindowThreadProcessId(fg, &pid);
        RECT r; MONITORINFO mi{ sizeof(mi) };
        if (pid != GetCurrentProcessId() && GetWindowRect(fg, &r) && GetMonitorInfoW(MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST), &mi) &&
            r.left <= mi.rcMonitor.left && r.top <= mi.rcMonitor.top && r.right >= mi.rcMonitor.right && r.bottom >= mi.rcMonitor.bottom) return;
    }
    if (!alertas::Confirm(Tr(L"O WacOS em Rust já pode ser testado"),
                          Tr(L"Ligue a edição do WacOS reescrita em Rust em Ajustes do Sistema > Experimental > BETA-TEST. Ela ainda está em teste e dá para voltar para esta edição a qualquer momento."),
                          Tr(L"Abrir Ajustes"), [] { shell::OpenSettings(L"experimental"); }, shell::dir + L"\\" EXE_SETTINGS, Tr(L"Agora não"))) return;
    shell::SetSetting(L"aviso_beta_rust", L"1");
    // mostrado: as tentativas param (o timer de 30 s acima ainda roda uma vez e sai pela primeira linha)
    Log(L"beta: aviso da edição em Rust mostrado");
}

// SF Symbols: em desenvolvimento o exe fica em bin\ (o pacote fica um nível acima); instalado, o exe fica na raiz
// da instalação e o pacote viaja em {app}\icones\simbolos. Antes só se olhava um nível acima, então no app instalado
// nenhum .svg era achado e os controles da Ilha (play/pause/voltar/avançar) apareciam sem ícone.
static std::wstring SimboloDir(const std::wstring& dir) {
    std::wstring local = dir + L"\\icones\\simbolos";
    if (GetFileAttributesW(local.c_str()) != INVALID_FILE_ATTRIBUTES) return local;
    size_t p = dir.find_last_of(L'\\');
    return (p == std::wstring::npos ? dir : dir.substr(0, p)) + L"\\icones\\simbolos";
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int) {
    // --sair: pede ao Shell que já está rodando para encerrar (instalador/desinstalador). Antes o ajudante
    // (removido no corte do repositório) cuidava disto; sem ele o --sair abria um Shell novo em vez de sair.
    if (wcsstr(GetCommandLineW(), L"--sair")) {
        HANDLE one = CreateMutexW(nullptr, TRUE, L"ShellProprioUmaInstancia");
        if (one && GetLastError() != ERROR_ALREADY_EXISTS) { ReleaseMutex(one); CloseHandle(one); return 0; }  // não está rodando
        if (HWND m = FindWindowW(L"ShellMensagens", nullptr)) SendMessageTimeoutW(m, WM_CLOSE, 0, 0, SMTO_ABORTIFHUNG, 3000, nullptr);
        if (one) {
            WaitForSingleObject(one, 5000);
            CloseHandle(one);
        }
        return 0;
    }
    if (int r = AjudanteRodar(GetCommandLineW()); r >= 0) return r;
    if (migrar::TrocarPeloNovo()) return 0;  // nome velho (SequoiaShell.exe): o WacOSShell.exe ao lado assume
    if (const wchar_t* a = wcsstr(GetCommandLineW(), L"--depois-de ")) {  // reinício: espera o Shell antigo sair (até 20 s)
        if (HANDLE old = OpenProcess(SYNCHRONIZE, FALSE, wcstoul(a + 12, nullptr, 10))) { WaitForSingleObject(old, 20000); CloseHandle(old); }
    }
    if (bloqueio::Watchdog(GetCommandLineW())) return 0;  // vigia da tela de bloqueio (outro processo)
    if (wcsstr(GetCommandLineW(), L"--bloqueio-png ")) {  // imagem de teste da tela de bloqueio
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        OleInitialize(nullptr);
        LoadSettings();  // o tema (Tahoe/Sequoia) e o idioma valem também na imagem de teste
        if (ui::Init()) bloqueio::RenderPng(GetCommandLineW());
        return 0;
    }
    if (wcsstr(GetCommandLineW(), L"--senha-bloqueio")) {  // define a senha própria da tela de bloqueio
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        return bloqueio::SetPasswordUi(hi);
    }
    if (wcsstr(GetCommandLineW(), L"--testar-bloqueio")) {  // a tela de bloqueio por ~3,5 s, sem conferir senha
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        OleInitialize(nullptr);
        return ui::Init() ? bloqueio::Preview(hi) : 1;
    }
    if (wcsstr(GetCommandLineW(), L"--testar-boot")) { SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); return boot::Preview(hi); }
    HANDLE single = CreateMutexW(nullptr, TRUE, L"ShellProprioUmaInstancia");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        // reinício: o Shell antigo ainda não largou (preso no relatório de erro do Windows, por exemplo).
        // Antes o novo desistia e ficava sem Shell nenhum; agora espera ele sair (até 60 s)
        DWORD w = wcsstr(GetCommandLineW(), L"--depois-de ") && single ? WaitForSingleObject(single, 60000) : WAIT_TIMEOUT;
        if (w != WAIT_OBJECT_0 && w != WAIT_ABANDONED) return 0;
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    shell::inst = hi;
    wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
    shell::dir = exe; shell::dir = shell::dir.substr(0, shell::dir.find_last_of(L'\\'));
    // o log da sessão anterior fica em shell-anterior.log (o vigia escreve lá o motivo de um reinício)
    MoveFileExW((shell::dir + L"\\shell.log").c_str(), (shell::dir + L"\\shell-anterior.log").c_str(), MOVEFILE_REPLACE_EXISTING);
    g_log = _wfsopen((shell::dir + L"\\shell.log").c_str(), L"w, ccs=UTF-8", _SH_DENYNO);
    Log(L"Shell iniciando (Spotlight + Dynamic Island)");
    OleInitialize(nullptr);
    ctxmenu::Init(hi, nullptr);  // sem log: o menu gravava e esperava o disco na thread da interface (mesma trava do arquivo do Log)
    if (!ui::Init()) { Log(L"erro: Direct2D/DirectWrite"); return 1; }
    LoadSettings();
    StartAjustesFileWatch();  // watch ajustes.txt para live reload externo
    migrar::Registro();  // caminhos com o nome velho (Sequoia) no registro do Windows (depois dos ajustes: grava um)

    simbolo::Dir() = SimboloDir(shell::dir);  // SF Symbols da barra de menus
    apps::Load(shell::dir + L"\\" EXE_FINDER);
    apps::Refresh();

    WNDCLASSW mc{}; mc.lpfnWndProc = MsgProc; mc.hInstance = hi; mc.lpszClassName = L"ShellMensagens";
    RegisterClassW(&mc);
    g_msg = CreateWindowExW(WS_EX_TOOLWINDOW, mc.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, hi, nullptr);
    apps::ours.push_back(g_msg);
    // os menus de contexto dos apps (Finder...) pedem o vidro mesmo com o Shell como administrador
    ChangeWindowMessageFilterEx(g_msg, RegisterWindowMessageW(L"WacOSMenuVidro"), MSGFLT_ALLOW, nullptr);
    atualizacao::Start(g_msg);  // aviso de versão nova no GitHub (90 s depois e a cada 6 h)
    boot::Progress(0.2f);

    // Cria somente os recursos ligados nos ajustes; um não depende do outro.
    bool spotOn = SpotsOn(), ilhaOn = IlhaOn();
    if (spotOn && !spotlight::Create(hi)) Log(L"erro criando o Spotlight");
    if (ilhaOn && !ilha::Create(hi)) Log(L"erro criando a Ilha Dinâmica");
    if (spotOn) { instalados::Start(); indice::Start(); }  // apps instalados e índice de arquivos
    if (ilhaOn) brilho::Start();  // brilho da tela do notebook na Ilha (issue #39)
    tray::Start(nullptr);  // ícones da bandeja (sem callback menubar)
    boot::Progress(0.7f);

    WM_SHELLHOOK = RegisterWindowMessageW(L"SHELLHOOK");
    RegisterShellHookWindow(g_msg);
    // Alt+Space para Spotlight
    ReloadShortcut(); UpdateKeyboardRemap();
    g_volumeKeys = shell::Setting(L"volume_mac", L"1") == L"1";
    EnsureKeyThread(g_spotMods != 0 || g_volumeKeys || g_swapLeftModifiers || g_macSpaceKeys);
    SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, OnWinEvent, 0, 0, WINEVENT_OUTOFCONTEXT);
    jogo::GanchoPosicao(OnWinEvent, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);  // sai no modo jogo (jogo.cpp)
    SetTimer(g_msg, 1, 1000, nullptr);
    SetTimer(g_msg, 2, 200, nullptr);
    SetTimer(g_msg, 9, 3000, nullptr);  // pré-carregar o menu de contexto
    Log(L"pronto: Spotlight + Dynamic Island");
    boot::Done();
    // "Iniciar em segundo plano" (iniciar_minimizado): o Spotlight já é um app de fundo. Desligado, a busca abre
    // junto no login, para o usuário ver que ele começou. Só no login: em reinícios e reaberturas não abre nada.
    if (spotOn && shell::Setting(L"iniciar_minimizado", L"1") == L"0" && !wcsstr(GetCommandLineW(), L"--depois-de "))
        PostMessageW(g_msg, WM_APP_SPOTLIGHT, 0, 0);

    MSG msg;
    sentinela::Start(g_msg);  // interface parada 1 s ou mais: o shell.log diz onde (issue #32)
    while (GetMessageW(&msg, nullptr, 0, 0)) { sentinela::ultimaMsg = msg.message; sentinela::ultimaJanela = msg.hwnd; TranslateMessage(&msg); DispatchMessageW(&msg); }
    Restore();
    DeregisterShellHookWindow(g_msg);
    LogDescarrega();
    if (g_log) fflush(g_log);
    ReleaseMutex(single);
    TerminateProcess(GetCurrentProcess(), 0);
    return 0;
}

// ---- modo nativo: o Shell como a barra de tarefas do Windows (barra-nativa\MacBarra.dll, dentro do explorer.exe).
// A MacBarra chama numa thread própria quando o explorer cria a barra (ITrayUI::OnCreate) e esta função só
// volta quando a barra é destruída. Mesmas peças do WacOSShell.exe, menos as que são de processo:
// mutex de instância única, DPI do processo, tela de inicialização, filtro de falhas, TerminateProcess,
// mesa própria (a mesa é do explorer), tela de bloqueio própria (é o AuthUX), ganchos com DLL nos outros
// programas (janelas.cpp) e esconder a barra do Windows (ela somos nós).
// Mantido apenas para Spotlight + Dynamic Island.
int shell::RodarNativo(HINSTANCE hi, const std::wstring& dirBin, const std::wstring& logPath) {
    nativo = true;
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    shell::inst = hi;
    shell::dir = dirBin;
    g_log = _wfsopen(logPath.c_str(), L"w, ccs=UTF-8", _SH_DENYNO);
    Log(L"Shell nativo (Spotlight + Dynamic Island) iniciando dentro do explorer (pid %lu), pasta %ls", GetCurrentProcessId(), dirBin.c_str());
    OleInitialize(nullptr);
    ctxmenu::Init(hi, nullptr);  // sem log: o menu gravava e esperava o disco na thread da interface (mesma trava do arquivo do Log)
    if (!ui::Init()) { Log(L"erro: Direct2D/DirectWrite"); return 1; }
    LoadSettings();
    StartAjustesFileWatch();  // watch ajustes.txt para live reload externo

    simbolo::Dir() = SimboloDir(shell::dir);
    simbolo::Preload();  // os SF Symbols numa thread: desenhar nunca espera o disco (simbolos.h)
    apps::Load(shell::dir + L"\\" EXE_FINDER);
    apps::Refresh();

    WNDCLASSW mc{}; mc.lpfnWndProc = MsgProc; mc.hInstance = hi; mc.lpszClassName = L"ShellMensagens";
    RegisterClassW(&mc);
    g_msg = CreateWindowExW(WS_EX_TOOLWINDOW, mc.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, hi, nullptr);
    apps::ours.push_back(g_msg);
    ChangeWindowMessageFilterEx(g_msg, RegisterWindowMessageW(L"WacOSMenuVidro"), MSGFLT_ALLOW, nullptr);
    atualizacao::Start(g_msg);  // aviso de versão nova no GitHub (90 s depois e a cada 6 h)

    // Cria somente os recursos ligados nos ajustes; um não depende do outro.
    bool spotOn = SpotsOn(), ilhaOn = IlhaOn();
    if (spotOn && !spotlight::Create(hi)) Log(L"erro criando o Spotlight");
    if (ilhaOn && !ilha::Create(hi)) Log(L"erro criando a Ilha Dinâmica");
    if (spotOn) { instalados::Start(); indice::Start(); }
    if (ilhaOn) brilho::Start();
    tray::Start(nullptr);  // nativo: ícones chegam por tray::DoExplorer

    WM_SHELLHOOK = RegisterWindowMessageW(L"SHELLHOOK");
    RegisterShellHookWindow(g_msg);
    ReloadShortcut(); UpdateKeyboardRemap();
    g_volumeKeys = shell::Setting(L"volume_mac", L"1") == L"1";
    EnsureKeyThread(g_spotMods != 0 || g_volumeKeys || g_swapLeftModifiers || g_macSpaceKeys);
    SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, OnWinEvent, 0, 0, WINEVENT_OUTOFCONTEXT);
    jogo::GanchoPosicao(OnWinEvent, WINEVENT_OUTOFCONTEXT);  // sai no modo jogo (jogo.cpp)
    SetTimer(g_msg, 1, 1000, nullptr);
    SetTimer(g_msg, 9, 3000, nullptr);  // pré-carregar o menu de contexto
    Log(L"pronto (nativo): Spotlight + Dynamic Island");

    MSG msg;
    sentinela::Start(g_msg);  // interface parada 1 s ou mais: o shell.log diz onde (issue #32)
    while (GetMessageW(&msg, nullptr, 0, 0)) { sentinela::ultimaMsg = msg.message; sentinela::ultimaJanela = msg.hwnd; TranslateMessage(&msg); DispatchMessageW(&msg); }
    Restore();
    DeregisterShellHookWindow(g_msg);
    Log(L"Shell nativo encerrado");
    LogDescarrega();
    if (g_log) fflush(g_log);
    return 0;
}
