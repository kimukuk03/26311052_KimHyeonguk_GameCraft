#include "ScenePlay.h"
#include "App.h"
#include "GameInput.h"
#include "GameSound.h"
#include "GraphicEngine.h"
#include "ScenePlayResult.h"
#include "glc2d.h"

#include <Windows.h>
#include <cstdio>
#include <cmath>

namespace
{
	//하단 콘솔 높이 (콘솔 이미지의 원본 높이와 같다)
	const float HUD_HEIGHT = 150.0f;

	//콘솔 이미지를 만든 기준 너비
	const float HUD_BASE_WIDTH = 960.0f;

	//콘솔 안쪽 홈 위치 (콘솔 이미지 기준 좌표)
	const float MINIMAP_X = 14.0f;
	const float MINIMAP_Y = 16.0f;
	const float MINIMAP_W = 130.0f;
	const float MINIMAP_H = 126.0f;

	const float INFO_X = 168.0f;
	const float INFO_Y = 16.0f;
	const float INFO_W = 430.0f;
	const float INFO_H = 126.0f;

	const float CMD_X = 622.0f;
	const float CMD_Y = 16.0f;

	//스테이지 시작 배너를 보여주는 시간
	const unsigned long long BANNER_TIME = 2200;

	//피격 붉은 효과 지속 시간
	const unsigned long long HIT_FLASH_TIME = 220;

	//스테이지를 넘어갈 때 회복량
	const int STAGE_CLEAR_HEAL = 40;

	//총알 한 발당 데미지
	const int BULLET_DAMAGE = 25;

	//힐팩 하나가 회복시키는 체력
	const int HEALPACK_AMOUNT = 25;

	//힐팩이 화면에 그려지는 크기
	const float HEALPACK_SIZE = 26.0f;

	//스테이지 이름
	const char* g_stageName[4] =
	{
		"",
		"FORWARD BARRACKS",
		"HYDRALISK NEST",
		"ULTRALISK CAVERN"
	};
}

ScenePlay::ScenePlay()
{
	m_message = "Scene Play";
}

//플레이 화면 초기화
int ScenePlay::Init()
{
	//글꼴 준비 (한 번만 생성)
	if (m_fontBig == -1)
	{
		m_fontBig = g2_FontCreate("netmarble Medium", 44);
	}

	if (m_fontBody == -1)
	{
		m_fontBody = g2_FontCreate("netmarble Medium", 22);
	}

	if (m_fontSmall == -1)
	{
		m_fontSmall = g2_FontCreate("netmarble Medium", 15);
	}

	//콘솔 UI 이미지
	m_txConsole =
		g2_TextureLoad("resource/ui/console.png", 0);

	m_txResourcePlate =
		g2_TextureLoad("resource/ui/plate_resource.png", 0);

	m_txCmdButton =
		g2_TextureLoad("resource/ui/cmd_button.png", 0);

	m_txIconMineral =
		g2_TextureLoad("resource/ui/icon_mineral.png", 0);

	m_txIconGas =
		g2_TextureLoad("resource/ui/icon_gas.png", 0);

	m_txIconSupply =
		g2_TextureLoad("resource/ui/icon_supply.png", 0);

	m_txCrosshair =
		g2_TextureLoad("resource/ui/crosshair.png", 0);

	m_txVignette =
		g2_TextureLoad("resource/ui/vignette_hit.png", 0);

	//힐팩 이미지
	m_txHealPack =
		g2_TextureLoad("resource/ui/healpack.png", 0);

	//초상화로 마린 이미지 한 장을 쓴다
	m_txPortrait =
		g2_TextureLoad("resource/character/marine/move/move_01.png", 0);

	//마린 준비
	m_player.Init();

	m_killCount = 0;
	m_effectCount = 0;

	m_playStartTime = GetTickCount64();

	m_healPackCount = 0;

	//전장에서는 조준점만 보이게 OS 커서를 숨긴다
	g2_SetCursorShow(0);

	//전투 배경음
	GameSound::PlayBgm(
		GameSound::SND_BGM_BATTLE
	);

	//Stage 1부터 시작
	LoadStage(1);

	return 0;
}

//현재 스테이지에 맞는 몬스터 배치
void ScenePlay::SpawnStageMobs()
{
	m_mobCount = 0;

	//Stage 1 저글링
	if (m_currentStage == 1)
	{
		float positions[12][2] =
		{
			{ 650.0f, 220.0f },
			{ 800.0f, 180.0f },
			{ 1200.0f, 200.0f },
			{ 1350.0f, 300.0f },

			{ 700.0f, 380.0f },
			{ 880.0f, 430.0f },
			{ 1100.0f, 470.0f },
			{ 1400.0f, 450.0f },

			{ 700.0f, 600.0f },
			{ 900.0f, 650.0f },
			{ 1100.0f, 700.0f },
			{ 1300.0f, 680.0f }
		};

		for (int i = 0; i < 12; i++)
		{
			m_mobs[i].Init(
				MobType::ZERGLING
			);

			m_mobs[i].SetPosition(
				positions[i][0],
				positions[i][1]
			);
		}

		m_mobCount = 12;
	}

	//Stage 2 히드라
	else if (m_currentStage == 2)
	{
		float positions[8][2] =
		{
			{ 520.0f, 220.0f },
			{ 760.0f, 180.0f },
			{ 1050.0f, 220.0f },
			{ 1320.0f, 260.0f },

			{ 560.0f, 610.0f },
			{ 820.0f, 650.0f },
			{ 1080.0f, 620.0f },
			{ 1340.0f, 580.0f }
		};

		for (int i = 0; i < 8; i++)
		{
			m_mobs[i].Init(
				MobType::HYDRALISK
			);

			m_mobs[i].SetPosition(
				positions[i][0],
				positions[i][1]
			);
		}

		m_mobCount = 8;
	}

	//Stage 3 울트라 보스 셋
	else if (m_currentStage == 3)
	{
		float positions[3][2] =
		{
			{ m_mapWidth * 0.70f, m_mapHeight * 0.28f },
			{ m_mapWidth * 0.78f, m_mapHeight * 0.52f },
			{ m_mapWidth * 0.70f, m_mapHeight * 0.74f }
		};

		for (int i = 0; i < 3; i++)
		{
			m_mobs[i].Init(
				MobType::ULTRALISK
			);

			m_mobs[i].SetPosition(
				positions[i][0],
				positions[i][1]
			);
		}

		m_mobCount = 3;

		//보스 등장 포효
		GameSound::Play(
			GameSound::SND_ULTRA_ROAR
		);
	}
}

