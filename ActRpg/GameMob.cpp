#include "GameMob.h"
#include "GameSound.h"
#include "glc2d.h"

#include <Windows.h>
#include <cmath>
#include <cstdio>

namespace
{
	//사망 연출 한 장당 재생 시간
	const unsigned long long DEATH_FRAME_TIME = 120;

	//공격 동작을 보여주는 시간
	const unsigned long long ATTACK_ANIM_TIME = 320;

	//8방향 이미지 파일 이름
	const char* g_directionName[8] =
	{
		"down",
		"down_left",
		"left",
		"up_left",
		"up",
		"up_right",
		"right",
		"down_right"
	};
}

int  GameMob::s_txMove[3][8][4];
int  GameMob::s_txZerglingAttack[8][4];
int  GameMob::s_txZerglingAttackEffect[4];
int  GameMob::s_txZerglingDeath[5];
int  GameMob::s_txSplat[5];
int  GameMob::s_txProjectile = -1;

bool GameMob::s_loaded[3] =
{
	false, false, false
};

bool GameMob::s_commonLoaded = false;

GameMob::GameMob()
{
}

void GameMob::LoadSharedResources(MobType type)
{
	char path[256];

	//모든 몬스터가 함께 쓰는 이펙트
	if (!s_commonLoaded)
	{
		//사망 이펙트
		for (int i = 0; i < 5; i++)
		{
			sprintf_s(
				path,
				"resource/effect/splat_%02d.png",
				i + 1
			);

			//컬러키를 0으로 넘겨 흰색이 사라지지 않게 한다
			s_txSplat[i] =
				g2_TextureLoad(path, 0);
		}

		//히드라 투사체
		s_txProjectile =
			g2_TextureLoad(
				"resource/character/hydralisk/projectile/projectile_01.png", 0
			);

		s_commonLoaded = true;
	}

	int typeIndex =
		(int)type;

	if (s_loaded[typeIndex])
	{
		return;
	}

	const char* basePath = "";

	if (type == MobType::ZERGLING)
	{
		basePath =
			"resource/character/zergling_split_assets/move";
	}
	else if (type == MobType::HYDRALISK)
	{
		basePath =
			"resource/character/hydralisk/move";
	}
	else
	{
		basePath =
			"resource/character/ultralisk/move";
	}

	//8방향 x 4프레임 자동 로드
	for (int dir = 0; dir < 8; dir++)
	{
		for (int frame = 0; frame < 4; frame++)
		{
			sprintf_s(
				path,
				"%s/move_%s_%02d.png",
				basePath,
				g_directionName[dir],
				frame + 1
			);

			s_txMove[typeIndex][dir][frame] =
				g2_TextureLoad(path, 0);
		}
	}

	//저글링만 공격 동작과 사망 이미지를 따로 가지고 있다
	if (type == MobType::ZERGLING)
	{
		for (int dir = 0; dir < 8; dir++)
		{
			for (int frame = 0; frame < 4; frame++)
			{
				sprintf_s(
					path,
					"resource/character/zergling_split_assets/attack/attack_%s_%02d.png",
					g_directionName[dir],
					frame + 1
				);

				s_txZerglingAttack[dir][frame] =
					g2_TextureLoad(path, 0);
			}
		}

		for (int frame = 0; frame < 4; frame++)
		{
			sprintf_s(
				path,
				"resource/character/zergling_split_assets/attack_effect/attack_effect_%02d.png",
				frame + 1
			);

			s_txZerglingAttackEffect[frame] =
				g2_TextureLoad(path, 0);
		}

		for (int frame = 0; frame < 5; frame++)
		{
			sprintf_s(
				path,
				"resource/character/zergling_split_assets/death/death_%02d.png",
				frame + 1
			);

			s_txZerglingDeath[frame] =
				g2_TextureLoad(path, 0);
		}
	}

	s_loaded[typeIndex] = true;
}

