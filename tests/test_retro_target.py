from pathlib import Path
import os,subprocess,unittest
R=Path(__file__).resolve().parents[1]
class RetroTarget(unittest.TestCase):
 def test_real_layout_scaler_input(self):
  out=Path(os.environ['CYM_TEST_OUT'])/'retro-target';out.mkdir(parents=True,exist_ok=True)
  p=subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I'+str(R/'ESP32C5/main'),str(R/'tests/retro/target_layout_cases.c'),str(R/'ESP32C5/main/retro_target_layout.c'),'-o',str(out/'layout')],capture_output=True,text=True);self.assertEqual(p.returncode,0,p.stdout+p.stderr)
  p=subprocess.run([str(out/'layout')],capture_output=True,text=True);self.assertEqual(p.returncode,0,p.stdout+p.stderr)
 def test_production_path_wiring(self):
  m=(R/'ESP32C5/main/main.c').read_text(); t=(R/'ESP32C5/main/retro_target.c').read_text()
  self.assertIn('retro_target_boot',m);self.assertIn('retro_target_touch_snapshot',m)
  self.assertIn('cym_messenger_game_blocked()',m)
  self.assertIn('retro_session_tick',t);self.assertIn('retro_library_list',t);self.assertIn('doom_audio_write',t)
  self.assertIn('eTaskGetState(job)==eSuspended',t);self.assertNotIn('vTaskDelete(NULL)',t)

 def test_chat_admission_real_helper(self):
  text=(R/'ESP32C5/main/cym_messenger.c').read_text()
  marker='bool cym_messenger_game_blocked(void)'
  self.assertIn(marker,text)
  a=text.index(marker);b=text.index('{',a);i=b+1;depth=1
  while depth:
   depth+=(text[i]=='{')-(text[i]=='}');i+=1
  fn=text[a:i]
  out=Path(os.environ['CYM_TEST_OUT'])/'retro-chat';out.mkdir(parents=True,exist_ok=True)
  code='#include <stdbool.h>\n#include <assert.h>\n#define portENTER_CRITICAL(x) ((void)(x))\n#define portEXIT_CRITICAL(x) ((void)(x))\nstatic int mux,worker_task,launching,key_busy,key_ready;static void*ctl;static struct {bool tx_queued; unsigned count,view_count;} data,*context;\n'+fn+'\nint main(void){assert(!cym_messenger_game_blocked());ctl=&data;context=&data;assert(!cym_messenger_game_blocked());worker_task=1;assert(cym_messenger_game_blocked());worker_task=0;launching=1;assert(cym_messenger_game_blocked());launching=0;key_busy=1;assert(cym_messenger_game_blocked());key_busy=0;key_ready=1;assert(cym_messenger_game_blocked());key_ready=0;data.tx_queued=1;assert(cym_messenger_game_blocked());data.tx_queued=0;data.count=1;assert(cym_messenger_game_blocked());data.count=0;data.view_count=1;assert(cym_messenger_game_blocked());return 0;}\n'
  (out/'cases.c').write_text(code)
  p=subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror',str(out/'cases.c'),'-o',str(out/'cases')],capture_output=True,text=True);self.assertEqual(p.returncode,0,p.stdout+p.stderr)
  self.assertEqual(subprocess.run([str(out/'cases')]).returncode,0)
