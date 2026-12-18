// Real share arithmetic and carry state, synthetic relations. Players 1 and 2 are human and computer.
#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct ee_player ee_player;
int patch_gathered_resource(int (*share)(ee_player *, int, int));
void set_fee(int id, float fee);
void reset_players(void);
void gather(int id, long r, long n);
long balance(int id, int r);
ee_player *player_at(int id);
int player_get_index(const ee_player *p);
void player_stock_add(ee_player *player, int resource, int amount);
float player_get_tribute_fee(const ee_player *player);

#define internal static
#define REL_ENEMY 1
static FILE *g_log;
static uint32_t game_time(void) { return 0; }
static int out, enemy;
static int is_out(ee_player *p) { return player_get_index(p) == out; }
static int relation_of(int a, int b) { return a == enemy && b != a ? REL_ENEMY : 0; }

#include "treaty.inc"

static void reset(void)
{
    memset(&g_tr_share, 0, sizeof g_tr_share);
    out = enemy = 0;
    reset_players();
}

int main(void)
{
    reset();
    share_set(1, 2, 50);
    gather(1, 2, 10);   // no hook installed
    assert(balance(1, 2) == 10 && !balance(2, 2));
    assert(patch_gathered_resource(share_taken));

    for (int p = 1; p <= 2; ++p) {
        int q = 3 - p;
        for (int r = 2; r <= 6; ++r) {
            reset();
            set_fee(p, 0.4f);
            share_set(p, q, 25);
            share_set(q, p, 75);
            gather(p, r, 28);   // one load, 7 taken at the giver's fee, 5 paid
            assert(balance(p, r) == 21 && balance(q, r) == 5);
            assert(g_tr_share.gathered[p] == 28 && !g_tr_share.gathered[q]);
            assert(g_tr_share.paid[p][q] == 5 && !g_tr_share.paid[q][p]);
            player_stock_add(player_at(p), r, 28);   // identical amount, ordinary transfer
            player_stock_add(player_at(q), r, 1);
            assert(balance(p, r) == 49 && balance(q, r) == 6);
            assert(g_tr_share.gathered[p] == 28 && !g_tr_share.gathered[q]);

            reset();
            set_fee(p, 0.4f);
            share_set(p, q, 25);
            for (int i = 0; i < 28; ++i)
                gather(p, r, 1);   // mining, both kinds of remainder carried
            assert(balance(p, r) == 21 && balance(q, r) == 5);
            assert(!g_tr_share.part[p][q][r] && !g_tr_share.rest[p][q][r]);
        }
    }

    reset();
    share_set(1, 2, 50);
    share_set(1, 3, 25);   // no such recipient
    enemy = 1;
    gather(1, 2, 8);
    enemy = 2;
    gather(1, 2, 8);
    enemy = 0;
    out = 2;
    gather(1, 2, 8);
    assert(balance(1, 2) == 24 && !balance(2, 2) && g_tr_share.gathered[1] == 24);
    out = 0;
    gather(1, 2, -2);
    gather(1, 2, 0);
    gather(1, 1, 4);
    assert(balance(1, 2) == 22 && !balance(2, 2) && g_tr_share.gathered[1] == 24);
    gather(1, 3, 1);
    gather(1, 4, 1);
    assert(!balance(2, 3) && !balance(2, 4));
    share_set(1, 2, 0);
    assert(!g_tr_share.part[1][2][3] && !g_tr_share.part[1][2][4]);
    gather(1, 3, 10);
    assert(balance(1, 3) == 11 && !balance(2, 3));

    reset();
    share_set(2, 1, 75);
    gather(2, 6, INT_MAX);
    assert(balance(1, 6) == (long)INT_MAX * 3 / 4);
    assert(balance(1, 6) + balance(2, 6) == INT_MAX);
    gather(2, 5, (long)INT_MAX + 1);
    assert(balance(2, 5) == (long)INT_MAX + 1 && !balance(1, 5));
    puts("PASS native credits, transfers, no re-sharing, fees, carry, eligibility and width");
}
