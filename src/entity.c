#include <stdio.h>
#include <stdlib.h>
#include "entity.h"
#include "map.h" 
#include "player.h"

Entity* generateEntities(struct GameMap *game, struct Player *player, int *out_count) {
    int area = game->width * game->height;
    int count = area / 5;
    if (count < 5) count = 5;
    int is_boss_level = (game->is_cave == 0 && game->distance > 0 && (game->distance + 1) % 3 == 0);

    Entity *entities = (Entity*)malloc(count * sizeof(Entity));
    if (entities == NULL) {
        printf("Ошибка выделения памяти под сущности!\n");
        *out_count = 0;
        return NULL;
    }

    int placed = 0;
    if (is_boss_level) {
        for (int y = 0; y < game->height; y++) {
            for (int x = 0; x < game->width; x++) {
                if (game->map[y][x] == 'O') {
                    game->map[y][x] = 'X';
                }
            }
        }

        int bx, by;
        do {
            bx = rand() % (game->width - 2) + 1;
            by = rand() % (game->height - 2) + 1;
        } while (game->map[by][bx] != '.');

        Entity boss;
        boss.type = ENT_BOSS;
        boss.symbol = 'L';
        boss.x = bx; 
        boss.y = by;
        boss.hp = 5 + (game->distance * 10);
        boss.max_hp = boss.hp;
        boss.attack = (3 + game->distance) * 3;
        boss.defence = 0;
        boss.is_alive = 1;
        
        entities[placed] = boss;
        placed++;
        game->map[by][bx] = 'L';
    }
    while (placed < count) {
        int rx = rand() % (game->width - 2) + 1;
        int ry = rand() % (game->height - 2) + 1;

        if (game->map[ry][rx] != '.') continue;

        Entity e;
        e.x = rx;
        e.y = ry;
        e.is_alive = 1;

        int type_roll = rand() % 100;
        if (game->is_cave == 1) {
            e.type = ENT_ROCK;
            e.symbol = 'R';
            e.hp = 10 + (game->distance * 2);
            e.max_hp = e.hp;
            e.attack = 0;
            e.drop_item_id = ITEM_STONE;
        } 
        
        else {
            if (type_roll < 40) {
                e.type = ENT_TREE;
                e.symbol = 'T';
                e.hp = 5 + (game->distance * 2);
                e.max_hp = e.hp;
                e.attack = 0;
                e.drop_item_id = ITEM_WOOD;
            } else if (type_roll < 70) {
                e.type = ENT_BERRY;
                e.symbol = 'B';
                e.hp = 1; 
                e.max_hp = 1;
                e.attack = 0;
                e.drop_item_id = ITEM_BERRY;
            } else {
                e.type = ENT_MONSTER;
                e.symbol = 'M';
                e.hp = 10 + (game->distance);
                e.max_hp = e.hp;
                e.attack = 3 + game->distance;
                e.defence = 0 + game->distance;
                e.drop_item_id = ITEM_MEAT;
            }
        } 

        entities[placed] = e;
        placed++;
        game->map[ry][rx] = e.symbol;
    }

    *out_count = count;
    return entities;
}

void freeEntities(Entity *entities) {
    if (entities != NULL) {
        printf("Память массива сущностей по адресу %p освобождена\n", (void*)entities);
        free(entities);
    }
}

void interactWithEntity(Player *player, Entity *entity, struct GameMap *game) {
    player->stamina -= 2;
    if (player->stamina < 0) player->stamina = 0;

    if (entity->type == ENT_TREE || entity->type == ENT_BERRY || entity->type == ENT_ROCK) {
        entity->hp -= player->attack;
        printf("\nВы ударили %c! (Осталось прочности: %d/%d)\n", entity->symbol, entity->hp, entity->max_hp);
        
        if (entity->hp <= 0) {
            entity->is_alive = 0;
            game->map[entity->y][entity->x] = '.'; 
            printf("Вы добыли ресурс!\n");
            
            int slot = -1;
            for (int i = 0; i < INV_SIZE; i++) {
                if (player->inventory[i] == ITEM_EMPTY) { slot = i; break; }
            }
            if (slot != -1) {
                player->inventory[slot] = entity->drop_item_id;
                printf("Предмет добавлен в инвентарь.\n");
            } else {
                printf("Рюкзак полон!\n");
            }
        }
    }
    else if (entity->type == ENT_MONSTER || entity->type == ENT_BOSS) {
        int player_damage = player->attack - (entity->defence / 2);
        if (player_damage < 1) player_damage = 1;
        entity->hp -= player_damage;
        
        printf("\nВы ударили монстра на %d урона! (HP монстра: %d/%d)\n", player_damage, entity->hp, entity->max_hp);
        
        if (entity->hp <= 0) {
            entity->is_alive = 0;
            game->map[entity->y][entity->x] = '.';

            if (entity->type == ENT_BOSS) {
                printf("\n!!! ВЫ ПОБЕДИЛИ БОССА !!!\n");
                printf("Решетка на выходе открыта. Вы получаете 500 золота!\n");
                player->gold += 500;

                for (int y = 0; y < game->height; y++) {
                    for (int x = 0; x < game->width; x++) {
                        if (game->map[y][x] == 'X') {
                            game->map[y][x] = 'O';
                        }
                    }
                }
            } else {
            printf("Вы победили монстра!\n");
            }
            int slot = -1;
            for (int i = 0; i < INV_SIZE; i++) {
                if (player->inventory[i] == ITEM_EMPTY) { slot = i; break; }
            }
            if (slot != -1) {
                player->inventory[slot] = entity->drop_item_id;
                printf("Вы получили трофей.\n");
            }
        } else {
            int monster_damage = entity->attack - (player->defense / 2);
            if (monster_damage < 1) monster_damage = 1;
            player->hp -= monster_damage;
            printf("Монстр ударил вас на %d урона! (Ваше HP: %d/%d)\n", monster_damage, player->hp, player->max_hp);
        }
    }
}
void updateEntities(struct GameMap *game, Player *player) {
    for (int i = 0; i < game->entity_count; i++) {
        Entity *e = &game->entities[i];

        if (!e->is_alive) continue;

        switch (e->type) {
            case ENT_TREE:
            case ENT_BERRY:
                break; 

            case ENT_MONSTER:
                int dir = rand() % 4;
                int nx = e->x;
                int ny = e->y;

                if (dir == 0) ny--;
                else if (dir == 1) ny++;
                else if (dir == 2) nx--;
                else if (dir == 3) nx++;

                if (nx > 0 && nx < game->width - 1 && ny > 0 && ny < game->height - 1) {

                    if (nx == player->x && ny == player->y) {
                        int dmg = e->attack - (player->defense / 2);
                        if (dmg < 1) dmg = 1;
                        player->hp -= dmg;
                        printf("\n[!] Монстр напал на вас! Вы потеряли %d HP.\n", dmg);
                    }

                    else if (game->map[ny][nx] == '.') {
                        game->map[e->y][e->x] = '.';
                        e->x = nx;
                        e->y = ny;
                        game->map[e->y][e->x] = 'M';
                    }
                }
                break;
        }
    }
}