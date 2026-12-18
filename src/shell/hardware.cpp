// hardware.cpp — hardware bridges for the Dynamic Island: system master volume (WASAPI) and
// display brightness (WMI for internal panels, DDC/CI for external monitors). No third-party code.
#include "shell.h"
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <wbemidl.h>
#include <physicalmonitorenumerationapi.h>
#include <highlevelmonitorconfigurationapi.h>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

#pragma comment(lib, "dxva2.lib")
#pragma comment(lib, "wbemuuid.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")

namespace {

template <class T> struct Com {
    T* p = nullptr;
    ~Com() { if (p) p->Release(); }
    T** operator&() { return &p; }
    T* operator->() { return p; }
    explicit operator bool() const { return p != nullptr; }
};

// ---- volume: endpoint de saída padrão (WASAPI)
IAudioEndpointVolume* Endpoint() {
    Com<IMMDeviceEnumerator> en;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en))) || !en) return nullptr;
    Com<IMMDevice> dev;
    if (FAILED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dev)) || !dev) return nullptr;
    IAudioEndpointVolume* v = nullptr;
    if (FAILED(dev->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, (void**)&v))) return nullptr;
    return v;
}

// ---- brilho: WMI (tela embutida)
bool WmiBrightnessGet(IWbemServices* svc, int& out) {
    Com<IEnumWbemClassObject> en;
    BSTR lang = SysAllocString(L"WQL"), q = SysAllocString(L"SELECT CurrentBrightness FROM WmiMonitorBrightness");
    HRESULT hr = svc->ExecQuery(lang, q, WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, nullptr, &en);
    SysFreeString(lang); SysFreeString(q);
    if (FAILED(hr) || !en) return false;
    IWbemClassObject* o = nullptr; ULONG n = 0;
    hr = en->Next(3000, 1, &o, &n);
    if (FAILED(hr) || !n || !o) { if (o) o->Release(); return false; }
    VARIANT v; VariantInit(&v);
    bool ok = SUCCEEDED(o->Get(L"CurrentBrightness", 0, &v, nullptr, nullptr)) && SUCCEEDED(VariantChangeType(&v, &v, 0, VT_I4));
    if (ok) out = std::clamp((int)v.lVal, 0, 100);
    VariantClear(&v); o->Release();
    return ok;
}

bool WmiBrightnessSet(IWbemServices* svc, int pct) {
    Com<IEnumWbemClassObject> en;
    BSTR lang = SysAllocString(L"WQL"), q = SysAllocString(L"SELECT * FROM WmiMonitorBrightnessMethods");
    HRESULT hr = svc->ExecQuery(lang, q, WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, nullptr, &en);
    SysFreeString(lang); SysFreeString(q);
    if (FAILED(hr) || !en) return false;
    IWbemClassObject* inst = nullptr; ULONG n = 0;
    hr = en->Next(3000, 1, &inst, &n);
    if (FAILED(hr) || !n || !inst) { if (inst) inst->Release(); return false; }
    VARIANT vp; VariantInit(&vp);
    bool ok = false;
    if (SUCCEEDED(inst->Get(L"__PATH", 0, &vp, nullptr, nullptr)) && vp.vt == VT_BSTR) {
        Com<IWbemClassObject> cls;
        Com<IWbemClassObject> inSig;
        Com<IWbemClassObject> inParams;
        BSTR clsName = SysAllocString(L"WmiMonitorBrightnessMethods");
        BSTR methName = SysAllocString(L"WmiSetBrightness");
        bool have = SUCCEEDED(svc->GetObject(clsName, 0, nullptr, &cls, nullptr)) && cls &&
            SUCCEEDED(cls->GetMethod(methName, 0, &inSig, nullptr)) && inSig &&
            SUCCEEDED(inSig->SpawnInstance(0, &inParams)) && inParams;
        SysFreeString(methName);
        if (have) {
            VARIANT t, b; VariantInit(&t); VariantInit(&b);
            t.vt = VT_I4; t.lVal = 0;
            b.vt = VT_I4; b.lVal = std::clamp(pct, 0, 100);
            inParams->Put(L"Timeout", 0, &t, 0);
            inParams->Put(L"Brightness", 0, &b, 0);
            VARIANT path; VariantInit(&path);
            if (SUCCEEDED(inst->Get(L"__PATH", 0, &path, nullptr, nullptr)))
                ok = SUCCEEDED(svc->ExecMethod(path.bstrVal, methName, 0, nullptr, inParams.p, nullptr, nullptr));
            VariantClear(&path);
        }
        SysFreeString(clsName);
    }
    VariantClear(&vp); inst->Release();
    return ok;
}

bool WmiOpen(Com<IWbemLocator>& loc, Com<IWbemServices>& svc) {
    if (FAILED(CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&loc))) || !loc) return false;
    BSTR ns = SysAllocString(L"ROOT\\WMI");
    HRESULT hr = loc->ConnectServer(ns, nullptr, nullptr, nullptr, 0, nullptr, nullptr, &svc);
    SysFreeString(ns);
    if (FAILED(hr) || !svc) return false;
    CoSetProxyBlanket(svc.p, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE);
    return true;
}

