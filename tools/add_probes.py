"""Add three passive logic-analyzer connections for Lab 3, preserving backup.
Run at the repository root: python tools/add_probes.py
"""
from pathlib import Path
import json
import shutil
import sys

path = Path('diagram.json')
if not path.is_file():
    sys.exit('ERROR: run this script from the LR1-Heliostat project root.')

data = json.loads(path.read_text(encoding='utf-8-sig'))
parts = {p.get('id'): p for p in data.get('parts', [])}
if parts.get('nucleo', {}).get('type') != 'board-st-nucleo-c031c6':
    sys.exit('ERROR: expected Nucleo STM32C031C6 with id nucleo.')
if parts.get('logic1', {}).get('type') != 'wokwi-logic-analyzer':
    sys.exit('ERROR: expected Wokwi logic analyzer with id logic1.')

connections = data.get('connections')
if not isinstance(connections, list):
    sys.exit('ERROR: diagram.json has no connections list.')

new_pairs = [
    ('nucleo:PA8', 'logic1:D5'),  # Physical MODE button
    ('nucleo:PA6', 'logic1:D6'),  # Firmware response to MODE
    ('nucleo:PA7', 'logic1:D7'),  # Blocking-operation marker
]

# Reject conflicts on the analyzer, and prior use of the probe output pins.
for mcu_pin, analyzer_pin in new_pairs:
    for conn in connections:
        pins = conn[:2]
        if analyzer_pin in pins and mcu_pin not in pins:
            sys.exit(f'ERROR: {analyzer_pin} already connected; inspect diagram manually.')
        if mcu_pin in ('nucleo:PA6', 'nucleo:PA7') and mcu_pin in pins and analyzer_pin not in pins:
            sys.exit(f'ERROR: {mcu_pin} already used; inspect diagram manually.')

added = 0
for mcu_pin, analyzer_pin in new_pairs:
    if not any({mcu_pin, analyzer_pin} == set(c[:2]) for c in connections):
        connections.append([mcu_pin, analyzer_pin, 'green', []])
        added += 1

if added:
    backup = path.with_name('diagram.before-lab3-probes.json')
    if not backup.exists():
        shutil.copy2(path, backup)
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(f'OK: added {added} channels to diagram.json; backup: {backup.name}')
else:
    print('OK: D5, D6, D7 already correctly connected; nothing changed.')
print('D5=PA8 MODE_INPUT; D6=PA6 MODE_RESPONSE; D7=PA7 BLOCK_ACTIVE')
