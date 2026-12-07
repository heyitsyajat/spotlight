#pragma once
// Schema de validação para ajustes.txt — camada tipada sobre o formato chave=valor existente.
// Fonte única de verdade: %APPDATA%\Shell\ajustes.txt (UTF-8 com BOM).
// Uso: schema::Validate(e, valor) no caminho de leitura e escrita; schema::Default(chave) para padrões.

#include <windows.h>
#include <string>
#include <vector>
#include <climits>

namespace schema {

enum class Type { Bool, Int, Float, String, Enum };

struct SchemaEntry {
    std::wstring key;
    Type type;
    std::wstring def;           // valor padrão como string
    std::wstring description;   // para tooltips na UI
    std::vector<std::pair<std::wstring, std::wstring>> enumOptions; // para Enum: {valor, rótulo}
    int min = INT_MIN, max = INT_MAX; // para Int/Float
    std::wstring section;       // "general", "spotlight", "ilha", "keyboard", "startup", "appearance", "advanced"
    bool requiresRestart = false;
};

// Retorna a entrada do schema para uma chave, ou nullptr se não definida
const SchemaEntry* Find(const wchar_t* key);

// Valida e coerçe um valor string conforme o schema; retorna string coerçida (ou default se falhar)
std::wstring Validate(const SchemaEntry& e, const std::wstring& raw);

// Obtém o valor padrão string para uma chave
std::wstring Default(const wchar_t* key);

// Todas as chaves definidas para uma seção
std::vector<std::wstring> KeysInSection(const std::wstring& section);

// Declaração do array completo (definido em ajustes_schema.cpp)
extern const SchemaEntry g_schema[];
extern const size_t g_schemaCount;

} // namespace schema