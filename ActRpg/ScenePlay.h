#pragma once

#include "GameScene.h"
#include "GamePlayer.h"
#include "GameMob.h"

//총알 명중, 폭발 같은 짧은 화면 효과
struct PlayEffect
{
	float x;
	float y;
	float life;
	float maxLife;
	float size;
};

//몬스터가 죽으면서 남기는 힐팩
struct HealPack
{
	float x;
	float y;
	int amount;
	bool active;
};

class ScenePlay : public GameScene
{
public:
	ScenePlay();

	int Init() override;
	int Update() override;
	int Render() override;
	int Destroy() override;

private:
	//스테이지 적재
	void LoadStage(int stage);

	//카메라 이동
	void UpdateCamera();

	//현재 스테이지 몬스터 배치
	void SpawnStageMobs();

	//몬스터끼리 겹치지 않도록 밀어낸다
	void SeparateMobs();

	//명중 효과 추가
	void AddHitEffect(float x, float y, float size);

	//힐팩 떨어뜨리기
	void DropHealPack(float x, float y);

	//힐팩 획득 처리
	void UpdateHealPacks();

	//힐팩 출력
	void RenderHealPacks();

	//명중 효과 갱신
	void UpdateEffects(float deltaTime);

	//전장(콘솔 위쪽) 렌더링
	void RenderWorld();

	//스타크래프트식 하단 콘솔
	void RenderConsole();

	//콘솔 왼쪽 미니맵
	void RenderMinimap(float x, float y, float width, float height);

	//화면 위쪽 정보 (보스 체력, 스테이지 배너 등)
	void RenderOverlay();

	//살아있는 몬스터 수
	int GetAliveMobCount() const;

private:
	int m_txMap = -1;

	//하단 콘솔과 UI 이미지
	int m_txConsole = -1;
	int m_txResourcePlate = -1;
	int m_txCmdButton = -1;
	int m_txIconMineral = -1;
	int m_txIconGas = -1;
	int m_txIconSupply = -1;
	int m_txCrosshair = -1;
	int m_txVignette = -1;
	int m_txPortrait = -1;
	int m_txHealPack = -1;

	//UI 글꼴
	int m_fontBig = -1;
	int m_fontBody = -1;
	int m_fontSmall = -1;

	float m_mapWidth = 0.0f;
	float m_mapHeight = 0.0f;

	float m_cameraX = 0.0f;
	float m_cameraY = 0.0f;

	float m_cameraZoom = 1.5f;

	int m_currentStage = 1;

	//통계
	int m_killCount = 0;
	unsigned long long m_playStartTime = 0;
	unsigned long long m_stageEnterTime = 0;

	GamePlayer m_player;

	static const int MAX_MOBS = 16;

	GameMob m_mobs[MAX_MOBS];

	int m_mobCount = 0;

	CollisionBox m_collisionBoxes[30];

	int m_collisionCount = 0;

	static const int MAX_HEALPACKS = 24;

	HealPack m_healPacks[MAX_HEALPACKS];

	int m_healPackCount = 0;

	static const int MAX_EFFECTS = 64;

	PlayEffect m_effects[MAX_EFFECTS];

	int m_effectCount = 0;
};
