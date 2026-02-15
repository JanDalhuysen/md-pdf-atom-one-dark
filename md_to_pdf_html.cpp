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

// Atom One Dark Colors
const std::string BASE_CSS_STYLE = R"(
<style>
    @import url('https://fonts.googleapis.com/css2?family=JetBrains+Mono:wght@400;700&family=Nunito:wght@400;700&display=swap');

    :root {
        --black: #181a1f;
        --bg0: #282c34;
        --bg1: #31353f;
        --bg2: #393f4a;
        --bg3: #3b3f4c;
        --bg-d: #21252b;
        --bg-blue: #73b8f1;
        --bg-yellow: #ebd09c;
        --fg: #abb2bf;
        --purple: #c678dd;
        --green: #98c379;
        --orange: #d19a66;
        --blue: #61afef;
        --yellow: #e5c07b;
        --cyan: #56b6c2;
        --red: #e86671;
        --grey: #5c6370;
        --light-grey: #848b98;
        --dark-cyan: #2b6f77;
        --dark-red: #993939;
        --dark-yellow: #93691d;
        --dark-purple: #8a3fa0;
    }

    @page { margin: 0; }

    body {
        background-color: var(--bg0);
        color: var(--fg);
        /* font-family: 'Nunito', 'Segoe UI Emoji', 'Noto Color Emoji', sans-serif; */
        /* font-family: Arial, sans-serif; */
        font-family: 'Roboto', sans-serif;
        line-height: 1.6;
        padding: 2rem;
        max-width: 800px;
        margin: 0 auto;
    }

    h1, h2, h3, h4, h5, h6 {
        color: var(--blue);
        margin-top: 1.5em;
    }

    h1 { border-bottom: 1px solid var(--bg2); padding-bottom: 0.3em; }

    code {
        font-family: 'JetBrains Mono', monospace;
        background-color: var(--bg1);
        padding: 0.2em 0.4em;
        border-radius: 3px;
        color: var(--green);
    }

    pre {
        background-color: var(--bg1);
        padding: 1em;
        border-radius: 5px;
        overflow-x: auto;
    }

    pre code {
        background-color: transparent;
        padding: 0;
        color: var(--fg);
    }

    a { color: var(--cyan); text-decoration: none; }
    a:hover { text-decoration: underline; }

    blockquote {
        border-left: 4px solid var(--purple);
        padding-left: 1em;
        color: var(--grey);
        margin-left: 0;
    }

    hr {
        border: none;
        border-top: 1px solid var(--bg2);
        margin: 2em 0;
    }

    img {
        max-width: 100%;
        height: auto;
        display: block;
        margin: 1em auto;
    }

    strong { color: var(--orange); }
    em { color: var(--yellow); }

    /* Scrollbar for web viewing (optional) */
    ::-webkit-scrollbar { width: 10px; }
    ::-webkit-scrollbar-track { background: var(--bg0); }
    ::-webkit-scrollbar-thumb { background: var(--bg3); border-radius: 5px; }
)";

const std::string PYGMENTS_CSS = R"(
    /* Pygments (pygments) highlight style for Pandoc HTML */
    pre code span.al { color: #ff0000; font-weight: bold; }
    pre code span.an { color: #60a0b0; font-weight: bold; font-style: italic; }
    pre code span.at { color: #7d9029; }
    pre code span.bn { color: #40a070; }
    pre code span.bu { color: #008000; }
    pre code span.cf { color: #007020; font-weight: bold; }
    pre code span.ch { color: #4070a0; }
    pre code span.cn { color: #880000; }
    pre code span.co { color: #60a0b0; font-style: italic; }
    pre code span.cv { color: #60a0b0; font-weight: bold; font-style: italic; }
    pre code span.do { color: #ba2121; font-style: italic; }
    pre code span.dt { color: #902000; }
    pre code span.dv { color: #40a070; }
    pre code span.er { color: #ff0000; font-weight: bold; }
    pre code span.ex { }
    pre code span.fl { color: #40a070; }
    pre code span.fu { color: #06287e; }
    pre code span.im { color: #008000; font-weight: bold; }
    pre code span.in { color: #60a0b0; font-weight: bold; font-style: italic; }
    pre code span.kw { color: #007020; font-weight: bold; }
    pre code span.op { color: #666666; }
    pre code span.ot { color: #007020; }
    pre code span.pp { color: #bc7a00; }
    pre code span.sc { color: #4070a0; }
    pre code span.ss { color: #bb6688; }
    pre code span.st { color: #4070a0; }
    pre code span.va { color: #19177c; }
    pre code span.vs { color: #4070a0; }
    pre code span.wa { color: #60a0b0; font-weight: bold; font-style: italic; }
)";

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

std::string build_css_style()
{
    std::string css = BASE_CSS_STYLE;
    css += "\n" + PYGMENTS_CSS;
    css += "\n</style>\n";
    css += "<script id=\"MathJax-script\" async "
           "src=\"https://cdn.jsdelivr.net/npm/mathjax@4/tex-mml-chtml.js\"></script>\n";
    return css;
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
    // Using --no-highlight to handle styling via CSS manually or let pandoc generate classes
    // Adding --mathjax for math support if needed, and smart typography
    std::string pandoc_cmd = "pandoc \"" + input_file + "\" -o \"" + temp_body +
                             "\" --from markdown+emoji --mathjax --highlight-style=pygments";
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
    full_out << build_css_style();
    full_out << "\n</head>\n<body>\n";
    full_out << body_content;
    full_out << "\n</body>\n</html>";
    full_out.close();

    // 4. Convert HTML to PDF using Chromium
    // Note: --no-pdf-header-footer removes default headers
    // --print-to-pdf requires absolute path or filename in current dir
    std::string chromium_cmd =
        "chromium --headless --disable-gpu --print-to-pdf=\"" + output_pdf + "\" \"" + temp_full +
        "\" --no-pdf-header-footer --run-all-compositor-stages-before-draw --virtual-time-budget=10000";

    // Attempt to find chromium or chrome if simple 'chromium' fails?
    // For now, assuming 'chromium' is in PATH as per user attempts.
    // Windows users might have 'chrome' instead. Let's try a fallback or just use what user had.
    // User had: chromium --headless ...
    run_command(chromium_cmd);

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
    papersize << "'{" << paper_width_mm << "mm," << paper_height_mm << "mm}'";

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
