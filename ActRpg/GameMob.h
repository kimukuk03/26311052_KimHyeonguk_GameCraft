#pragma once

#include "GameCharacter.h"
#include <vector>

enum class MobType
{
	ZERGLING,
	HYDRALISK,
	ULTRALISK
};

enum class MobAttackType
{
	MELEE,
	RANGED
};

struct MobProjectile
{
	float x;
	float y;

	float dirX;
	float dirY;

	float speed;
	float life;
};

class GameMob : public GameCharacter
{
public:
	GameMob();

	//몬스터 종류에 맞게 초기화
	int Init(MobType type);

	//개별 몬스터 상태 정리
	int Destroy();

	//공유 리소스 해제
	static void ReleaseSharedResources();

	//추적, 이동, 공격, 투사체 처리
	void Update(
		GameCharacter* target,
		float deltaTime,
		CollisionBox* collisionBoxes,
		int collisionCount
	);

	//살아있는 몬스터 출력
	void Render(
		float cameraX,
		float cameraY,
		float cameraZoom
	);

	//사망 연출과 시체 출력 (살아있는 몬스터보다 먼저 그린다)
	void RenderCorpse(
		float cameraX,
		float cameraY,
		float cameraZoom
	);

	//피격 처리
	int Damage(int damage) override;

	//사망 여부
	bool IsDead() const override;

	//종류
	MobType GetType() const;

	//겹침을 밀어내기 위한 이동
	void PushBy(float dx, float dy);

	//죽으면서 힐팩을 떨어뜨리는지
	//(한 번만 true를 돌려주고 표시를 지운다)
	bool TakeHealPackDrop();

private:
	//공유 이미지 로드
	static void LoadSharedResources(MobType type);

	//방향 계산
	void UpdateDirection(
		float dx,
		float dy
	);

	//지형 충돌 검사
	bool CheckCollision(
		float x,
		float y,
		CollisionBox* collisionBoxes,
		int collisionCount
	);

	//공격
	void AttackTarget(
		GameCharacter* target,
		float targetX,
		float targetY
	);

	//히드라 투사체 생성
	void ShootProjectile(
		float targetX,
		float targetY
	);

	//히드라 투사체 처리
	void UpdateProjectiles(
		GameCharacter* target,
		float deltaTime,
		CollisionBox* collisionBoxes,
		int collisionCount
	);

private:
	MobType m_type = MobType::ZERGLING;
	MobAttackType m_attackType = MobAttackType::MELEE;

	float m_moveSpeed = 80.0f;

	float m_renderScale = 0.30f;

	float m_attackRange = 55.0f;

	int m_attackDamage = 10;

	unsigned long long m_attackCooldown = 700;
	unsigned long long m_lastAttackTime = 0;

	bool m_isDead = false;

	//죽을 때 힐팩을 남길지, 그리고 아직 떨어뜨리지 않았는지
	bool m_dropHealPack = false;
	bool m_healPackTaken = false;

	//사망 연출 시작 시간
	unsigned long long m_deathStartTime = 0;

	//공격 동작 시작 시간
	unsigned long long m_attackAnimStartTime = 0;

	int m_facingDir = 0;
	int m_moveFrame = 0;

	bool m_isMoving = false;

	unsigned long long m_lastMoveAnimTime = 0;

	std::vector<MobProjectile> m_projectiles;

private:
	//종류별 공유 이동 이미지
	static int s_txMove[3][8][4];

	//저글링 공격 이미지와 타격 이펙트
	static int s_txZerglingAttack[8][4];
	static int s_txZerglingAttackEffect[4];

	//저글링 사망 이미지
	static int s_txZerglingDeath[5];

	//히드라 / 울트라가 함께 쓰는 사망 이펙트
	static int s_txSplat[5];

	//히드라 투사체
	static int s_txProjectile;

	//공유 리소스 로드 여부
	static bool s_loaded[3];

	//공용 이펙트 로드 여부
	static bool s_commonLoaded;
};
