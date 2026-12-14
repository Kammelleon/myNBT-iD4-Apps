/* SPDX-License-Identifier: GPL-3.0-only */
/* stereo input for a single mirror session */
#ifndef CP_AUDIO_H
#define CP_AUDIO_H
void mirror_pcm(const short* pcm, unsigned frames);
void mirror_audio_stop(void);
void mirror_audio_join(void);
#endif
