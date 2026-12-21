"""Tests for the silent comparison, independent of UE on the developer PC."""
import csv
from pathlib import Path
import runpy
import tempfile
import unittest

probe = runpy.run_path(str(Path(__file__).with_name('Test-Hitches.py')))

def sample():
    return """-NoSound -PrilivReview
MENU play host=1 teams=0 bots=7
t.MaxFPS = "240"
r.VSync = "0"
r.ScreenPercentage = "100"
r.DynamicRes.OperationMode = "0"
r.pso.evictiontime = "60"
REVIEW worst period=1 step=7072 ms=18
REVIEW server period=1 steps=7200 seats=8 shards=24
""" + ''.join('WHITE_STATS period=1 1920x1080 ' + name +
              ' samples=28600 total=120000 mean=4.2 p99=5 worst=18\n'
              for name in ('frame','gpu','draw','game','drawcalls'))

def parse(log):
    return probe['report'](log,240,1,60,'default')['periods'][0]

class HitchProbe(unittest.TestCase):
    def test_tail_is_never_imputed(self):
        self.assertNotIn('tail',parse(sample()))
        tail = 'REVIEW tail period=1 p999=6.9 over12_5=2 over25=0 over50=0\n'
        self.assertEqual(parse(sample()+tail)['tail']['over12_5'],2)
        for extra in (tail+tail,tail.replace('6.9','4.1'),tail.replace('over50=0','over50=1')):
            with self.assertRaises(RuntimeError):
                parse(sample()+extra)

    def test_incomplete_or_unmatched_runs(self):
        for key in ('-NoSound','bots=7','shards=24','steps=7200','1920x1080','240','total=120000'):
            with self.assertRaises((RuntimeError,KeyError),msg=key):
                parse(sample().replace(key,''))
        for extra in ('SOUND stereo start','-ExecCmds=r.AllowOcclusionQueries 0','FFA reconnect'):
            with self.assertRaises(RuntimeError):
                parse(sample()+extra)

    def test_count_full_csv_and_reject_short_capture(self):
        with tempfile.TemporaryDirectory() as temp:
            path=Path(temp)/'user/Saved/Profiling/CSV'
            path.mkdir(parents=True)
            with (path/'test.csv').open('w',newline='') as stream:
                writer=csv.writer(stream)
                writer.writerow(['EVENTS','PSO/PSOMisses'])
                writer.writerows([['','1']]*2999)
                stream.flush()
                with self.assertRaises(RuntimeError):
                    probe['pso_counts'](Path(temp))
                writer.writerow(['','4'])
                writer.writerow(['EVENTS','PSO/PSOMisses','NewColumn'])
            self.assertEqual(probe['pso_counts'](Path(temp))['every_600'],[600]*4+[603])

    def test_exported_track_alignment(self):
        log = """[2026.01.01-23.59.59:000][  0]Engine is initialized.
[2026.01.02-00.00.07:000][ 80]LogTemp: Display: REVIEW view step=1 segment=1100
[2026.01.02-00.02.07:000][280]LogTemp: Display: REVIEW worst period=1 step=200"""
        with tempfile.TemporaryDirectory() as temp:
            path=Path(temp)/'ticks.csv'
            with path.open('w',newline='') as stream:
                writer=csv.writer(stream)
                writer.writerow(['ThreadName','TimerId','StartTime','Duration'])
                writer.writerows(['Game Frames',i,i/10,.1] for i in range(1290))
            data=[dict(period=1,frame=dict(samples=1200))]
            series=probe['trace_times'](path,log,data)
            self.assertEqual(series['120'],100)
            self.assertEqual(data[0]['insights']['over50'],1200)
            with self.assertRaises(RuntimeError):
                probe['trace_times'](path,log.replace('[280]','[281]'),data)
