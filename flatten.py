"""Stack the pages of a Chromium PDF on Windows when pdfjam is unavailable."""
import sys
import pymupdf

with pymupdf.open(sys.argv[1]) as source, pymupdf.open() as result:
    page = result.new_page(width=max(p.rect.width for p in source),
                           height=sum(p.rect.height for p in source))
    y = 0
    for original in source:
        target = original.rect + (0, y, 0, y)
        page.show_pdf_page(target, source, original.number)
        for link in original.get_links():
            if link["kind"] == pymupdf.LINK_URI:
                page.insert_link({"kind": pymupdf.LINK_URI, "uri": link["uri"],
                                  "from": link["from"] + (0, y, 0, y)})
        y += original.rect.height
    result.save(sys.argv[2], deflate=True)
