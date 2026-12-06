#include <c64.h>
#include <string.h>
#include <stdlib.h>

#define SPRITE_PTRS ((unsigned char*)0x07F8)
#define SCREEN_RAM  ((unsigned char*)0x0400)
#define COLOR_RAM   ((unsigned char*)0xD800)

// Linker-safe sprite buffer (7 sprites * 64 bytes + 64 bytes alignment padding = 512 bytes)
unsigned char sprite_pool[512];

#define MAX_MISSILES 4  // Sprites 2, 3, 4, 5
#define ENEMY_MAX_HP 5  // 5 hits for regular enemies
#define BOSS_MAX_HP  15 // 15 hits for Mega Rocketos (Levels 5, 10, 15, 20, 25, 30)
#define MAX_LEVELS   30 // 30 levels total
#define NUM_STARS    24 // 14 distant stars + 10 close stars

// SID NTSC Frequency Values
#define NOTE_F3 0x12D0
#define NOTE_G3 0x151F
#define NOTE_A3 0x17B5
#define NOTE_B3 0x1A9D
#define NOTE_C4 0x1C32
#define NOTE_E4 0x2386
#define NOTE_F4 0x25A1
#define NOTE_G4 0x2A3E
#define NOTE_A4 0x2F6B
#define NOTE_B4 0x353A
#define NOTE_C5 0x3864
#define NOTE_E5 0x470C
#define NOTE_G5 0x547C
#define NOTE_OFF 0x0000

#define DRM_OFF   0
#define DRM_KICK  1
#define DRM_SNARE 2
#define DRM_HIHAT 3

// Main Theme (16 Steps)
// Voice 1: C E G C E G C E G C E G C E G C
const unsigned int theme_v1[16] = {
    NOTE_C4, NOTE_E4, NOTE_G4, NOTE_C5,
    NOTE_E5, NOTE_G5, NOTE_C4, NOTE_E4,
    NOTE_G4, NOTE_C5, NOTE_E5, NOTE_G5,
    NOTE_C4, NOTE_E4, NOTE_G4, NOTE_C5
};

// Voice 2: F A C F A C F C A F C A F A C F
const unsigned int theme_v2[16] = {
    NOTE_F3, NOTE_A3, NOTE_C4, NOTE_F4,
    NOTE_A4, NOTE_C5, NOTE_F4, NOTE_C4,
    NOTE_A3, NOTE_F3, NOTE_C4, NOTE_A3,
    NOTE_F3, NOTE_A3, NOTE_C4, NOTE_F4
};

// Voice 3: kick off hihat off snare off kick kick hihat kick snare off hihat
const unsigned char theme_v3[16] = {
    DRM_KICK,  DRM_OFF,   DRM_HIHAT, DRM_OFF,
    DRM_SNARE, DRM_OFF,   DRM_KICK,  DRM_KICK,
    DRM_HIHAT, DRM_KICK,  DRM_SNARE, DRM_OFF,
    DRM_HIHAT, DRM_OFF,   DRM_OFF,   DRM_OFF
};

// Game Over Jingle (16 Steps): c c c b b b a a a g g g f f f off
const unsigned int gameover_v1[16] = {
    NOTE_C5, NOTE_C5, NOTE_C5,
    NOTE_B4, NOTE_B4, NOTE_B4,
    NOTE_A4, NOTE_A4, NOTE_A4,
    NOTE_G4, NOTE_G4, NOTE_G4,
    NOTE_F4, NOTE_F4, NOTE_F4,
    NOTE_OFF
};

const unsigned char wave_colors[8] = {5, 3, 14, 4, 10, 7, 13, 1};

// 24x21 Sprite Bitmaps (63 bytes + 1 padding byte)
const unsigned char ship_bitmap[64] = {
    0x00,0x18,0x00, 0x00,0x18,0x00, 0x00,0x3C,0x00,
    0x00,0x3C,0x00, 0x00,0x7E,0x00, 0x00,0x7E,0x00,
    0x00,0xFF,0x00, 0x01,0xFF,0x80, 0x03,0xDB,0xC0,
    0x07,0x99,0xE0, 0x0F,0x18,0xF0, 0x1E,0x18,0x78,
    0x3C,0x3C,0x3C, 0x78,0x7E,0x1E, 0xF0,0xFF,0x0F,
    0xE0,0xE7,0x07, 0xC0,0x42,0x03, 0x00,0x00,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00, 0
};

