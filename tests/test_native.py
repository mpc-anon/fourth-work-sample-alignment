import os,tempfile,unittest
from contextlib import contextmanager
from pathlib import Path
from alignbench.run import run_case
@contextmanager
def records(name):
 root=os.environ.get('ALIGN_TEST_RECORDS')
 if root:
  directory=Path(root)/name;directory.mkdir(parents=True,exist_ok=False)
  yield directory
 else:
  with tempfile.TemporaryDirectory() as directory:yield Path(directory)
@unittest.skipUnless(Path(os.environ.get('ALIGN_BINARY','/opt/align-build/align_native')).is_file(),'native binary unavailable')
class NativeTests(unittest.TestCase):
 def test_multi_party_boundaries(self):
  with records('boundaries') as d:
   for m in (3,4,5):
    for case in ('partial','identical','disjoint','empty_first','empty_pivot','empty_last','all_empty','unequal','no_common_prefix'):
     for mode in ('intersection','difference'):
      with self.subTest(m=m,case=case,mode=mode):run_case(Path(d)/f'{m}-{case}-{mode}',m,8,3,mode,case,threads=2)
 def test_chunking(self):
  with records('chunking') as d:
   for mode in ('intersection','difference'):run_case(Path(d)/mode,4,17,5,mode,cap=10)
