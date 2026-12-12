#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>
#include <sstream>
#include <stdexcept>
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

std::string run_command_capture(const std::string &cmd)
{
    std::cout << "Running: " << cmd << std::endl;
#ifdef _WIN32
    FILE *pipe = _popen(cmd.c_str(), "r");
#else
    FILE *pipe = popen(cmd.c_str(), "r");
#endif
    if (!pipe)
    {
        throw std::runtime_error("Failed to open pipe for command.");
    }

    std::ostringstream output;
    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr)
    {
        output << buffer;
    }

#ifdef _WIN32
    int ret = _pclose(pipe);
#else
    int ret = pclose(pipe);
#endif
    if (ret != 0)
    {
        throw std::runtime_error("Command failed with exit code: " + std::to_string(ret));
    }

    return output.str();
}

struct PdfInfo
{
    int pages = 0;
    double width_mm = 0.0;
    double height_mm = 0.0;
};

PdfInfo parse_pdfinfo(const std::string &pdfinfo_output)
{
    PdfInfo info;
    std::regex pages_re(R"(^Pages:\s*(\d+))", std::regex_constants::icase | std::regex_constants::multiline);
    std::regex size_re(R"(^Page size:\s*([0-9.]+)\s*x\s*([0-9.]+)\s*pts)",
                       std::regex_constants::icase | std::regex_constants::multiline);

    std::smatch match;
    if (std::regex_search(pdfinfo_output, match, pages_re))
    {
        info.pages = std::stoi(match[1].str());
    }
    if (std::regex_search(pdfinfo_output, match, size_re))
    {
        double width_pts = std::stod(match[1].str());
        double height_pts = std::stod(match[2].str());
        const double pt_to_mm = 25.4 / 72.0;
        info.width_mm = width_pts * pt_to_mm;
        info.height_mm = height_pts * pt_to_mm;
    }

    if (info.pages <= 0 || info.width_mm <= 0.0 || info.height_mm <= 0.0)
    {
        throw std::runtime_error("Failed to parse pdfinfo output for pages or page size.");
    }

    return info;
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
    std::string temp_body = stem + "_body.html";
    std::string temp_full = stem + "_full.html";
    std::string output_pdf = stem + "_html.pdf";
    std::string single_page_pdf = stem + "_single.pdf";

    // 1. Convert Markdown to HTML body using Pandoc
    std::string pandoc_cmd = "pandoc \"" + input_file + "\" -o \"" + temp_body +
                             "\" --from markdown+emoji --mathjax";
    run_command(pandoc_cmd);

    // 2. Read the body content
    std::ifstream body_in(temp_body);
    if (!body_in)
    {
        std::cerr << "Failed to read generated HTML body." << std::endl;
        return 1;
    }
    std::string body_content((std::istreambuf_iterator<char>(body_in)), std::istreambuf_iterator<char>());
    body_in.close();

    // 3. Construct full HTML
    std::ofstream full_out(temp_full);
    full_out << "<!DOCTYPE html>\n<html>\n<head>\n<meta charset=\"UTF-8\">\n";
    std::ifstream css(fs::path(argv[0]).parent_path() / "one-dark.css");
    if (!css)
        css.open("one-dark.css");
    if (!css)
    {
        std::cerr << "Cannot find one-dark.css beside the executable or in the working directory.\n";
        return 1;
    }
    full_out << R"(<meta name="viewport" content="width=device-width, initial-scale=1">)"
             << "\n<style>" << css.rdbuf() << "</style>\n"
             << R"(<script id="MathJax-script" async src="https://cdn.jsdelivr.net/npm/mathjax@4/tex-mml-chtml.js"></script>)";
    full_out << "\n</head>\n<body>\n";
    full_out << body_content;
    full_out << "\n</body>\n</html>";
    full_out.close();

    // 4. Convert HTML to PDF using Chromium
    const char *configured = std::getenv("CHROME_PATH");
#ifdef _WIN32
    std::string chrome = configured ? configured : R"(C:\Program Files\Google\Chrome\Application\chrome.exe)";
#else
    std::string chrome = configured ? configured : "chromium";
#endif
    std::string chromium_cmd = "\"" + chrome + "\" --headless --disable-gpu --print-to-pdf=\"" +
        fs::absolute(output_pdf).string() + "\" \"" + fs::absolute(temp_full).string() +
        "\" --no-pdf-header-footer --run-all-compositor-stages-before-draw --virtual-time-budget=10000";
#ifdef _WIN32
    // cmd.exe removes the outer quote pair.
    chromium_cmd = "\"" + chromium_cmd + "\"";
#endif
    run_command(chromium_cmd);

#ifdef _WIN32
    if (std::system("where.exe pdfjam >nul 2>&1") != 0)
    {
        auto helper = fs::path(argv[0]).parent_path() / "flatten.py";
        if (!fs::exists(helper)) helper = "flatten.py";
        run_command("python \"" + helper.string() + "\" \"" + output_pdf + "\" \"" + single_page_pdf + "\"");
        return 0;
    }
#endif

    // 5. Use pdfinfo to determine number of pages and page size
    PdfInfo info;
    try
    {
        std::string pdfinfo_cmd = "pdfinfo \"" + output_pdf + "\"";
        std::string pdfinfo_output = run_command_capture(pdfinfo_cmd);
        info = parse_pdfinfo(pdfinfo_output);
    }
    catch (const std::exception &ex)
    {
        std::cerr << "pdfinfo parsing failed: " << ex.what() << std::endl;
        return 1;
    }

    // 6. Flatten pages into a single tall page using pdfjam
    int nup_rows = info.pages;
    double paper_width_mm = info.width_mm;
    double paper_height_mm = info.height_mm * nup_rows;

    std::ostringstream papersize;
    papersize.setf(std::ios::fixed);
    papersize.precision(2);
    papersize << "\"{" << paper_width_mm << "mm," << paper_height_mm << "mm}\"";

    std::ostringstream nup;
    nup << "1x" << nup_rows;

    std::string pdfjam_cmd = "pdfjam --nup " + nup.str() + " --noautoscale true --papersize " + papersize.str() +
                             " --outfile \"" + single_page_pdf + "\" \"" + output_pdf + "\"";
    run_command(pdfjam_cmd);

    // 7. Cleanup
    // fs::remove(temp_body);
    // fs::remove(temp_full);

    std::cout << "Successfully created " << output_pdf << std::endl;

    return 0;
}