//스테이지 불러오기
void ScenePlay::LoadStage(int stage)
{
	//기존 몬스터 상태 정리
	for (int i = 0; i < m_mobCount; i++)
	{
		m_mobs[i].Destroy();
	}

	m_mobCount = 0;
	m_effectCount = 0;
	m_healPackCount = 0;

	//기존 맵 해제
	if (m_txMap != -1)
	{
		g2_TextureRelease(
			m_txMap
		);

		m_txMap = -1;
	}

	m_currentStage = stage;

	m_stageEnterTime = GetTickCount64();

	//Stage 1 맵
	if (stage == 1)
	{
		m_txMap =
			g2_TextureLoad(
				"resource/BG/BG_stage1.png", 0
			);
	}

	//Stage 2 맵
	else if (stage == 2)
	{
		m_txMap =
			g2_TextureLoad(
				"resource/BG/BG_stage2.png", 0
			);
	}

	//Stage 3 맵
	else
	{
		m_txMap =
			g2_TextureLoad(
				"resource/BG/BG_stage3.png", 0
			);
	}

	//현재 맵 실제 크기
	m_mapWidth =
		(float)g2_TextureWidth(
			m_txMap
		);

	m_mapHeight =
		(float)g2_TextureHeight(
			m_txMap
		);

	//맵 왼쪽에서 시작
	m_player.SetPosition(
		150.0f,
		m_mapHeight * 0.5f
	);

	//카메라 초기화
	m_cameraX = 0.0f;
	m_cameraY = 0.0f;

	//충돌박스 초기화
	m_collisionCount = 0;

	//위쪽 벽
	m_collisionBoxes[m_collisionCount++] =
	{
		0.0f,
		0.0f,
		m_mapWidth,
		80.0f
	};

	//왼쪽 벽
	m_collisionBoxes[m_collisionCount++] =
	{
		0.0f,
		0.0f,
		80.0f,
		m_mapHeight
	};

	//아래쪽 벽
	m_collisionBoxes[m_collisionCount++] =
	{
		0.0f,
		m_mapHeight - 80.0f,
		m_mapWidth,
		80.0f
	};

	//Stage 1과 Stage 2는 오른쪽에 출구를 남긴다
	if (stage < 3)
	{
		float exitCenterY =
			m_mapHeight * 0.5f;

		float exitHalfHeight =
			85.0f;

		//오른쪽 위쪽 벽
		m_collisionBoxes[m_collisionCount++] =
		{
			m_mapWidth - 80.0f,
			0.0f,
			80.0f,
			exitCenterY - exitHalfHeight
		};

		//오른쪽 아래쪽 벽
		m_collisionBoxes[m_collisionCount++] =
		{
			m_mapWidth - 80.0f,
			exitCenterY + exitHalfHeight,
			80.0f,
			m_mapHeight
		};
	}
	else
	{
		//Stage 3은 보스맵이라 출구 없음
		m_collisionBoxes[m_collisionCount++] =
		{
			m_mapWidth - 80.0f,
			0.0f,
			80.0f,
			m_mapHeight
		};
	}

	//Stage 1 전용 장애물
	if (stage == 1)
	{
		//배럭
		m_collisionBoxes[m_collisionCount++] =
		{
			205.0f,
			110.0f,
			300.0f,
			270.0f
		};

		//바위
		m_collisionBoxes[m_collisionCount++] =
		{
			435.0f,
			430.0f,
			105.0f,
			60.0f
		};

		m_collisionBoxes[m_collisionCount++] =
		{
			1035.0f,
			310.0f,
			105.0f,
			55.0f
		};

		m_collisionBoxes[m_collisionCount++] =
		{
			1195.0f,
			565.0f,
			125.0f,
			50.0f
		};
	}

	//Stage 2는 현재 내부 장애물 없이 외곽 벽만 사용

	//현재 스테이지 몬스터 생성
	SpawnStageMobs();
}

//살아있는 몬스터 수
int ScenePlay::GetAliveMobCount() const
{
	int count = 0;

	for (int i = 0; i < m_mobCount; i++)
	{
		if (!m_mobs[i].IsDead())
		{
			count++;
		}
	}

	return count;
}

