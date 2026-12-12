-- Share the HTML palette with LuaLaTeX. Only named six-digit CSS colours are imported.
function Pandoc(doc)
  local css = assert(io.open("one-dark.css", "r"))
  local definitions = {}
  for line in css:lines() do
    local name, hex = line:match("%-%-(%a+):%s*#(%x%x%x%x%x%x);")
    if name then
      table.insert(definitions, "\\definecolor{od" .. name .. "}{HTML}{" .. hex .. "}")
    end
  end
  css:close()
  local header = assert(io.open("emoji_header.tex", "r"))
  table.insert(definitions, header:read("*a"))
  header:close()
  local includes = doc.meta["header-includes"] or pandoc.List()
  if pandoc.utils.type(includes) ~= "List" then includes = pandoc.List({includes}) end
  includes:insert(pandoc.MetaBlocks({pandoc.RawBlock("latex", table.concat(definitions, "\n"))}))
  doc.meta["header-includes"] = includes
  return doc
end

function Header(h)
  h.content:insert(1, pandoc.RawInline("latex", "\\color{odblue}"))
  return h
end

function Strong(el)
  el.content:insert(1, pandoc.RawInline("latex", "\\color{odgreen}"))
  return el
end

function Table(t)
  -- Use paragraph columns, so Pandoc's longtable can wrap text and repeat the head.
  local widths = {}
  for i in ipairs(t.colspecs) do widths[i] = 8 end
  local function measure(row)
    for i, cell in ipairs(row.cells) do
      if cell.col_span ~= 1 then return end
      local length = utf8.len(pandoc.utils.stringify(cell.contents))
      widths[i] = math.max(widths[i], math.min(36, length))
    end
  end
  for _, row in ipairs(t.head.rows) do
    measure(row)
    for _, cell in ipairs(row.cells) do
      for _, block in ipairs(cell.contents) do
        if block.t == "Plain" or block.t == "Para" then
          block.content:insert(1, pandoc.RawInline("latex", "\\odheader{"))
          block.content:insert(pandoc.RawInline("latex", "}"))
        end
      end
    end
  end
  for _, body in ipairs(t.bodies) do
    for _, row in ipairs(body.body) do measure(row) end
  end
  local total = 0
  for _, width in ipairs(widths) do total = total + width end
  local specs = t.colspecs
  for i, spec in ipairs(specs) do spec[2] = widths[i] / total end
  t.colspecs = specs
  -- Give TeX break opportunities inside long identifiers without changing the text.
  local function wrap(el)
    if utf8.len(el.text) <= 12 then return end
    local parts = pandoc.Inlines({})
    for _, cp in utf8.codes(el.text) do
      if #parts > 0 then parts:insert(pandoc.RawInline("latex", "\\allowbreak{}")) end
      local char = utf8.char(cp)
      parts:insert(el.t == "Code" and pandoc.Code(char, el.attr) or pandoc.Str(char))
    end
    return parts
  end
  return t:walk({Code = wrap, Str = wrap})
end
