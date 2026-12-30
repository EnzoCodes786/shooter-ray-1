// EnemyAI.h - decision making for regular enemies and bosses.
#pragma once
#include "Enemy.h"
namespace EnemyAI {
void Update(Enemy& e, World& w, Squad& s, float dt);
void UpdateBoss(Enemy& e, World& w, Squad& s, float dt);
void Sense(Enemy& e, World& w, Squad& s, float dt);
bool GoTo(Enemy& e, World& w, Vector3 p);              // plans a path; false when unreachable
bool Follow(Enemy& e, World& w, float speed, float dt); // true once arrived
void Shoot(Enemy& e, World& w, float spreadDeg, float damage, Sfx snd, int pellets = 1);
void Face(Enemy& e, Vector3 p, float dt, float rate = 6);
}
