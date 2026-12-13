#!/usr/bin/env python3
"""Build the three quarter-turn symmetric native layouts from one sector each."""
import json
from pathlib import Path

MAPS = Path(__file__).resolve().parents[1] / 'data' / 'maps'


def arena(name, boxes, props, hills):
    layout = dict(version=1, id=name.lower().replace(' ', '-'), name=name.upper(),
                  size=[24, 24], obstacles=[], spawns=[], props=[])
    for i, (x, y) in enumerate([(4, 4), (20, 20), (20, 4), (4, 20)]):
        layout['spawns'].append(dict(id=i, x=x, y=y))
    for _ in range(4):
        for x, y, w, h in boxes:
            layout['obstacles'].append(dict(id=len(layout['obstacles']) + 1,
                                            x=x, y=y, width=w, height=h))
        for x, y, kind in props:
            layout['props'].append(dict(id=len(layout['props']) + 3, x=x, y=y, kind=kind))
        boxes = [(24 - y - h, x, h, w) for x, y, w, h in boxes]
        props = [(24 - y, x, kind) for x, y, kind in props]
    layout['hill_points'] = [dict(x=x, y=y) for x, y in hills]
    (MAPS / (layout['id'] + '.json')).write_text(json.dumps(layout, indent=2) + '\n')


arena('Candy Cane Village', [(7, 3, 3, 3), (6, 9, 2, 3)],
      [(4, 8, 'bulbed-tree'), (10, 7.5, 'tree')],
      [(12, 12), (12, 2.5), (21.5, 12), (12, 21.5), (2.5, 12)])
arena('Frozen Harbor', [(10, 3, 4, 1), (7, 10, 1, 1)], [(6, 3, 'tree')],
      [(12, 12), (7, 7), (17, 7), (17, 17), (7, 17)])
arena('Workshop Yard', [(10, 7, 4, 1), (5, 8, 2, 2)], [(12, 4, 'bulbed-tree')],
      [(12, 12)])
