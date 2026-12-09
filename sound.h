#pragma once
#include "window.h"
#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")

enum Sound
{
    SFX_COIN,
    SFX_JUMP,
    SFX_SLIDE,
    SFX_LANE,
    SFX_START,
    SFX_GAMEOVER,
    SFX_WHOOSH,
    SFX_HIT         
};

inline void initSounds()
{
    static bool soundsReady = false;
    if (soundsReady) return;

    mciSendStringA("open \"coin.wav\"          type mpegvideo alias sfx_coin", NULL, 0, NULL);
    mciSendStringA("open \"jump.wav\"          type mpegvideo alias sfx_jump", NULL, 0, NULL);
    mciSendStringA("open \"slide.wav\"         type mpegvideo alias sfx_slide", NULL, 0, NULL);
    mciSendStringA("open \"lane_1_whoosh.wav\" type mpegvideo alias sfx_lane", NULL, 0, NULL);
    mciSendStringA("open \"start.wav\"         type mpegvideo alias sfx_start", NULL, 0, NULL);
    mciSendStringA("open \"gameover.wav\"      type mpegvideo alias sfx_gameover", NULL, 0, NULL);
    mciSendStringA("open \"whoosh.wav\"        type mpegvideo alias sfx_whoosh", NULL, 0, NULL);
    mciSendStringA("open \"hit.wav\"           type mpegvideo alias sfx_hit", NULL, 0, NULL); 

    mciSendStringA("setaudio sfx_whoosh volume to 450", NULL, 0, NULL);
    mciSendStringA("setaudio sfx_lane   volume to 650", NULL, 0, NULL);

    soundsReady = true;
}

inline void playSound(Sound s)
{
    initSounds();

    switch (s)
    {
    case SFX_COIN:     mciSendStringA("play sfx_coin from 0", NULL, 0, NULL); break;
    case SFX_JUMP:     mciSendStringA("play sfx_jump from 0", NULL, 0, NULL); break;
    case SFX_SLIDE:    mciSendStringA("play sfx_slide from 0", NULL, 0, NULL); break;
    case SFX_LANE:     mciSendStringA("play sfx_lane from 0", NULL, 0, NULL); break;
    case SFX_START:    mciSendStringA("play sfx_start from 0", NULL, 0, NULL); break;
    case SFX_GAMEOVER: mciSendStringA("play sfx_gameover from 0", NULL, 0, NULL); break;
    case SFX_WHOOSH:   mciSendStringA("play sfx_whoosh from 0", NULL, 0, NULL); break;
    case SFX_HIT:      mciSendStringA("play sfx_hit from 0", NULL, 0, NULL); break; 
    }
}