#include "pool.h"
#include <assert.h>
#include <stdio.h>

typedef struct {
    char     name[32];
    float    durability;
    uint32_t quantity;
    uint8_t  padding[24]; /* 64 bytes total */
} Item;

typedef struct {
    float hp;
} Enemy;

/* Generates Item_ID */
DEFINE_POOL_ID(Item);
/* Generates Item_Pool, Item_Pool_init, Item_Pool_alloc, Item_Pool_get, etc. */
DEFINE_POOL(Item);

DEFINE_POOL_ID(Enemy);
DEFINE_POOL(Enemy);

int main(void) {
    Item_Pool items;
    Item_Pool_init(&items, 8); /* 64-byte structs in chunks of 8 (512 bytes per chunk) */

    /* 1. Allocate and populate */
    Item_ID sword = Item_Pool_alloc(&items);
    Item *item = Item_Pool_get(&items, sword);
    snprintf(item->name, sizeof(item->name), "Iron Sword");
    item->durability = 50.0f;

    Item_ID shield = Item_Pool_alloc(&items);
    Item *sh = Item_Pool_get(&items, shield);
    snprintf(sh->name, sizeof(sh->name), "Wooden Shield");
    sh->durability = 20.0f;

    Enemy_Pool enemies;
    Enemy_Pool_init(&enemies, 8);
    /* 2. Type safety: Item_ID and Enemy_ID are distinct structs */
    //Enemy_Pool_get(&enemies, sword); // <-- Compile error!

    /* 3. Standard C for-loop iteration (safe to free items mid-loop) */
    POOL_FOREACH (&items, Item, item, id) {
        printf("Slot %u (gen %u): %s\n", id.index, id.gen, item->name);
    }

    /* 4. Stale ID safety */
    Item_Pool_free(&items, sword);
    assert(Item_Pool_get(&items, sword) == NULL); /* Old ID is now invalid */

    /* Reusing slot 0 gives it gen = 2, so `sword` (gen = 1) still cannot access it */
    Item_ID potion = Item_Pool_alloc(&items);
    assert(potion.index == 0 && potion.gen == 2);
    assert(Item_Pool_get(&items, sword) == NULL);

    printf(POOL_ID_FMT"\n", POOL_ID_ARG(potion));

    Item_Pool_destroy(&items);
    return 0;
}
