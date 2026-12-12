#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

void run_command(const std::string &cmd)
{
    std::cout << "Running: " << cmd << std::endl;
    int ret = std::system(cmd.c_str());
    if (ret != 0)
    {
        std::cerr << "Command failed with exit code: " << ret << std::endl;
        exit(1);
    }
}

void update_emoji_lua(const std::set<std::string> &missing_codes)
{
    std::string lua_file = "emoji.lua";
    std::ifstream in(lua_file);
    if (!in)
    {
        std::cerr << "Could not open " << lua_file << " for reading." << std::endl;
        return;
    }
    std::stringstream buffer;
    buffer << in.rdbuf();
    std::string content = buffer.str();
    in.close();

    // Find the end of the is_emoji function
    size_t func_pos = content.find("function is_emoji");
    if (func_pos == std::string::npos)
        return;

    // Search for "\nend" to avoid matching "end" inside comments (e.g. "Extended-A")
    size_t end_pos = content.find("\nend", func_pos);
    if (end_pos == std::string::npos)
        return;

    std::string insertions = "";
    for (const auto &code : missing_codes)
    {
        insertions += "\n\t\tor (code == 0x" + code + ")";
    }

    content.insert(end_pos, insertions);

    std::ofstream out(lua_file);
    out << content;
    out.close();
    std::cout << "Updated " << lua_file << " with " << missing_codes.size() << " new missing emoji codes." << std::endl;
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <input_markdown_file>" << std::endl;
        return 1;
    }

    std::string input_file = argv[1];
    fs::path input_path(input_file);
    std::string stem = input_path.stem().string();
    std::string output_pdf = stem + "_latex.pdf";
    std::string log_file = "pandoc_log.txt";

    std::string pandoc_cmd =
        "pandoc \"" + input_file + "\" -o \"" + output_pdf +
        "\" --from markdown -V geometry:margin=1in -V colorlinks=true -V urlcolor=odblue -V linkcolor=odblue -V citecolor=odblue --lua-filter=tables.lua --lua-filter=emoji.lua --pdf-engine=lualatex";

    // Run first time
    run_command(pandoc_cmd + " 2> " + log_file);

    // 3. Check for missing characters
    std::ifstream log_in(log_file);
    std::string line;
    std::regex re(R"(U\+([0-9A-Fa-f]+))");
    std::smatch match;
    std::set<std::string> missing_codes;

    while (std::getline(log_in, line))
    {
        if (line.find("[WARNING] Missing character:") != std::string::npos)
        {
            if (std::regex_search(line, match, re))
            {
                if (match.size() > 1)
                {
                    missing_codes.insert(match.str(1));
                }
            }
        }
    }
    log_in.close();

    // 4. If missing codes found, update lua and retry
    if (!missing_codes.empty())
    {
        std::cout << "Found missing characters. Updating emoji.lua..." << std::endl;
        update_emoji_lua(missing_codes);
        std::cout << "Re-running pandoc..." << std::endl;
        run_command(pandoc_cmd); // No need to capture log second time unless we want to loop, but once should be enough
                                 // for now.
    }

    // 5. Cleanup
    // fs::remove(log_file);

    std::cout << "Successfully created " << output_pdf << std::endl;

    return 0;
}
