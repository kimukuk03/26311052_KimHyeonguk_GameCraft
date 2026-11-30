#include "GamePlayer.h"
#include "GameInput.h"
#include "GameSound.h"
#include "App.h"
#include "glc2d.h"

#include <Windows.h>
#include <cmath>
#include <cstdio>

namespace
{
	//사망 연출 한 장당 재생 시간
	const unsigned long long DEATH_FRAME_TIME = 130;

	//사격 자세를 유지하는 시간
	const unsigned long long ATTACK_POSE_TIME = 150;

	//총구 화염이 보이는 시간
	const unsigned long long MUZZLE_FLASH_TIME = 60;

	//스팀팩 지속 시간
	const unsigned long long STIM_DURATION = 12000;

	//스팀팩 재사용 대기 시간
	const unsigned long long STIM_COOLDOWN = 16000;

	//스팀팩 사용 시 소모하는 체력
	const int STIM_HP_COST = 10;

	//스팀팩 기본 이동 속도
	const float BASE_MOVE_SPEED = 150.0f;

	//스팀팩 기본 연사 간격
	const unsigned long long BASE_FIRE_INTERVAL = 100;
}

GamePlayer::GamePlayer()
{
	//텍스처 배열 초기화
	for (int i = 0; i < 16; i++)
	{
		m_txMove[i] = -1;
		m_txAttack[i] = -1;
	}

	for (int i = 0; i < 5; i++)
	{
		m_txDeath[i] = -1;
	}

	//마린 충돌 크기
	m_collisionW = 35.0f;
	m_collisionH = 35.0f;
}

int GamePlayer::Init()
{
	char path[256];

	//마린 이동 이미지 로드
	for (int i = 0; i < 16; i++)
	{
		sprintf_s(
			path,
			"resource/character/marine/move/move_%02d.png",
			i + 1
		);

		//컬러키를 0으로 넘겨 흰색이 사라지지 않게 한다
		m_txMove[i] =
			g2_TextureLoad(path, 0);
	}

	//마린 사격 이미지 로드
	for (int i = 0; i < 16; i++)
	{
		sprintf_s(
			path,
			"resource/character/marine/attack/attack_%02d.png",
			i + 1
		);

		m_txAttack[i] =
			g2_TextureLoad(path, 0);
	}

	//마린 사망 이미지 로드
	for (int i = 0; i < 5; i++)
	{
		sprintf_s(
			path,
			"resource/character/marine/death/death_%02d.png",
			i + 1
		);

		m_txDeath[i] =
			g2_TextureLoad(path, 0);
	}

	//총알 이미지 로드
	m_txBullet =
		g2_TextureLoad(
			"resource/character/marine/bullet/bullet_01.png", 0
		);

	//총구 화염 이미지 로드
	m_txMuzzleFlash =
		g2_TextureLoad(
			"resource/character/muzzle/muzzle_flash.png", 0
		);

	//마린 상태 초기화
	m_maxHp = 100;
	m_hp = 100;

	m_facingDir = 0;
	m_moveFrame = 0;
	m_isMoving = false;

	m_isDead = false;
	m_deathStartTime = 0;
	m_lastHitTime = 0;

	m_stimEndTime = 0;
	m_stimReadyTime = 0;

	m_moveSpeed = BASE_MOVE_SPEED;
	m_fireInterval = BASE_FIRE_INTERVAL;

	m_lastMoveAnimTime =
		GetTickCount64();

	m_lastShotTime = 0;

	m_muzzleFlashX = 0.0f;
	m_muzzleFlashY = 0.0f;

	m_bullets.clear();

	return 0;
}