// ---- brilho: DDC/CI no monitor principal (monitores externos que aceitam)
bool DdcGet(int& out) {
    HMONITOR mon = MonitorFromPoint({ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
    DWORD n = 0;
    if (!GetNumberOfPhysicalMonitorsFromHMONITOR(mon, &n) || !n) return false;
    std::vector<PHYSICAL_MONITOR> pm(n);
    if (!GetPhysicalMonitorsFromHMONITOR(mon, n, pm.data())) return false;
    DWORD mn = 0, cur = 0, mx = 100;
    bool ok = GetMonitorBrightness(pm[0].hPhysicalMonitor, &mn, &cur, &mx) && mx > mn;
    if (ok) out = std::clamp((int)std::lround(100.0 * (cur - mn) / (mx - mn)), 0, 100);
    DestroyPhysicalMonitors(n, pm.data());
    return ok;
}
bool DdcSet(int pct) {
    HMONITOR mon = MonitorFromPoint({ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
    DWORD n = 0;
    if (!GetNumberOfPhysicalMonitorsFromHMONITOR(mon, &n) || !n) return false;
    std::vector<PHYSICAL_MONITOR> pm(n);
    if (!GetPhysicalMonitorsFromHMONITOR(mon, n, pm.data())) return false;
    DWORD mn = 0, cur = 0, mx = 100;
    bool ok = GetMonitorBrightness(pm[0].hPhysicalMonitor, &mn, &cur, &mx) && mx > mn &&
              SetMonitorBrightness(pm[0].hPhysicalMonitor, mn + (DWORD)std::lround(std::clamp(pct, 0, 100) / 100.0 * (mx - mn)));
    DestroyPhysicalMonitors(n, pm.data());
    return ok;
}

// 0 = ainda não sabe, 1 = WMI (tela embutida), 2 = DDC/CI (monitor externo), -1 = sem suporte
std::atomic<int> g_briMode{ 0 };
std::atomic<int> g_briVal{ -1 };
std::atomic<HWND> g_briNotify{ nullptr };
std::atomic<UINT> g_briMsg{ 0 };
std::mutex g_hwMx;
std::condition_variable g_hwCv;
int g_briPending = -1;
bool g_briWorker = false;
bool g_briInitWanted = false;

void Notify() {
    if (HWND h = g_briNotify.load(); h && IsWindow(h)) PostMessageW(h, g_briMsg.load(), 0, 0);
}

void BrightProbe() {
    int mode = -1, val = -1;
    Com<IWbemLocator> loc; Com<IWbemServices> svc;
    if (WmiOpen(loc, svc) && WmiBrightnessGet(svc.p, val)) mode = 1;
    else if (DdcGet(val)) mode = 2;
    g_briMode.store(mode);
    g_briVal.store(val);
    Log(L"hw: brilho %ls (valor %d)", mode == 1 ? L"WMI" : mode == 2 ? L"DDC/CI" : L"sem suporte", val);
}

void BrightApply(int pct) {
    int mode = g_briMode.load();
    if (mode == 0) { BrightProbe(); mode = g_briMode.load(); }
    bool ok = false;
    if (mode == 1) {
        Com<IWbemLocator> loc; Com<IWbemServices> svc;
        if (WmiOpen(loc, svc)) ok = WmiBrightnessSet(svc.p, pct);
    } else if (mode == 2) ok = DdcSet(pct);
    if (ok) g_briVal.store(pct);
    else {
        int back = -1;
        if (mode == 1) {
            Com<IWbemLocator> loc; Com<IWbemServices> svc;
            if (WmiOpen(loc, svc) && WmiBrightnessGet(svc.p, back)) g_briVal.store(back);
        } else if (mode == 2 && DdcGet(back)) g_briVal.store(back);
    }
    Notify();
}

void BrightWorker() {
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) { /* já inicializado nesta thread */ }
    if (g_briInitWanted) { g_briInitWanted = false; BrightProbe(); Notify(); }
    for (;;) {
        int v = -1;
        {
            std::unique_lock<std::mutex> l(g_hwMx);
            g_hwCv.wait(l, [] { return g_briPending >= 0; });
            v = g_briPending; g_briPending = -1;
        }
        BrightApply(v);
    }
}

void BrightKick(bool init) {
    {
        std::lock_guard<std::mutex> l(g_hwMx);
        if (init) g_briInitWanted = true;
        if (g_briWorker) { g_hwCv.notify_one(); return; }
        g_briWorker = true;
    }
    std::thread(BrightWorker).detach();
}

}  // namespace

bool hw::AudioState(float& level, bool& mute) {
    IAudioEndpointVolume* v = Endpoint();
    if (!v) { level = 0; mute = true; return false; }
    float f = 0; BOOL m = FALSE;
    HRESULT hr = v->GetMasterVolumeLevelScalar(&f);
    v->GetMute(&m);
    v->Release();
    level = std::clamp(f, 0.f, 1.f);
    mute = m != FALSE;
    return SUCCEEDED(hr);
}

bool hw::AudioSet(float level, bool unmute) {
    IAudioEndpointVolume* v = Endpoint();
    if (!v) return false;
    float f = std::clamp(level, 0.f, 1.f);
    HRESULT hr = v->SetMasterVolumeLevelScalar(f, nullptr);
    if (SUCCEEDED(hr) && unmute) v->SetMute(FALSE, nullptr);
    v->Release();
    return SUCCEEDED(hr);
}

bool hw::AudioSetMute(bool mute) {
    IAudioEndpointVolume* v = Endpoint();
    if (!v) return false;
    HRESULT hr = v->SetMute(mute ? TRUE : FALSE, nullptr);
    v->Release();
    return SUCCEEDED(hr);
}

void hw::BrightInit(HWND notify, UINT msg) {
    g_briNotify.store(notify);
    g_briMsg.store(msg);
    BrightKick(true);
}

bool hw::BrightAvailable() { return g_briMode.load() == 1 || g_briMode.load() == 2; }

int hw::BrightValue() { return g_briVal.load(); }

void hw::BrightSet(int pct) {
    pct = std::clamp(pct, 0, 100);
    g_briVal.store(pct);  // mostra já; o worker confirma
    {
        std::lock_guard<std::mutex> l(g_hwMx);
        g_briPending = pct;
    }
    BrightKick(false);
}
