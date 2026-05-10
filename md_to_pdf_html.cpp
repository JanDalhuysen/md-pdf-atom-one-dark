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

// Atom One Dark
const std::string BASE_CSS_STYLE = R"(
<style>
    @import url('https://fonts.googleapis.com/css2?family=JetBrains+Mono:wght@400;700&family=Nunito:wght@400;700&display=swap');

    :root {
        --black: #262b34;
        --bg0: #282c34;
        --bg1: #262b34;
        --bg2: #5c6370;
        --bg3: #7f848e;
        --bg-d: #262b34;
        --bg-blue: #61afef;
        --bg-yellow: #e5c07b;
        --fg: #abb2bf;
        --purple: #c678dd;
        --green: #98c379;
        --orange: #d19a66;
        --blue: #61afef;
        --yellow: #e5c07b;
        --cyan: #56b6c2;
        --red: #e06c75;
        --grey: #5c6370;
        --light-grey: #7f848e;
        --dark-cyan: #56b6c2;
        --dark-red: #be5046;
        --dark-yellow: #d19a66;
        --dark-purple: #c678dd;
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

    span {
        color: var(--yellow);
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
    /* Pygments (pygments) highlight style for Pandoc HTML - Atom One Dark */
    pre code span.al { color: #e06c75; font-weight: bold; }                    /* Alert */
    pre code span.an { color: #56b6c2; font-weight: bold; font-style: italic; } /* Annotation */
    pre code span.at { color: #d19a66; }                                      /* Attribute */
    pre code span.bn { color: #d19a66; }                                      /* BaseN */
    pre code span.bu { color: #e5c07b; }                                      /* Built-in */
    pre code span.cf { color: #c678dd; font-weight: bold; }                    /* ControlFlow */
    pre code span.ch { color: #98c379; }                                      /* Char */
    pre code span.cn { color: #d19a66; }                                      /* Constant */
    pre code span.co { color: #5c6370; font-style: italic; }                   /* Comment */
    pre code span.cv { color: #56b6c2; font-weight: bold; font-style: italic; } /* CommentVar */
    pre code span.do { color: #7f848e; font-style: italic; }                   /* Documentation */
    pre code span.dt { color: #e5c07b; }                                      /* DataType */
    pre code span.dv { color: #d19a66; }                                      /* DecVal */
    pre code span.er { color: #e06c75; font-weight: bold; }                    /* Error */
    pre code span.ex { color: #61afef; font-weight: bold; }                    /* Extension */
    pre code span.fl { color: #d19a66; }                                      /* Float */
    pre code span.fu { color: #61afef; font-weight: bold; }                    /* Function */
    pre code span.im { color: #c678dd; font-weight: bold; }                    /* Import */
    pre code span.in { color: #56b6c2; font-weight: bold; font-style: italic; } /* Information */
    pre code span.kw { color: #c678dd; font-weight: bold; }                    /* Keyword */
    pre code span.op { color: #56b6c2; }                                      /* Operator */
    pre code span.ot { color: #d19a66; }                                      /* Other */
    pre code span.pp { color: #61afef; }                                      /* Preprocessor */
    pre code span.sc { color: #98c379; }                                      /* SpecialChar */
    pre code span.ss { color: #98c379; }                                      /* SpecialString */
    pre code span.st { color: #98c379; }                                      /* String */
    pre code span.va { color: #e06c75; }                                      /* Variable */
    pre code span.vs { color: #98c379; }                                      /* VerbatimString */
    pre code span.wa { color: #e5c07b; font-weight: bold; font-style: italic; } /* Warning */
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