//WASD 이동 처리
void GamePlayer::UpdateMovement(
	CollisionBox* collisionBoxes,
	int collisionCount,
	float mapWidth,
	float mapHeight
)
{
	//죽은 뒤에는 움직이지 않는다
	if (m_isDead)
	{
		m_isMoving = false;
		return;
	}

	//프레임 시간을 초 단위로 변환
	float deltaTime =
		g_pApp->GetGameTime()->GetDeltaTime()
		/ 1000.0f;

	//프레임이 순간적으로 너무 길어지는 경우 제한
	if (deltaTime > 0.05f)
	{
		deltaTime = 0.05f;
	}

	float inputX = 0.0f;
	float inputY = 0.0f;

	//왼쪽 이동
	if (GetGameInput()->GetKeyState('A'))
	{
		inputX -= 1.0f;
	}

	//오른쪽 이동
	if (GetGameInput()->GetKeyState('D'))
	{
		inputX += 1.0f;
	}

	//위쪽 이동
	if (GetGameInput()->GetKeyState('W'))
	{
		inputY -= 1.0f;
	}

	//아래쪽 이동
	if (GetGameInput()->GetKeyState('S'))
	{
		inputY += 1.0f;
	}

	//키 입력이 있는지 확인
	m_isMoving =
		inputX != 0.0f ||
		inputY != 0.0f;

	//대각선 이동이 직선보다 빨라지지 않도록 보정
	if (
		inputX != 0.0f &&
		inputY != 0.0f
		)
	{
		inputX *= 0.707106f;
		inputY *= 0.707106f;
	}

	//이번 프레임 이동 거리
	float moveX =
		inputX *
		m_moveSpeed *
		deltaTime;

	float moveY =
		inputY *
		m_moveSpeed *
		deltaTime;

	//X축 이동 예정 위치
	float nextX =
		m_x + moveX;

	//X축 충돌 검사
	if (!CheckCollision(
		nextX,
		m_y,
		collisionBoxes,
		collisionCount
	))
	{
		m_x = nextX;
	}

	//Y축 이동 예정 위치
	float nextY =
		m_y + moveY;

	//Y축 충돌 검사
	if (!CheckCollision(
		m_x,
		nextY,
		collisionBoxes,
		collisionCount
	))
	{
		m_y = nextY;
	}

	//맵 왼쪽 제한
	if (m_x < 0.0f)
	{
		m_x = 0.0f;
	}

	//맵 위쪽 제한
	if (m_y < 0.0f)
	{
		m_y = 0.0f;
	}

	//맵 오른쪽 제한
	if (m_x > mapWidth - m_collisionW)
	{
		m_x =
			mapWidth - m_collisionW;
	}

	//맵 아래쪽 제한
	if (m_y > mapHeight - m_collisionH)
	{
		m_y =
			mapHeight - m_collisionH;
	}

	unsigned long long currentTime =
		GetTickCount64();

	//이동 중일 때 애니메이션 재생
	if (m_isMoving)
	{
		if (
			currentTime - m_lastMoveAnimTime
			> 180
			)
		{
			m_moveFrame++;

			if (m_moveFrame >= 2)
			{
				m_moveFrame = 0;
			}

			m_lastMoveAnimTime =
				currentTime;
		}
	}
	else
	{
		//정지하면 첫 번째 프레임 사용
		m_moveFrame = 0;
	}
}

//마우스 조준과 사격 처리
void GamePlayer::UpdateCombat(
	float cameraX,
	float cameraY,
	float cameraZoom,
	CollisionBox* collisionBoxes,
	int collisionCount
)
{
	unsigned long long currentTime =
		GetTickCount64();

	//스팀팩 효과가 끝나면 원래 능력치로 되돌린다
	if (
		m_stimEndTime != 0 &&
		currentTime >= m_stimEndTime
		)
	{
		m_stimEndTime = 0;

		m_moveSpeed = BASE_MOVE_SPEED;
		m_fireInterval = BASE_FIRE_INTERVAL;
	}

	//살아있을 때만 조준하고 쏜다
	if (!m_isDead)
	{
		//F 키를 누르는 순간 스팀팩 사용
		if (
			GetGameInput()->GetKeyState('F')
			== EInput::EINPUT_DOWN
			)
		{
			UseStimPack();
		}

		//마우스 방향으로 마린 회전
		UpdateDirection(
			cameraX,
			cameraY,
			cameraZoom
		);

		//좌클릭을 누르고 있는 동안 연사
		if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
		{
			if (
				currentTime - m_lastShotTime
				>= m_fireInterval
				)
			{
				ShootBullet(
					cameraX,
					cameraY,
					cameraZoom
				);
			}
		}
	}

	//프레임 시간을 초 단위로 변환
	float deltaTime =
		g_pApp->GetGameTime()->GetDeltaTime()
		/ 1000.0f;

	if (deltaTime > 0.05f)
	{
		deltaTime = 0.05f;
	}

	//모든 총알 이동
	for (int i = 0; i < (int)m_bullets.size(); i++)
	{
		m_bullets[i].x +=
			m_bullets[i].dirX
			* m_bullets[i].speed
			* deltaTime;

		m_bullets[i].y +=
			m_bullets[i].dirY
			* m_bullets[i].speed
			* deltaTime;

		//총알 수명 감소
		m_bullets[i].life -=
			deltaTime;
	}

	//충돌하거나 수명이 끝난 총알 삭제
	for (
		int i = (int)m_bullets.size() - 1;
		i >= 0;
		i--
		)
	{
		bool removeBullet =
			false;

		//지형에 맞은 총알 삭제
		if (
			CheckBulletCollision(
				m_bullets[i].x,
				m_bullets[i].y,
				collisionBoxes,
				collisionCount
			)
			)
		{
			removeBullet = true;
		}

		//수명이 끝난 총알 삭제
		if (m_bullets[i].life <= 0.0f)
		{
			removeBullet = true;
		}

		if (removeBullet)
		{
			m_bullets.erase(
				m_bullets.begin() + i
			);
		}
	}
}

