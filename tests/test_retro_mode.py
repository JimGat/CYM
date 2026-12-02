from pathlib import Path
import os, subprocess, unittest
R=Path(__file__).resolve().parents[1]
class RetroMode(unittest.TestCase):
 def test_production_mode_and_selection(self):
  out=Path(os.environ['CYM_TEST_OUT'])/'retro-mode';out.mkdir(parents=True,exist_ok=True)
  src=R/'tests/retro/mode_cases.c'
  cmd=['cc','-std=c11','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I'+str(R/'ESP32C5/components/cym_doom/include'),str(src),str(R/'ESP32C5/components/cym_doom/game_mode.c'),'-o',str(out/'cases')]
  p=subprocess.run(cmd,capture_output=True,text=True);self.assertEqual(p.returncode,0,p.stdout+p.stderr)
  p=subprocess.run([str(out/'cases')],capture_output=True,text=True);self.assertEqual(p.returncode,0,p.stdout+p.stderr)
