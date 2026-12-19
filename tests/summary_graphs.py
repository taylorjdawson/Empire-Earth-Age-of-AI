"""Compare native post-game operations with the paired UGraph implementation."""
import os
from pathlib import Path
import subprocess
import tempfile

engine = Path(os.environ['OPENEE64'])
api = Path(__file__).resolve().parents[1] / 'openee64/api'
source = (api / 'summary.cpp').read_text()
graphs = (engine / 'src/Low-Level Engine/Utilities/UGraph.cpp').read_text()
host = engine / 'src/Empire Earth'
line = (host / 'User Interface Thread/EEUIPGSLineGraph.cpp').read_text()
summary = (host / 'UI Events/EEUIEPostGameSummaryEvents.cpp').read_text()
labels = (api / 'gen/next.h').read_text()
for name, tag, unit in [('EEAppendSummaryPoint', 'append', line), ('EEPruneSummary', 'prune', summary),
                        ('EECombineSummary', 'combine', summary)]:
    assert unit.count(name + '(') == 2 and 'EE_OVERRIDABLE(presentation)\nvoid ' + name in unit
    label, = (row for row in labels.splitlines() if row.startswith('#define AGE_NEXT_summary_' + tag + ' '))
    assert name in label and label.endswith('$next"')
with tempfile.TemporaryDirectory() as folder:
    work = Path(folder)
    (work / 'stock.inc').write_text(graphs[graphs.index('class UUGraphSeriesDataPointSorter'):])
    # Use recording functions for the three next labels. Execute the actual adapter bodies.
    (work / 'candidate.inc').write_text(source[source.index('static bool sSummaryEnabled'):source.index('using SummaryPoint')]
                                        + source[source.index('// over: EEAppendSummaryPoint'):source.rindex('#endif')])
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', engine / 'include', '-I', work, Path(__file__).with_suffix('.cpp'), '-o', work / 'graphs'],
                   check=True)
    subprocess.run([work / 'graphs'], check=True)