//마우스 방향을 8방향으로 변환
void GamePlayer::UpdateDirection(
	float cameraX,
	float cameraY,
	float cameraZoom
)
{
	VEC3i mousePos =
		GetGameInput()->MousePosition();

	//눈에 보이는 마린 스프라이트의 한가운데를 기준으로 삼는다
	float marineCenterX;
	float marineCenterY;

	GetSpriteCenter(
		marineCenterX,
		marineCenterY
	);

	//화면상의 마린 중심 좌표
	float playerScreenX =
		(marineCenterX - cameraX)
		* cameraZoom;

	float playerScreenY =
		(marineCenterY - cameraY)
		* cameraZoom;

	//마린에서 마우스로 향하는 방향
	float dx =
		(float)mousePos.x -
		playerScreenX;

	float dy =
		(float)mousePos.y -
		playerScreenY;

	//조준 각도 저장 (총알 회전에 사용)
	m_aimAngle = atan2f(dy, dx);

	//각도 계산
	float angle =
		m_aimAngle
		* 180.0f
		/ 3.14159265f;

	//오른쪽
	if (
		angle >= -22.5f &&
		angle < 22.5f
		)
	{
		m_facingDir = 6;
	}
	//오른쪽 아래
	else if (
		angle >= 22.5f &&
		angle < 67.5f
		)
	{
		m_facingDir = 7;
	}
	//아래
	else if (
		angle >= 67.5f &&
		angle < 112.5f
		)
	{
		m_facingDir = 0;
	}
	//왼쪽 아래
	else if (
		angle >= 112.5f &&
		angle < 157.5f
		)
	{
		m_facingDir = 1;
	}
	//왼쪽
	else if (
		angle >= 157.5f ||
		angle < -157.5f
		)
	{
		m_facingDir = 2;
	}
	//왼쪽 위
	else if (
		angle >= -157.5f &&
		angle < -112.5f
		)
	{
		m_facingDir = 3;
	}
	//위
	else if (
		angle >= -112.5f &&
		angle < -67.5f
		)
	{
		m_facingDir = 4;
	}
	//오른쪽 위
	else
	{
		m_facingDir = 5;
	}
}

//그려지는 마린 스프라이트의 한가운데 (월드 좌표)
void GamePlayer::GetSpriteCenter(
	float& centerX,
	float& centerY
)
{
	//현재 방향의 첫 번째 프레임 기준
	int textureIndex =
		m_facingDir * 2;

	float marineWidth =
		(float)g2_TextureWidth(
			m_txMove[textureIndex]
		)
		* m_renderScale;

	float marineHeight =
		(float)g2_TextureHeight(
			m_txMove[textureIndex]
		)
		* m_renderScale;

	//이미지를 못 읽은 경우에는 충돌 박스를 쓴다
	if (marineWidth <= 0.0f || marineHeight <= 0.0f)
	{
		centerX = GetCenterX();
		centerY = GetCenterY();
		return;
	}

	centerX = m_x + marineWidth * 0.5f;
	centerY = m_y + marineHeight * 0.5f;
}