//몬스터끼리 겹치지 않도록 살짝 밀어낸다
void ScenePlay::SeparateMobs()
{
	for (int i = 0; i < m_mobCount; i++)
	{
		if (m_mobs[i].IsDead())
		{
			continue;
		}

		for (int j = i + 1; j < m_mobCount; j++)
		{
			if (m_mobs[j].IsDead())
			{
				continue;
			}

			float dx =
				m_mobs[j].GetCenterX() - m_mobs[i].GetCenterX();

			float dy =
				m_mobs[j].GetCenterY() - m_mobs[i].GetCenterY();

			//겹침 판정에 쓸 최소 거리
			float minDistance =
				(m_mobs[i].GetCollisionWidth()
					+ m_mobs[j].GetCollisionWidth()) * 0.42f;

			float distance =
				sqrtf(dx * dx + dy * dy);

			if (distance >= minDistance)
			{
				continue;
			}

			//완전히 겹쳐 있으면 임의 방향으로 민다
			if (distance < 0.001f)
			{
				dx = 1.0f;
				dy = 0.0f;
				distance = 1.0f;
			}

			float push =
				(minDistance - distance) * 0.5f;

			dx /= distance;
			dy /= distance;

			m_mobs[i].PushBy(-dx * push, -dy * push);
			m_mobs[j].PushBy(dx * push, dy * push);
		}
	}
}

//명중 효과 추가
void ScenePlay::AddHitEffect(float x, float y, float size)
{
	if (m_effectCount >= MAX_EFFECTS)
	{
		return;
	}

	PlayEffect& effect =
		m_effects[m_effectCount];

	effect.x = x;
	effect.y = y;
	effect.life = 0.18f;
	effect.maxLife = 0.18f;
	effect.size = size;

	m_effectCount++;
}

//명중 효과 갱신
void ScenePlay::UpdateEffects(float deltaTime)
{
	for (int i = m_effectCount - 1; i >= 0; i--)
	{
		m_effects[i].life -= deltaTime;

		if (m_effects[i].life <= 0.0f)
		{
			//마지막 효과를 당겨서 지운다
			m_effects[i] = m_effects[m_effectCount - 1];
			m_effectCount--;
		}
	}
}

//힐팩 떨어뜨리기
void ScenePlay::DropHealPack(float x, float y)
{
	if (m_healPackCount >= MAX_HEALPACKS)
	{
		return;
	}

	HealPack& pack =
		m_healPacks[m_healPackCount];

	pack.x = x;
	pack.y = y;
	pack.amount = HEALPACK_AMOUNT;
	pack.active = true;

	m_healPackCount++;
}

//마린이 힐팩을 밟았는지 확인
void ScenePlay::UpdateHealPacks()
{
	if (m_player.IsDead())
	{
		return;
	}

	float playerX = m_player.GetX();
	float playerY = m_player.GetY();

	float playerW = m_player.GetCollisionWidth();
	float playerH = m_player.GetCollisionHeight();

	for (int i = 0; i < m_healPackCount; i++)
	{
		if (!m_healPacks[i].active)
		{
			continue;
		}

		float packX =
			m_healPacks[i].x - HEALPACK_SIZE * 0.5f;

		float packY =
			m_healPacks[i].y - HEALPACK_SIZE * 0.5f;

		//사각형끼리 겹치는지 검사
		if (
			playerX < packX + HEALPACK_SIZE &&
			playerX + playerW > packX &&
			playerY < packY + HEALPACK_SIZE &&
			playerY + playerH > packY
			)
		{
			//체력이 가득 차 있으면 그대로 둔다
			if (
				m_player.GetHP()
				>= m_player.GetMaxHP()
				)
			{
				continue;
			}

			m_player.Heal(
				m_healPacks[i].amount
			);

			m_healPacks[i].active = false;

			GameSound::Play(
				GameSound::SND_HEAL_PICKUP
			);
		}
	}
}

//힐팩 출력
void ScenePlay::RenderHealPacks()
{
	if (m_txHealPack == -1)
	{
		return;
	}

	float sourceW =
		(float)g2_TextureWidth(m_txHealPack);

	float sourceH =
		(float)g2_TextureHeight(m_txHealPack);

	if (sourceW <= 0.0f || sourceH <= 0.0f)
	{
		return;
	}

	float drawSize =
		HEALPACK_SIZE * m_cameraZoom;

	VEC2 scale{
		drawSize / sourceW,
		drawSize / sourceH
	};

	//시간에 따라 살짝 위아래로 움직이게 한다
	float bob =
		sinf((float)GetTickCount64() * 0.005f) * 3.0f;

	for (int i = 0; i < m_healPackCount; i++)
	{
		if (!m_healPacks[i].active)
		{
			continue;
		}

		VEC2 position{
			(m_healPacks[i].x - m_cameraX) * m_cameraZoom
				- drawSize * 0.5f,

			(m_healPacks[i].y - m_cameraY) * m_cameraZoom
				- drawSize * 0.5f + bob
		};

		g2_Draw2D(
			m_txHealPack,
			nullptr,
			&position,
			&scale
		);
	}
}

