# Markdown to PDF Converter with Atom One Dark and Emoji Support

This project provides two C++ tools to convert Markdown files to PDF, each with a different approach to styling and emoji support.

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

- **C++ Compiler** (g++)
- **Pandoc**
- **Chromium** (for HTML converter)
- **pdfinfo** (usually from Poppler, e.g. `poppler-utils`)
- **pdfjam** (for HTML single-page flattening, often from TeX Live)
- **LuaLaTeX** (usually part of TeX Live or MiKTeX)
- **Fonts**: `Noto Color Emoji` or `Segoe UI Emoji` (for emojis).

## Compilation

Compile the programs using `g++`:

Windows:

```bash
g++ md_to_pdf_html.cpp -o md2pdf_html.exe
g++ md_to_pdf_latex.cpp -o md2pdf_latex.exe
```

Linux:

```bash
g++ md_to_pdf_html.cpp -o md2pdf_html
g++ md_to_pdf_latex.cpp -o md2pdf_latex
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
- `emoji_header.tex`: LaTeX header definitions.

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