//총구 위치 계산
//방향별 오프셋 표 대신, 마린 한가운데에서 조준 방향으로
//총신 길이만큼 밀어낸 지점을 총구로 삼는다.
//이렇게 하면 어느 방향을 보든 총알이 몸 앞에서 나간다.
void GamePlayer::GetMuzzlePosition(
	float& muzzleX,
	float& muzzleY
)
{
	float centerX;
	float centerY;

	GetSpriteCenter(centerX, centerY);

	//현재 방향의 첫 번째 프레임 기준 크기
	int textureIndex =
		m_facingDir * 2;

	float marineWidth =
		(float)g2_TextureWidth(
			m_txMove[textureIndex]
		)
		* m_renderScale;

	if (marineWidth <= 0.0f)
	{
		marineWidth = m_collisionW;
	}

	//몸 바깥으로 살짝 나오는 거리
	float muzzleRadius =
		marineWidth * 0.46f;

	muzzleX =
		centerX + cosf(m_aimAngle) * muzzleRadius;

	muzzleY =
		centerY + sinf(m_aimAngle) * muzzleRadius;
}

void GamePlayer::ShootBullet(
	float cameraX,
	float cameraY,
	float cameraZoom
)
{
	VEC3i mousePos =
		GetGameInput()->MousePosition();

	float muzzleX;
	float muzzleY;

	//현재 방향의 총구 위치 가져오기
	GetMuzzlePosition(
		muzzleX,
		muzzleY
	);

	float muzzleScreenX =
		(muzzleX - cameraX)
		* cameraZoom;

	float muzzleScreenY =
		(muzzleY - cameraY)
		* cameraZoom;

	//총구에서 마우스로 향하는 방향
	float dx =
		(float)mousePos.x
		- muzzleScreenX;

	float dy =
		(float)mousePos.y
		- muzzleScreenY;

	float length =
		sqrtf(
			dx * dx +
			dy * dy
		);

	if (length < 1.0f)
	{
		return;
	}

	dx /= length;
	dy /= length;

	Bullet bullet;

	//총구 바로 앞에서 총알 생성
	bullet.x =
		muzzleX + dx * 4.0f;

	bullet.y =
		muzzleY + dy * 4.0f;

	bullet.dirX = dx;
	bullet.dirY = dy;

	bullet.speed = 850.0f;
	bullet.life = 2.0f;

	m_bullets.push_back(bullet);

	//총구 화염 위치 저장
	m_muzzleFlashX =
		muzzleX;

	m_muzzleFlashY =
		muzzleY;

	//화염 표시 시작 시간
	m_lastShotTime =
		GetTickCount64();

	//사격음
	GameSound::Play(
		GameSound::SND_MARINE_FIRE
	);
}

//마린과 장애물 충돌 검사
bool GamePlayer::CheckCollision(
	float x,
	float y,
	CollisionBox* collisionBoxes,
	int collisionCount
)
{
	for (int i = 0; i < collisionCount; i++)
	{
		CollisionBox& box =
			collisionBoxes[i];

		if (
			x < box.x + box.width &&
			x + m_collisionW > box.x &&
			y < box.y + box.height &&
			y + m_collisionH > box.y
			)
		{
			return true;
		}
	}

	return false;
}

//총알과 지형 충돌 검사
bool GamePlayer::CheckBulletCollision(
	float x,
	float y,
	CollisionBox* collisionBoxes,
	int collisionCount
)
{
	//총알 충돌 범위
	float bulletRadius =
		2.0f;

	for (int i = 0; i < collisionCount; i++)
	{
		CollisionBox& box =
			collisionBoxes[i];

		if (
			x + bulletRadius > box.x &&
			x - bulletRadius < box.x + box.width &&
			y + bulletRadius > box.y &&
			y - bulletRadius < box.y + box.height
			)
		{
			return true;
		}
	}

	return false;
}

