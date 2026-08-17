#include <Windows.h>
#include <PhysicalMonitorEnumerationAPI.h>
#include <LowLevelMonitorConfigurationAPI.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <limits>

#pragma comment(lib, "Dxva2.lib")

struct monitor_info {
    HANDLE handle;
    std::wstring description;
};

static std::vector<monitor_info> monitors;

static BOOL CALLBACK monitor_enum_proc(HMONITOR hMonitor, HDC, LPRECT, LPARAM) {
    DWORD physical_monitor_count = 0;

    if (!GetNumberOfPhysicalMonitorsFromHMONITOR(hMonitor, &physical_monitor_count))
        return TRUE;

    if (physical_monitor_count == 0)
        return TRUE;

    std::vector<PHYSICAL_MONITOR> physical_monitors(physical_monitor_count);

    if (!GetPhysicalMonitorsFromHMONITOR(hMonitor, physical_monitor_count, physical_monitors.data()))
        return TRUE;

    for (const auto& monitor : physical_monitors) {
        monitor_info info{};
        info.handle = monitor.hPhysicalMonitor;
        info.description = monitor.szPhysicalMonitorDescription;

        monitors.push_back(info);
    }

    return TRUE;
}

static bool get_input_source(HANDLE monitor, DWORD& value, DWORD& maximum) {
    MC_VCP_CODE_TYPE type{};

    return GetVCPFeatureAndVCPFeatureReply(
        monitor,
        0x60,
        &type,
        &value,
        &maximum
    );
}

static bool set_input_source(HANDLE monitor, DWORD value) {
    return SetVCPFeature(monitor, 0x60, value);
}

static bool get_input_source_values(HANDLE monitor, std::vector<DWORD>& values) {
    DWORD length = 0;

    if (!GetCapabilitiesStringLength(monitor, &length) || length == 0)
        return false;

    std::vector<char> capabilities(length + 1, '\0');

    if (!CapabilitiesRequestAndCapabilitiesReply(monitor, capabilities.data(), length))
        return false;

    const std::string capabilities_string(capabilities.data());
    const size_t value_list_start = capabilities_string.find("60(");

    if (value_list_start == std::string::npos)
        return false;

    const size_t values_start = value_list_start + 3;
    const size_t values_end = capabilities_string.find(')', values_start);

    if (values_end == std::string::npos)
        return false;

    std::istringstream value_stream(
        capabilities_string.substr(values_start, values_end - values_start));
    std::string token;

    while (value_stream >> token) {
        try {
            values.push_back(static_cast<DWORD>(std::stoul(token, nullptr, 16)));
        }
        catch (const std::exception&) {
            values.clear();
            return false;
        }
    }

    return !values.empty();
}

static void print_possible_input_source_values(const std::vector<DWORD>& values) {
    std::wcout << L"    Valores possiveis para 0x60:";

    for (size_t i = 0; i < values.size(); ++i) {
        const DWORD value = values[i];
        std::wcout << L" " << value << L" (0x"
                   << std::hex << value << std::dec << L")";

        if (i + 1 < values.size())
            std::wcout << L",";
    }

    std::wcout << L"\n";
    std::wcout << L"    Esses valores correspondem aos inputs (VGA, HDMI, DP)";
    std::wcout << L"\n";
}

static bool parse_dword_argument(const wchar_t* argument, DWORD& value) {
    try {
        const std::wstring text(argument);
        size_t parsed_characters = 0;
        const unsigned long parsed = std::stoul(text, &parsed_characters, 0);

        if (parsed_characters != text.size() ||
            parsed > static_cast<unsigned long>((std::numeric_limits<DWORD>::max)()))
            return false;

        value = static_cast<DWORD>(parsed);
        return true;
    }
    catch (const std::exception&) {
        return false;
    }
}

