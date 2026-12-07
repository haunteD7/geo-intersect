"""Render page previews and validate basic report invariants."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path('build/report_deps').resolve()))
import pymupdf
from docx import Document

root = Path(__file__).resolve().parents[1]
report = root / 'report'
pdf = pymupdf.open(next(report.glob('*.pdf')))
out = root / 'build' / 'report_preview'
out.mkdir(exist_ok=True)
text = '\n'.join(page.get_text() for page in pdf)
assert text.count('[МЕСТО ДЛЯ СКРИНШОТА:') == 5
assert not any(len(page.get_text().strip()) < 25 for page in pdf), 'Empty page'
assert 'ВВЕДЕНИЕ' in text and 'ЗАКЛЮЧЕНИЕ' in text
assert 'ПРИЛОЖЕНИЕ А.' in text
for i, page in enumerate(pdf):
    # Footers may lie below the text area, but no visible text may be clipped.
    for block in page.get_text('dict')['blocks']:
        if block['type'] != 0:
            continue
        for line in block['lines']:
            for span in line['spans']:
                x0, y0, x1, y1 = span['bbox']
                assert x0 >= 0 and y0 >= 0 and x1 <= page.rect.width + 1 and y1 <= page.rect.height + 1, (i + 1, span)
    page.get_pixmap(matrix=pymupdf.Matrix(.9, .9)).save(str(out / f'page-{i+1:02}.png'))
for start in range(0, len(pdf), 16):
    sheet = pymupdf.open()
    canvas = sheet.new_page(width=1000, height=1416)
    for j in range(min(16, len(pdf) - start)):
        col, row = j % 4, j // 4
        rect = pymupdf.Rect(col * 250 + 3, row * 354 + 3, (col + 1) * 250 - 3, (row + 1) * 354 - 3)
        canvas.show_pdf_page(rect, pdf, start + j)
    canvas.get_pixmap().save(str(out / f'sheet-{start//16+1}.png'))
    sheet.close()
doc = Document(next(report.glob('*.docx')))
sec = doc.sections[0]
assert abs(sec.page_width.mm - 210) < .1
assert abs(sec.page_height.mm - 297) < .1
for value, target in [(sec.left_margin.mm,30), (sec.right_margin.mm,15), (sec.top_margin.mm,20), (sec.bottom_margin.mm,20)]:
    assert abs(value-target)<.1
assert doc.styles['Normal'].font.name == 'Times New Roman'
assert doc.styles['Normal'].font.size.pt == 14
print(f'REPORT_OK pages={len(pdf)} placeholders=5 A4 margins=30/15/20/20 font=TNR14')
print('Contact sheets and full-page previews are in build/report_preview')
