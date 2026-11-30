#include "GameCharacter.h"

GameCharacter::GameCharacter()
{
}

GameCharacter::~GameCharacter()
{
}

//데미지를 받고 남은 체력 반환
int GameCharacter::Damage(int damage)
{
	m_hp -= damage;

	if (m_hp < 0)
	{
		m_hp = 0;
	}

	return m_hp;
}

//대상에게 데미지 적용
int GameCharacter::Attack(
	GameCharacter* target,
	int damage
)
{
	if (target == nullptr)
	{
		return -1;
	}

	return target->Damage(
		damage
	);
}

//기본 구현은 체력이 0이면 사망
bool GameCharacter::IsDead() const
{
	return m_hp <= 0;
}

//X 위치 반환
float GameCharacter::GetX() const
{
	return m_x;
}

//Y 위치 반환
float GameCharacter::GetY() const
{
	return m_y;
}

//충돌 박스 중심 X
float GameCharacter::GetCenterX() const
{
	return m_x + m_collisionW * 0.5f;
}

//충돌 박스 중심 Y
float GameCharacter::GetCenterY() const
{
	return m_y + m_collisionH * 0.5f;
}

//충돌 박스 가로 크기
float GameCharacter::GetCollisionWidth() const
{
	return m_collisionW;
}

//충돌 박스 세로 크기
float GameCharacter::GetCollisionHeight() const
{
	return m_collisionH;
}

//현재 체력 반환
int GameCharacter::GetHP() const
{
	return m_hp;
}

//최대 체력 반환
int GameCharacter::GetMaxHP() const
{
	return m_maxHp;
}

//체력 회복
void GameCharacter::Heal(int amount)
{
	m_hp += amount;

	if (m_hp > m_maxHp)
	{
		m_hp = m_maxHp;
	}
}

//위치 설정
void GameCharacter::SetPosition(
	float x,
	float y
)
{
	m_x = x;
	m_y = y;
}