const unsigned char enemy_bitmap[64] = {
    0x00,0x00,0x00, 0x00,0x7E,0x00, 0x03,0xFF,0xC0,
    0x0F,0xFF,0xF0, 0x1F,0xDB,0xF8, 0x3F,0x99,0xFC,
    0x7F,0xFF,0xFE, 0xFF,0xFF,0xFF, 0xFF,0x66,0xFF,
    0x7E,0x00,0x7E, 0x3C,0x3C,0x3C, 0x18,0x7E,0x18,
    0x30,0x42,0x0C, 0x60,0x00,0x06, 0x00,0x00,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00, 0
};

const unsigned char missile_bitmap[64] = {
    0x00,0x18,0x00, 0x00,0x3C,0x00, 0x00,0x3C,0x00,
    0x00,0x3C,0x00, 0x00,0x18,0x00, 0x00,0x18,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00, 0
};

const unsigned char explosion1_bitmap[64] = {
    0x00,0x00,0x00, 0x00,0x81,0x00, 0x02,0x42,0x40,
    0x08,0x3C,0x10, 0x04,0xFF,0x20, 0x11,0xFF,0x88,
    0x03,0xDB,0xC0, 0x27,0x99,0xE4, 0x0F,0xFF,0xF0,
    0x4F,0xFF,0xF2, 0x0F,0xFF,0xF0, 0x27,0x99,0xE4,
    0x03,0xDB,0xC0, 0x11,0xFF,0x88, 0x04,0xFF,0x20,
    0x08,0x3C,0x10, 0x02,0x42,0x40, 0x00,0x81,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00, 0
};

const unsigned char explosion2_bitmap[64] = {
    0x08,0x18,0x10, 0x20,0x81,0x04, 0x04,0x00,0x20,
    0x40,0x42,0x02, 0x02,0x18,0x40, 0x88,0x00,0x11,
    0x00,0x81,0x00, 0x24,0x00,0x24, 0x01,0x24,0x80,
    0x80,0x00,0x01, 0x01,0x24,0x80, 0x24,0x00,0x24,
    0x00,0x81,0x00, 0x88,0x00,0x11, 0x02,0x18,0x40,
    0x40,0x42,0x02, 0x04,0x00,0x20, 0x20,0x81,0x04,
    0x08,0x18,0x10, 0x00,0x00,0x00, 0x00,0x00,0x00, 0
};

const unsigned char fireball_bitmap[64] = {
    0x00,0x10,0x00, 0x00,0x38,0x00, 0x00,0x7C,0x00,
    0x00,0xFE,0x00, 0x01,0xFF,0x00, 0x01,0xD7,0x00,
    0x00,0xFE,0x00, 0x00,0x7C,0x00, 0x00,0x38,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00, 0
};

const unsigned char boss_bitmap[64] = {
    0x00,0x3C,0x00, 0x00,0xFF,0x00, 0x03,0xFF,0xC0,
    0x0F,0xDB,0xF0, 0x1F,0x99,0xF8, 0x3F,0xFF,0xFC,
    0x7F,0xE7,0xFE, 0xFF,0xC3,0xFF, 0xFF,0xFF,0xFF,
    0xFF,0x99,0xFF, 0x7E,0xFF,0x7E, 0x7E,0x7E,0x7E,
    0x3C,0x3C,0x3C, 0x3C,0x18,0x3C, 0x18,0x18,0x18,
    0x18,0x00,0x18, 0x18,0x00,0x18, 0x00,0x00,0x00,
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00, 0
};

// Dynamic Sprite Block IDs computed from sprite_pool
unsigned char blk_ship, blk_enemy, blk_mis, blk_exp1, blk_exp2, blk_fire, blk_boss;

// Parallax Starfield Data (0..13 = Distant Layer, 14..23 = Close Layer)
unsigned char star_col[NUM_STARS] = {
    2, 5, 9, 13, 17, 21, 25, 29, 33, 37, 4, 15, 27, 35,
    1, 7, 11, 16, 20, 24, 30, 34, 38, 12
};

unsigned char star_row[NUM_STARS] = {
    2, 7, 12, 18, 22, 4, 9, 15, 20, 24, 6, 13, 19, 10,
    3, 11, 17, 23, 5, 14, 21, 8, 16, 1
};

unsigned char star_tick = 0;