int GameMob::Init(MobType type)
{
	m_type = type;

	LoadSharedResources(type);

	m_projectiles.clear();

	m_isDead = false;
	m_deathStartTime = 0;
	m_attackAnimStartTime = 0;

	m_dropHealPack = false;
	m_healPackTaken = false;

	m_facingDir = 0;
	m_moveFrame = 0;

	m_isMoving = false;

	m_lastMoveAnimTime =
		GetTickCount64();

	m_lastAttackTime = 0;

	//저글링
	if (type == MobType::ZERGLING)
	{
		m_maxHp = 100;
		m_hp = 100;

		m_moveSpeed = 80.0f;

		m_collisionW = 45.0f;
		m_collisionH = 45.0f;

		m_renderScale = 0.30f;

		m_attackType =
			MobAttackType::MELEE;

		m_attackRange = 55.0f;

		m_attackDamage = 10;

		m_attackCooldown = 700;
	}

	//히드라
	else if (type == MobType::HYDRALISK)
	{
		m_maxHp = 180;
		m_hp = 180;

		m_moveSpeed = 60.0f;

		m_collisionW = 55.0f;
		m_collisionH = 55.0f;

		m_renderScale = 0.24f;

		m_attackType =
			MobAttackType::RANGED;

		m_attackRange = 260.0f;

		m_attackDamage = 15;

		m_attackCooldown = 1000;
	}

	//울트라
	else
	{
		//세 마리가 함께 나오므로 한 마리당 체력을 낮췄다
		m_maxHp = 480;
		m_hp = 480;

		//보스다운 압박감을 주도록 이동 속도를 크게 올렸다
		m_moveSpeed = 112.0f;

		m_collisionW = 90.0f;
		m_collisionH = 80.0f;

		m_renderScale = 0.42f;

		m_attackType =
			MobAttackType::MELEE;

		m_attackRange = 95.0f;

		m_attackDamage = 25;

		m_attackCooldown = 900;
	}

	return 0;
}

void GameMob::Update(
	GameCharacter* target,
	float deltaTime,
	CollisionBox* collisionBoxes,
	int collisionCount
)
{
	if (target == nullptr)
	{
		return;
	}

	//죽었어도 이미 발사된 히드라 탄은 이동
	UpdateProjectiles(
		target,
		deltaTime,
		collisionBoxes,
		collisionCount
	);

	if (m_isDead)
	{
		return;
	}

	//마린이 죽으면 더 이상 쫓지 않는다
	if (target->IsDead())
	{
		m_isMoving = false;
		return;
	}

	float targetX =
		target->GetCenterX();

	float targetY =
		target->GetCenterY();

	float dx =
		targetX - GetCenterX();

	float dy =
		targetY - GetCenterY();

	float distance =
		sqrtf(
			dx * dx +
			dy * dy
		);

	if (distance < 1.0f)
	{
		return;
	}

	//마린 방향으로 바라보기
	UpdateDirection(
		dx,
		dy
	);

	//공격 사거리보다 멀면 추적
	if (distance > m_attackRange)
	{
		m_isMoving = true;

		dx /= distance;
		dy /= distance;

		float moveX =
			dx *
			m_moveSpeed *
			deltaTime;

		float moveY =
			dy *
			m_moveSpeed *
			deltaTime;

		float nextX =
			m_x + moveX;

		if (!CheckCollision(
			nextX,
			m_y,
			collisionBoxes,
			collisionCount
		))
		{
			m_x = nextX;
		}

		float nextY =
			m_y + moveY;

		if (!CheckCollision(
			m_x,
			nextY,
			collisionBoxes,
			collisionCount
		))
		{
			m_y = nextY;
		}
	}
	else
	{
		//사거리 안에서는 멈추고 공격
		m_isMoving = false;

		AttackTarget(
			target,
			targetX,
			targetY
		);
	}

	//이동 애니메이션
	unsigned long long currentTime =
		GetTickCount64();

	if (m_isMoving)
	{
		if (
			currentTime - m_lastMoveAnimTime
			> 120
			)
		{
			m_moveFrame++;

			if (m_moveFrame >= 4)
			{
				m_moveFrame = 0;
			}

			m_lastMoveAnimTime =
				currentTime;
		}
	}
	else
	{
		m_moveFrame = 0;
	}
}