int ScenePlay::Update()
{
	//ESC로 종료
	if (GetGameInput()->GetKeyState(VK_ESCAPE))
	{
		PostQuitMessage(0);
		return 0;
	}

	//마린 이동
	m_player.UpdateMovement(
		m_collisionBoxes,
		m_collisionCount,
		m_mapWidth,
		m_mapHeight
	);

	//카메라 이동
	UpdateCamera();

	//마린 조준과 사격
	m_player.UpdateCombat(
		m_cameraX,
		m_cameraY,
		m_cameraZoom,
		m_collisionBoxes,
		m_collisionCount
	);

	//프레임 시간
	float deltaTime =
		g_pApp->GetGameTime()->GetDeltaTime()
		/ 1000.0f;

	if (deltaTime > 0.05f)
	{
		deltaTime = 0.05f;
	}

	//모든 몬스터 처리
	for (int i = 0; i < m_mobCount; i++)
	{
		//몬스터 이동과 공격
		m_mobs[i].Update(
			&m_player,
			deltaTime,
			m_collisionBoxes,
			m_collisionCount
		);

		//살아있는 몬스터만 총알 피격 처리
		if (!m_mobs[i].IsDead())
		{
			float hitX[16];
			float hitY[16];

			int hitCount =
				m_player.CheckBulletHit(
					m_mobs[i].GetX(),
					m_mobs[i].GetY(),
					m_mobs[i].GetCollisionWidth(),
					m_mobs[i].GetCollisionHeight(),
					hitX,
					hitY,
					16
				);

			if (hitCount > 0)
			{
				//명중 효과와 소리
				int effectCount =
					hitCount < 16 ? hitCount : 16;

				for (int h = 0; h < effectCount; h++)
				{
					AddHitEffect(hitX[h], hitY[h], 16.0f);
				}

				GameSound::PlayThrottled(
					GameSound::SND_BULLET_HIT,
					70
				);

				m_mobs[i].Damage(
					hitCount * BULLET_DAMAGE
				);

				//방금 죽었으면 처치 수 증가
				if (m_mobs[i].IsDead())
				{
					m_killCount++;

					//확률에 따라 힐팩을 남긴다
					if (m_mobs[i].TakeHealPackDrop())
					{
						DropHealPack(
							m_mobs[i].GetCenterX(),
							m_mobs[i].GetCenterY()
						);
					}
				}
			}
		}
	}

	//몬스터 겹침 정리
	SeparateMobs();

	//힐팩 획득 처리
	UpdateHealPacks();

	//화면 효과 갱신
	UpdateEffects(deltaTime);

	//마린이 죽으면 사망 연출이 끝난 뒤 결과 화면으로
	if (m_player.IsDead())
	{
		if (m_player.IsDeathAnimFinished())
		{
			ScenePlayResult::SetResult(
				false,
				m_killCount,
				(int)((GetTickCount64() - m_playStartTime) / 1000)
			);

			g_pApp->ChangeScene(
				GAME_PHASE::SCENE_PLAYRESULT
			);
		}

		return 0;
	}

	//Stage 1과 2는 오른쪽 출구로 다음 스테이지 이동
	if (m_currentStage < 3)
	{
		float exitCenterY =
			m_mapHeight * 0.5f;

		if (
			m_player.GetX()
				> m_mapWidth - 130.0f &&
			m_player.GetY()
				> exitCenterY - 90.0f &&
			m_player.GetY()
				< exitCenterY + 90.0f
			)
		{
			//다음 스테이지로 넘어가며 체력을 조금 회복
			GameSound::Play(
				GameSound::SND_STAGE_CLEAR
			);

			m_player.Heal(STAGE_CLEAR_HEAL);

			LoadStage(
				m_currentStage + 1
			);

			return 0;
		}
	}

	//Stage 3 보스 처치 확인
	if (
		m_currentStage == 3 &&
		m_mobCount > 0
		)
	{
		//울트라 셋을 모두 죽이면 게임 클리어
		bool allBossDead = true;

		for (int i = 0; i < m_mobCount; i++)
		{
			if (!m_mobs[i].IsDead())
			{
				allBossDead = false;
				break;
			}
		}

		if (allBossDead)
		{
			ScenePlayResult::SetResult(
				true,
				m_killCount,
				(int)((GetTickCount64() - m_playStartTime) / 1000)
			);

			g_pApp->ChangeScene(
				GAME_PHASE::SCENE_PLAYRESULT
			);

			return 0;
		}
	}

	return 0;
}

//카메라 이동
void ScenePlay::UpdateCamera()
{
	float screenWidth =
		(float)g2_GetScnW();

	//콘솔이 차지하는 아래쪽을 빼고 전장만 기준으로 삼는다
	float screenHeight =
		(float)g2_GetScnH() - HUD_HEIGHT;

	float cameraViewWidth =
		screenWidth / m_cameraZoom;

	float cameraViewHeight =
		screenHeight / m_cameraZoom;

	//마린을 중심으로 카메라 이동
	m_cameraX =
		m_player.GetCenterX()
		- cameraViewWidth * 0.5f;

	m_cameraY =
		m_player.GetCenterY()
		- cameraViewHeight * 0.5f;

	float maxCameraX =
		m_mapWidth
		- cameraViewWidth;

	float maxCameraY =
		m_mapHeight
		- cameraViewHeight;

	if (maxCameraX < 0.0f)
	{
		maxCameraX = 0.0f;
	}

	if (maxCameraY < 0.0f)
	{
		maxCameraY = 0.0f;
	}

	if (m_cameraX < 0.0f)
	{
		m_cameraX = 0.0f;
	}

	if (m_cameraY < 0.0f)
	{
		m_cameraY = 0.0f;
	}

	if (m_cameraX > maxCameraX)
	{
		m_cameraX = maxCameraX;
	}

	if (m_cameraY > maxCameraY)
	{
		m_cameraY = maxCameraY;
	}
}

