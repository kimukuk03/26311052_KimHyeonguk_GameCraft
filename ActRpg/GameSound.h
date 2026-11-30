#pragma once

// 게임 전체에서 공유하는 효과음 모음
// 실제로 쓰는 음원만 resource/sound/sfx 아래로 추려 두었다
class GameSound
{
public:
	enum SOUND_ID : int
	{
		SND_MARINE_FIRE = 0,	// 마린 사격
		SND_MARINE_HURT,		// 마린 피격
		SND_MARINE_DEATH,		// 마린 사망
		SND_MARINE_STIM,		// 스팀팩 사용
		SND_HEAL_PICKUP,		// 힐팩 획득
		SND_BULLET_HIT,			// 총알 명중

		SND_ZERGLING_ATTACK,	// 저글링 공격
		SND_ZERGLING_DEATH,		// 저글링 사망

		SND_HYDRA_FIRE,			// 히드라 침 발사
		SND_HYDRA_HIT,			// 히드라 침 명중
		SND_HYDRA_DEATH,		// 히드라 사망

		SND_ULTRA_ATTACK,		// 울트라 공격
		SND_ULTRA_HIT,			// 울트라 타격
		SND_ULTRA_DEATH,		// 울트라 사망
		SND_ULTRA_ROAR,			// 울트라 등장 포효

		SND_UI_CLICK,			// 버튼 클릭
		SND_UI_HOVER,			// 버튼 위에 올림
		SND_STAGE_CLEAR,		// 스테이지 통과
		SND_VICTORY,			// 승리
		SND_DEFEAT,				// 패배

		SND_BGM_MENU,			// 메뉴 배경음
		SND_BGM_BATTLE,			// 전투 배경음

		SOUND_COUNT
	};

public:
	// 전체 효과음 로드 (App::Init에서 한 번만 호출)
	static void Init();

	// 전체 효과음 해제 (App::Destroy에서 호출)
	static void Release();

	// 한 번 재생
	static void Play(SOUND_ID id);

	// 반복 재생 (배경음)
	static void PlayLoop(SOUND_ID id);

	// 재생 중지
	static void Stop(SOUND_ID id);

	// 배경음 전환 (틀고 있던 배경음은 멈춘다)
	static void PlayBgm(SOUND_ID id);

	// 배경음 정지
	static void StopBgm();

	// 같은 소리가 너무 촘촘히 겹치지 않도록 간격 제한을 두고 재생
	static void PlayThrottled(SOUND_ID id, unsigned long long intervalMs);

private:
	static int					s_sound[SOUND_COUNT];
	static unsigned long long	s_lastPlayTime[SOUND_COUNT];
	static bool					s_loaded;

	//지금 재생 중인 배경음 (-1이면 없음)
	static int					s_currentBgm;
};
