#pragma once

#include "GameCharacter.h"
#include <vector>

//마린이 발사한 총알
struct Bullet
{
	float x;
	float y;

	float dirX;
	float dirY;

	float speed;

	//총알이 너무 오래 남지 않도록 수명 설정
	float life;
};

class GamePlayer : public GameCharacter
{
public:
	GamePlayer();

	//마린 리소스 초기화
	int Init();

	//마린 리소스 해제
	int Destroy();

	//WASD 이동 처리
	void UpdateMovement(
		CollisionBox* collisionBoxes,
		int collisionCount,
		float mapWidth,
		float mapHeight
	);

	//마우스 조준과 사격 처리
	void UpdateCombat(
		float cameraX,
		float cameraY,
		float cameraZoom,
		CollisionBox* collisionBoxes,
		int collisionCount
	);

	//마린, 총알, 총구 화염 출력
	void Render(
		float cameraX,
		float cameraY,
		float cameraZoom
	);

	//총알과 적 충돌 검사
	//맞은 위치를 outHitX / outHitY 로 최대 maxOut 개까지 돌려준다
	int CheckBulletHit(
		float x,
		float y,
		float width,
		float height,
		float* outHitX = nullptr,
		float* outHitY = nullptr,
		int maxOut = 0
	);

	//피격 처리 (피격음과 화면 효과용 시간 기록)
	int Damage(int damage) override;

	//사망 여부
	bool IsDead() const override;

	//사망 연출이 끝났는지
	bool IsDeathAnimFinished() const;

	//마지막 피격 시각 (화면 붉은 효과용)
	unsigned long long GetLastHitTime() const;

	//스팀팩 사용 (체력을 지불하고 일정 시간 강화)
	void UseStimPack();

	//스팀팩이 동작 중인지
	bool IsStimActive() const;

	//스팀팩을 다시 쓸 수 있는지
	bool IsStimReady() const;

	//스팀팩 남은 시간(초)
	float GetStimRemainSeconds() const;

	//살아있는 총알 개수
	int GetBulletCount() const;

private:
	//마린과 지형 충돌 검사
	bool CheckCollision(
		float x,
		float y,
		CollisionBox* collisionBoxes,
		int collisionCount
	);

	//총알과 지형 충돌 검사
	bool CheckBulletCollision(
		float x,
		float y,
		CollisionBox* collisionBoxes,
		int collisionCount
	);

	//마우스 위치에 따라 8방향 결정
	void UpdateDirection(
		float cameraX,
		float cameraY,
		float cameraZoom
	);

	//마우스 방향으로 총알 생성
	void ShootBullet(
		float cameraX,
		float cameraY,
		float cameraZoom
	);

	//그려지는 마린 스프라이트의 한가운데
	void GetSpriteCenter(
		float& centerX,
		float& centerY
	);

	//조준 방향 기준 총구 위치 계산
	void GetMuzzlePosition(
		float& muzzleX,
		float& muzzleY
	);

private:
	//8방향마다 2프레임씩 총 16장
	int m_txMove[16];

	//8방향마다 2프레임씩 총 16장 (사격 자세)
	int m_txAttack[16];

	//사망 연출 5장
	int m_txDeath[5];

	//총알 이미지
	int m_txBullet = -1;

	//총구 화염 이미지
	int m_txMuzzleFlash = -1;

	//현재 바라보는 방향
	//0 아래
	//1 왼쪽 아래
	//2 왼쪽
	//3 왼쪽 위
	//4 위
	//5 오른쪽 위
	//6 오른쪽
	//7 오른쪽 아래
	int m_facingDir = 0;

	//이동 애니메이션 프레임
	int m_moveFrame = 0;

	//현재 이동 중인지 확인
	bool m_isMoving = false;

	//이동 애니메이션 시간
	unsigned long long m_lastMoveAnimTime = 0;

	//마지막 총알 발사 시간
	unsigned long long m_lastShotTime = 0;

	//마지막 피격 시간
	unsigned long long m_lastHitTime = 0;

	//스팀팩이 끝나는 시각
	unsigned long long m_stimEndTime = 0;

	//스팀팩 재사용 가능 시각
	unsigned long long m_stimReadyTime = 0;

	//사망 상태와 사망 연출 시작 시간
	bool m_isDead = false;
	unsigned long long m_deathStartTime = 0;

	//연사 간격
	//100ms = 초당 약 10발
	unsigned long long m_fireInterval = 100;

	//마지막으로 발사한 총구 위치
	float m_muzzleFlashX = 0.0f;
	float m_muzzleFlashY = 0.0f;

	//마린 이동 속도
	//초당 이동 거리
	float m_moveSpeed = 150.0f;

	//마린 출력 크기
	float m_renderScale = 0.14f;

	//조준 각도 (라디안) - 총알 회전에 사용
	float m_aimAngle = 0.0f;

	//현재 존재하는 총알
	std::vector<Bullet> m_bullets;
};