//전장 렌더링
void ScenePlay::RenderWorld()
{
	//맵 화면 위치
	VEC2 mapPosition{
		-m_cameraX * m_cameraZoom,
		-m_cameraY * m_cameraZoom
	};

	//맵 확대
	VEC2 mapScale{
		m_cameraZoom,
		m_cameraZoom
	};

	//맵 출력
	g2_Draw2D(
		m_txMap,
		nullptr,
		&mapPosition,
		&mapScale
	);

	//시체부터 먼저 깔아 준다
	for (int i = 0; i < m_mobCount; i++)
	{
		m_mobs[i].RenderCorpse(
			m_cameraX,
			m_cameraY,
			m_cameraZoom
		);
	}

	//살아있는 몬스터
	for (int i = 0; i < m_mobCount; i++)
	{
		m_mobs[i].Render(
			m_cameraX,
			m_cameraY,
			m_cameraZoom
		);
	}

	//힐팩
	RenderHealPacks();

	//마린
	m_player.Render(
		m_cameraX,
		m_cameraY,
		m_cameraZoom
	);

	//명중 효과
	for (int i = 0; i < m_effectCount; i++)
	{
		float ratio =
			m_effects[i].life / m_effects[i].maxLife;

		float size =
			m_effects[i].size * (1.4f - ratio * 0.5f) * m_cameraZoom;

		float x =
			(m_effects[i].x - m_cameraX) * m_cameraZoom
			- size * 0.5f;

		float y =
			(m_effects[i].y - m_cameraY) * m_cameraZoom
			- size * 0.5f;

		GraphicEngine::DrawRect(
			x, y, size, size,
			GraphicEngine::UI_YELLOW
		);
	}

	//몬스터 체력 바 (다친 적만)
	for (int i = 0; i < m_mobCount; i++)
	{
		if (m_mobs[i].IsDead())
		{
			continue;
		}

		if (m_mobs[i].GetHP() >= m_mobs[i].GetMaxHP())
		{
			continue;
		}

		float barWidth =
			m_mobs[i].GetCollisionWidth() * m_cameraZoom;

		float barX =
			(m_mobs[i].GetX() - m_cameraX) * m_cameraZoom;

		float barY =
			(m_mobs[i].GetY() - m_cameraY) * m_cameraZoom
			- 10.0f;

		float ratio =
			(float)m_mobs[i].GetHP()
			/ (float)m_mobs[i].GetMaxHP();

		GraphicEngine::DrawRect(
			barX, barY, barWidth, 5.0f,
			GraphicEngine::UI_BLACK
		);

		GraphicEngine::DrawRect(
			barX + 1.0f, barY + 1.0f,
			(barWidth - 2.0f) * ratio, 3.0f,
			ratio > 0.5f
			? GraphicEngine::UI_GREEN
			: GraphicEngine::UI_RED
		);
	}
}

//콘솔 왼쪽 미니맵
void ScenePlay::RenderMinimap(
	float x,
	float y,
	float width,
	float height
)
{
	if (m_mapWidth <= 0.0f || m_mapHeight <= 0.0f)
	{
		return;
	}

	//맵 비율을 유지한 채 미니맵 영역에 맞춘다
	float scaleX = width / m_mapWidth;
	float scaleY = height / m_mapHeight;

	float scale =
		scaleX < scaleY ? scaleX : scaleY;

	float drawW = m_mapWidth * scale;
	float drawH = m_mapHeight * scale;

	float baseX = x + (width - drawW) * 0.5f;
	float baseY = y + (height - drawH) * 0.5f;

	//지형 바탕
	GraphicEngine::DrawRect(
		baseX, baseY, drawW, drawH,
		GraphicEngine::UI_SLOT
	);

	//벽과 장애물
	for (int i = 0; i < m_collisionCount; i++)
	{
		GraphicEngine::DrawRect(
			baseX + m_collisionBoxes[i].x * scale,
			baseY + m_collisionBoxes[i].y * scale,
			m_collisionBoxes[i].width * scale,
			m_collisionBoxes[i].height * scale,
			GraphicEngine::UI_GRAY
		);
	}

	//적 위치
	for (int i = 0; i < m_mobCount; i++)
	{
		if (m_mobs[i].IsDead())
		{
			continue;
		}

		float dotSize =
			m_mobs[i].GetType() == MobType::ULTRALISK
			? 7.0f
			: 4.0f;

		GraphicEngine::DrawRect(
			baseX + m_mobs[i].GetCenterX() * scale - dotSize * 0.5f,
			baseY + m_mobs[i].GetCenterY() * scale - dotSize * 0.5f,
			dotSize, dotSize,
			GraphicEngine::UI_RED
		);
	}

	//마린 위치
	if (!m_player.IsDead())
	{
		GraphicEngine::DrawRect(
			baseX + m_player.GetCenterX() * scale - 2.5f,
			baseY + m_player.GetCenterY() * scale - 2.5f,
			5.0f, 5.0f,
			GraphicEngine::UI_GREEN
		);
	}

	//현재 보고 있는 화면 범위
	float viewW =
		(float)g2_GetScnW() / m_cameraZoom;

	float viewH =
		((float)g2_GetScnH() - HUD_HEIGHT) / m_cameraZoom;

	GraphicEngine::DrawFrame(
		baseX + m_cameraX * scale,
		baseY + m_cameraY * scale,
		viewW * scale,
		viewH * scale,
		1.0f,
		GraphicEngine::UI_WHITE
	);
}

