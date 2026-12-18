#include "ajustes_schema.h"
#include <algorithm>
#include <cwctype>

namespace schema {

// ============================================================
// Schema completo — todas as chaves de paginas.cpp mapeadas para seções
// Ordem: general, spotlight, ilha, keyboard, startup, appearance, advanced
// ============================================================

const SchemaEntry g_schema[] = {
    // ---------- general ----------
    { L"idioma", Type::Enum, L"en", L"Idioma da interface",
      { {L"pt", L"Português"}, {L"en", L"English"} }, INT_MIN, INT_MAX, L"general", false },
    { L"avisar_atualizacao", Type::Bool, L"1", L"Avisar quando houver atualização", {}, INT_MIN, INT_MAX, L"general", false },
    { L"atualizacao_automatica", Type::Bool, L"0", L"Instalar atualizações automaticamente", {}, INT_MIN, INT_MAX, L"general", false },
    { L"app_nap", Type::Bool, L"1", L"Soneca de Apps (App Nap)", {}, INT_MIN, INT_MAX, L"general", false },
    { L"modo_jogo", Type::Bool, L"1", L"Modo Jogo", {}, INT_MIN, INT_MAX, L"general", false },
    { L"reduzir_movimento", Type::Bool, L"0", L"Reduzir movimento", {}, INT_MIN, INT_MAX, L"general", false },

    // ---------- spotlight ----------
    { L"spotlight_ativo", Type::Bool, L"1", L"Ativar a Busca Spotlight", {}, INT_MIN, INT_MAX, L"spotlight", false },
    { L"atalho_spotlight", Type::String, L"alt", L"Atalho do Spotlight (modificadores + Space)", {}, INT_MIN, INT_MAX, L"keyboard", false },
    { L"atalho_win_h", Type::Enum, L"ocultar", L"Win+H",
      { {L"ocultar", L"Ocultar app"}, {L"voz", L"Ditado de voz"} }, INT_MIN, INT_MAX, L"spotlight", false },
    { L"siri_provedor", Type::Enum, L"local", L"Provedor da Siri",
      { {L"local", L"Local"}, {L"web", L"Web"} }, INT_MIN, INT_MAX, L"spotlight", false },
    { L"siri_modelo", Type::String, L"", L"Modelo da Siri", {}, INT_MIN, INT_MAX, L"spotlight", false },
    { L"siri_web", Type::Bool, L"0", L"Siri: busca na Web", {}, INT_MIN, INT_MAX, L"spotlight", false },

    // ---------- ilha (Dynamic Island) ----------
    { L"ilha", Type::Bool, L"1", L"Ativar Ilha Dinâmica", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_estilo", Type::Enum, L"notch", L"Estilo da Ilha",
      { {L"notch", L"Entalhe (Notch)"}, {L"ilha", L"Pílula (Ilha)"}, {L"notificacao", L"Somente notificações"} }, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_desloc", Type::Int, L"0", L"Deslocamento horizontal da Ilha (pt)", {}, -200, 200, L"ilha", false },
    { L"ilha_posicao", Type::String, L"topo_centro", L"Posição da Ilha", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_desloc_y", Type::Int, L"0", L"Deslocamento vertical da Ilha (pt)", {}, -200, 200, L"ilha", false },
    { L"ilha_margem", Type::Int, L"8", L"Margem das bordas da Ilha (pt)", {}, 0, 120, L"ilha", false },
    { L"ilha_cor", Type::String, L"", L"Cor da Ilha (hex)", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_opacidade", Type::Float, L"0.9", L"Opacidade da Ilha", {}, 0, 100, L"ilha", false },
    { L"ilha_vidro", Type::Bool, L"1", L"Vidro na Ilha", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"volume_mac", Type::Bool, L"1", L"Teclas de volume → HUD da Ilha", {}, INT_MIN, INT_MAX, L"ilha", false },
    // Ajustes > Ilha Dinâmica > Personalizar: cada recurso da Ilha liga/desliga sozinho
    { L"ilha_media", Type::Bool, L"1", L"Controles de mídia", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_timer", Type::Bool, L"1", L"Timer", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_transferencia", Type::Bool, L"1", L"Transferência", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_estante", Type::Bool, L"1", L"Estante", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_sistema", Type::Bool, L"1", L"Sistema", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_brilho", Type::Bool, L"1", L"Brilho na Ilha", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_bateria", Type::Bool, L"1", L"Bateria na Ilha", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_microfone", Type::Bool, L"1", L"Indicador de microfone", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_camera", Type::Bool, L"1", L"Indicador de câmera", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_downloads", Type::Bool, L"1", L"Download concluído na Ilha", {}, INT_MIN, INT_MAX, L"ilha", false },
    { L"ilha_ola", Type::Bool, L"1", L"Saudação ao ligar", {}, INT_MIN, INT_MAX, L"ilha", false },

    // ---------- keyboard ----------
    { L"atalhos_mac", Type::Bool, L"0", L"Atalhos estilo Mac (desligado: não interfere no Windows)", {}, INT_MIN, INT_MAX, L"keyboard", false },
    { L"seletor_mac", Type::Bool, L"0", L"Alt+Tab: seletor de apps do Mac", {}, INT_MIN, INT_MAX, L"keyboard", true },
    { L"trocar_alt_ctrl_esquerdos", Type::Bool, L"0", L"Trocar Alt e Ctrl esquerdos", {}, INT_MIN, INT_MAX, L"keyboard", false },
    { L"atalhos_espaco_mac", Type::Bool, L"0", L"Espaço: atalhos Mac (Cmd+Espaço=Spotlight)", {}, INT_MIN, INT_MAX, L"keyboard", false },
    { L"parar_mapeamentos_externos", Type::Bool, L"0", L"Parar mapeamentos externos", {}, INT_MIN, INT_MAX, L"keyboard", false },

    // ---------- startup ----------
    { L"iniciar_com_windows", Type::Bool, L"1", L"Iniciar o Spotlight com o Windows", {}, INT_MIN, INT_MAX, L"startup", false },
    { L"iniciar_minimizado", Type::Bool, L"1", L"Iniciar em segundo plano (sem janela)", {}, INT_MIN, INT_MAX, L"startup", false },
    { L"abrir_login", Type::Bool, L"1", L"Abrir Central de Controle no login", {}, INT_MIN, INT_MAX, L"startup", false },
    { L"modo", Type::Enum, L"completo", L"Modo de execução do Spotlight",
      { {L"completo", L"Completo (Shell + Apps)"}, {L"dock", L"Somente Dock"} }, INT_MIN, INT_MAX, L"startup", false },
    { L"finder_padrao", Type::Bool, L"0", L"Abrir pastas no Finder", {}, INT_MIN, INT_MAX, L"startup", false },
    { L"finder_volta", Type::Bool, L"1", L"Finder volta ao abrir Shell", {}, INT_MIN, INT_MAX, L"startup", false },
    { L"winlogon_shell_antes", Type::String, L"", L"Shell anterior (interno)", {}, INT_MIN, INT_MAX, L"startup", false },

    // ---------- appearance ----------
    { L"tema", Type::Enum, L"auto", L"Tema",
      { {L"auto", L"Automático (sistema)"}, {L"claro", L"Claro"}, {L"escuro", L"Escuro"} }, INT_MIN, INT_MAX, L"appearance", false },
    { L"aparencia_auto", Type::Bool, L"0", L"Aparência automática (segue o Windows)", {}, INT_MIN, INT_MAX, L"appearance", false },
    { L"destaque", Type::Enum, L"azul", L"Cor de destaque",
      { {L"azul", L"Azul"}, {L"roxo", L"Roxo"}, {L"rosa", L"Rosa"}, {L"vermelho", L"Vermelho"},
        {L"laranja", L"Laranja"}, {L"amarelo", L"Amarelo"}, {L"verde", L"Verde"}, {L"grafite", L"Grafite"}, {L"lavanda", L"Lavanda"} }, INT_MIN, INT_MAX, L"appearance", false },
    { L"liquid_glass", Type::Bool, L"0", L"Liquid Glass (Tahoe / macOS 26)", {}, INT_MIN, INT_MAX, L"appearance", true },
    { L"liquid_estilo", Type::Enum, L"nitido", L"Estilo do vidro líquido",
      { {L"nitido", L"Nítido"}, {L"tingido", L"Tingido"} }, INT_MIN, INT_MAX, L"appearance", false },
    { L"liquid_refracao", Type::Float, L"0.5", L"Refração do vidro", {}, 0, 100, L"appearance", false },
    { L"golden_gate", Type::Bool, L"0", L"Golden Gate (macOS 27)", {}, INT_MIN, INT_MAX, L"appearance", true },
    { L"vidro_tinta", Type::Float, L"0.5", L"Tinta do vidro (Golden Gate)", {}, 0, 100, L"appearance", false },
    { L"leopard", Type::Bool, L"0", L"Leopard (Mac OS X 10.5)", {}, INT_MIN, INT_MAX, L"appearance", true },
    { L"reduzir_transparencia", Type::Bool, L"0", L"Reduzir transparência", {}, INT_MIN, INT_MAX, L"appearance", false },
    { L"estilo_icones", Type::Enum, L"padrao", L"Estilo dos ícones",
      { {L"padrao", L"Padrão"}, {L"escuro", L"Escuro"} }, INT_MIN, INT_MAX, L"appearance", false },
    { L"estilo_escuro_auto", Type::Bool, L"0", L"Ícones escuros automáticos", {}, INT_MIN, INT_MAX, L"appearance", false },
    { L"cor_pastas", Type::Int, L"-1", L"Cor das pastas", {}, -1, 9, L"appearance", false },
    { L"realce_texto", Type::Int, L"0", L"Realce de texto", {}, 0, 8, L"appearance", false },
    { L"realce_original", Type::String, L"", L"Realce original (interno)", {}, INT_MIN, INT_MAX, L"appearance", false },

    // ---------- advanced ----------
    { L"genio", Type::Bool, L"1", L"Efeito Gênio (animação de minimizar)", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"animar_abertura", Type::Bool, L"1", L"Animar abertura de janelas", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"ampliacao", Type::Bool, L"0", L"Ampliação (Zoom)", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"ampliacao_tamanho", Type::Float, L"1.5", L"Tamanho da ampliação", {}, 10, 500, L"advanced", false },
    { L"notif_duracao", Type::Int, L"5", L"Duração das notificações (segundos)", {}, 1, 60, L"advanced", false },
    { L"ocultar_windows", Type::Bool, L"0", L"Ocultar janelas do Windows", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"sobre_mac", Type::Enum, L"pc", L"Identificar como Mac",
      { {L"pc", L"PC"}, {L"macstudio", L"Mac Studio"} }, INT_MIN, INT_MAX, L"advanced", false },
    { L"temperatura", Type::Enum, L"celsius", L"Unidade de temperatura",
      { {L"celsius", L"Celsius"}, {L"fahrenheit", L"Fahrenheit"} }, INT_MIN, INT_MAX, L"advanced", false },
    { L"relogio_formato", Type::Enum, L"24h", L"Formato do relógio",
      { {L"12h", L"12 horas"}, {L"24h", L"24 horas"} }, INT_MIN, INT_MAX, L"advanced", false },
    { L"relogio_segundos", Type::Bool, L"0", L"Mostrar segundos no relógio", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"relogio_curto", Type::Bool, L"0", L"Relógio curto", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_altura", Type::Int, L"28", L"Altura da barra de menus", {}, 20, 60, L"advanced", false },
    { L"barra_desligada", Type::Bool, L"0", L"Barra de menus desligada", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_embaixo", Type::Bool, L"0", L"Barra de menus embaixo", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_fundo", Type::Enum, L"vidro", L"Fundo da barra",
      { {L"vidro", L"Vidro"}, {L"sólido", L"Sólido"}, {L"translucido", L"Translúcido"} }, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_icone_cinza", Type::Bool, L"0", L"Ícones da barra em cinza", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_icone_estilo", Type::Enum, L"normal", L"Estilo dos ícones da barra",
      { {L"normal", L"Normal"}, {L"compacto", L"Compacto"} }, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_mac_propria", Type::Bool, L"1", L"Barra própria do Mac", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_ocultar", Type::Bool, L"0", L"Ocultar barra automaticamente", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_privacidade", Type::Bool, L"0", L"Privacidade da barra", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_seta", Type::Bool, L"1", L"Seta na barra", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_tela_cheia", Type::Bool, L"1", L"Barra em tela cheia", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_todos_monitores", Type::Bool, L"1", L"Barra em todos os monitores", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_translucida", Type::Bool, L"1", L"Barra translúcida", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_vidro", Type::Bool, L"1", L"Vidro na barra", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_windows_monitores_antes", Type::String, L"", L"Estado anterior MMTaskbarEnabled (interno)", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"barra_windows_ocultar_antes", Type::String, L"", L"Estado anterior auto-hide (interno)", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"clique_mostra_mesa", Type::Bool, L"0", L"Clique mostra a mesa", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"dock_cor", Type::String, L"", L"Cor do Dock", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"dock_espaco", Type::Int, L"8", L"Espaçamento do Dock", {}, 0, 50, L"advanced", false },
    { L"dock_folga", Type::Int, L"12", L"Folga do Dock", {}, 0, 100, L"advanced", false },
    { L"dock_indicador", Type::Bool, L"1", L"Indicador de apps no Dock", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"dock_margem", Type::Int, L"12", L"Margem do Dock", {}, 0, 100, L"advanced", false },
    { L"dock_monitor", Type::Int, L"-1", L"Monitor do Dock (-1 = ativo)", {}, -1, 10, L"advanced", false },
    { L"dock_opacidade", Type::Float, L"0.85", L"Opacidade do Dock", {}, 0, 100, L"advanced", false },
    { L"dock_posicao", Type::Enum, L"baixo", L"Posição do Dock",
      { {L"baixo", L"Baixo"}, {L"esquerda", L"Esquerda"}, {L"direita", L"Direita"} }, INT_MIN, INT_MAX, L"advanced", false },
    { L"dock_raio", Type::Int, L"12", L"Raio do Dock", {}, 0, 50, L"advanced", false },
    { L"encaixe_windows", Type::Bool, L"1", L"Encaixe do Windows (Win+Setas)", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"janelas_mac", Type::Bool, L"1", L"Janelas estilo Mac", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"launchpad_icones", Type::Int, L"7", L"Ícones por linha no Launchpad", {}, 4, 12, L"advanced", false },
    { L"logo_barra", Type::Bool, L"1", L"Logo na barra", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"menu_vidro", Type::Bool, L"1", L"Vidro nos menus", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"mesa_espaco", Type::Int, L"20", L"Espaçamento da mesa", {}, 0, 100, L"advanced", false },
    { L"mesa_grade", Type::Bool, L"1", L"Grade na mesa", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"mesa_icone_tamanho", Type::Int, L"64", L"Tamanho dos ícones da mesa", {}, 32, 128, L"advanced", false },
    { L"mesa_icones", Type::Bool, L"1", L"Ícones na mesa", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"mesa_pilhas", Type::Bool, L"1", L"Pilhas na mesa", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"mesa_texto", Type::Bool, L"1", L"Texto nos ícones da mesa", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"modo_leve", Type::Bool, L"0", L"Modo leve", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"tingir_janelas", Type::Bool, L"0", L"Tingir janelas", {}, INT_MIN, INT_MAX, L"advanced", false },
    { L"vidro_real", Type::Bool, L"1", L"Vidro real (DWM)", {}, INT_MIN, INT_MAX, L"advanced", false },
};

const size_t g_schemaCount = sizeof(g_schema) / sizeof(g_schema[0]);

// ============================================================
// Implementação das funções de consulta
// ============================================================

const SchemaEntry* Find(const wchar_t* key) {
    if (!key) return nullptr;
    for (size_t i = 0; i < g_schemaCount; ++i) {
        if (g_schema[i].key == key) return &g_schema[i];
    }
    return nullptr;
}

std::wstring Validate(const SchemaEntry& e, const std::wstring& raw) {
    std::wstring v = raw;
    // Trim whitespace
    while (!v.empty() && std::iswspace(v.back())) v.pop_back();
    while (!v.empty() && std::iswspace(v.front())) v.erase(v.begin());

    switch (e.type) {
        case Type::Bool: {
            // Aceita: 1/0, true/false, sim/não, on/off, yes/no
            std::wstring lower = v;
            std::transform(lower.begin(), lower.end(), lower.begin(), ::towlower);
            if (lower == L"1" || lower == L"true" || lower == L"sim" || lower == L"on" || lower == L"yes") return L"1";
            if (lower == L"0" || lower == L"false" || lower == L"não" || lower == L"nao" || lower == L"off" || lower == L"no") return L"0";
            return e.def;
        }
        case Type::Int: {
            int val = _wtoi(v.c_str());
            if (val < e.min) val = e.min;
            if (val > e.max) val = e.max;
            wchar_t buf[32];
            swprintf_s(buf, L"%d", val);
            return buf;
        }
        case Type::Float: {
            float val = (float)_wtof(v.c_str());
            if (val < e.min) val = (float)e.min;
            if (val > e.max) val = (float)e.max;
            wchar_t buf[32];
            swprintf_s(buf, L"%.2f", val);
            return buf;
        }
        case Type::String: {
            return v.empty() ? e.def : v;
        }
        case Type::Enum: {
            if (v.empty()) return e.def;
            // Verifica se o valor está nas opções válidas
            for (const auto& opt : e.enumOptions) {
                if (opt.first == v) return v;
            }
            return e.def;
        }
    }
    return e.def;
}

std::wstring Default(const wchar_t* key) {
    const SchemaEntry* e = Find(key);
    return e ? e->def : L"";
}

std::vector<std::wstring> KeysInSection(const std::wstring& section) {
    std::vector<std::wstring> result;
    for (size_t i = 0; i < g_schemaCount; ++i) {
        if (g_schema[i].section == section) result.push_back(g_schema[i].key);
    }
    return result;
}

} // namespace schema