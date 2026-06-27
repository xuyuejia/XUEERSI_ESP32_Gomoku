/**
 * ================================================================
 * audio.h — 蜂鸣器音效（LEDC PWM 驱动）
 * ================================================================
 *
 * GPIO 14 → 无源蜂鸣器
 * LEDC 通道: 速度模式, 13-bit 分辨率, 5kHz 基频
 * ================================================================
 */

#ifndef AUDIO_H
#define AUDIO_H

#ifdef __cplusplus
extern "C" {
#endif

/** 音效类型 */
typedef enum {
    SND_PLACE   = 0,  /* 落子 */
    SND_AI_MOVE = 1,  /* AI 走棋 */
    SND_WIN     = 2,  /* 胜利 */
    SND_LOSE    = 3,  /* 失败 */
    SND_DRAW    = 4,  /* 平局 */
    SND_MENU    = 5,  /* 菜单切换 */
} sound_t;

/** 初始化 LEDC PWM（GPIO14） */
void audio_init(void);

/** 播放音效（受 audio_set_enabled 控制） */
void audio_play(sound_t snd);

/** 静音/取消静音 */
void audio_mute(void);

/** 设置音效开关 */
void audio_set_enabled(bool en);

#ifdef __cplusplus
}
#endif

#endif /* AUDIO_H */