//하단 콘솔
void ScenePlay::RenderConsole()
{
	float screenW = (float)g2_GetScnW();
	float screenH = (float)g2_GetScnH();

	float consoleY = screenH - HUD_HEIGHT;

	//콘솔 배경
	if (m_txConsole != -1)
	{
		float sourceW = (float)g2_TextureWidth(m_txConsole);
		float sourceH = (float)g2_TextureHeight(m_txConsole);

		if (sourceW > 0.0f && sourceH > 0.0f)
		{
			VEC2 position{ 0.0f, consoleY };

			VEC2 scale{
				screenW / sourceW,
				HUD_HEIGHT / sourceH
			};

			g2_Draw2D(m_txConsole, nullptr, &position, &scale);
		}
	}

	//콘솔 이미지 기준 좌표를 실제 화면 좌표로 바꾸는 비율
	float sx = screenW / HUD_BASE_WIDTH;

	// ---------------- 미니맵 ----------------
	RenderMinimap(
		MINIMAP_X * sx + 4.0f,
		consoleY + MINIMAP_Y + 4.0f,
		MINIMAP_W * sx - 8.0f,
		MINIMAP_H - 8.0f
	);

	// ---------------- 유닛 정보 ----------------
	float infoX = INFO_X * sx;
	float infoY = consoleY + INFO_Y;

	//초상화
	if (m_txPortrait != -1)
	{
		float sourceW = (float)g2_TextureWidth(m_txPortrait);
		float sourceH = (float)g2_TextureHeight(m_txPortrait);

		if (sourceW > 0.0f && sourceH > 0.0f)
		{
			float boxSize = 96.0f;

			GraphicEngine::DrawRect(
				infoX + 10.0f, infoY + 14.0f,
				boxSize, boxSize,
				GraphicEngine::UI_BLACK
			);

			//비율을 유지하며 상자 안에 맞춘다
			float fit =
				(boxSize - 8.0f) /
				(sourceW > sourceH ? sourceW : sourceH);

			VEC2 scale{ fit, fit };

			VEC2 position{
				infoX + 10.0f + (boxSize - sourceW * fit) * 0.5f,
				infoY + 14.0f + (boxSize - sourceH * fit) * 0.5f
			};

			g2_Draw2D(m_txPortrait, nullptr, &position, &scale);

			GraphicEngine::DrawFrame(
				infoX + 10.0f, infoY + 14.0f,
				boxSize, boxSize,
				2.0f,
				GraphicEngine::UI_GRAY
			);
		}
	}

	float textX = infoX + 120.0f;

	//유닛 이름
	{
		RECT r{
			(LONG)textX, (LONG)(infoY + 10.0f),
			(LONG)(infoX + INFO_W * sx), (LONG)(infoY + 40.0f)
		};

		g2_FontDrawText(m_fontBody, r, 0xFF9CE8FF, "TERRAN MARINE");
	}

	//체력 수치
	int hp = m_player.GetHP();
	int maxHp = m_player.GetMaxHP();

	float hpRatio =
		(float)hp / (float)maxHp;

	GraphicEngine::UI_COLOR hpColor =
		GraphicEngine::UI_GREEN;

	unsigned long hpTextColor = 0xFF4CFF4C;

	if (hpRatio <= 0.3f)
	{
		hpColor = GraphicEngine::UI_RED;
		hpTextColor = 0xFFFF5555;
	}
	else if (hpRatio <= 0.6f)
	{
		hpColor = GraphicEngine::UI_YELLOW;
		hpTextColor = 0xFFFFE04C;
	}

	//체력 게이지
	const float gaugeW = 250.0f;
	const float gaugeH = 20.0f;

	float gaugeX = textX;
	float gaugeY = infoY + 46.0f;

	GraphicEngine::DrawGauge(
		gaugeX, gaugeY,
		gaugeW, gaugeH,
		hpRatio,
		hpColor
	);

	//스타크래프트처럼 칸을 나눠 보이게 한다
	for (int i = 1; i < 10; i++)
	{
		GraphicEngine::DrawRect(
			gaugeX + gaugeW * (i / 10.0f),
			gaugeY + 2.0f,
			1.0f,
			gaugeH - 4.0f,
			GraphicEngine::UI_BLACK
		);
	}

	{
		char hpText[64];

		sprintf_s(hpText, "HP  %d / %d", hp, maxHp);

		RECT r{
			(LONG)gaugeX, (LONG)(gaugeY + 24.0f),
			(LONG)(gaugeX + gaugeW), (LONG)(gaugeY + 50.0f)
		};

		g2_FontDrawText(m_fontBody, r, hpTextColor, hpText);
	}

	//경과 시간
	{
		int seconds =
			(int)((GetTickCount64() - m_playStartTime) / 1000);

		char timeText[64];

		sprintf_s(
			timeText,
			"TIME  %02d:%02d",
			seconds / 60,
			seconds % 60
		);

		RECT r{
			(LONG)gaugeX, (LONG)(gaugeY + 50.0f),
			(LONG)(gaugeX + gaugeW), (LONG)(gaugeY + 74.0f)
		};

		g2_FontDrawText(m_fontSmall, r, 0xFFBFD0DC, timeText);
	}

	//스팀팩 상태
	{
		RECT r{
			(LONG)(gaugeX + 130.0f), (LONG)(gaugeY + 50.0f),
			(LONG)(gaugeX + gaugeW + 60.0f), (LONG)(gaugeY + 74.0f)
		};

		if (m_player.IsStimActive())
		{
			g2_FontDrawText(
				m_fontSmall, r, 0xFFFF7A6A,
				"STIM  %.1fs", m_player.GetStimRemainSeconds()
			);
		}
		else if (m_player.IsStimReady())
		{
			g2_FontDrawText(
				m_fontSmall, r, 0xFF8CFF8C, "STIM  READY  [F]"
			);
		}
		else
		{
			g2_FontDrawText(
				m_fontSmall, r, 0xFF78848F, "STIM  RELOADING"
			);
		}
	}

	// ---------------- 명령 카드 ----------------
	float cmdX = CMD_X * sx;
	float cmdY = consoleY + CMD_Y;

	const char* cmdLabel[10] =
	{
		"MOVE", "AIM", "FIRE", "STIM", "",
		"", "", "", "", "EXIT"
	};

	const char* cmdKey[10] =
	{
		"WASD", "MOUSE", "L-CLK", "F", "",
		"", "", "", "", "ESC"
	};

	for (int row = 0; row < 2; row++)
	{
		for (int col = 0; col < 5; col++)
		{
			int index = row * 5 + col;

			float bx = cmdX + 6.0f + col * 62.0f * sx;
			float by = cmdY + 4.0f + row * 62.0f;

			float bw = 56.0f * sx;
			float bh = 56.0f;

			//빈 칸은 어둡게만 둔다
			if (cmdLabel[index][0] == '\0')
			{
				GraphicEngine::DrawRect(
					bx, by, bw, bh,
					GraphicEngine::UI_SLOT
				);

				GraphicEngine::DrawFrame(
					bx, by, bw, bh,
					2.0f,
					GraphicEngine::UI_BLACK
				);

				continue;
			}

			if (m_txCmdButton != -1)
			{
				float sourceW = (float)g2_TextureWidth(m_txCmdButton);
				float sourceH = (float)g2_TextureHeight(m_txCmdButton);

				if (sourceW > 0.0f && sourceH > 0.0f)
				{
					VEC2 position{ bx, by };

					VEC2 scale{
						bw / sourceW,
						bh / sourceH
					};

					g2_Draw2D(m_txCmdButton, nullptr, &position, &scale);
				}
			}

			//스팀팩 칸은 상태에 따라 색이 달라진다
			unsigned long labelColor = 0xFFE6F2FF;

			if (index == 3)
			{
				if (m_player.IsStimActive())
				{
					labelColor = 0xFFFF7A6A;

					GraphicEngine::DrawFrame(
						bx, by, bw, bh,
						2.0f,
						GraphicEngine::UI_RED
					);
				}
				else if (m_player.IsStimReady())
				{
					labelColor = 0xFF8CFF8C;
				}
				else
				{
					labelColor = 0xFF78848F;
				}
			}

			RECT labelRect{
				(LONG)(bx + 4.0f), (LONG)(by + 10.0f),
				(LONG)(bx + bw - 2.0f), (LONG)(by + 30.0f)
			};

			g2_FontDrawText(
				m_fontSmall, labelRect, labelColor, cmdLabel[index]
			);

			RECT keyRect{
				(LONG)(bx + 4.0f), (LONG)(by + 30.0f),
				(LONG)(bx + bw - 2.0f), (LONG)(by + 50.0f)
			};

			g2_FontDrawText(
				m_fontSmall, keyRect, 0xFF8CA4B8, cmdKey[index]
			);
		}
	}
}

