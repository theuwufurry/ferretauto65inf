// Host-side logic test: fake ADC values, check HID output (keymap, Fn layer, right-half detect)
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#include "keyboard.h"
#include "hid.h"
#include "tusb.h"
#include "usb_descriptors.h"
extern struct key keyboard_keys[ADC_CHANNEL_COUNT][AMUX_CHANNEL_COUNT];
extern struct user_config keyboard_user_config;
static uint32_t now_ms=0; static uint8_t cur_mux=0, cur_adc=0; static uint8_t right_conn=0;
static uint16_t adcval[ADC_CHANNEL_COUNT][AMUX_CHANNEL_COUNT];
uint8_t last_mods; uint8_t last_keys[6]; uint16_t last_cc; int reports=0;
// keyboard_* hooks
void keyboard_read_config(){ memcpy(&keyboard_user_config,&keyboard_default_user_config,sizeof keyboard_user_config);}
uint8_t keyboard_write_config(uint8_t*b,uint16_t o,uint16_t s){return 1;}
void keyboard_select_amux(uint8_t c){cur_mux=c;}
void keyboard_select_adc(uint8_t c){cur_adc=c;}
uint16_t keyboard_read_adc(){ return adcval[cur_adc][cur_mux]; }
void keyboard_close_adc(){}
uint32_t keyboard_get_time(){return now_ms;}
uint8_t keyboard_is_right_half_connected(){return right_conn;}
void keyboard_mux_settle(){}
// tinyusb stubs
bool tud_rhport_init(uint8_t r, const tusb_rhport_init_t* i){return true;}
uint8_t const desc_ms_os_20[0xB2]={0};
void tud_task_ext(uint32_t t,bool i){}
bool tud_hid_n_ready(uint8_t i){return true;} bool tud_suspended(void){return false;} bool tud_remote_wakeup(void){return true;}
bool tud_hid_n_report(uint8_t i,uint8_t id,void const*r,uint16_t l){ if(id==REPORT_ID_CONSUMER_CONTROL){memcpy(&last_cc,r,2);} reports++; return true;}
bool tud_hid_n_keyboard_report(uint8_t i,uint8_t id,uint8_t m,const uint8_t k[6]){last_mods=m;memcpy(last_keys,k,6);reports++;return true;}
bool tud_control_xfer(uint8_t r,tusb_control_request_t const*q,void*b,uint16_t l){return true;}
bool tud_control_status(uint8_t r,tusb_control_request_t const*q){return true;}
static void run(int ms){ for(int i=0;i<ms;i++){ now_ms++; keyboard_task(); hid_task(); hid_task(); } }
static void setall(uint16_t v){ for(int a=0;a<ADC_CHANNEL_COUNT;a++)for(int m=0;m<AMUX_CHANNEL_COUNT;m++)adcval[a][m]=v; }
static void key(int r,int c,int down){ adcval[channels_by_row_col[r][c][0]][channels_by_row_col[r][c][1]] = down?1200:1800; }
static int has(uint8_t kc){for(int i=0;i<6;i++)if(last_keys[i]==kc)return 1;return 0;}
#define CHECK(x) do{ if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);fails++;} else printf("ok: %s\n",#x);}while(0)
extern uint32_t keyboard_spam_guard_trips;
static int anykey(){ for(int i=0;i<6;i++) if(last_keys[i]) return 1; return last_mods!=0; }
int main(){ int fails=0;
 setall(1800); keyboard_init_keys(); run(200);
 // left key: Q (r1c1)
 key(1,1,1); run(30); CHECK(has(HID_KEY_Q)); key(1,1,0); run(30); CHECK(!has(HID_KEY_Q));
 // top-left = Esc
 key(0,0,1); run(30); CHECK(has(HID_KEY_ESCAPE)); key(0,0,0); run(30);
 // right half not connected: P (r1c10) ignored
 key(1,10,1); run(30); CHECK(!has(HID_KEY_P)); key(1,10,0);
 right_conn=1; run(300);
 key(1,10,1); run(30); CHECK(has(HID_KEY_P)); key(1,10,0); run(30); CHECK(!has(HID_KEY_P));
 // Fn + 1 = F1, Fn + Esc = grave; release Fn before key -> F1 still released properly
 key(4,7,1); run(30); key(0,1,1); run(30); CHECK(has(HID_KEY_F1)); CHECK(!has(HID_KEY_1));
 key(4,7,0); run(30); CHECK(has(HID_KEY_F1)); key(0,1,0); run(30); CHECK(!has(HID_KEY_F1));
 key(4,7,1); run(30); key(0,0,1); run(30); CHECK(has(HID_KEY_GRAVE)); key(0,0,0); key(4,7,0); run(30); CHECK(!has(HID_KEY_GRAVE));
 // Fn + up arrow = volume up (consumer)
 key(4,7,1); run(30); key(3,12,1); run(30); CHECK(last_cc==HID_USAGE_CONSUMER_VOLUME_INCREMENT); key(3,12,0); run(30); CHECK(last_cc==0); key(4,7,0); run(30);
 // modifier: left shift
 key(3,0,1); run(30); CHECK(last_mods&0x02); key(3,0,0); run(30); CHECK(!(last_mods&0x02));
 // unplug right half while holding P -> released
 key(1,10,1); run(30); CHECK(has(HID_KEY_P)); right_conn=0; run(100); CHECK(!has(HID_KEY_P)); key(1,10,0);
 // every mapped key produces its base keycode
 right_conn=1; run(300); int bad=0;
 for(int r=0;r<MATRIX_ROWS;r++)for(int c=0;c<MATRIX_COLS;c++){ if(channels_by_row_col[r][c][0]==XXXX)continue;
   uint16_t kc=keyboard_default_user_config.keymaps[0][r][c]; if(kc==KC_FN)continue;
   key(r,c,1); run(30); int ok = (kc>=0xE0&&kc<=0xE7)? (last_mods!=0) : has((uint8_t)kc); if(!ok){printf("key r%dc%d kc=%02x not seen\n",r,c,kc);bad++;} key(r,c,0); run(30);}
 CHECK(bad==0);
 // --- spam guard ---
 int max_seen=0;
 // 1) whole board glitches at once (finger on the Black Pill): nothing may stay pressed
 uint32_t trips0=keyboard_spam_guard_trips;
 setall(1200);
 for(int i=0;i<200;i++){ run(1); int n=0; for(int k=0;k<6;k++) if(last_keys[k]) n++; if(n>max_seen) max_seen=n; }
 CHECK(keyboard_spam_guard_trips>trips0); CHECK(!anykey());
 printf("glitch: at most %d keys leaked, guard trips %u\n", max_seen, keyboard_spam_guard_trips-trips0);
 // back to rest -> keyboard works again
 setall(1800); run(500);
 key(1,1,1); run(30); CHECK(has(HID_KEY_Q)); key(1,1,0); run(30); CHECK(!has(HID_KEY_Q));
 // 2) a real 5-key chord still works (below the threshold)
 trips0=keyboard_spam_guard_trips;
 key(1,1,1); key(1,2,1); key(1,3,1); key(1,4,1); key(3,0,1); run(30);
 CHECK(has(HID_KEY_Q)&&has(HID_KEY_W)&&has(HID_KEY_E)&&has(HID_KEY_R)&&(last_mods&0x02));
 CHECK(keyboard_spam_guard_trips==trips0);
 key(1,1,0); key(1,2,0); key(1,3,0); key(1,4,0); key(3,0,0); run(30); CHECK(!anykey());
 // 3) fast typing, one key every 8 ms, 20 keys: no trip
 trips0=keyboard_spam_guard_trips;
 for(int c=1;c<=10;c++){ key(2,c,1); run(8); key(2,c,0); run(8); }
 for(int c=1;c<=10;c++){ key(1,c,1); run(8); key(1,c,0); run(8); }
 run(50); CHECK(keyboard_spam_guard_trips==trips0); CHECK(!anykey());
 // 4) readings stuck low for a long time -> re-calibrates, no stuck keys, then works again
 setall(1200); run(3000); CHECK(!anykey());
 setall(1800); run(600);
 key(1,1,1); run(30); CHECK(has(HID_KEY_Q)); key(1,1,0); run(30); CHECK(!has(HID_KEY_Q));
 printf("%s (%d fails)\n",fails?"FAILED":"ALL PASSED",fails); return fails; }
