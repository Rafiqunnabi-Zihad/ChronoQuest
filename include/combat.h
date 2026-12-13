#ifndef COMBAT_H
#define COMBAT_H

#include "game.h"

int rollDice(int numDice, int sides);
int startCombat(Player *p, Enemy *e);
Enemy generateEnemy(int floor);
void advanceFloor(Player *p);

#endif