//화면 위쪽 정보
void ScenePlay::RenderOverlay()
{
	float screenW = (float)g2_GetScnW();

	// ---------------- 자원 표시판 ----------------
	float plateW = 340.0f;
	float plateH = 36.0f;

	float plateX = screenW - plateW - 12.0f;
	float plateY = 10.0f;

	if (m_txResourcePlate != -1)
	{
		float sourceW = (float)g2_TextureWidth(m_txResourcePlate);
		float sourceH = (float)g2_TextureHeight(m_txResourcePlate);

		if (sourceW > 0.0f && sourceH > 0.0f)
		{
			VEC2 position{ plateX, plateY };

			VEC2 scale{
				plateW / sourceW,
				plateH / sourceH
			};

			g2_Draw2D(m_txResourcePlate, nullptr, &position, &scale);
		}
	}

	//아이콘과 숫자 (처치 수 / 스테이지 / 남은 적)
	struct ResourceItem
	{
		int texture;
		char text[32];
		unsigned long color;
	};

	ResourceItem items[3];

	items[0].texture = m_txIconMineral;
	sprintf_s(items[0].text, "%d", m_killCount);
	items[0].color = 0xFFAEE0FF;

	items[1].texture = m_txIconGas;
	sprintf_s(items[1].text, "%d / 3", m_currentStage);
	items[1].color = 0xFFA8E8A8;

	items[2].texture = m_txIconSupply;
	sprintf_s(items[2].text, "%d", GetAliveMobCount());
	items[2].color = 0xFFF0D98C;

	for (int i = 0; i < 3; i++)
	{
		float itemX = plateX + 14.0f + i * 110.0f;

		if (items[i].texture != -1)
		{
			float sourceW = (float)g2_TextureWidth(items[i].texture);
			float sourceH = (float)g2_TextureHeight(items[i].texture);

			if (sourceW > 0.0f && sourceH > 0.0f)
			{
				VEC2 position{ itemX, plateY + 7.0f };

				VEC2 scale{
					22.0f / sourceW,
					22.0f / sourceH
				};

				g2_Draw2D(items[i].texture, nullptr, &position, &scale);
			}
		}

		RECT r{
			(LONG)(itemX + 28.0f), (LONG)(plateY + 7.0f),
			(LONG)(itemX + 104.0f), (LONG)(plateY + 31.0f)
		};

		g2_FontDrawText(m_fontBody, r, items[i].color, items[i].text);
	}

	// ---------------- 스테이지 이름 ----------------
	{
		char stageText[64];

		sprintf_s(
			stageText,
			"STAGE %d  %s",
			m_currentStage,
			g_stageName[m_currentStage]
		);

		GraphicEngine::DrawRect(
			10.0f, 10.0f, 390.0f, 32.0f,
			GraphicEngine::UI_PANEL
		);

		RECT r{
			(LONG)20.0f, (LONG)14.0f,
			(LONG)396.0f, (LONG)40.0f
		};

		g2_FontDrawText(m_fontBody, r, 0xFFDDEEFF, stageText);
	}

	// ---------------- 보스 체력 바 ----------------
	if (m_currentStage == 3)
	{
		float barW = 420.0f;
		float barX = (screenW - barW) * 0.5f;
		float barY = 58.0f;

		//살아있는 울트라마다 한 줄씩
		int line = 0;

		for (int i = 0; i < m_mobCount; i++)
		{
			if (m_mobs[i].IsDead())
			{
				continue;
			}

			float ratio =
				(float)m_mobs[i].GetHP()
				/ (float)m_mobs[i].GetMaxHP();

			float y = barY + line * 30.0f;

			GraphicEngine::DrawRect(
				barX - 8.0f, y - 4.0f,
				barW + 16.0f, 26.0f,
				GraphicEngine::UI_PANEL
			);

			GraphicEngine::DrawGauge(
				barX, y,
				barW, 18.0f,
				ratio,
				GraphicEngine::UI_PURPLE
			);

			line++;
		}

		if (line > 0)
		{
			RECT r{
				(LONG)barX, (LONG)(barY - 26.0f),
				(LONG)(barX + barW), (LONG)(barY - 4.0f)
			};

			g2_FontDrawText(
				m_fontSmall, r, 0xFFFF9999,
				"ULTRALISK  x %d", line
			);
		}
	}

	// ---------------- 스테이지 시작 배너 ----------------
	{
		unsigned long long elapsed =
			GetTickCount64() - m_stageEnterTime;

		if (elapsed < BANNER_TIME)
		{
			float bannerW = 520.0f;
			float bannerH = 92.0f;

			float bannerX = (screenW - bannerW) * 0.5f;
			float bannerY = 150.0f;

			GraphicEngine::DrawRect(
				bannerX, bannerY, bannerW, bannerH,
				GraphicEngine::UI_PANEL
			);

			GraphicEngine::DrawFrame(
				bannerX, bannerY, bannerW, bannerH,
				3.0f,
				GraphicEngine::UI_CYAN
			);

			char bannerText[64];

			sprintf_s(bannerText, "STAGE %d", m_currentStage);

			RECT titleRect{
				(LONG)(bannerX + 24.0f), (LONG)(bannerY + 8.0f),
				(LONG)(bannerX + bannerW - 10.0f), (LONG)(bannerY + 58.0f)
			};

			g2_FontDrawText(m_fontBig, titleRect, 0xFFFFFFFF, bannerText);

			RECT nameRect{
				(LONG)(bannerX + 26.0f), (LONG)(bannerY + 56.0f),
				(LONG)(bannerX + bannerW - 10.0f), (LONG)(bannerY + 86.0f)
			};

			g2_FontDrawText(
				m_fontBody, nameRect, 0xFF9CE8FF,
				g_stageName[m_currentStage]
			);
		}
	}

	// ---------------- 피격 효과 ----------------
	{
		unsigned long long sinceHit =
			GetTickCount64() - m_player.GetLastHitTime();

		if (
			m_player.GetLastHitTime() != 0 &&
			sinceHit < HIT_FLASH_TIME &&
			m_txVignette != -1
			)
		{
			float sourceW = (float)g2_TextureWidth(m_txVignette);
			float sourceH = (float)g2_TextureHeight(m_txVignette);

			if (sourceW > 0.0f && sourceH > 0.0f)
			{
				VEC2 position{ 0.0f, 0.0f };

				VEC2 scale{
					screenW / sourceW,
					((float)g2_GetScnH() - HUD_HEIGHT) / sourceH
				};

				g2_Draw2D(m_txVignette, nullptr, &position, &scale);
			}
		}
	}

	// ---------------- 조준점 ----------------
	if (m_txCrosshair != -1 && !m_player.IsDead())
	{
		VEC3i mousePos =
			GetGameInput()->MousePosition();

		//콘솔 위에 있을 때는 그리지 않는다
		if ((float)mousePos.y < (float)g2_GetScnH() - HUD_HEIGHT)
		{
			float sourceW = (float)g2_TextureWidth(m_txCrosshair);
			float sourceH = (float)g2_TextureHeight(m_txCrosshair);

			if (sourceW > 0.0f && sourceH > 0.0f)
			{
				float size = 34.0f;

				VEC2 position{
					(float)mousePos.x - size * 0.5f,
					(float)mousePos.y - size * 0.5f
				};

				VEC2 scale{
					size / sourceW,
					size / sourceH
				};

				g2_Draw2D(m_txCrosshair, nullptr, &position, &scale);
			}
		}
	}
}

