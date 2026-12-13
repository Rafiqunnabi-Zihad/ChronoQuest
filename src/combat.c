#include "../include/combat.h"

int rollDice(int numDice, int sides) {
    int total = 0;
    for (int i = 0; i < numDice; i++) {
        total += (rand() % sides) + 1;
    }
    return total;
}

Enemy generateEnemy(int floor) {
    Enemy e;
    int tier = (floor < 1) ? 1 : floor;
    int roll = rand() % 3;

    if (tier == 1) {
        if (roll == 0) {
            strcpy(e.name, "Cave Rat");
            e.hp = 35;
            e.attack = 8;
            e.defense = 2;
            e.xpReward = 15;
            e.goldReward = 10;
        } else {
            strcpy(e.name, "Goblin Scout");
            e.hp = 45;
            e.attack = 11;
            e.defense = 3;
            e.xpReward = 22;
            e.goldReward = 15;
        }
    } else if (tier <= 3) {
        if (roll == 0) {
            strcpy(e.name, "Dungeon Orc");
            e.hp = 60 + (tier - 2) * 15;
            e.attack = 15 + (tier - 2) * 3;
            e.defense = 5 + (tier - 2) * 2;
            e.xpReward = 35 + (tier - 2) * 10;
            e.goldReward = 28 + (tier - 2) * 10;
        } else {
            strcpy(e.name, "Shadow Stalker");
            e.hp = 55 + (tier - 2) * 15;
            e.attack = 18 + (tier - 2) * 3;
            e.defense = 4 + (tier - 2) * 2;
            e.xpReward = 40 + (tier - 2) * 10;
            e.goldReward = 32 + (tier - 2) * 10;
        }
    } else {
        strcpy(e.name, (roll == 0) ? "Abyssal Knight" : "Obsidian Drake");
        e.hp = 95 + (tier - 4) * 25;
        e.attack = 22 + (tier - 4) * 5;
        e.defense = 8 + (tier - 4) * 3;
        e.xpReward = 65 + (tier - 4) * 20;
        e.goldReward = 55 + (tier - 4) * 15;
    }

    return e;
}

void advanceFloor(Player *p) {
    p->currentFloor++;
    printf("\nYou descend deeper into the dungeon! Now on Floor %d.\n", p->currentFloor);
}

static void resolveAttack(const char *attackerName, int attackStat,
                          const char *defenderName, int defenseStat,
                          int *defenderHp) {
    int d20 = rollDice(1, 20);
    int hitBonus = attackStat / 3;
    int targetAC = 10 + (defenseStat / 2);

    printf("\n[%s rolls 1d20: %d + %d = %d vs AC %d]\n",
           attackerName, d20, hitBonus, d20 + hitBonus, targetAC);

    if (d20 == 1) {
        printf("CRITICAL MISS! %s stumbles and misses completely!\n", attackerName);
        return;
    }

    if (d20 != 20 && (d20 + hitBonus) < targetAC) {
        printf("MISS! %s's attack is deflected by %s!\n", attackerName, defenderName);
        return;
    }

    /* Scale damage dice with attackStat: 1d6 base + 1 extra d6 per 10 attack */
    int numDice = 1 + (attackStat / 10);
    int statBonus = attackStat / 4;
    int damage;

    if (d20 == 20) {
        damage = rollDice(numDice * 2, 6) + statBonus;
        printf("CRITICAL HIT! %s strikes %s for %d damage (%dd6 + %d)!\n",
               attackerName, defenderName, damage, numDice * 2, statBonus);
    } else {
        damage = rollDice(numDice, 6) + statBonus;
        printf("HIT! %s strikes %s for %d damage (%dd6 + %d)!\n",
               attackerName, defenderName, damage, numDice, statBonus);
    }

    *defenderHp -= damage;
    if (*defenderHp < 0) {
        *defenderHp = 0;
    }
}

int startCombat(Player *p, Enemy *e) {
    char input[64];
    int choice;

    printf("\nA wild %s (Floor %d) appears!\n", e->name, p->currentFloor);

    while (p->hp > 0 && e->hp > 0) {
        printf("\n--- COMBAT TURN --- (%s: %d/%d HP, %d/%d Mana | %s: %d HP)\n",
               p->name, p->hp, p->maxHp, p->mana, p->maxMana, e->name, e->hp);
        printf("1. Attack (Roll to Hit)\n");
        printf("2. Heal (10 Mana - Restores 1d8 + %d HP)\n", p->defense / 2);
        printf("3. Run Away (1d20 Escape Check)\n");
        printf("Choose action: ");
        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL) {
            return -1;
        }
        if (sscanf(input, "%d", &choice) != 1) {
            printf("Invalid input! Enter 1, 2, or 3.\n");
            continue;
        }

        if (choice == 1) {
            /* Player attacks first */
            resolveAttack(p->name, p->attack, e->name, e->defense, &e->hp);

            if (e->hp <= 0) {
                printf("\nYou defeated the %s! Gained %d XP and %d gold.\n",
                       e->name, e->xpReward, e->goldReward);
                p->xp += e->xpReward;
                p->gold += e->goldReward;
                return 1;
            }

            /* Enemy counter-attacks */
            resolveAttack(e->name, e->attack, p->name, p->defense, &p->hp);

            if (p->hp <= 0) {
                printf("\nYou have been slain in combat...\n");
                return 0;
            }
        } else if (choice == 2) {
            int manaCost = 10;
            if (p->mana < manaCost) {
                printf("Not enough Mana to heal! (Need %d, have %d)\n", manaCost, p->mana);
                continue; /* Let player pick another action without losing their turn */
            }
            if (p->hp >= p->maxHp) {
                printf("You are already at full HP!\n");
                continue;
            }

            p->mana -= manaCost;
            int healAmount = rollDice(1, 8) + (p->defense / 2);
            p->hp += healAmount;
            if (p->hp > p->maxHp) {
                p->hp = p->maxHp;
            }
            printf("\nYou channel healing energy and recover %d HP! (%d/%d HP, %d/%d Mana)\n",
                   healAmount, p->hp, p->maxHp, p->mana, p->maxMana);

            /* Enemy attacks after you heal */
            resolveAttack(e->name, e->attack, p->name, p->defense, &p->hp);
            if (p->hp <= 0) {
                printf("\nYou have been slain in combat...\n");
                return 0;
            }
        } else if (choice == 3) {
            int escapeRoll = rollDice(1, 20);
            printf("[Escape Roll 1d20: %d (need 8+)]\n", escapeRoll);
            if (escapeRoll >= 8) {
                printf("You escaped from the %s safely!\n", e->name);
                return -1;
            }
            printf("Failed to escape! The %s gets a free strike!\n", e->name);
            resolveAttack(e->name, e->attack, p->name, p->defense, &p->hp);
            if (p->hp <= 0) {
                printf("\nYou were struck down while fleeing...\n");
                return 0;
            }
        } else {
            printf("Invalid choice! Pick 1, 2, or 3.\n");
        }
    }
    return 0;
}