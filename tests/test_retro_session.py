# SPDX-License-Identifier: MIT
from pathlib import Path
import os, subprocess, unittest
ROOT=Path(__file__).resolve().parents[1]
class RetroSession(unittest.TestCase):
 def test_actual_session_ownership(self):
  out=Path(os.environ.get("CYM_TEST_OUT",str(ROOT/".hermes/retro")))/"retro-session";out.mkdir(parents=True,exist_ok=True)
  fixture=out/"cym-test.gb";subprocess.run(["python3","-B",str(ROOT/"tests/retro/make_cartridge.py"),str(fixture)],check=True)
  comp=ROOT/"ESP32C5/components/cym_retro"
  cmd=["cc","-std=c11","-O1","-g","-Wall","-Wextra","-fsanitize=address,undefined","-DMINIGB_APU_AUDIO_FORMAT_S16SYS","-DAUDIO_SAMPLE_RATE=22050","-I"+str(comp/"include"),"-I"+str(comp/"vendor"),str(ROOT/"tests/retro/session_cases.c"),str(comp/"retro_session.c"),str(comp/"retro_core.c"),str(comp/"vendor/minigb_apu.c"),"-o",str(out/"cases")]
  r=subprocess.run(cmd,capture_output=True,text=True);(out/"compile.log").write_text(r.stdout+r.stderr);self.assertEqual(r.returncode,0,r.stdout+r.stderr)
  r=subprocess.run([str(out/"cases"),str(fixture)],capture_output=True,text=True);(out/"runtime.log").write_text(r.stdout+r.stderr);self.assertEqual(r.returncode,0,r.stdout+r.stderr);print(r.stdout)