//게임 화면 출력
int ScenePlay::Render()
{
	RenderWorld();
	RenderOverlay();
	RenderConsole();

	return 0;
}

//리소스 해제
int ScenePlay::Destroy()
{
	//몬스터 상태 정리
	for (int i = 0; i < m_mobCount; i++)
	{
		m_mobs[i].Destroy();
	}

	m_mobCount = 0;
	m_effectCount = 0;

	//몬스터 공용 이미지 해제
	GameMob::ReleaseSharedResources();

	//마린 해제
	m_player.Destroy();

	//맵 해제
	if (m_txMap != -1)
	{
		g2_TextureRelease(m_txMap);
		m_txMap = -1;
	}

	//전투 배경음 정지
	GameSound::StopBgm();

	//커서 복구
	g2_SetCursorShow(1);

	m_healPackCount = 0;

	//UI 이미지 해제
	int* uiTextures[10] =
	{
		&m_txConsole,
		&m_txResourcePlate,
		&m_txCmdButton,
		&m_txIconMineral,
		&m_txIconGas,
		&m_txIconSupply,
		&m_txCrosshair,
		&m_txVignette,
		&m_txPortrait,
		&m_txHealPack
	};

	for (int i = 0; i < 10; i++)
	{
		if (*uiTextures[i] != -1)
		{
			g2_TextureRelease(*uiTextures[i]);
			*uiTextures[i] = -1;
		}
	}

	return 0;
}
