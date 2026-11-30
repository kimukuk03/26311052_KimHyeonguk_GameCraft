#include "GameSound.h"
#include "glc2d.h"

#include <Windows.h>

int					GameSound::s_sound[GameSound::SOUND_COUNT];
unsigned long long	GameSound::s_lastPlayTime[GameSound::SOUND_COUNT];
bool				GameSound::s_loaded = false;
int					GameSound::s_currentBgm = -1;

namespace
{
	// SOUND_ID 순서와 1:1로 대응하는 실제 파일 경로
	const char* g_soundPath[GameSound::SOUND_COUNT] =
	{
		"resource/sound/sfx/marine_fire.wav",			// SND_MARINE_FIRE
		"resource/sound/sfx/hit_flesh.wav",			// SND_MARINE_HURT
		"resource/sound/sfx/marine_death.wav",	// SND_MARINE_DEATH
		"resource/sound/sfx/bullet_hit.wav",				// SND_BULLET_HIT

		"resource/sound/sfx/hit_flesh.wav",			// SND_ZERGLING_ATTACK
		"resource/sound/sfx/zergling_death.wav",	// SND_ZERGLING_DEATH

		"resource/sound/sfx/hydra_fire.wav",		// SND_HYDRA_FIRE
		"resource/sound/sfx/hydra_hit.wav",			// SND_HYDRA_HIT
		"resource/sound/sfx/hydra_death.wav",		// SND_HYDRA_DEATH

		"resource/sound/sfx/ultra_attack.wav",		// SND_ULTRA_ATTACK
		"resource/sound/sfx/ultra_hit.wav",		// SND_ULTRA_HIT
		"resource/sound/sfx/ultra_death.wav",		// SND_ULTRA_DEATH
		"resource/sound/sfx/ultra_roar.wav",		// SND_ULTRA_ROAR

		"resource/sound/sfx/ui_click.wav",			// SND_UI_CLICK
		"resource/sound/sfx/ui_hover.wav",			// SND_UI_HOVER
		"resource/sound/sfx/stage_clear.wav",			// SND_STAGE_CLEAR
		"resource/sound/sfx/victory.wav",				// SND_VICTORY
		"resource/sound/sfx/defeat.wav",				// SND_DEFEAT

		"resource/sound/sfx/bgm_menu.wav",				// SND_BGM_MENU
		"resource/sound/sfx/bgm_battle.wav"				// SND_BGM_BATTLE
	};
}

void GameSound::Init()
{
	if (s_loaded)
	{
		return;
	}

	for (int i = 0; i < SOUND_COUNT; i++)
	{
		s_sound[i] = g2_SoundLoad(g_soundPath[i]);
		s_lastPlayTime[i] = 0;
	}

	s_loaded = true;
}

void GameSound::Release()
{
	if (!s_loaded)
	{
		return;
	}

	for (int i = 0; i < SOUND_COUNT; i++)
	{
		if (s_sound[i] != -1)
		{
			g2_SoundRelease(s_sound[i]);
			s_sound[i] = -1;
		}
	}

	s_loaded = false;
	s_currentBgm = -1;
}

void GameSound::Play(SOUND_ID id)
{
	if (!s_loaded)
	{
		return;
	}

	if (id < 0 || id >= SOUND_COUNT)
	{
		return;
	}

	// 로드에 실패한 소리는 조용히 무시한다
	if (s_sound[id] == -1)
	{
		return;
	}

	g2_SoundPlay(s_sound[id], false);

	s_lastPlayTime[id] = GetTickCount64();
}

void GameSound::PlayLoop(SOUND_ID id)
{
	if (!s_loaded)
	{
		return;
	}

	if (id < 0 || id >= SOUND_COUNT)
	{
		return;
	}

	if (s_sound[id] == -1)
	{
		return;
	}

	g2_SoundPlay(s_sound[id], true);

	s_lastPlayTime[id] = GetTickCount64();
}

void GameSound::Stop(SOUND_ID id)
{
	if (!s_loaded)
	{
		return;
	}

	if (id < 0 || id >= SOUND_COUNT)
	{
		return;
	}

	if (s_sound[id] == -1)
	{
		return;
	}

	g2_SoundStop(s_sound[id]);
}

//배경음 전환
void GameSound::PlayBgm(SOUND_ID id)
{
	if (!s_loaded)
	{
		return;
	}

	//이미 같은 배경음이 흐르고 있으면 그대로 둔다
	if (s_currentBgm == (int)id)
	{
		return;
	}

	StopBgm();

	PlayLoop(id);

	s_currentBgm = (int)id;
}

//배경음 정지
void GameSound::StopBgm()
{
	if (s_currentBgm == -1)
	{
		return;
	}

	Stop((SOUND_ID)s_currentBgm);

	s_currentBgm = -1;
}

void GameSound::PlayThrottled(SOUND_ID id, unsigned long long intervalMs)
{
	if (!s_loaded)
	{
		return;
	}

	if (id < 0 || id >= SOUND_COUNT)
	{
		return;
	}

	unsigned long long now = GetTickCount64();

	if (now - s_lastPlayTime[id] < intervalMs)
	{
		return;
	}

	Play(id);
}