// Audio Sequencer & SFX State
unsigned char v1_sfx_timer = 0;
unsigned char v1_sfx_mode  = 0;
unsigned int  v1_sfx_freq  = 0;

unsigned char music_tick   = 0;
unsigned char music_step   = 0;
unsigned char go_step      = 0;
unsigned char go_done      = 0;
unsigned int  kick_freq    = 0;

void init_stars(void) {
    unsigned char i;
    unsigned int idx;
    for (i = 0; i < NUM_STARS; i++) {
        idx = star_row[i] * 40 + star_col[i];
        if (SCREEN_RAM[idx] == 32) {
            if (i < 14) {
                SCREEN_RAM[idx] = 46;                // '.' distant star
                COLOR_RAM[idx]  = (i & 1) ? 11 : 12; // Dark Gray / Medium Gray
            } else {
                SCREEN_RAM[idx] = 43;                // '+' close star
                COLOR_RAM[idx]  = (i & 1) ? 15 : 1;  // Light Gray / White
            }
        }
    }
}

void update_stars(unsigned char boss_c_act, unsigned char boss_c_col, unsigned char boss_c_row) {
    unsigned char i, start_idx, end_idx;
    unsigned int idx;

    star_tick++;

    // Every 5 frames: scroll Distant Layer (stars 0..13)
    if ((star_tick % 5) == 0) {
        start_idx = 0;
        end_idx   = 14;
    }
    // Every 2 frames: scroll Close Layer (stars 14..23)
    else if ((star_tick & 1) == 0) {
        start_idx = 14;
        end_idx   = NUM_STARS;
    } else {
        return;
    }

    for (i = start_idx; i < end_idx; i++) {
        idx = star_row[i] * 40 + star_col[i];

        // Erase old star (skip if Mega Rocketos's center bolt occupies this cell)
        if (!(boss_c_act && star_col[i] == boss_c_col && star_row[i] == boss_c_row)) {
            if (SCREEN_RAM[idx] == 46 || SCREEN_RAM[idx] == 43) {
                SCREEN_RAM[idx] = 32;
            }
        }

        // Scroll down 1 row (wrap from row 24 back to row 1 below HUD)
        if (++star_row[i] >= 25) {
            star_row[i] = 1;
            star_col[i] = (star_col[i] + 7) % 40;
        }

        idx = star_row[i] * 40 + star_col[i];

        if (SCREEN_RAM[idx] == 32) {
            if (i < 14) {
                SCREEN_RAM[idx] = 46;
                COLOR_RAM[idx]  = (i & 1) ? 11 : 12;
            } else {
                SCREEN_RAM[idx] = 43;
                COLOR_RAM[idx]  = (i & 1) ? 15 : 1;
            }
        }
    }
}

void init_sid(void) {
    memset((unsigned char*)0xD400, 0, 25);
    SID.amp = 0x0F;
    SID.v1.pw = 0x0800;
}

void play_launch_sfx(void) {
    if (v1_sfx_mode == 2 && v1_sfx_timer > 0) return;
    SID.v1.ctrl  = 0x00;
    v1_sfx_freq  = 0x2200;
    SID.v1.freq  = v1_sfx_freq;
    SID.v1.ad    = 0x02;
    SID.v1.sr    = 0xA0;
    SID.v1.ctrl  = 0x81;
    v1_sfx_mode  = 1;
    v1_sfx_timer = 5;
}

void play_hit_sfx(void) {
    if (v1_sfx_mode == 2 && v1_sfx_timer > 0) return;
    SID.v1.ctrl  = 0x00;
    v1_sfx_freq  = 0x1400;
    SID.v1.freq  = v1_sfx_freq;
    SID.v1.ad    = 0x02;
    SID.v1.sr    = 0x90;
    SID.v1.ctrl  = 0x81;
    v1_sfx_mode  = 3;
    v1_sfx_timer = 6;
}

void play_explosion_sfx(void) {
    SID.v1.ctrl  = 0x00;
    v1_sfx_freq  = 0x0900;
    SID.v1.freq  = v1_sfx_freq;
    SID.v1.ad    = 0x08;
    SID.v1.sr    = 0x80;
    SID.v1.ctrl  = 0x81;
    v1_sfx_mode  = 2;
    v1_sfx_timer = 20;
}

