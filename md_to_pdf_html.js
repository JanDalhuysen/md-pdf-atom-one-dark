const fs = require("fs").promises;
const path = require("path");
const { exec } = require("child_process");
const { promisify } = require("util");

const execAsync = promisify(exec);

// font-family: 'CaskaydiaCove Nerd Font', Consolas, 'Courier New', monospace;

// Atom One Dark Base CSS
const BASE_CSS_STYLE = `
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
  font-family: 'Roboto', sans-serif;
  line-height: 1.6;
  padding: 2rem;
  max-width: 850px;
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
::-webkit-scrollbar { width: 10px; }
::-webkit-scrollbar-track { background: var(--bg0); }
::-webkit-scrollbar-thumb { background: var(--bg3); border-radius: 5px; }
</style>
`;

// Pygments highlight style for Pandoc HTML - Atom One Dark
const PYGMENTS_CSS = `
<style>
pre code span.al { color: #e06c75; font-weight: bold; }
pre code span.an { color: #56b6c2; font-weight: bold; font-style: italic; }
pre code span.at { color: #d19a66; }
pre code span.bn { color: #d19a66; }
pre code span.bu { color: #e5c07b; }
pre code span.cf { color: #c678dd; font-weight: bold; }
pre code span.ch { color: #98c379; }
pre code span.cn { color: #d19a66; }
pre code span.co { color: #5c6370; font-style: italic; }
pre code span.cv { color: #56b6c2; font-weight: bold; font-style: italic; }
pre code span.do { color: #7f848e; font-style: italic; }
pre code span.dt { color: #e5c07b; }
pre code span.dv { color: #d19a66; }
pre code span.er { color: #e06c75; font-weight: bold; }
pre code span.ex { color: #61afef; font-weight: bold; }
pre code span.fl { color: #d19a66; }
pre code span.fu { color: #61afef; font-weight: bold; }
pre code span.im { color: #c678dd; font-weight: bold; }
pre code span.in { color: #56b6c2; font-weight: bold; font-style: italic; }
pre code span.kw { color: #c678dd; font-weight: bold; }
pre code span.op { color: #56b6c2; }
pre code span.ot { color: #d19a66; }
pre code span.pp { color: #61afef; }
pre code span.sc { color: #98c379; }
pre code span.ss { color: #98c379; }
pre code span.st { color: #98c379; }
pre code span.va { color: #e06c75; }
pre code span.vs { color: #98c379; }
pre code span.wa { color: #e5c07b; font-weight: bold; font-style: italic; }
</style>
`;

const MATHJAX_SCRIPT = `<script id="MathJax-script" async src="https://cdn.jsdelivr.net/npm/mathjax@4/tex-mml-chtml.js"></script>`;

function buildCssStyle() {
  return `${BASE_CSS_STYLE}\n${PYGMENTS_CSS}\n${MATHJAX_SCRIPT}`;
}

async function runCommand(cmd) {
  console.log(`Running: ${cmd}`);
  try {
    const { stdout, stderr } = await execAsync(cmd);
    if (stderr) {
      console.warn(`Command warning: ${stderr}`);
    }
    return stdout;
    // Note: If you need to capture stdout like the C++ version did for pdfinfo,
    // this function already returns it.
  } catch (error) {
    console.error(`Command failed with exit code: ${error.code}`);
    console.error(error.stderr || error.message);
    process.exit(1);
  }
}

function parsePdfInfo(pdfinfoOutput) {
  const info = { pages: 0, widthMm: 0.0, heightMm: 0.0 };

  const pagesRe = /^Pages:\s*(\d+)/im;
  const sizeRe = /^Page size:\s*([0-9.]+)\s*x\s*([0-9.]+)\s*pts/im;

  const pagesMatch = pdfinfoOutput.match(pagesRe);
  if (pagesMatch) {
    info.pages = parseInt(pagesMatch[1], 10);
  }

  const sizeMatch = pdfinfoOutput.match(sizeRe);
  if (sizeMatch) {
    const widthPts = parseFloat(sizeMatch[1]);
    const heightPts = parseFloat(sizeMatch[2]);
    const ptToMm = 25.4 / 72.0;
    info.widthMm = widthPts * ptToMm;
    info.heightMm = heightPts * ptToMm;
  }

  if (info.pages <= 0 || info.widthMm <= 0.0 || info.heightMm <= 0.0) {
    throw new Error("Failed to parse pdfinfo output for pages or page size.");
  }

  return info;
}

async function main() {
  const args = process.argv.slice(2);

  if (args.length < 1) {
    console.error(`Usage: node ${path.basename(__filename)} <input_markdown_file>`);
    process.exit(1);
  }

  const inputFile = args[0];
  const inputPath = path.parse(inputFile);
  const stem = inputPath.name;

  const tempBody = `${stem}_body.html`;
  const tempFull = `${stem}_full.html`;
  const outputPdf = `${stem}_html.pdf`;
  const singlePagePdf = `${stem}_single.pdf`;

  try {
    // 1. Convert Markdown to HTML body using Pandoc
    const pandocCmd = `pandoc "${inputFile}" -o "${tempBody}" --from markdown+emoji --mathjax --highlight-style=pygments`;
    await runCommand(pandocCmd);

    // 2. Read the body content
    const bodyContent = await fs.readFile(tempBody, "utf8");

    // 3. Construct full HTML
    const fullHtml = `<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
${buildCssStyle()}
</head>
<body>
${bodyContent}
</body>
</html>`;

    await fs.writeFile(tempFull, fullHtml, "utf8");

    // 4. Convert HTML to PDF using Chromium
    // Note: Adjust 'chromium' to 'google-chrome' or 'chrome' if needed for your OS
    const chromiumCmd = `chromium --headless --disable-gpu --print-to-pdf="${outputPdf}" "${tempFull}" --no-pdf-header-footer --run-all-compositor-stages-before-draw --virtual-time-budget=10000`;
    await runCommand(chromiumCmd);

    // 5. Use pdfinfo to determine number of pages and page size
    const pdfinfoCmd = `pdfinfo "${outputPdf}"`;
    const pdfinfoOutput = await runCommand(pdfinfoCmd);
    const info = parsePdfInfo(pdfinfoOutput);

    // 6. Flatten pages into a single tall page using pdfjam
    const nupRows = info.pages;
    const paperWidthMm = info.widthMm;
    const paperHeightMm = info.heightMm * nupRows;

    // Format to 2 decimal places as in the C++ version
    const paperSizeStr = `'${paperWidthMm.toFixed(2)}mm,${paperHeightMm.toFixed(2)}mm'`;
    const nupStr = `1x${nupRows}`;

    const pdfjamCmd = `pdfjam --nup ${nupStr} --noautoscale true --papersize '{${paperSizeStr}}' --outfile "${singlePagePdf}" "${outputPdf}"`;
    await runCommand(pdfjamCmd);

    // 7. Cleanup (Optional, matching the commented-out C++ code)
    // await fs.unlink(tempBody);
    // await fs.unlink(tempFull);

    console.log(`Successfully created ${outputPdf} and ${singlePagePdf}`);
  } catch (error) {
    console.error("An error occurred:", error.message);
    process.exit(1);
  }
}

main();
