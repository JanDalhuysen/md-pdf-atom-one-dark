# Markdown to PDF Converter with Atom One Dark and Emoji Support

Convert Markdown to PDF with either Chromium or LuaLaTeX. Both converters have C++ and Node.js entry points. Run them from this directory.

## One Dark and tables

Edit [one-dark.css](one-dark.css) to change the shared palette. Keep each variable on its own line with a six-digit hex value so the LaTeX filter can read it.
The defaults come from [Atom One Dark Syntax](https://github.com/atom/one-dark-syntax/blob/master/styles/colors.less) and
[One Dark UI](https://github.com/atom/one-dark-ui/blob/master/styles/ui-variables-custom.less).
Images, emoji and explicitly styled input retain their own colours.

Use Markdown alignment markers to left-align labels, centre statuses and right-align measurements. Both engines repeat table headers across pages.
Chromium also uses tabular numerals, compact spacing on wide tables and a darker header background.

```markdown
| Measurement | Status | Value |
|:------------|:------:|------:|
| Frame rate  | Ready  | 30 Hz |
| Duration    | Ready  | 42 s  |
```

### Node.js quick start

```sh
node md_to_pdf_html.js input.md
node md_to_pdf_latex.js input.md
```

These commands use the same external tools as the compiled versions but need no C++ compiler.

The Node.js HTML converter accepts `$...$` and `\(...\)` for inline equations,
and `$$...$$` and `\[...\]` for display equations. Pandoc's
`tex_math_single_backslash` extension makes `\(` and `\[` start equations.
Use code spans or fenced code to show the delimiters literally.

## Tools

### 1. HTML-based Converter (`md_to_pdf_html.cpp`)

Converts Markdown to PDF via HTML using Chromium, then flattens pages into a single tall PDF.

- **Features**:
  - **Atom One Dark** color scheme.
  - **MathJax** support for LaTeX equations.
  - **Custom CSS** with Roboto for body text and JetBrains Mono for code.
  - **Single-page flattening** using `pdfinfo` + `pdfjam`.
- **Process**: Markdown -> Pandoc (HTML body) -> Chromium (PDF) -> pdfjam (single tall PDF).

### 2. LaTeX-based Converter (`md_to_pdf_latex.cpp`)

Converts Markdown to PDF via LuaLaTeX.

- **Features**:
  - **Auto-Emoji Fixer**: Automatically detects missing emoji warnings from Pandoc/LaTeX and updates `emoji.lua` to include them.
  - **Lua Filter**: Wraps emojis in a custom command to ensure they use the correct font.
  - **High-quality Typesetting** via LaTeX.
- **Process**: Markdown -> Pandoc (LuaLaTeX) -> PDF.

## Prerequisites

Ensure you have the following installed and in your system PATH:

- **C++ Compiler** (g++ with C++17, for compiled versions only)
- **Pandoc**
- **Chromium** for the HTML converter. On Windows the default is Google Chrome under Program Files. Set `CHROME_PATH` to override the executable.
- **pdfinfo** (usually from Poppler, e.g. `poppler-utils`)
- **pdfjam** for single-page output. On Windows, if pdfjam is missing, install PyMuPDF with `python -m pip install pymupdf` instead. This fallback also skips pdfinfo.
- **LuaLaTeX** (usually part of TeX Live or MiKTeX)
- **Fonts**: `Noto Color Emoji` or `Segoe UI Emoji` (for emojis).

## Compilation

Compile the programs using `g++`:

Windows:

```bash
g++ -std=c++17 md_to_pdf_html.cpp -o md2pdf_html.exe
g++ -std=c++17 md_to_pdf_latex.cpp -o md2pdf_latex.exe
```

Linux:

```bash
g++ -std=c++17 md_to_pdf_html.cpp -o md2pdf_html
g++ -std=c++17 md_to_pdf_latex.cpp -o md2pdf_latex
```

## Usage

### HTML Method

```bash
./md2pdf_html <input_file.md>
```

Outputs:

- `<filename>_html.pdf` (direct Chromium output)
- `<filename>_single.pdf` (flattened single-page output via `pdfjam`)

### LaTeX Method

```bash
./md2pdf_latex <input_file.md>
```

Output: `<filename>_latex.pdf`

_Note: If the LaTeX converter encounters missing emojis, it will automatically update `emoji.lua` and retry the conversion._

_Note: The current programs keep intermediate files (for example `*_body.html`, `*_full.html`, and `pandoc_log.txt`) because cleanup is commented out in source._

## Files

- `md_to_pdf_html.cpp`: Source for HTML converter.
- `md_to_pdf_latex.cpp`: Source for LaTeX converter.
- `emoji.lua`: Pandoc Lua filter for handling emojis.
- `one-dark.css`: Shared colours and HTML layout, embedded into the generated HTML.
- `tables.lua`: LaTeX table sizing, wrapping, heading styles and palette import.
- `emoji_header.tex`: Shared LaTeX header and syntax highlighting.
- `flatten.py`: Windows fallback for tall PDFs.

## Example

Markdown:

```markdown
### 🧮 Setup

Suppose the differential equation is:

$$
y'' + ay' + by = 0
$$

The characteristic equation is:

$$
r^2 + ar + b = 0
$$

Let’s say it has a **repeated root** $r$, meaning:

$$
r = r_1 = r_2
$$

This happens when the discriminant $D = a^2 - 4b = 0$.

---

### 📐 General Solution Form (Repeated Root)

When the root is repeated, the general solution is:

$$
\boxed{y(x) = (C_1 + C_2 x) e^{r x}}
$$
```

HTML:

<img width="1216" height="897" alt="image" src="https://github.com/user-attachments/assets/8212eb5a-0306-4dd8-8124-3b62ebe82be4" />

$\LaTeX$ :

<img width="1866" height="901" alt="image" src="https://github.com/user-attachments/assets/578a2757-9d80-472c-bb73-20203b9786cd" />
