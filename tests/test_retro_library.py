# SPDX-License-Identifier: MIT
from pathlib import Path
import os, subprocess, unittest, importlib.util
ROOT=Path(__file__).resolve().parents[1]
class RetroLibrary(unittest.TestCase):
 def test_actual_confined_library(self):
  out=Path(os.environ.get("CYM_TEST_OUT",str(ROOT/".hermes/retro")))/"retro-library";out.mkdir(parents=True,exist_ok=True)
  root=out/"gb";root.mkdir(exist_ok=True)
  spec=importlib.util.spec_from_file_location("cartridge",ROOT/"tests/retro/make_cartridge.py");mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod);rom=mod.cartridge()
  # Eight valid and two malformed regular .gb entries; browser is not validator.
  for i in range(8):(root/(str(i)+".gb")).write_bytes(rom)
  (root/"bad.gb").write_bytes(rom[:100]);(root/"unsupported.gb").write_bytes(bytes(32768));(root/"directory.gb").mkdir(exist_ok=True)
  outside=out/"outside.gb";outside.write_bytes(rom)
  if not (root/"linked.gb").exists():(root/"linked.gb").symlink_to(outside)
  comp=ROOT/"ESP32C5/components/cym_retro"
  cmd=["cc","-std=c11","-D_XOPEN_SOURCE=700","-O1","-g","-Wall","-Wextra","-fsanitize=address,undefined","-DMINIGB_APU_AUDIO_FORMAT_S16SYS","-DAUDIO_SAMPLE_RATE=22050","-I"+str(comp/"include"),"-I"+str(comp/"vendor"),str(ROOT/"tests/retro/library_cases.c"),str(comp/"retro_library.c"),str(comp/"retro_core.c"),str(comp/"vendor/minigb_apu.c"),"-o",str(out/"cases")]
  r=subprocess.run(cmd,capture_output=True,text=True);(out/"compile.log").write_text(r.stdout+r.stderr);self.assertEqual(r.returncode,0,r.stdout+r.stderr)
  r=subprocess.run([str(out/"cases"),str(root)],capture_output=True,text=True);(out/"runtime.log").write_text(r.stdout+r.stderr);self.assertEqual(r.returncode,0,r.stdout+r.stderr);print(r.stdout)