int wmain(int argc, wchar_t* argv[]) {
    if (argc != 1 && argc != 3) {
        std::wcerr << L"Uso: ddc monitor.exe [monitor valor]\n"
            << L"Exemplo: ddc monitor.exe 0 5\n";
        return 1;
    }

    const bool command_line_mode = argc == 3;

monitor_selection:
    std::cerr.clear();

    if (!monitors.empty()) {
        monitors.clear();
        system("clear");
    }

    if (!EnumDisplayMonitors(nullptr, nullptr, monitor_enum_proc, 0)) {
        std::cerr << "Falha ao enumerar os monitores.\n";
        return 1;
    }

    if (monitors.empty()) {
        std::cerr << "Nenhum monitor DDC/CI encontrado.\n";
        return 1;
    }

    std::wcout << L"Monitores encontrados:\n\n";

    std::vector<bool> has_support{};
    int not_supported_count = 0;
    for (size_t i = 0; i < monitors.size(); i++) {
        DWORD current = 0;
        DWORD maximum = 0;
        std::vector<DWORD> possible_values;

        std::wcout << L"ID: [" << i << L"] " << monitors[i].description << L"\n";

        if (get_input_source(monitors[i].handle, current, maximum)) {
            has_support.push_back(true);
            std::wcout << L"    VCP 0x60 atual: " << current;
            std::wcout << L" (0x" << std::hex << current << std::dec << L")\n";
            std::wcout << L"    Maximo de Valores: " << maximum << L"\n";

            if (get_input_source_values(monitors[i].handle, possible_values))
                print_possible_input_source_values(possible_values);
            else
                std::wcout << L"    Valores possiveis: nao informados pelo monitor\n";
        }
        else {
            has_support.push_back(false);
            not_supported_count++;
            std::wcout << L"    VCP 0x60: nao suportado / sem resposta DDC/CI\n";
        }

        std::wcout << L"\n";
    }

    static int tries = 0;
    if (not_supported_count >= monitors.size()) {
        std::wcout << L"    Nenhum monitor com suporte DDC/CI encontrado\n";
        std::wcout << L"    Refazendo a procura...\n";
        Sleep(2000);
        tries++;

        if (tries < 5)
        goto monitor_selection;

        std::wcout << L"    Sem suporte!!\n";
        std::getchar();
        return 0;
    }

    size_t target_monitor_index = 0;
    DWORD command_line_value = 0;
    tries = 0; //reseta as tentativas

    if (command_line_mode) {
        DWORD monitor_index = 0;

        if (!parse_dword_argument(argv[1], monitor_index) ||
            !parse_dword_argument(argv[2], command_line_value)) {
            std::wcerr << L"Parametro invalido. Use: ddc_monitor.exe (ID) 0 (Valor) 5\n";

            for (auto& monitor : monitors)
                DestroyPhysicalMonitor(monitor.handle);

            return 1;
        }

        target_monitor_index = monitor_index;
    }
    else {
        std::cout << "Selecione o ID do monitor alvo: ";
        std::cin >> target_monitor_index;
    }

    if (!std::cin || target_monitor_index >= monitors.size()) {
        std::cerr << "Monitor alvo invalido.\n";

        for (auto& monitor : monitors)
            DestroyPhysicalMonitor(monitor.handle);

        Sleep(1000);

        goto monitor_selection;
    }

    if (!has_support.empty() && !has_support[target_monitor_index]) {
        std::cerr << "Monitor nao possui suporte para DDC/CI.\n";
        Sleep(1000);
        goto monitor_selection;
    }

    HANDLE target = monitors[target_monitor_index].handle;

    std::wcout << L"Monitor selecionado: " << monitors[target_monitor_index].description << L"\n\n";

    DWORD current = 0;
    DWORD maximum = 0;

    if (!get_input_source(target, current, maximum)) {
        std::cerr << "Nao foi possivel ler VCP 0x60 do monitor.\n";

        for (auto& monitor : monitors)
            DestroyPhysicalMonitor(monitor.handle);

        return 1;
    }

    std::cout << "Valor atual de 0x60: " << current << " (0x" << std::hex << current << std::dec << ")\n";

    std::vector<DWORD> possible_values;
    if (get_input_source_values(target, possible_values))
        print_possible_input_source_values(possible_values);
    else
        std::cout << "Valores possiveis: nao informados pelo monitor\n";

    bool changed = false;
    while (!changed)
    {
        DWORD new_value = 0;
        if (command_line_mode) {
            new_value = command_line_value;
        }
        else {
            std::cout << "Novo valor: ";
            std::cin >> new_value;
        }

        if (!std::cin) {
            std::cerr << "Valor invalido.\n";

            for (auto& monitor : monitors)
                DestroyPhysicalMonitor(monitor.handle);

            return 1;
        }

        if (!set_input_source(target, new_value)) {
            std::cerr << "Falha ao alterar VCP 0x60. Win32 error: " << GetLastError() << "\n";

            for (auto& monitor : monitors)
                DestroyPhysicalMonitor(monitor.handle);

            return 1;
        }

        std::cout << "\nVCP 0x60 alterado para " << new_value << ".\n";

        Sleep(500);
        changed = true;




        /*DWORD updated = 0;
        DWORD updated_maximum = 0;

        if (get_input_source(target, updated, updated_maximum))
            std::cout << "Valor atual agora: " << updated << " (0x" << std::hex << updated << std::dec << ")\n";
        else
            std::cout << "Nao foi possivel obter o valor depois da troca.\n";

        for (auto& monitor : monitors)
            DestroyPhysicalMonitor(monitor.handle);*/
    }

    if (!command_line_mode)
        goto monitor_selection;

    return 0;
}
