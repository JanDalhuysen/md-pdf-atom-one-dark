const fs = require("fs").promises;
const path = require("path");
const { exec, execFile, spawnSync } = require("child_process");
const { promisify } = require("util");

const execAsync = promisify(exec);

const MATHJAX_SCRIPT = `<script id="MathJax-script" async src="https://cdn.jsdelivr.net/npm/mathjax@4/tex-mml-chtml.js"></script>`;

async function runCommand(cmd) {
  console.log(`Running: ${cmd}`);
  try {
    const { stdout, stderr } = await execAsync(cmd);
    if (stderr) {
      console.warn(`Command warning: ${stderr}`);
    }
    return stdout;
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
    const pandocCmd = `pandoc "${inputFile}" -o "${tempBody}" --from markdown+emoji+tex_math_single_backslash --mathjax`;
    await runCommand(pandocCmd);

    // 2. Read the body content
    const bodyContent = await fs.readFile(tempBody, "utf8");

    // 3. Construct full HTML
    const css = await fs.readFile(path.join(__dirname, "one-dark.css"), "utf8");
    const fullHtml = `<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>${css}</style>
${MATHJAX_SCRIPT}
</head>
<body>
${bodyContent}
</body>
</html>`;

    await fs.writeFile(tempFull, fullHtml, "utf8");

    // 4. Convert HTML to PDF using Chromium
    const chrome = process.env.CHROME_PATH || (process.platform === "win32"
      ? "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe" : "chromium");
    await promisify(execFile)(chrome, [
      "--headless", "--disable-gpu", "--no-pdf-header-footer", "--run-all-compositor-stages-before-draw",
      "--virtual-time-budget=10000", "--print-to-pdf=" + path.resolve(outputPdf), path.resolve(tempFull),
    ]);

    if (process.platform === "win32" && spawnSync("where.exe", ["pdfjam"]).status !== 0) {
      await promisify(execFile)("python", [path.join(__dirname, "flatten.py"), outputPdf, singlePagePdf]);
      return;
    }

    // 5. Use pdfinfo to determine number of pages and page size
    const pdfinfoCmd = `pdfinfo "${outputPdf}"`;
    const pdfinfoOutput = await runCommand(pdfinfoCmd);
    const info = parsePdfInfo(pdfinfoOutput);

    // 6. Flatten pages into a single tall page using pdfjam
    const nupRows = info.pages;
    const paperWidthMm = info.widthMm;
    const paperHeightMm = info.heightMm * nupRows;

    // Format to 2 decimal places as in the C++ version
    const paperSizeStr = `${paperWidthMm.toFixed(2)}mm,${paperHeightMm.toFixed(2)}mm`;
    const nupStr = `1x${nupRows}`;

    const pdfjamCmd = `pdfjam --nup ${nupStr} --noautoscale true --papersize "{${paperSizeStr}}" --outfile "${singlePagePdf}" "${outputPdf}"`;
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
