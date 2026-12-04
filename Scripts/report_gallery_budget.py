"""Report only the conservatory's selected runtime packages after Mac cook."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
cooked = root / 'Saved/Cooked/Mac/HumanFishing/Content/HumanFishing'
assert cooked.exists(), 'Run the Mac cook/package first'
files = []
for file in sorted(cooked.rglob('*')):
    if not file.is_file():
        continue
    rel = file.relative_to(cooked).as_posix()
    if rel.startswith('Gallery/') or rel.startswith('UI/Theme/T_UI_Gallery.'):
        files.append(dict(path=rel, bytes=file.stat().st_size))
assert files, 'Conservatory packages were not cooked'
total = sum(f['bytes'] for f in files)
result = dict(date='2026-12-03', cooked_bytes=total,
              cooked_MiB=round(total / 2**20, 3), runtime_texture_max=1024,
              current_Content_MiB=round(sum(f.stat().st_size for f in
                  (root / 'Content').rglob('*') if f.is_file()) / 2**20, 3),
              files=files)
(root / 'docs/gallery-resource-budget.json').write_text(json.dumps(result, indent=2))
print(json.dumps({k: v for k, v in result.items() if k != 'files'}, indent=2))
