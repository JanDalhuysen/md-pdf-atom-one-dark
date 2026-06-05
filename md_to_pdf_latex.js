const fs = require("fs").promises;
const path = require("path");
const { exec } = require("child_process");
const { promisify } = require("util");

const execAsync = promisify(exec);

const LATEX_HEADER = `
\\hyphenpenalty=10000
\\exhyphenpenalty=10000

\\pagenumbering{gobble} % This line disables page numbers for the entire document

\\usepackage{fontspec}
\\newfontfamily\\emoji{Noto Color Emoji}[Renderer=Harfbuzz]
\\newcommand{\\emojiChar}[1]{{\\emoji #1}}
`;

async function runCommand(cmd) {
  console.log(`Running: ${cmd}`);
  try {
    const { stdout, stderr } = await execAsync(cmd);
    return stdout;
  } catch (error) {
    console.error(`Command failed with exit code: ${error.code}`);
    console.error(error.stderr || error.message);
    process.exit(1);
  }
}

function updateEmojiLua(missingCodes) {
  return fs
    .readFile("emoji.lua", "utf8")
    .then((content) => {
      const funcPos = content.indexOf("function is_emoji");
      if (funcPos === -1) {
        console.warn("Could not find function is_emoji in emoji.lua");
        return;
      }

      const endPos = content.indexOf("\nend", funcPos);
      if (endPos === -1) {
        console.warn("Could not find end of function in emoji.lua");
        return;
      }

      let insertions = "";
      for (const code of missingCodes) {
        insertions += `\n\tor (code == 0x${code})`;
      }

      const updatedContent = content.slice(0, endPos) + insertions + content.slice(endPos);

      return fs.writeFile("emoji.lua", updatedContent, "utf8").then(() => {
        console.log(`Updated emoji.lua with ${missingCodes.size} new missing emoji codes.`);
      });
    })
    .catch((err) => {
      console.error(`Failed to update emoji.lua: ${err.message}`);
      process.exit(1);
    });
}

function parseMissingCodes(logContent) {
  const missingCodes = new Set();
  const lines = logContent.split("\n");
  const re = /U\+([0-9A-Fa-f]+)/;

  for (const line of lines) {
    if (line.includes("[WARNING] Missing character:")) {
      const match = re.exec(line);
      if (match && match[1]) {
        missingCodes.add(match[1]);
      }
    }
  }

  return missingCodes;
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
  const outputPdf = `${stem}_latex.pdf`;
  const headerFile = "emoji_header.tex";
  const logFile = "pandoc_log.txt";

  // 1. Create temporary header file
  await fs.writeFile(headerFile, LATEX_HEADER, "utf8");

  // 2. Run Pandoc with LuaLaTeX and the header, capturing stderr
  const pandocCmd = `pandoc "${inputFile}" -o "${outputPdf}" --from markdown -V geometry:margin=1in --lua-filter=emoji.lua --pdf-engine=lualatex -H ${headerFile}`;

  // Run first time, capture stderr to log file
  await runCommand(`${pandocCmd} 2> ${logFile}`);

  // 3. Check for missing characters
  const logContent = await fs.readFile(logFile, "utf8");
  const missingCodes = parseMissingCodes(logContent);

  // 4. If missing codes found, update lua and retry
  if (missingCodes.size > 0) {
    console.log("Found missing characters. Updating emoji.lua...");
    await updateEmojiLua(missingCodes);
    console.log("Re-running pandoc...");
    await runCommand(pandocCmd);
  }

  // 5. Cleanup (Optional, matching the commented-out C++ code)
  // await fs.unlink(headerFile);
  // await fs.unlink(logFile);

  console.log(`Successfully created ${outputPdf}`);
}

main();