void GamePlayer::Render(
	float cameraX,
	float cameraY,
	float cameraZoom
)
{
	unsigned long long currentTime =
		GetTickCount64();

	//총알 출력
	for (int i = 0; i < (int)m_bullets.size(); i++)
	{
		//총알 이미지를 좌표 한가운데에 맞춰 그린다
		float bulletDrawW =
			(float)g2_TextureWidth(m_txBullet)
			* 0.035f * cameraZoom;

		float bulletDrawH =
			(float)g2_TextureHeight(m_txBullet)
			* 0.035f * cameraZoom;

		VEC2 bulletPosition{
			(m_bullets[i].x - cameraX) * cameraZoom
				- bulletDrawW * 0.5f,

			(m_bullets[i].y - cameraY) * cameraZoom
				- bulletDrawH * 0.5f
		};

		VEC2 bulletScale{
			0.035f * cameraZoom,
			0.035f * cameraZoom
		};

		g2_Draw2D(
			m_txBullet,
			nullptr,
			&bulletPosition,
			&bulletScale
		);
	}

	//마린 위치
	VEC2 marinePosition{
		(m_x - cameraX)
			* cameraZoom,

		(m_y - cameraY)
			* cameraZoom
	};

	VEC2 marineScale{
		m_renderScale
			* cameraZoom,

		m_renderScale
			* cameraZoom
	};

	//사망 연출
	if (m_isDead)
	{
		int deathFrame =
			(int)(
				(currentTime - m_deathStartTime)
				/ DEATH_FRAME_TIME
				);

		if (deathFrame > 4)
		{
			deathFrame = 4;
		}

		if (m_txDeath[deathFrame] != -1)
		{
			//마지막 장면은 서서히 옅어지게 한다
			unsigned long long elapsed =
				currentTime - m_deathStartTime;

			unsigned long long fadeStart =
				DEATH_FRAME_TIME * 5;

			unsigned long alpha = 255;

			if (elapsed > fadeStart)
			{
				unsigned long long fade =
					elapsed - fadeStart;

				if (fade >= 600)
				{
					alpha = 40;
				}
				else
				{
					alpha =
						(unsigned long)(255 - (fade * 215) / 600);
				}
			}

			unsigned long deathColor =
				(alpha << 24) | 0x00FFFFFF;

			g2_Draw2D(
				m_txDeath[deathFrame],
				nullptr,
				&marinePosition,
				&marineScale,
				nullptr,
				0.0f,
				deathColor
			);
		}

		return;
	}

	//최근에 쐈으면 사격 자세, 아니면 이동 자세
	bool isShooting =
		(currentTime - m_lastShotTime)
		< ATTACK_POSE_TIME;

	int textureIndex =
		m_facingDir * 2
		+ m_moveFrame;

	int marineTexture =
		isShooting
		? m_txAttack[textureIndex]
		: m_txMove[textureIndex];

	//사격 이미지가 없으면 이동 이미지로 대체
	if (marineTexture == -1)
	{
		marineTexture =
			m_txMove[textureIndex];
	}

	//스팀팩 중에는 붉게 달아오른 색으로 그린다
	unsigned long marineColor =
		IsStimActive()
		? 0xFFFF9A8A
		: 0xFFFFFFFF;

	//마린 출력
	g2_Draw2D(
		marineTexture,
		nullptr,
		&marinePosition,
		&marineScale,
		nullptr,
		0.0f,
		marineColor
	);

	//총구 화염 출력
	if (
		m_txMuzzleFlash != -1 &&
		(currentTime - m_lastShotTime) < MUZZLE_FLASH_TIME
		)
	{
		float flashSourceW =
			(float)g2_TextureWidth(m_txMuzzleFlash);

		float flashSourceH =
			(float)g2_TextureHeight(m_txMuzzleFlash);

		if (flashSourceW > 0.0f && flashSourceH > 0.0f)
		{
			//화면에서 약 26픽셀 크기로 보이게 맞춘다
			float flashSize = 26.0f * cameraZoom;

			VEC2 flashScale{
				flashSize / flashSourceW,
				flashSize / flashSourceH
			};

			VEC2 flashPosition{
				(m_muzzleFlashX - cameraX) * cameraZoom
					- flashSize * 0.5f,

				(m_muzzleFlashY - cameraY) * cameraZoom
					- flashSize * 0.5f
			};

			g2_Draw2D(
				m_txMuzzleFlash,
				nullptr,
				&flashPosition,
				&flashScale
			);
		}
	}
}

//피격 처리
int GamePlayer::Damage(int damage)
{
	//이미 죽었으면 더 이상 처리하지 않는다
	if (m_isDead)
	{
		return 0;
	}

	m_lastHitTime =
		GetTickCount64();

	int remainHp =
		GameCharacter::Damage(damage);

	if (remainHp <= 0)
	{
		m_isDead = true;

		m_deathStartTime =
			GetTickCount64();

		GameSound::Play(
			GameSound::SND_MARINE_DEATH
		);
	}
	else
	{
		//피격음이 너무 겹치지 않게 간격을 둔다
		GameSound::PlayThrottled(
			GameSound::SND_MARINE_HURT,
			180
		);
	}

	return remainHp;
}

