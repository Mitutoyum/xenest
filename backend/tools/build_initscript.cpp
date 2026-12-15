#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <bytecoder/bytecoder.h>

namespace fs = std::filesystem;

static std::string ReadFile(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);

    if (!file) {
        throw std::runtime_error(
            "failed to open " + path.string()
        );
    }

    return {
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>()
    };
}

static std::string Iterate(const fs::path& path, int indent = 0) {
    const std::string base(indent, '\t');
    const std::string inner(indent + 1, '\t');

    std::string content = "{\n";

    std::vector<fs::directory_entry> entries;

    for (const auto& entry : fs::directory_iterator(path)) {
        entries.push_back(entry);
    }

    std::sort(
        entries.begin(),
        entries.end(),
        [](const auto& a, const auto& b) {
            return a.path().filename().string()
                < b.path().filename().string();
        }
    );

    for (const auto& entry : entries) {
        const auto& item = entry.path();
        const auto name = item.filename().string();

        if (entry.is_directory()) {
            content += inner;
            content += "[\"" + name + "\"] = ";
            content += Iterate(item, indent + 1);
            content += ",\n";
            continue;
        }

        if (!entry.is_regular_file()) {
            continue;
        }

        if (name == "loader.lua") {
            continue;
        }

        std::string script;

        try {
            script = ReadFile(item);
        }
        catch (...) {
            continue;
        }

        const std::string script_indent(indent + 2, '\t');

        std::string indented_script;

        std::size_t start = 0;

        while (start < script.size()) {
            const std::size_t end = script.find('\n', start);

            if (end == std::string::npos) {
                indented_script += script_indent;
                indented_script += script.substr(start);
                break;
            }

            indented_script += script_indent;
            indented_script += script.substr(start, end - start);
            indented_script += '\n';

            start = end + 1;
        }

        content += inner;
        content += "[\"" + item.stem().string() + "\"] = function(load_module)\n";
        content += indented_script;
        content += '\n';
        content += inner;
        content += "end,\n";
    }

    content += base;
    content += '}';

    return content;
}

static void WriteTextFile(
    const fs::path& output,
    const std::string& content
) {
    std::ofstream file(
        output,
        std::ios::binary | std::ios::trunc
    );

    if (!file) {
        throw std::runtime_error(
            "failed to open output: " + output.string()
        );
    }

    file.write(
        content.data(),
        static_cast<std::streamsize>(content.size())
    );

    if (!file) {
        throw std::runtime_error(
            "failed to write output: " + output.string()
        );
    }
}

static void WriteBytecodeFile(
    const fs::path& output,
    const std::string& bytecode
) {
    std::ofstream file(
        output,
        std::ios::binary | std::ios::trunc
    );

    if (!file) {
        throw std::runtime_error(
            "failed to open output: " + output.string()
        );
    }

    file.write(
        bytecode.data(),
        static_cast<std::streamsize>(bytecode.size())
    );

    if (!file) {
        throw std::runtime_error(
            "failed to write output: " + output.string()
        );
    }
}

static void WriteHeader(
    const fs::path& output,
    const std::string& bytecode
) {
    std::ofstream file(
        output,
        std::ios::binary | std::ios::trunc
    );

    if (!file) {
        throw std::runtime_error(
            "failed to open output: " + output.string()
        );
    }

    file << R"(#pragma once

#include <cstddef>
#include <cstdint>

namespace Executor::Initscript {

inline constexpr std::uint8_t Data[] = {
)";

    constexpr std::size_t BytesPerLine = 16;
    constexpr char Hex[] = "0123456789ABCDEF";

    for (std::size_t i = 0; i < bytecode.size(); ++i) {
        if (i % BytesPerLine == 0) {
            file << "    ";
        }

        const auto byte = static_cast<std::uint8_t>(
            static_cast<unsigned char>(bytecode[i])
        );

        file << "0x"
             << Hex[(byte >> 4) & 0xF]
             << Hex[byte & 0xF];

        if (i + 1 != bytecode.size()) {
            file << ", ";
        }

        if ((i + 1) % BytesPerLine == 0) {
            file << '\n';
        }
    }

    if (bytecode.size() % BytesPerLine != 0) {
        file << '\n';
    }

    file << R"(};

inline constexpr std::size_t Size = sizeof(Data);

}
)";

    if (!file) {
        throw std::runtime_error(
            "failed to write header output: " + output.string()
        );
    }
}

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr
            << "Usage: build_initscript "
            << "<luau-directory> "
            << "<output-directory>\n";

        return 1;
    }

    try {
        Executor::Bytecoder bytecoder;

        const fs::path luau = argv[1];
        const fs::path output_directory = argv[2];

        fs::create_directories(output_directory);

        const fs::path main_lua = luau / "main.lua";

        std::string content = "local modules = ";
        content += Iterate(luau);
        content += '\n';
        content += ReadFile(main_lua);

        std::string initscript;
        initscript += "task.spawn(function()";
        initscript += content;
        initscript += "\nend);return require(script.Parent.PlayerListController).new()";

        const fs::path source_output =
            output_directory / "initscript.lua";

        const fs::path bytecode_output =
            output_directory / "initscript.luac";

        const fs::path header_output =
            output_directory / "initscript.hpp";

        WriteTextFile(
            source_output,
            initscript
        );

        auto bytecode = bytecoder.Compile(initscript);

        if (!bytecode) {
            std::cerr
                << "Failed to compile init script: "
                << bytecode.error()
                << '\n';

            return 1;
        }

        WriteBytecodeFile(
            bytecode_output,
            *bytecode
        );

        WriteHeader(
            header_output,
            *bytecode
        );

        std::cout
            << "Compiled init script:\n"
            << "  Source:   " << source_output << '\n'
            << "  Bytecode: " << bytecode_output << '\n'
            << "  Header:   " << header_output << '\n'
            << "  Size:     " << bytecode->size() << " bytes\n";

        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