void GameMob::UpdateDirection(
	float dx,
	float dy
)
{
	float angle =
		atan2f(dy, dx)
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

void GameMob::AttackTarget(
	GameCharacter* target,
	float targetX,
	float targetY
)
{
	unsigned long long currentTime =
		GetTickCount64();

	if (
		currentTime - m_lastAttackTime
		< m_attackCooldown
		)
	{
		return;
	}

	//공격 동작 시작
	m_attackAnimStartTime = currentTime;

	//공격 사운드
	if (m_type == MobType::ZERGLING)
	{
		GameSound::PlayThrottled(
			GameSound::SND_ZERGLING_ATTACK,
			90
		);
	}
	else if (m_type == MobType::HYDRALISK)
	{
		GameSound::PlayThrottled(
			GameSound::SND_HYDRA_FIRE,
			90
		);
	}
	else
	{
		GameSound::Play(
			GameSound::SND_ULTRA_ATTACK
		);
	}

	//근접 공격
	if (
		m_attackType ==
		MobAttackType::MELEE
		)
	{
		target->Damage(
			m_attackDamage
		);

		//울트라는 타격음을 한 번 더 얹는다
		if (m_type == MobType::ULTRALISK)
		{
			GameSound::Play(
				GameSound::SND_ULTRA_HIT
			);
		}
	}

	//원거리 공격
	else
	{
		ShootProjectile(
			targetX,
			targetY
		);
	}

	m_lastAttackTime =
		currentTime;
}

void GameMob::ShootProjectile(
	float targetX,
	float targetY
)
{
	float startX =
		GetCenterX();

	float startY =
		GetCenterY();

	float dx =
		targetX - startX;

	float dy =
		targetY - startY;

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

	MobProjectile projectile;

	projectile.x = startX;
	projectile.y = startY;

	projectile.dirX = dx;
	projectile.dirY = dy;

	projectile.speed = 430.0f;
	projectile.life = 2.6f;

	m_projectiles.push_back(
		projectile
	);
}

void GameMob::UpdateProjectiles(
	GameCharacter* target,
	float deltaTime,
	CollisionBox* collisionBoxes,
	int collisionCount
)
{
	for (
		int i = (int)m_projectiles.size() - 1;
		i >= 0;
		i--
		)
	{
		MobProjectile& p =
			m_projectiles[i];

		p.x +=
			p.dirX *
			p.speed *
			deltaTime;

		p.y +=
			p.dirY *
			p.speed *
			deltaTime;

		p.life -= deltaTime;

		bool remove =
			false;

		//지형 충돌
		for (
			int j = 0;
			j < collisionCount;
			j++
			)
		{
			CollisionBox& box =
				collisionBoxes[j];

			if (
				p.x >= box.x &&
				p.x <= box.x + box.width &&
				p.y >= box.y &&
				p.y <= box.y + box.height
				)
			{
				remove = true;
				break;
			}
		}

		//마린 충돌
		if (!remove && !target->IsDead())
		{
			float playerX = target->GetX();
			float playerY = target->GetY();

			float playerW = target->GetCollisionWidth();
			float playerH = target->GetCollisionHeight();

			if (
				p.x >= playerX &&
				p.x <= playerX + playerW &&
				p.y >= playerY &&
				p.y <= playerY + playerH
				)
			{
				target->Damage(
					m_attackDamage
				);

				GameSound::PlayThrottled(
					GameSound::SND_HYDRA_HIT,
					120
				);

				remove = true;
			}
		}

		if (p.life <= 0.0f)
		{
			remove = true;
		}

		if (remove)
		{
			m_projectiles.erase(
				m_projectiles.begin() + i
			);
		}
	}
}

bool GameMob::CheckCollision(
	float x,
	float y,
	CollisionBox* collisionBoxes,
	int collisionCount
)
{
	for (
		int i = 0;
		i < collisionCount;
		i++
		)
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

int GameMob::Damage(int damage)
{
	if (m_isDead)
	{
		return 0;
	}

	int remainHp =
		GameCharacter::Damage(damage);

	if (remainHp <= 0)
	{
		m_isDead = true;

		m_deathStartTime =
			GetTickCount64();

		//종류에 따라 힐팩을 남길 확률을 정한다
		int dropChance = 30;

		if (m_type == MobType::HYDRALISK)
		{
			dropChance = 45;
		}
		else if (m_type == MobType::ULTRALISK)
		{
			//보스는 반드시 남긴다
			dropChance = 100;
		}

		//시간 값을 섞어 간단한 난수로 쓴다
		int roll =
			(int)((m_deathStartTime / 7 + (unsigned long long)(m_x + m_y)) % 100);

		m_dropHealPack = roll < dropChance;

		//종류별 사망음
		if (m_type == MobType::ZERGLING)
		{
			GameSound::Play(
				GameSound::SND_ZERGLING_DEATH
			);
		}
		else if (m_type == MobType::HYDRALISK)
		{
			GameSound::Play(
				GameSound::SND_HYDRA_DEATH
			);
		}
		else
		{
			GameSound::Play(
				GameSound::SND_ULTRA_DEATH
			);
		}
	}

	return remainHp;
}

bool GameMob::IsDead() const
{
	return m_isDead;
}

MobType GameMob::GetType() const
{
	return m_type;
}

//힐팩 드랍 여부를 한 번만 돌려준다
bool GameMob::TakeHealPackDrop()
{
	if (!m_dropHealPack || m_healPackTaken)
	{
		return false;
	}

	m_healPackTaken = true;

	return true;
}

void GameMob::PushBy(float dx, float dy)
{
	m_x += dx;
	m_y += dy;
}

//사망 연출과 시체
void GameMob::RenderCorpse(
	float cameraX,
	float cameraY,
	float cameraZoom
)
{
	if (!m_isDead)
	{
		return;
	}

	unsigned long long elapsed =
		GetTickCount64() - m_deathStartTime;

	int frame =
		(int)(elapsed / DEATH_FRAME_TIME);

	if (frame > 4)
	{
		frame = 4;
	}

	//마지막 장면부터 서서히 옅어져 시체로 남는다
	unsigned long alpha = 255;

	unsigned long long fadeStart =
		DEATH_FRAME_TIME * 5;

	if (elapsed > fadeStart)
	{
		unsigned long long fade =
			elapsed - fadeStart;

		if (fade >= 900)
		{
			alpha = 70;
		}
		else
		{
			alpha =
				(unsigned long)(255 - (fade * 185) / 900);
		}
	}

	unsigned long corpseColor =
		(alpha << 24) | 0x00FFFFFF;

	//저글링은 전용 사망 이미지를 쓴다
	if (m_type == MobType::ZERGLING)
	{
		int texture =
			s_txZerglingDeath[frame];

		if (texture == -1)
		{
			return;
		}

		VEC2 position{
			(m_x - cameraX) * cameraZoom,
			(m_y - cameraY) * cameraZoom
		};

		VEC2 scale{
			m_renderScale * cameraZoom,
			m_renderScale * cameraZoom
		};

		g2_Draw2D(
			texture,
			nullptr,
			&position,
			&scale,
			nullptr,
			0.0f,
			corpseColor
		);

		return;
	}

	//히드라와 울트라는 공용 이펙트를 쓴다
	int texture =
		s_txSplat[frame];

	if (texture == -1)
	{
		return;
	}

	float sourceW =
		(float)g2_TextureWidth(texture);

	float sourceH =
		(float)g2_TextureHeight(texture);

	if (sourceW <= 0.0f || sourceH <= 0.0f)
	{
		return;
	}

	//충돌 박스보다 조금 크게 깔아 준다
	float splatSize =
		m_collisionW * 1.5f * cameraZoom;

	VEC2 scale{
		splatSize / sourceW,
		splatSize / sourceH
	};

	VEC2 position{
		(GetCenterX() - cameraX) * cameraZoom
			- splatSize * 0.5f,

		(GetCenterY() - cameraY) * cameraZoom
			- splatSize * 0.5f
	};

	g2_Draw2D(
		texture,
		nullptr,
		&position,
		&scale,
		nullptr,
		0.0f,
		corpseColor
	);
}

void GameMob::Render(
	float cameraX,
	float cameraY,
	float cameraZoom
)
{
	unsigned long long currentTime =
		GetTickCount64();

	//살아있는 몬스터 출력
	if (!m_isDead)
	{
		VEC2 position{
			(m_x - cameraX)
				* cameraZoom,

			(m_y - cameraY)
				* cameraZoom
		};

		VEC2 scale{
			m_renderScale
				* cameraZoom,

			m_renderScale
				* cameraZoom
		};

		//공격 중인지 확인
		bool isAttacking =
			(currentTime - m_attackAnimStartTime)
			< ATTACK_ANIM_TIME;

		int texture =
			s_txMove[(int)m_type]
			[m_facingDir]
			[m_moveFrame];

		//저글링은 공격 동작 이미지를 가지고 있다
		if (
			isAttacking &&
			m_type == MobType::ZERGLING
			)
		{
			int attackFrame =
				(int)(
					(currentTime - m_attackAnimStartTime)
					/ (ATTACK_ANIM_TIME / 4)
					);

			if (attackFrame > 3)
			{
				attackFrame = 3;
			}

			int attackTexture =
				s_txZerglingAttack[m_facingDir][attackFrame];

			if (attackTexture != -1)
			{
				texture = attackTexture;
			}
		}

		g2_Draw2D(
			texture,
			nullptr,
			&position,
			&scale
		);

		//저글링 타격 이펙트
		if (
			isAttacking &&
			m_type == MobType::ZERGLING
			)
		{
			int effectFrame =
				(int)(
					(currentTime - m_attackAnimStartTime)
					/ (ATTACK_ANIM_TIME / 4)
					);

			if (effectFrame > 3)
			{
				effectFrame = 3;
			}

			int effectTexture =
				s_txZerglingAttackEffect[effectFrame];

			if (effectTexture != -1)
			{
				float sourceW =
					(float)g2_TextureWidth(effectTexture);

				float sourceH =
					(float)g2_TextureHeight(effectTexture);

				if (sourceW > 0.0f && sourceH > 0.0f)
				{
					float effectSize =
						42.0f * cameraZoom;

					VEC2 effectScale{
						effectSize / sourceW,
						effectSize / sourceH
					};

					VEC2 effectPosition{
						(GetCenterX() - cameraX) * cameraZoom
							- effectSize * 0.5f,

						(GetCenterY() - cameraY) * cameraZoom
							- effectSize * 0.5f
					};

					g2_Draw2D(
						effectTexture,
						nullptr,
						&effectPosition,
						&effectScale
					);
				}
			}
		}
	}

	//히드라 투사체 출력
	if (
		m_type ==
		MobType::HYDRALISK
		)
	{
		if (s_txProjectile == -1)
		{
			return;
		}

		float sourceW =
			(float)g2_TextureWidth(s_txProjectile);

		float sourceH =
			(float)g2_TextureHeight(s_txProjectile);

		if (sourceW <= 0.0f || sourceH <= 0.0f)
		{
			return;
		}

		//화면에서 약 20픽셀 크기로 보이게 맞춘다
		float projectileSize =
			20.0f * cameraZoom;

		VEC2 scale{
			projectileSize / sourceW,
			projectileSize / sourceH
		};

		for (
			int i = 0;
			i < (int)m_projectiles.size();
			i++
			)
		{
			VEC2 position{
				(m_projectiles[i].x - cameraX) * cameraZoom
					- projectileSize * 0.5f,

				(m_projectiles[i].y - cameraY) * cameraZoom
					- projectileSize * 0.5f
			};

			g2_Draw2D(
				s_txProjectile,
				nullptr,
				&position,
				&scale
			);
		}
	}
}

int GameMob::Destroy()
{
	m_projectiles.clear();

	return 0;
}

void GameMob::ReleaseSharedResources()
{
	for (
		int type = 0;
		type < 3;
		type++
		)
	{
		if (!s_loaded[type])
		{
			continue;
		}

		for (
			int dir = 0;
			dir < 8;
			dir++
			)
		{
			for (
				int frame = 0;
				frame < 4;
				frame++
				)
			{
				if (
					s_txMove[type][dir][frame]
					!= -1
					)
				{
					g2_TextureRelease(
						s_txMove[type][dir][frame]
					);

					s_txMove[type][dir][frame]
						= -1;
				}
			}
		}

		//저글링 전용 이미지 해제
		if (type == (int)MobType::ZERGLING)
		{
			for (int dir = 0; dir < 8; dir++)
			{
				for (int frame = 0; frame < 4; frame++)
				{
					if (s_txZerglingAttack[dir][frame] != -1)
					{
						g2_TextureRelease(
							s_txZerglingAttack[dir][frame]
						);

						s_txZerglingAttack[dir][frame] = -1;
					}
				}
			}

			for (int frame = 0; frame < 4; frame++)
			{
				if (s_txZerglingAttackEffect[frame] != -1)
				{
					g2_TextureRelease(
						s_txZerglingAttackEffect[frame]
					);

					s_txZerglingAttackEffect[frame] = -1;
				}
			}

			for (int frame = 0; frame < 5; frame++)
			{
				if (s_txZerglingDeath[frame] != -1)
				{
					g2_TextureRelease(
						s_txZerglingDeath[frame]
					);

					s_txZerglingDeath[frame] = -1;
				}
			}
		}

		s_loaded[type] = false;
	}

	//공용 이펙트 해제
	if (s_commonLoaded)
	{
		for (int frame = 0; frame < 5; frame++)
		{
			if (s_txSplat[frame] != -1)
			{
				g2_TextureRelease(s_txSplat[frame]);
				s_txSplat[frame] = -1;
			}
		}

		if (s_txProjectile != -1)
		{
			g2_TextureRelease(s_txProjectile);
			s_txProjectile = -1;
		}

		s_commonLoaded = false;
	}
}