void trigger_drum(unsigned char drm) {
    SID.v3.ctrl = 0x00;
    if (drm == DRM_KICK) {
        kick_freq   = 0x0580;
        SID.v3.freq = kick_freq;
        SID.v3.ad   = 0x03;
        SID.v3.sr   = 0x00;
        SID.v3.ctrl = 0x11;
    } else if (drm == DRM_SNARE) {
        kick_freq   = 0;
        SID.v3.freq = 0x1C00;
        SID.v3.ad   = 0x05;
        SID.v3.sr   = 0x00;
        SID.v3.ctrl = 0x81;
    } else if (drm == DRM_HIHAT) {
        kick_freq   = 0;
        SID.v3.freq = 0x6800;
        SID.v3.ad   = 0x01;
        SID.v3.sr   = 0x00;
        SID.v3.ctrl = 0x81;
    } else {
        kick_freq   = 0;
    }
}

void start_gameover_music(void) {
    v1_sfx_timer = 0;
    v1_sfx_mode  = 0;
    go_step      = 0;
    go_done      = 0;
    music_tick   = 0;
    SID.v1.ctrl  = 0x00;
    SID.v2.ctrl  = 0x00;
    SID.v3.ctrl  = 0x00;
}

void reset_main_music(void) {
    music_tick = 0;
    music_step = 0;
    go_step    = 0;
    go_done    = 0;
}