bool GamePlayer::IsDead() const
{
	return m_isDead;
}

//사망 연출이 끝났는지
bool GamePlayer::IsDeathAnimFinished() const
{
	if (!m_isDead)
	{
		return false;
	}

	return (GetTickCount64() - m_deathStartTime)
		> (DEATH_FRAME_TIME * 5 + 400);
}

//스팀팩 사용
void GamePlayer::UseStimPack()
{
	if (m_isDead)
	{
		return;
	}

	unsigned long long currentTime =
		GetTickCount64();

	//아직 재사용 대기 중
	if (currentTime < m_stimReadyTime)
	{
		return;
	}

	//체력을 지불할 수 없으면 사용하지 못한다
	if (m_hp <= STIM_HP_COST)
	{
		return;
	}

	m_hp -= STIM_HP_COST;

	m_stimEndTime = currentTime + STIM_DURATION;
	m_stimReadyTime = currentTime + STIM_COOLDOWN;

	//이동 속도와 연사 속도를 올린다
	m_moveSpeed = BASE_MOVE_SPEED * 1.5f;
	m_fireInterval = BASE_FIRE_INTERVAL / 2;

	GameSound::Play(
		GameSound::SND_MARINE_STIM
	);
}

bool GamePlayer::IsStimActive() const
{
	if (m_stimEndTime == 0)
	{
		return false;
	}

	return GetTickCount64() < m_stimEndTime;
}

bool GamePlayer::IsStimReady() const
{
	if (m_isDead)
	{
		return false;
	}

	return GetTickCount64() >= m_stimReadyTime;
}

float GamePlayer::GetStimRemainSeconds() const
{
	if (!IsStimActive())
	{
		return 0.0f;
	}

	return (float)(m_stimEndTime - GetTickCount64()) / 1000.0f;
}

unsigned long long GamePlayer::GetLastHitTime() const
{
	return m_lastHitTime;
}

int GamePlayer::GetBulletCount() const
{
	return (int)m_bullets.size();
}

//마린 리소스 해제
int GamePlayer::Destroy()
{
	//마린 이동 이미지 해제
	for (int i = 0; i < 16; i++)
	{
		if (m_txMove[i] != -1)
		{
			g2_TextureRelease(m_txMove[i]);
			m_txMove[i] = -1;
		}

		if (m_txAttack[i] != -1)
		{
			g2_TextureRelease(m_txAttack[i]);
			m_txAttack[i] = -1;
		}
	}

	//사망 이미지 해제
	for (int i = 0; i < 5; i++)
	{
		if (m_txDeath[i] != -1)
		{
			g2_TextureRelease(m_txDeath[i]);
			m_txDeath[i] = -1;
		}
	}

	//총알 이미지 해제
	if (m_txBullet != -1)
	{
		g2_TextureRelease(m_txBullet);
		m_txBullet = -1;
	}

	//총구 화염 이미지 해제
	if (m_txMuzzleFlash != -1)
	{
		g2_TextureRelease(m_txMuzzleFlash);
		m_txMuzzleFlash = -1;
	}

	m_bullets.clear();

	return 0;
}

//총알과 적 충돌 검사
int GamePlayer::CheckBulletHit(
	float x,
	float y,
	float width,
	float height,
	float* outHitX,
	float* outHitY,
	int maxOut
)
{
	int hitCount = 0;

	//뒤에서부터 검사해야 erase가 안전함
	for (
		int i = (int)m_bullets.size() - 1;
		i >= 0;
		i--
		)
	{
		//총알이 적의 충돌박스 안에 들어왔는지 확인
		if (
			m_bullets[i].x >= x &&
			m_bullets[i].x <= x + width &&
			m_bullets[i].y >= y &&
			m_bullets[i].y <= y + height
			)
		{
			//맞은 위치를 돌려준다
			if (
				outHitX != nullptr &&
				outHitY != nullptr &&
				hitCount < maxOut
				)
			{
				outHitX[hitCount] = m_bullets[i].x;
				outHitY[hitCount] = m_bullets[i].y;
			}

			//맞은 총알 삭제
			m_bullets.erase(
				m_bullets.begin() + i
			);

			hitCount++;
		}
	}

	return hitCount;
}
