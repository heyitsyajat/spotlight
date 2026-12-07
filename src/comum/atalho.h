#pragma once
// Atalhos globais do Spotlight — formato "modificador+modificador" (ex.: "alt", "win", "ctrl+shift").
// Uma única fonte de verdade para o Shell (que instala o gancho) e o Spotlight Settings (que edita).
// A tecla é sempre Espaço; só os modificadores mudam, o que mantém o atalho previsível e detectável.
#include <windows.h>
#include <string>
#include <vector>

namespace atalho {

enum Mod { None = 0, Alt = 1, Ctrl = 2, Shift = 4, Win = 8 };

inline std::wstring Lower(std::wstring s) {
    for (auto& c : s) c = (wchar_t)towlower(c);
    return s;
}

// "alt" / "win" / "ctrl" (e combinações com '+', ex.: "ctrl+alt"). Desconhecido -> Alt.
inline int Parse(const std::wstring& spec) {
    std::wstring s = Lower(spec);
    int m = None;
    size_t p = 0;
    while (p <= s.size()) {
        size_t q = s.find(L'+', p);
        std::wstring part = s.substr(p, q == std::wstring::npos ? std::wstring::npos : q - p);
        while (!part.empty() && part.front() == L' ') part.erase(part.begin());
        while (!part.empty() && part.back() == L' ') part.pop_back();
        if (part == L"alt") m |= Alt;
        else if (part == L"ctrl" || part == L"control") m |= Ctrl;
        else if (part == L"shift") m |= Shift;
        else if (part == L"win" || part == L"windows") m |= Win;
        if (q == std::wstring::npos) break;
        p = q + 1;
    }
    return m ? m : Alt;
}

inline std::wstring Canonical(int mods) {
    if (!mods) mods = Alt;
    std::wstring s;
    auto add = [&](const wchar_t* n) { if (!s.empty()) s += L'+'; s += n; };
    if (mods & Ctrl) add(L"ctrl");
    if (mods & Alt) add(L"alt");
    if (mods & Shift) add(L"shift");
    if (mods & Win) add(L"win");
    return s;
}

inline std::wstring Name(const std::wstring& spec) {
    std::wstring s;
    auto add = [&](const wchar_t* n) { if (!s.empty()) s += L" + "; s += n; };
    int m = Parse(spec);
    if (m & Ctrl) add(L"Ctrl");
    if (m & Alt) add(L"Alt");
    if (m & Shift) add(L"Shift");
    if (m & Win) add(L"Win");
    s += L" + Space";
    return s;
}

inline bool Matches(int mods, bool alt, bool ctrl, bool shift, bool win) {
    return ((mods & Alt) != 0) == alt && ((mods & Ctrl) != 0) == ctrl &&
           ((mods & Shift) != 0) == shift && ((mods & Win) != 0) == win;
}

// Aviso quando a combinação é usada pelo Windows. Vazio = sem conflito conhecido.
inline std::wstring Conflict(const std::wstring& spec) {
    int m = Parse(spec);
    if (m & Win) return L"Win + Space alterna o idioma do teclado no Windows e não pode ser usado com segurança.";
    if ((m & Ctrl) && !(m & Alt) && !(m & Shift)) return L"Ctrl + Space costuma ser usado pelo método de entrada (IME) do Windows.";
    if ((m & Shift) && !(m & Alt) && !(m & Ctrl)) return L"Shift + Space rola a página em muitos aplicativos.";
    return L"";
}

inline bool IsValid(const std::wstring& spec) {
    std::wstring s = Lower(spec);
    if (s.empty()) return false;
    for (wchar_t c : s)
        if (c != L'a' && c != L'l' && c != L't' && c != L'c' && c != L'r' && c != L'o' && c != L'n' &&
            c != L'w' && c != L'i' && c != L's' && c != L'h' && c != L'f' && c != L'+' && c != L' ')
            return false;
    return Parse(s) != 0;
}

// Opções oferecidas no Spotlight Settings: {valor, rótulo}.
inline const std::vector<std::pair<const wchar_t*, const wchar_t*>>& Options() {
    static const std::vector<std::pair<const wchar_t*, const wchar_t*>> opts = {
        { L"alt", L"Alt + Space" },
        { L"alt+shift", L"Alt + Shift + Space" },
        { L"ctrl+alt", L"Ctrl + Alt + Space" },
        { L"ctrl", L"Ctrl + Space" },
        { L"win", L"Win + Space" },
    };
    return opts;
}

inline int OptionIndex(const std::wstring& spec) {
    std::wstring c = Canonical(Parse(spec));
    auto& o = Options();
    for (int i = 0; i < (int)o.size(); i++) if (c == o[i].first) return i;
    return 0;
}

}  // namespace atalho