void update_audio(unsigned char is_gameover) {
    unsigned int note;
    SID.amp = 0x0F;

    if (v1_sfx_timer > 0) {
        v1_sfx_timer--;
if (v1_sfx_mode == 1) {
v1_sfx_freq -= 0x0280;
} else if (v1_sfx_mode == 3) {
v1_sfx_freq += 0x0180;
} else {
v1_sfx_freq -= 0x0040;
}
SID.v1.freq = v1_sfx_freq;
if (v1_sfx_timer == 0) {
SID.v1.ctrl = 0x80;
v1_sfx_mode = 0;
}
}
if (kick_freq > 0x0140) {
kick_freq -= 0x0090;
SID.v3.freq = kick_freq;
}
if (is_gameover) {
if (go_done) return;
if (music_tick == 0) {
note = gameover_v1[go_step];
SID.v1.ctrl = 0x00;
if (note == NOTE_OFF) {
go_done = 1;
} else {
SID.v1.freq = note;
SID.v1.ad   = 0x04;
SID.v1.sr   = 0x60;
SID.v1.ctrl = 0x41;
}
} else if (music_tick == 7) {
SID.v1.ctrl = 0x40;
}
if (++music_tick >= 10) {
music_tick = 0;
if (!go_done && ++go_step >= 16) {
go_done = 1;
}
}
return;
}
if (music_tick == 0) {
if (v1_sfx_timer == 0) {
SID.v1.ctrl = 0x00;
SID.v1.freq = theme_v1[music_step];
SID.v1.ad   = 0x03;
SID.v1.sr   = 0x50;
SID.v1.ctrl = 0x41;
}
SID.v2.ctrl = 0x00;
SID.v2.freq = theme_v2[music_step];
SID.v2.ad   = 0x04;
SID.v2.sr   = 0x60;
SID.v2.ctrl = 0x11;
trigger_drum(theme_v3[music_step]);
} else if (music_tick == 6) {
if (v1_sfx_timer == 0) SID.v1.ctrl = 0x40;
SID.v2.ctrl = 0x10;
SID.v3.ctrl &= 0xFE;
}
if (++music_tick >= 9) {
music_tick = 0;
music_step = (music_step + 1) & 0x0F;
}
}
void wait_vblank(void) {
while (VIC.rasterline != 250);
while (VIC.rasterline == 250);
}
void set_sprite_pos(unsigned char idx, unsigned int x, unsigned char y) {
VIC.spr_pos[idx].x = x & 0xFF;
VIC.spr_pos[idx].y = y;
if (x & 0x100) {
VIC.spr_hi_x |= (1 << idx);
} else {
VIC.spr_hi_x &= ~(1 << idx);
}
}
void print_text(unsigned char col, unsigned char row, const char* str, unsigned char color) {
unsigned int offset = row * 40 + col;
unsigned char i = 0;
while (str[i]) {
unsigned char ch = str[i];
if (ch >= 'A' && ch <= 'Z') ch -= 64;
SCREEN_RAM[offset + i] = ch;
COLOR_RAM[offset + i] = color;
i++;
}
}
void draw_hud(unsigned int score, unsigned char lives, unsigned char level, unsigned char enemy_hp, unsigned char is_boss) {
char buf[6];
buf[0] = '0' + (level / 10) % 10;
buf[1] = '0' + (level % 10);
buf[2] = 0;
print_text(0, 0, "LV:", 7);
print_text(3, 0, buf, 7);
buf[0] = '0' + (enemy_hp / 10) % 10;
buf[1] = '0' + (enemy_hp % 10);
buf[2] = 0;
print_text(6, 0, "HP:", 3);
print_text(9, 0, buf, is_boss ? 2 : 10);
if (is_boss) {
print_text(12, 0, "MEGA ROCKETOS", 7);
} else {
print_text(12, 0, "             ", 1);
}
buf[0] = '0' + (score / 10000) % 10;
buf[1] = '0' + (score / 1000) % 10;
buf[2] = '0' + (score / 100) % 10;
buf[3] = '0' + (score / 10) % 10;
buf[4] = '0' + (score % 10);
buf[5] = 0;
print_text(26, 0, "SC:", 1);
print_text(29, 0, buf, 5);
buf[0] = '0' + lives;
buf[1] = 0;
print_text(36, 0, "L:", 1);
print_text(38, 0, buf, 2);
}
unsigned char read_joystick(void) {
unsigned char joy1, joy2;
CIA1.ddra = 0x00;
CIA1.ddrb = 0x00;
joy1 = ~CIA1.prb & 0x1F;
joy2 = ~CIA1.pra & 0x1F;
return joy1 | joy2;
}
unsigned char get_enemy_speed(unsigned char level) {
return 2 + (level / 8); // Scales from 2 px/frame (Lv 1) to 5 px/frame (Lv 30)
}
unsigned char get_enemy_cooldown(unsigned char level) {
if (level >= 28) return 22;
return 62 - level;      // Scales from 61 frames (Lv 1) down to 22 frames (Lv 30)
}
void setup_wave_enemy(unsigned char level, unsigned char* is_boss, unsigned char* hp, unsigned char* base_col) {
if ((level % 5) == 0) {
*is_boss = 1;
*hp = BOSS_MAX_HP;
*base_col = 2;
SPRITE_PTRS[1] = blk_boss;
VIC.spr_exp_x |= 0x02;
VIC.spr_exp_y |= 0x02;
} else {
*is_boss = 0;
*hp = ENEMY_MAX_HP;
*base_col = wave_colors[(level - 1) & 7];
SPRITE_PTRS[1] = blk_enemy;
VIC.spr_exp_x &= ~0x02;
VIC.spr_exp_y &= ~0x02;
}
VIC.spr_color[1] = *base_col;
}
void main(void) {
unsigned int aligned_addr;
unsigned char* spr_mem;
unsigned int player_x = 172, enemy_x = 172;
unsigned char player_y = 220, enemy_y = 75;
signed char enemy_dir = 2;
unsigned int p_mis_x[MAX_MISSILES];
unsigned char p_mis_y[MAX_MISSILES];
unsigned char p_mis_act[MAX_MISSILES];
unsigned char fire_cooldown = 0;
unsigned int e_mis0_x = 0, e_mis1_x = 0;
unsigned char e_mis0_y = 0, e_mis1_y = 0;
unsigned char e_mis0_act = 0, e_mis1_act = 0;
unsigned char e_mis0_fuel = 0;
unsigned char boss_c_col = 0, boss_c_row = 0, boss_c_act = 0, boss_c_tick = 0;
unsigned char enemy_timer = 55;
unsigned char level = 1;
unsigned char is_boss = 0;
unsigned char enemy_hp = ENEMY_MAX_HP;
unsigned char enemy_hit_flash = 0;
unsigned char enemy_base_color = wave_colors[0];
unsigned char explode_timer = 0;
unsigned char enemy_explode_timer = 0;
unsigned int score = 0;
unsigned char lives = 3;
unsigned char game_over = 0;
unsigned char joy, coll, i, spr_mask, spd, p_col, p_row;
VIC.bordercolor = 0;
VIC.bgcolor0 = 0;
memset(SCREEN_RAM, 32, 1000);
// Align sprite_pool to a 64-byte boundary inside linker-owned RAM
aligned_addr = ((unsigned int)sprite_pool + 63) & ~63;
spr_mem = (unsigned char*)aligned_addr;
blk_ship  = (unsigned char)(aligned_addr >> 6);
blk_enemy = blk_ship + 1;
blk_mis   = blk_ship + 2;
blk_exp1  = blk_ship + 3;
blk_exp2  = blk_ship + 4;
blk_fire  = blk_ship + 5;
blk_boss  = blk_ship + 6;
memcpy(spr_mem,       ship_bitmap,       64);
memcpy(spr_mem + 64,  enemy_bitmap,      64);
memcpy(spr_mem + 128, missile_bitmap,    64);
memcpy(spr_mem + 192, explosion1_bitmap, 64);
memcpy(spr_mem + 256, explosion2_bitmap, 64);
memcpy(spr_mem + 320, fireball_bitmap,   64);
memcpy(spr_mem + 384, boss_bitmap,       64);
SPRITE_PTRS[0] = blk_ship;
VIC.spr_color[0] = 10;
for (i = 0; i < MAX_MISSILES; i++) {
p_mis_act[i] = 0;
SPRITE_PTRS[2 + i] = blk_mis;
VIC.spr_color[2 + i] = 7;
}
SPRITE_PTRS[6] = blk_fire;
VIC.spr_color[6] = 8;
SPRITE_PTRS[7] = blk_fire;
VIC.spr_color[7] = 7;
setup_wave_enemy(level, &is_boss, &enemy_hp, &enemy_base_color);
init_sid();
reset_main_music();
VIC.spr_ena = 0x03;
draw_hud(score, lives, level, enemy_hp, is_boss);
init_stars();
while (1) {
wait_vblank();
update_audio(game_over == 1);
if (game_over == 0) {
update_stars(boss_c_act, boss_c_col, boss_c_row);
}
joy = read_joystick();
if (game_over > 0) {
if (game_over == 2) {
print_text(6, 11, "ALL 30 LEVELS CLEARED - WIN!", 7);
print_text(8, 13, "PRESS FIRE TO PLAY AGAIN", 5);
} else {
print_text(9, 12, "GAME OVER - PRESS FIRE", 2);
}
if (joy & 0x10) {
memset(SCREEN_RAM, 32, 1000);
score = 0;
lives = 3;
level = 1;
enemy_hit_flash = 0;
game_over = 0;
explode_timer = 0;
enemy_explode_timer = 0;
e_mis0_act = 0;
e_mis1_act = 0;
boss_c_act = 0;
for (i = 0; i < MAX_MISSILES; i++) p_mis_act[i] = 0;
player_x = 172;
player_y = 220;
enemy_x = 172;
enemy_y = 75;
SPRITE_PTRS[0] = blk_ship;
VIC.spr_color[0] = 10;
setup_wave_enemy(level, &is_boss, &enemy_hp, &enemy_base_color);
enemy_dir = get_enemy_speed(1);
VIC.spr_ena = 0x03;
reset_main_music();
draw_hud(score, lives, level, enemy_hp, is_boss);
init_stars();
}
continue;
}
// 1. Player Explosion OR Movement & Rapid Fire
if (explode_timer > 0) {
explode_timer--;
if (explode_timer > 15) {
SPRITE_PTRS[0] = blk_exp1;
VIC.spr_color[0] = (explode_timer & 2) ? 7 : 8;
} else {
SPRITE_PTRS[0] = blk_exp2;
VIC.spr_color[0] = (explode_timer & 2) ? 8 : 2;
}
VIC.bordercolor = (explode_timer > 24) ? 2 : 0;
if (explode_timer == 0) {
VIC.bordercolor = 0;
SPRITE_PTRS[0] = blk_ship;
VIC.spr_color[0] = 10;
player_x = 172;
player_y = 220;
if (lives == 0) {
game_over = 1;
VIC.spr_ena = 0x00;
if (boss_c_act) {
SCREEN_RAM[boss_c_row * 40 + boss_c_col] = 32;
boss_c_act = 0;
}
start_gameover_music();
}
}
} else {
if ((joy & 0x01) && player_y > 130) player_y -= 2;
if ((joy & 0x02) && player_y < 228) player_y += 2;
if ((joy & 0x04) && player_x > 30)  player_x -= 3;
if ((joy & 0x08) && player_x < 314) player_x += 3;
if (fire_cooldown > 0) fire_cooldown--;
if ((joy & 0x10) && fire_cooldown == 0) {
for (i = 0; i < MAX_MISSILES; i++) {
if (!p_mis_act[i]) {
p_mis_act[i] = 1;
p_mis_x[i] = player_x;
p_mis_y[i] = player_y - 12;
VIC.spr_ena |= (1 << (2 + i));
fire_cooldown = 8;
play_launch_sfx();
break;
}
}
}
}
// 2. Player Heat-Seeking Missiles Tracking Enemy / Boss
for (i = 0; i < MAX_MISSILES; i++) {
if (p_mis_act[i]) {
unsigned int target_x = is_boss ? (enemy_x + 12) : enemy_x;
unsigned char target_y = is_boss ? (enemy_y + 10) : enemy_y;
if (p_mis_x[i] < target_x) p_mis_x[i] += 2;
else if (p_mis_x[i] > target_x) p_mis_x[i] -= 2;
if (p_mis_y[i] > target_y) p_mis_y[i] -= 3;
else if (p_mis_y[i] < target_y) p_mis_y[i] += 3;
if (p_mis_y[i] < 52) {
p_mis_act[i] = 0;
VIC.spr_ena &= ~(1 << (2 + i));
} else {
set_sprite_pos(2 + i, p_mis_x[i], p_mis_y[i]);
}
}
}
// 3. Enemy / Boss Explosion OR Patrol & Firing
if (enemy_explode_timer > 0) {
enemy_explode_timer--;
if (enemy_explode_timer > 14) {
SPRITE_PTRS[1] = blk_exp1;
VIC.spr_color[1] = (enemy_explode_timer & 2) ? 1 : 7;
} else {
SPRITE_PTRS[1] = blk_exp2;
VIC.spr_color[1] = (enemy_explode_timer & 2) ? 7 : 3;
}
if (enemy_explode_timer == 0) {
if (is_boss && lives < 9) {
lives++;
}
if (level >= MAX_LEVELS) {
game_over = 2;
VIC.spr_ena = 0x00;
VIC.spr_exp_x = 0x00;
VIC.spr_exp_y = 0x00;
if (boss_c_act) {
SCREEN_RAM[boss_c_row * 40 + boss_c_col] = 32;
boss_c_act = 0;
}
draw_hud(score, lives, level, 0, is_boss);
continue;
}
level++;
setup_wave_enemy(level, &is_boss, &enemy_hp, &enemy_base_color);
enemy_x = is_boss ? 160 : (50 + (rand() % 220));
spd = get_enemy_speed(level);
enemy_dir = (rand() & 1) ? spd : -spd;
enemy_timer = get_enemy_cooldown(level);
draw_hud(score, lives, level, enemy_hp, is_boss);
}
} else {
if (enemy_hit_flash > 0) {
enemy_hit_flash--;
VIC.spr_color[1] = (enemy_hit_flash & 1) ? 1 : enemy_base_color;
if (enemy_hit_flash == 0) VIC.spr_color[1] = enemy_base_color;
}
spd = get_enemy_speed(level);
enemy_x += enemy_dir;
if (enemy_x >= (is_boss ? 286 : 310)) enemy_dir = -spd;
if (enemy_x <= 34) enemy_dir = spd;
if (explode_timer == 0) {
if (--enemy_timer == 0) {
if (is_boss) {
if (!e_mis0_act && !e_mis1_act && !boss_c_act) {
e_mis0_act = 1;
e_mis0_x = enemy_x - 6;
e_mis0_y = enemy_y + 24;
e_mis0_fuel = 110;
VIC.spr_ena |= 0x40;
e_mis1_act = 1;
e_mis1_x = enemy_x + 26;
e_mis1_y = enemy_y + 24;
VIC.spr_ena |= 0x80;
boss_c_act = 1;
boss_c_col = (enemy_x - 12) / 8;
if (boss_c_col > 39) boss_c_col = 39;
boss_c_row = 5;
boss_c_tick = 0;
enemy_timer = get_enemy_cooldown(level);
} else {
enemy_timer = 15;
}
} else if (!e_mis0_act) {
e_mis0_act = 1;
e_mis0_x = enemy_x;
e_mis0_y = enemy_y + 14;
e_mis0_fuel = 135;
enemy_timer = get_enemy_cooldown(level);
VIC.spr_ena |= 0x40;
} else {
enemy_timer = 15;
}
}
}
}
// 4. Update Enemy / Boss Projectiles
if (e_mis0_act) {
VIC.spr_color[6] = (e_mis0_fuel & 2) ? 8 : 7;
if (is_boss) {
if (e_mis0_x > 28) e_mis0_x -= 1;
e_mis0_y += 3;
} else {
if (e_mis0_x < player_x) e_mis0_x += 1;
else if (e_mis0_x > player_x) e_mis0_x -= 1;
if (e_mis0_y < player_y) e_mis0_y += 2;
else if (e_mis0_y > player_y) e_mis0_y -= 1;
}
if (--e_mis0_fuel == 0 || e_mis0_y > 240 || e_mis0_y < 52) {
e_mis0_act = 0;
VIC.spr_ena &= ~0x40;
} else {
set_sprite_pos(6, e_mis0_x, e_mis0_y);
}
}
if (e_mis1_act) {
VIC.spr_color[7] = (e_mis1_y & 2) ? 7 : 2;
if (e_mis1_x < 330) e_mis1_x += 1;
e_mis1_y += 3;
if (e_mis1_y > 240) {
e_mis1_act = 0;
VIC.spr_ena &= ~0x80;
} else {
set_sprite_pos(7, e_mis1_x, e_mis1_y);
}
}
if (boss_c_act) {
if (++boss_c_tick >= 2) {
boss_c_tick = 0;
SCREEN_RAM[boss_c_row * 40 + boss_c_col] = 32;
if (++boss_c_row >= 24) {
boss_c_act = 0;
} else {
SCREEN_RAM[boss_c_row * 40 + boss_c_col] = 42;
COLOR_RAM[boss_c_row * 40 + boss_c_col] = 7;
}
}
}
set_sprite_pos(0, player_x, player_y);
set_sprite_pos(1, enemy_x, enemy_y);
// 5. Hardware & Character Collision Detection
coll = VIC.spr_coll;
if (enemy_explode_timer == 0 && (coll & 0x02)) {
for (i = 0; i < MAX_MISSILES; i++) {
spr_mask = (1 << (2 + i));
if (p_mis_act[i] && (coll & spr_mask)) {
p_mis_act[i] = 0;
VIC.spr_ena &= ~spr_mask;
if (enemy_hp > 1) {
enemy_hp--;
enemy_hit_flash = 8;
score += is_boss ? 50 : 20;
play_hit_sfx();
} else {
enemy_hp = 0;
enemy_explode_timer = is_boss ? 36 : 24;
score += is_boss ? 500 : 100;
play_explosion_sfx();
}
draw_hud(score, lives, level, enemy_hp, is_boss);
break;
}
}
}
if (e_mis0_act && (coll & 0x40)) {
for (i = 0; i < MAX_MISSILES; i++) {
spr_mask = (1 << (2 + i));
if (p_mis_act[i] && (coll & spr_mask)) {
p_mis_act[i] = 0;
e_mis0_act = 0;
VIC.spr_ena &= ~(spr_mask | 0x40);
score += 25;
play_explosion_sfx();
draw_hud(score, lives, level, enemy_hp, is_boss);
break;
}
}
}
if (e_mis1_act && (coll & 0x80)) {
for (i = 0; i < MAX_MISSILES; i++) {
spr_mask = (1 << (2 + i));
if (p_mis_act[i] && (coll & spr_mask)) {
p_mis_act[i] = 0;
e_mis1_act = 0;
VIC.spr_ena &= ~(spr_mask | 0x80);
score += 25;
play_explosion_sfx();
draw_hud(score, lives, level, enemy_hp, is_boss);
break;
}
}
}
if (explode_timer == 0) {
unsigned char hit_player = 0;
if (e_mis0_act && (coll & 0x41) == 0x41) {
e_mis0_act = 0;
VIC.spr_ena &= ~0x40;
hit_player = 1;
}
if (e_mis1_act && (coll & 0x81) == 0x81) {
e_mis1_act = 0;
VIC.spr_ena &= ~0x80;
hit_player = 1;
}
if (boss_c_act) {
p_col = (player_x - 16) / 8;
p_row = (player_y - 46) / 8;
if (abs((int)p_col - (int)boss_c_col) <= 1 && abs((int)p_row - (int)boss_c_row) <= 1) {
SCREEN_RAM[boss_c_row * 40 + boss_c_col] = 32;
boss_c_act = 0;
hit_player = 1;
}
}
if (hit_player) {
explode_timer = 30;
if (lives > 0) lives--;
play_explosion_sfx();
draw_hud(score, lives, level, enemy_hp, is_boss);
}
}
}
}