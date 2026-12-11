#!/usr/bin/env python3
"""Create twenty SVG icons and merge demo collections without replacing existing files."""
import argparse
import json
import os
from pathlib import Path
import tempfile

SHAPES = [
    ('Солнце', '<circle cx="48" cy="48" r="16"/><path d="M48 15v9m0 48v9M15 48h9m48 0h9M25 25l7 7m32 32 7 7M25 71l7-7m32-32 7-7"/>'),
    ('Луна', '<path d="M64 20a29 29 0 1 0 12 47A30 30 0 0 1 64 20Z"/>'),
    ('Облако', '<path d="M28 68a16 16 0 1 1 1-32 22 22 0 0 1 42 3 15 15 0 0 1-1 29Z"/>'),
    ('Гора', '<path d="m15 75 28-52 14 26 10-17 17 43ZM34 40l9 6 8-8"/>'),
    ('Лист', '<path d="M23 72C13 32 48 16 77 19c3 36-16 62-54 53Zm0 0 39-38"/>'),
    ('Папка', '<path d="M17 31h25l8 9h29v35H17Zm0 9V24h24l8 7h30v9"/>'),
    ('Документ', '<path d="M28 17h27l16 17v45H28Zm27 0v18h16M38 47h23M38 59h23M38 70h15"/>'),
    ('Календарь', '<rect x="19" y="26" width="58" height="52" rx="5"/><path d="M19 41h58M33 18v16m30-16v16M31 53h8m10 0h8m10 0h1M31 65h8m10 0h8"/>'),
    ('Часы', '<circle cx="48" cy="48" r="29"/><path d="M48 28v22l16 10"/>'),
    ('Письмо', '<rect x="16" y="27" width="64" height="44" rx="5"/><path d="m18 29 30 24 30-24M18 69l20-23m40 23L58 46"/>'),
    ('Музыка', '<path d="M39 68V28l32-8v40M39 39l32-8"/><ellipse cx="29" cy="69" rx="10" ry="8"/><ellipse cx="61" cy="61" rx="10" ry="8"/>'),
    ('Камера', '<path d="M16 34h17l6-12h19l6 12h16v40H16Z"/><circle cx="48" cy="53" r="14"/>'),
    ('Кино', '<rect x="17" y="20" width="62" height="57" rx="4"/><path d="M17 34h62M30 20l10 14m8-14 10 14m8-14 10 14m-35 9 19 10-19 11Z"/>'),
    ('Игра', '<path d="M30 33h36c12 0 19 35 9 39-5 2-13-10-16-10H37c-3 0-11 12-16 10-10-4-3-39 9-39Z"/><path d="M32 42v15m-7-8h14M61 44h1m8 10h1"/>'),
    ('Книга', '<path d="M48 28c-12-8-24-8-31-4v48c10-4 22-4 31 3 9-7 21-7 31-3V24c-7-4-19-4-31 4Zm0 0v47"/>'),
    ('Ракета', '<path d="M36 59c-2-26 20-39 38-38 1 18-12 40-38 38Zm0-16-15 7v18l15-9 9 15 13-16M29 69l-9 9"/><circle cx="58" cy="37" r="6"/>'),
    ('Сердце', '<path d="M48 75 22 51C2 29 31 10 48 31c17-21 46-2 26 20Z"/>'),
    ('Звезда', '<path d="m48 16 10 21 24 3-17 17 4 24-21-11-21 11 4-24-17-17 24-3Z"/>'),
    ('Кофе', '<path d="M23 37h39v24a19 19 0 0 1-39 0Zm39 3h6a11 11 0 0 1 0 22h-6M17 81h57M32 18v10m13-13v13m13-10v10"/>'),
    ('Дом', '<path d="m15 45 33-28 33 28M25 39v40h46V39M41 79V56h15v23"/>'),
]


def generate(directory):
    directory.mkdir(parents=True, exist_ok=True)
    icons = directory / 'custom-icons'
    icons.mkdir(exist_ok=True)
    path = directory / 'collections.json'
    data = json.loads(path.read_text()) if path.exists() else {'version': 1, 'collections': []}
    if data.get('version') != 1 or not isinstance(data.get('collections'), list):
        raise ValueError('Unsupported collections.json; no files were changed')
    colors = ['#e6a23c', '#8b7cf6', '#4aa8dc', '#49ad89', '#de7c9c']
    files = []
    for i, (name, shape) in enumerate(SHAPES):
        filename = f'Тест-{i + 1:02d}-{name}.svg'
        files.append(filename)
        svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="96" height="96" viewBox="0 0 96 96">'
               f'<rect x="2" y="2" width="92" height="92" rx="20" fill="{colors[i // 4]}"/>'
               f'<g fill="none" stroke="white" stroke-width="4" stroke-linecap="round" stroke-linejoin="round">{shape}</g></svg>')
        if not (icons / filename).exists():
            (icons / filename).write_text(svg)
    groups = {'Избранные': [files[i] for i in [0, 5, 10, 15, 16, 17]],
              'Природа': files[:5], 'Работа': files[5:10] + [files[14], files[18]],
              'Досуг': files[10:15] + [files[16], files[18]], 'Личное': files[15:]}
    for name, members in groups.items():
        entry = next((item for item in data['collections'] if item['name'] == name), None)
        if entry is None:
            entry = {'name': name, 'icons': []}
            data['collections'].append(entry)
        entry['icons'] = list(dict.fromkeys(entry['icons'] + members))
    fd, temporary = tempfile.mkstemp(dir=directory, prefix='collections-', suffix='.tmp')
    try:
        with os.fdopen(fd, 'w') as output:
            json.dump(data, output, ensure_ascii=False, indent=2)
            output.write('\n')
        os.replace(temporary, path)
    finally:
        if os.path.exists(temporary):
            os.unlink(temporary)
    print(f'20 demo icons and 5 collections ready in {directory}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--directory', type=Path, default=Path(__file__).resolve().parents[1] / 'build/debug')
    generate(parser.parse_args().directory)
