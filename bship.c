#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char uchar;

// output of bship f, after about an hour.
// 30093975536 arrangements
// 13659009420 footprints roundup
// 3380 diagonal
// 0 reflection

/*********************************************************************
An arrangement is the position of all five boats on the board.
The eight rotations and reflections of an arrangement are distinct.
This can be seen from the carrier alone.
Spin the board around until at least 3 of the carrier squares are in the upper
left quadrant, then reflect through the main diagonal if need be,
so the carrrier is horizontal.
That's 8 distinct arrangements.
The program assumes this has already been done, and thus it puts the carrier
in one of 15 positions at the upper left, and computes arrangements from there.
The result is then multiplied by 8.

A footprint is the set of holes consumed by the ships on the board,
regardless of which ships consume which holes. For example,
we can always swap the cruiser and sub without changing the footprint.
Pass an argument of f if you want this program to count footprints.
Each footprint is 17 holes.
This is convenient because it means the four rotations
of any footprint are unique.
More than half the holes are in the upper or lower half of the board,
and more than half the holes are in the left or right half of the board.

Reflection through the main diagonal could give the same footprint.
Put the carrier and battle in row J, columns 2 through 10,
and put the other three ships up column 10.
Flip this through the diagonal and it's the same.
And there are others.

To be its own reflection, an odd number of squares are on the main diagonal.
In the above example, just one.
Each ship puts at most one square on the main diagonal.
It is easy to test whether a footprint is symmetric,
through the main diagonal or the antidiagonal.
A footprint cannot be symmetric through both.
It would have an odd number of squares on the main diagonal,
but to be symmetric through the antidiagonal, it has to have an even number of squares on the main diagonal.

How might boats move about and give the same footprint?
In other words, how might the arrangements overcount the footprints?
We already mentioned the cruiser sub swap;
that overcounts the footprint by a factor of 2.
What else do we have?

If pt is isolated it can't move, because no ship ccan replace it.
If sub, cruiser, or battle is isolated, it can't move (save the sister swap).
If pt is almost isolated, and touches one ship,
on one square of its side, it can't move.
If pt touches precisely two ships, on either side of the same square, it can't move.
If sub touches one ship on its middle, or a ship on either side of its middle,
touching only at its middle square, it can't move (save the sister swap).
If battle touches ships only at its two middle squares, it can't move.

The example of ships on the bottom row and right column is an extreme overcount.
The three small ships on the right can arrange in 6 different ways.
And battle and carrier can swap, so that's 2 times 6.
Swap sub and pt with carrier, now the bottom three ships arrange in 6 ways.
And another 6 if we interchange carrier and cruiser on the right.
Swap cruiser and pt with carrier, now the bottom three ships arrange in 6 ways.
And another 6 if we interchange carrier and sub.
That's 36 so far.
Reflect through the main diagonal, so that battle is in column 10
rather than row J. We have 72 arrangements giving the same footprint.
This is in fact the highest overcount.

How to count footprints from arrangements?
Each arrangement increments its footprint and all 8 rotations of that footprint,
just as it incremented all 8 rotations of the arrangement in the simpler case.
We already showed the rotations of the footprint are distinct.
Suppose we determined, by moving ships about, that k ship arrangements
lead to the same footprint.
In this event, add 8/k.

Start with a footprint f with overcount k.
Move the ships about to find the k possibilities that make f.
Each one pulls back to a unique arrangement, as the carrier moves
back to the upper left an horizontal.
That arrangement has a footprint that is a rotation of f.
It will be computed with the same algorithm,
and the overcount will again be k.
This arrangement (indirectly) adds 1/k to f.
This happens k times over, hence f is fully counted.

We desperately need an example or two.
Put the carrier battle and pt in the upper left along row A and column 1,
so that the footprint is symmetric so far.
Put the sub and cruiser in the upper right.
This gives a footprint f,
and implies 7 other images of f.
We found f by carrier in row A, battle in the upper left, and pt below battle.
This is the first time we see f.
We found an overcount of k, and added 8/k, or 1, to f and all its images.
If 1 is spread out, we added 1/8 to f.
Three more arrangements with carrier in row A leave f in place.
We run into each of these and add 1/8 to f.
Four more arrangements, still preserving f, put carrier in column 1.
We will run into the reflections (through the main diagonal)
of these arrangements later.
These four arrangements have footprint g, where sub is in the lower left.
We add 1/8 to g, 4 times over, but in doing so we also add 1/8 to f, 4 times over.
All that means f is counted once.

Now put the sub in the upper right and cruiser in lower left,
so f is indeed symmetric.
It still has overcount k.
But there are only 4 images of f, the 4 rotations.
Add 8/8 or 1 to the images of f, and we are adding 1/4 to f.
This happens 4 times over as per the arrangements with carrier in row A.
There are 4 more arrangements producing f, with carrier in column 1.
These are nonstandard arrangements.
Flip them over to see them as we will encounter them.
But the thing is, we've already seen them, we've already counted them.
So once again, f (symmetric) is counted precisely once.

Many values of k arise, such as 46, 26, 34, etc.
We need to take the lcm of all these values, if we want to stay within
the integers and avoid floating point arithmetic.
Unfortunately the lcm is 160626866400,
32*27*25*7*11*13*17*19*23,
which is to large even for a long long.
So I'll have to settle for an lcm with most of the factors and hope
the division errors don't catch up with me, after 30 billion arrangements.
I keep all the factors up through 17,
but divide by 8 since we are going to multiply by 8 anyways.
*********************************************************************/

static const int lcm = 45945900;

// 0 on the board means a hole is unused, nonzero means it is occupied by a ship.
// The dimensions of 16 are important here, and more than enough for 10 by 10.
static char b[16][16];
static long long cnt = 0;  // count arrangements
static long long cnt_foot = 0; // count footprints
static long long cnt_foot_sym = 0;
static long long cnt_foot_ref = 0;
static int top = 10;
static char unroll = 1, foot;
static char carrier_midline;
static char *bk = b[0];

void printBoard()
{
    for(int x = 1; x <= top; ++x) {
        for(int y = 1; y <= top; ++y)
            printf("%d", b[x][y]);
        printf("\n");
    }
}

char diagsym()
{
    for(int x = 1; x < top; ++x)
        for(int y = x + 1; y <= top; ++y)
            if(b[x][y] ^ b[y][x]) goto antidiag;
//  puts(":"); printBoard();
    return 1;
antidiag:
    for(int x = 1; x < top; ++x)
        for(int y = x + 1; y <= top; ++y)
            if(b[x][top+1-y] ^ b[y][top+1-x]) goto done;
//  puts(";"); printBoard();
    return 1;
done:
    return 0;
}

char reflection()
{
    if(!(top&1)) return 0;
    for(int x = 1; x <= top; ++x)
        for(int y = 1; y <= top/2; ++y)
            if(b[x][y] ^ b[x][top+1-y]) goto vertical;
//  puts(":"); printBoard();
    return 1;
vertical:
    for(int x = 1; x <= top/2; ++x)
        for(int y = 1; y <= top; ++y)
            if(b[x][y] ^ b[top+1-x][y]) goto done;
//  puts(";"); printBoard();
    return 1;
done:
    return 0;
}

// Remember where we placed some ships, to make compute_k run faster.
static uchar fix_pt;
static uchar psl, psh; // sub
static uchar pcl, pch; // cruiser
static uchar pbl, pbh; // battle
static uchar pal; // aircraft location, always horizontal


int compute_k()
{
    static const char holes[4] = {5, 4, 3, 2};
    char avail[4];
    uchar fix_sub = 0, fix_cruiser = 0, fix_battle = 0;
    char expect = 17;
    int n, h, h1, h2, d, l;
    char *p = bk + 17;
    struct frame { char *p; int n, h1, h2, d; } stack[8];
    struct frame *sf = stack - 1;
    int k = 0;

    avail[0] = avail[1] = avail[3] = 1, avail[2] = 2;
    if(fix_pt) expect = 15, avail[3] = 0;

if(psl == 255) goto skip_fix; // for textBoard()

    if(psh && !bk[psl - 1] && !bk[psl - 16] && !bk[psl + 16] &&
    !bk[(psl+2) + 1] && !bk[(psl+2) - 16] && !bk[(psl+2) + 16])
        fix_sub = 1;
    if(pch && !bk[pcl - 1] && !bk[pcl - 16] && !bk[pcl + 16] &&
    !bk[(pcl+2) + 1] && !bk[(pcl+2) - 16] && !bk[(pcl+2) + 16])
        fix_cruiser = 1;
    if(pbh && !bk[pbl - 1] && !bk[pbl - 16] && !bk[pbl + 16] &&
    !bk[(pbl+3) + 1] && !bk[(pbl+3) - 16] && !bk[(pbl+3) + 16])
        fix_battle = 1;
    if(!psh && !bk[psl - 1] && !bk[psl - 16] && !bk[psl + 1] &&
    !bk[(psl+32) - 1] && !bk[(psl+32) + 16] && !bk[(psl+32) + 1])
        fix_sub = 1;
    if(!pch && !bk[pcl - 1] && !bk[pcl - 16] && !bk[pcl + 1] &&
    !bk[(pcl+32) - 1] && !bk[(pcl+32) + 16] && !bk[(pcl+32) + 1])
        fix_cruiser = 1;
    if(!pbh && !bk[pbl - 1] && !bk[pbl - 16] && !bk[pbl + 1] &&
    !bk[(pbl+48) - 1] && !bk[(pbl+48) + 16] && !bk[(pbl+48) + 1])
        fix_battle = 1;

// if everything is fixed there is nothing to do
    if(fix_battle & fix_pt) {
        if(fix_sub & fix_cruiser) return 2;
/* We may still be able to discern.
Warning! This assumes top <= 10.
But if top > 10 we will probably overrun the long long;
lots of things would have to be redesigned.
In particular, we can't have carrier sub cruiser in a line.
But carrier can be in line with one of the sister ships. */
        if(psh && (psl == pal + 5 || pal == psl + 3)) return 4;
        if(pch && (pcl == pal + 5 || pal == pcl + 3)) return 4;
        if(psh | pch) return 2;
// now both vertical, check for corner.
        if(psl == pal - 33 && pcl == pal - 81) return 4;
        if(pcl == pal - 33 && psl == pal - 81) return 4;
        if(psl == pal - 1 && pcl == pal + 47) return 4;
        if(pcl == pal - 1 && psl == pal + 47) return 4;
        if(psl == pal+ 5 && pcl == pal + 53) return 4;
        if(pcl == pal+ 5 && psl == pal + 53) return 4;
        if(psl == pal- 27 && pcl == pal - 75) return 4;
        if(pcl == pal- 27 && psl == pal - 75) return 4;
        return 2;
    }

    if(fix_sub) {
        if(psh) bk[psl] = bk[psl+1] = bk[psl+2] = 0;
        else bk[psl] = bk[psl+16] = bk[psl+32] = 0;
        avail[2]--, expect -= 3;
    }
    if(fix_cruiser) {
        if(pch) bk[pcl] = bk[pcl+1] = bk[pcl+2] = 0;
        else bk[pcl] = bk[pcl+16] = bk[pcl+32] = 0;
        avail[2]--, expect -= 3;
    }
    if(fix_battle) {
        if(pbh) bk[pbl] = bk[pbl+1] = bk[pbl+2] = bk[pbl+3] = 0;
        else bk[pbl] = bk[pbl+16] = bk[pbl+32] = bk[pbl+48] = 0;
        avail[1]--, expect -= 4;
    }
skip_fix:

    push:
    ++sf;
    while(!*p) ++p;
    sf->p = p;
    h1 = 1;
    if(!p[1]) goto got_h1;
    ++h1;
    if(!p[2]) goto got_h1;
    ++h1;
    if(!p[3]) goto got_h1;
    ++h1;
    if(!p[4]) goto got_h1;
    ++h1;
    if(!p[5]) goto got_h1;
    ++h1;
    if(!p[6]) goto got_h1;
    ++h1;
    if(!p[7]) goto got_h1;
    ++h1;
    got_h1:
    h2 = 1;
    if(!p[16]) goto got_h2;
    ++h2;
    if(!p[32]) goto got_h2;
    ++h2;
    if(!p[48]) goto got_h2;
    ++h2;
    if(!p[64]) goto got_h2;
    ++h2;
    if(!p[80]) goto got_h2;
    ++h2;
    if(!p[96]) goto got_h2;
    ++h2;
    if(!p[112]) goto got_h2;
    ++h2;
    got_h2:
    if(expect < 5 || expect == 5 && avail[0]) {
// one ship left to place, this has to be it, or bust.
        if(expect == h1 || expect == h2) ++k;
        goto pop;
    }
    sf->h1 = h1, sf->h2 = h2;
    n = -1, d = 1;
    if(h1 == 1 || h1 == 2 && !avail[3])
        d = 2;
    else if(h2 == 1 || h2 == 2 && !avail[3])
        d = 2, --n;
    sf->d = d;

    next:
    n += d;
    if(n >= 8) goto pop;
    if(!avail[n/2]) goto next;
    h = holes[n/2];
    if(h > expect) goto next;
    // try horizontal first, then vertical.
    if(!(n&1)) {
        if(h > h1) goto next;
    // there's room, but see if it leaves an isolated square
        if(h1 == h + 1 && !(p[h+16]|p[h-16])) goto next;
        if(!avail[3] && h1 == h + 2 && !(p[h+17]|p[h-15])) goto next;
// place this ship here in the footprint
// h is no more than 5, so let's unroll
// every instruction in this function matters
        p[0] = p[1] = 0;
        if(h == 2) goto placed;
        p[2] = 0;
        if(h == 3) goto placed;
        p[3] = 0;
        if(h == 4) goto placed;
        p[4] = 0;
    } else {
        if(h > h2) goto next;
        if(h2 == h + 1 && !(p[16*h+1]|p[16*h-1])) goto next;
        if(!avail[3] && h2 == h + 2 && !(p[16*h+17]|p[16*h+15])) goto next;
        p[0] = p[16] = 0;
        if(h == 2) goto placed;
        p[32] = 0;
        if(h == 3) goto placed;
        p[48] = 0;
        if(h == 4) goto placed;
        p[64] = 0;
    }
placed:
    avail[n/2]--;
    expect -= h;
    sf->n = n;
    goto push;

    pop:
    if(--sf < stack) {
        k *= 2;
        if(fix_sub) {
            if(psh) bk[psl] = bk[psl+1] = bk[psl+2] = 1;
            else bk[psl] = bk[psl+16] = bk[psl+32] = 1;
        }
        if(fix_cruiser) {
            if(pch) bk[pcl] = bk[pcl+1] = bk[pcl+2] = 1;
            else bk[pcl] = bk[pcl+16] = bk[pcl+32] = 1;
        }
        if(fix_battle) {
            if(pbh) bk[pbl] = bk[pbl+1] = bk[pbl+2] = bk[pbl+3] = 1;
            else bk[pbl] = bk[pbl+16] = bk[pbl+32] = bk[pbl+48] = 1;
        }
        return k;
    }
    p = sf->p, n = sf->n, h1 = sf->h1, h2 = sf->h2, d = sf->d;
    h = holes[n/2];
    if(!(n&1)) {
        p[0] = p[1] = 1;
        if(h == 2) goto unplaced;
        p[2] = 1;
        if(h == 3) goto unplaced;
        p[3] = 1;
        if(h == 4) goto unplaced;
        p[4] = 1;
    } else {
        p[0] = p[16] = 1;
        if(h == 2) goto unplaced;
        p[32] = 1;
        if(h == 3) goto unplaced;
        p[48] = 1;
        if(h == 4) goto unplaced;
        p[64] = 1;
    }
unplaced:
    avail[n/2]++;
    expect += h;
    goto next;
    }

// place the ships from largest to smallest, from carrier to pt.
// The routines to place them are in reverse order, for convenience of reference.
// 40.5s -O 17s
// foot -O 20m06s
// foot t8 -O 1m22s
void placePT_standard()
{
    for(int x = 1; x <= top; ++x)
        for(int y = 1; y <= top; ++y) {
            if(b[x][y]) continue;
            if(y <= top-1 && !b[x][y+1]) {
                ++cnt;
                if(foot) {
                    fix_pt = 0;
// nothing at either end, and the ship is forced to run in that direction,
// any longer ship wouldn't fit.
                    if(!(b[x][y-1]|b[x][y+2]) &&
                    (!(b[x-1][y]|b[x+1][y]) ||
                    !(b[x-1][y+1]|b[x+1][y+1]) ||
                    // ship above but nothing above that.
                    !(b[x+1][y]|b[x+1][y+1]|b[x-2][y]|b[x-2][y+1]) ||
                    // ship below but nothing below that.
                    !(b[x-1][y]|b[x-1][y+1]|b[x+2][y]|b[x+2][y+1])
                    ))
                        fix_pt = 1;
                    else if(!(b[x-1][y]|b[x+1][y]|b[x-1][y+1]|b[x+1][y+1])) {
// at this point there is nothing on either side of the pt.
// See if there is nothing on one end, and the middle of a ship on the other,
// which would leave an isolated hole if the pt was longer.
                        if(!b[x][y+2] && (
                        b[x-1][y-1] && !b[x-2][y-1] && !b[x-1][y-2] ||
                        b[x+1][y-1] && !b[x+2][y-1] && !b[x+1][y-2]))
                            fix_pt = 1;
                        else if(!b[x][y-1] && (
                        b[x-1][y+2] && !b[x-2][y+2] && !b[x-1][y+3] ||
                        b[x+1][y+2] && !b[x+2][y+2] && !b[x+1][y+3]))
                            fix_pt = 1;
                    }
                    if(!fix_pt) bk[16*x+y] = bk[16*x+y+1] = 1;
                    int k = compute_k();
// we have to put pt on the board to determine symmetry
                    b[x][y] = b[x][y+1] = 1;
                    char sym = ((b[y][x]&b[y+1][x] || b[top+1-y][top+1-x]&b[top+1-(y+1)][top+1-x]) && diagsym());
                    char ref = reflection();
                    int add = 8*lcm/k;
                    cnt_foot += add;
                    if(sym) cnt_foot_sym += add;
                    if(ref) cnt_foot_ref += add;
                    b[x][y] = b[x][y+1] = 0;
                }
            }
            if(x <= top-1 && !b[x+1][y]) {
                ++cnt;
                if(foot) {
                    fix_pt = 0;
                    if(!(b[x-1][y]|b[x+2][y]) &&
                    (!(b[x][y-1]|b[x][y+1]) ||
                    !(b[x+1][y-1]|b[x+1][y+1]) ||
                    !(b[x][y-1]|b[x+1][y-1]|b[x][y+2]|b[x+1][y+2]) ||
                    !(b[x][y+1]|b[x+1][y+1]|b[x][y-2]|b[x+1][y-2])
                    ))
                        fix_pt = 1;
                    else if(!(b[x][y-1]|b[x][y+1]|b[x+1][y-1]|b[x+1][y+1])) {
                        if(!b[x+2][y] && (
                        b[x-1][y-1] && !b[x-2][y-1] && !b[x-1][y-2] ||
                        b[x-1][y+1] && !b[x-1][y+2] && !b[x-2][y+1]))
                            fix_pt = 1;
                        else if(!b[x-1][y] && (
                        b[x+2][y-1] && !b[x+2][y-2] && !b[x+3][y-1] ||
                        b[x+2][y+1] && !b[x+2][y+2] && !b[x+3][y+1]))
                            fix_pt = 1;
                    }
                    if(!fix_pt) bk[16*x+y] = bk[16*x+16+y] = 1;
                    int k = compute_k();
                    b[x][y] = b[x+1][y] = 1;
                    char sym = ((b[y][x]&b[y][x+1] || b[top+1-y][top+1-x]&b[top+1-y][top+1-(x+1)]) && diagsym());
                    char ref = reflection();
                    int add = 8*lcm/k;
                    cnt_foot += add;
                    if(sym) cnt_foot_sym += add;
                    if(ref) cnt_foot_ref += add;
                    b[x][y] = b[x+1][y] = 0;
                }
            }
        }
}

// unroll the loops. gcc might be able to do this,
// but I can do it better.
// 23.5s -O 7s
void placePT_fast()
{
    const char *p;
    for(int r = 1; r <= 10; ++r) {
        p = b[r];
        cnt +=
          !(p[1]|p[2]) +
          !(p[2]|p[3]) +
          !(p[3]|p[4]) +
          !(p[4]|p[5]) +
          !(p[5]|p[6]) +
          !(p[6]|p[7]) +
          !(p[7]|p[8]) +
          !(p[8]|p[9]) +
          !(p[9]|p[10]);
        p = b[0] + r;
        cnt +=
          !(p[16]|p[32]) +
          !(p[32]|p[48]) +
          !(p[48]|p[64]) +
          !(p[64]|p[80]) +
          !(p[80]|p[96]) +
          !(p[96]|p[112]) +
          !(p[112]|p[128]) +
          !(p[128]|p[144]) +
          !(p[144]|p[160]);
    }
}

void placeSub()
{
    for(int x = 1; x <= top; ++x)
        for(int y = 1; y <= top; ++y) {
            if(b[x][y]) continue;
            if(y <= top-2 && !(b[x][y+1] | b[x][y+2])) {
                b[x][y] = b[x][y+1] = b[x][y+2] = 1;
                psl = 16*x + y, psh = 1;
                if(unroll) placePT_fast(); else placePT_standard();
                b[x][y] = b[x][y+1] = b[x][y+2] = 0;
            }
            if(x <= top-2 && !(b[x+1][y] | b[x+2][y])) {
                b[x][y] = b[x+1][y] = b[x+2][y] = 1;
                psl = 16*x + y, psh = 0;
                if(unroll) placePT_fast(); else placePT_standard();
                b[x][y] = b[x+1][y] = b[x+2][y] = 0;
            }
        }
}

// this is the same code as placeSub, since both ships have three holes
void placeCruiser()
{
    for(int x = 1; x <= top; ++x) {
        for(int y = 1; y <= top; ++y) {
            if(b[x][y]) continue;
            if(y <= top-2 && !(b[x][y+1] | b[x][y+2])) {
                b[x][y] = b[x][y+1] = b[x][y+2] = 1;
                pcl = 16*x + y, pch = 1;
                placeSub();
                b[x][y] = b[x][y+1] = b[x][y+2] = 0;
            }
            if(x <= top-2 && !(b[x+1][y] | b[x+2][y]) &&
// special code for 5 by 5 board
            !(top == 5 && pbl%16 == 3 && y > 3)) {
                b[x][y] = b[x+1][y] = b[x+2][y] = 1;
                pcl = 16*x + y, pch = 0;
                placeSub();
                b[x][y] = b[x+1][y] = b[x+2][y] = 0;
            }
        }
    }
}

void placeBattle()
{
    for(int x = 1; x <= top; ++x) {
        if(carrier_midline && x > carrier_midline) break;
        for(int y = 1; y <= top; ++y) {
            if(b[x][y]) continue;
            if(y <= top-3 && !(b[x][y+1] | b[x][y+2] | b[x][y+3]) &&
// special code for 5 by 5 board
            !(top == 5 && y == 2)) {
// top <= 6 is mostly for debugging, so print location of battleship
//              if(top <= 6 && foot) printf("battle h %d,%d\n", x, y);
                b[x][y] = b[x][y+1] = b[x][y+2] = b[x][y+3] = 1;
                pbl = 16*x + y, pbh = 1;
                placeCruiser();
                b[x][y] = b[x][y+1] = b[x][y+2] = b[x][y+3] = 0;
            }
            if(x <= top-3 && !(b[x+1][y] | b[x+2][y] | b[x+3][y]) &&
// special code for 5 by 5 board
            !(top == 5 && y > 3)) {
//              if(top <= 6 && foot) printf("battle v %d,%d\n", x, y);
                b[x][y] = b[x+1][y] = b[x+2][y] = b[x+3][y] = 1;
                pbl = 16*x + y, pbh = 0;
                placeCruiser();
                b[x][y] = b[x+1][y] = b[x+2][y] = b[x+3][y] = 0;
            }
        }
    }
}

// symmetry; put carrier horizontal and in the upper left quadrant
void placeCarrier()
{
    for(int x = 1; x <= (top+1)/2; ++x) {
        carrier_midline = 0;
        if(top&1 && x == (top+1)/2) carrier_midline = x;
        for(int y = 1; y <= (top+1)/2 - 2; ++y) {
        if(foot) printf("carrier %d,%d\n", x, y);
        b[x][y] = b[x][y+1] = b[x][y+2] = b[x][y+3] = b[x][y+4] = 1;
        pal = 16*x + y;
        placeBattle();
        b[x][y] = b[x][y+1] = b[x][y+2] = b[x][y+3] = b[x][y+4] = 0;
        }
    }
}

void testBoard()
{
    char line[32];
    int l = 0;
    if(top != 10) { puts("top must be 10 for the test board option"); exit(1); }
    for(int x = 1; x <= 10; ++x) {
        fgets(line, sizeof(line), stdin);
        for(int y = 1; y <= 10; ++y) {
            if(line[y-1] == '0') continue;
            b[x][y] = 1;
            if(l == 17) { puts("too many holes are marked"); exit(1); }
            ++l;
        }
    }
    if(l < 17) { puts("not enough holes are marked"); exit(1); }
// this doesn't benefit from our fix_pt logic, nor does it test that logic,
// but should still give the right answer.
    fix_pt = 0;
    psl = 255;
    int k = compute_k();
    printf("k=%d\n", k);
    if(diagsym()) puts("symmetric");
    exit(0);
}

int main(int argc, const char **argv)
{
    int e; // the error
    const char *args = argc > 1 ? argv[1] : "";
    if(strchr(args, 'b')) testBoard();
    if(strchr(args, 'f')) unroll = 0, foot = 1;
    if(strstr(args, "t5")) unroll = 0, top = 5;
    if(strstr(args, "t6")) unroll = 0, top = 6;
    if(strstr(args, "t8")) unroll = 0, top = 8;

    placeCarrier();

    printf("%lld arrangements\n", cnt * 8);
    if(foot) {
        e = cnt_foot % lcm;
        if(!e)
            printf("%lld footprints\n", cnt_foot/lcm);
        else if(e + lcm/100 >= lcm) // 99% is good enough
            printf("%lld footprints roundup\n", cnt_foot/lcm + 1);
        else printf("%lld footprints error %d\n", cnt_foot/lcm, e);
        e = cnt_foot_sym % lcm;
        if(!e)
            printf("%lld diagonal\n", cnt_foot_sym/lcm);
        else if(e + lcm/100 >= lcm)
            printf("%lld diagonal roundup\n", cnt_foot_sym/lcm + 1);
        else printf("%lld diagonal error %d\n", cnt_foot_sym/lcm, e);
        e = cnt_foot_ref % lcm;
        if(!e)
            printf("%lld reflection\n", cnt_foot_ref/lcm);
        else if(e + lcm/100 >= lcm)
            printf("%lld reflection roundup\n", cnt_foot_ref/lcm + 1);
        else printf("%lld reflection error %d\n", cnt_foot_ref/lcm, e);
    }
}

/*********************************************************************
One might reasonably ask how many arrangements, or footprints,
are there when grouped by rotations and reflections.
A clump of boats in the upper left would be considered the same as
that clump of boats rotated over into the upper right,
or reflected down into the lower left.
One might ask that question.

Arrangements is trivial, for I already proved that all 8 reflections
and rotations of a given arrangement are distinct.
So take the number and divide by 8.
30093975536 / 8 = 3761746942
Boom!

Footprints I also proved are distinct under rotations, but not always
through diagonal reflection, so there is a bit of work to do here,
but not much. It's a small step.
Call upon the Bernside Polya theorem. Recognize that the group acting on our set
is the dihedral group D4, which has order 8.
Then determine the number of footprints fixed by each group action.
We find the total under group identity, and 0 under the rotations,
and 0 under vertical and horizontal reflections.
All I have to do is count the diagonal symmetric footprints as I go,
which is part of the f option.
Apply the formula and we are there.
(13659009420 + 0 + 0 + 0 + 0 + 0 + 3380) / 8 = 1707376600
*********************************************************************/

/*********************************************************************
The software is complex and subtle, can we validate it to some extent?
Run with ft6, which restricts to a 6 by 6 board.

6687136 arrangements
2575208 footprints roundup
152 symmetric

There are 38 symmetric footprints, up to rotations.
Let's try to confirm that by hand. It should be manageable.

Put the carrier entirely above the diagonal, A2 through A6.
This gives an imbalance of 5.
At least one ship touches the diagonal.
A1 is a candidate for that.
Put battle in A1.
If two ships are below in column 1, we can't reflect this picture in the upper right.
Thus pt is below and we are in balance.
The sisters can't touch the diagonal; that doesn't work.
They are off diagonal and on either side, in any of 6 positions. @6
6 corner + sisters.

111111
100001
100001
100001
100000
111100

Put pt in A1.
Battle could fill in below, giving the same situation, and the same footprints.
If battle is in Row C then sub is below and we can't complete the picture.
Let sub point down, then something has to fill in F1.
If has to be battle, with cruiser on the right. We saw this before, corner + sisters.
If sub is across in Row C then Cruiser is below.
Battle has to fill in B3 and this doesn't work.

Put sub in A1.
The only way to finish is pt below sub, battle in row F, and cruiser on the right, which we saw before.

At this point A1 has to be empty.
Something has to be in B1.
If battle runs down column 1, we still need to fill in F1.
Its counterpart is in column 6, and the last ship is on the diagonal, and that can't balance.

Let battle run across in row B.
Something is vertical in column 1.
This won't work.

Put sub in B1 pointing down.
If 2 ships fill in below then the last ship can't make up for that on the right.
pt is below, and the tail of battle has to be on the diagonal, making a corner. @4
Legs + 4 corner.

011111
100010
100010
100010
111110
100000

Let sub run across in row B.
Something has to be vertical in column 1. Try battle.
Something is in C2.
If it is horizontal it touches the diagonal, and the last ship is also on the diagonal,
and that could work with cruiser and pt. @1
Legs + double bump.

011111
111000
111100
101100
100000
100000

Or cruiser could run down column 2 with pt in row B,
but this is legs + corner wich we saw before.

We finished battle in column 1 below sub, so something in column 1 is horizontal.
If it is in row F, we still need something in C2, and there are no ships left for the right side.
Put the cruiser in F1 pointing up,
and we can make this work with battle in row C and pt in row D,
but this is the double bump again.
Put pt in F1, with battle in row C and cruiser in row D, no good.

Finally put pt in B1.
Let it run across, with battle below. This is in balance.
The sisters fill in in 6 ways, but one of them is a repeat.
When they bump up against 2,2 it looks like the corner
placed in the legs in an earlier section. @5
Jog legs + sisters.

011111
110000
100001
100001
100001
101110

Without battle, something in column 1 is horizontal.
It could be in row F, battle, with cruiser on the right.
Covered in the previous paragraph.
That's the only one that works, so let pt point down.
Something has to be vertical, and there is only room for sub.
This is legs, the same situation we saw earlier.
That finishes carrier off diagonal.
We've got 16 out of 38.

Put the tail of the carrier on the main diagonal, on A1 or B2.
Assume no other ships are on the diagonal.
One side has +4 and we have to make up for that.
If the sisters are opposite, then we are left with battle and pt,
and that won't make a net gain of 4.
One way to balance is battle in column 6, and sub and pt down column 1, and cruiser in row F.
We've seen this pattern before.
Another way has the carrier in row B. @1
Jog rectangles.

001111
011111
110000
110000
110000
110000

With that finished, 2 other ships, besides the carrier,
touch the diagonal.
If battle is wholly in the upper right, we have 8 squares to make up,
but only 6 squares can be below the diagonal.
If sub is in the upper right, we have 7 to make up, and the other three ships are on or below the diagonal.
The tail of one is on and its reflection is all or part of the sub.
The tail of another is on and its reflection is all or part of the sub.
The sub can't cover both these reflections.
Perhaps the tail of the pt is on and its reflection is part of the carrier.
That puts pt below the tail of the carrier.
The sub and battle make a corner on the diagonal.
There are two solutions here, but they are also coming up in subsequent sections.
This because we can flip the corner to where the sub is below the diagonal.
So let's set this possibility aside for now.
Say the sub is not wholly above the diagonal.
If a ship is wholly above the diagonal it is the pt.

If a ship is in A6, above the diagonal, it has to be the pt.
Or if the carrier is in row B and anyone is above it has to be the pt.
That's an imbalance of 6 squares, and we have 10 to play with, and 2 are on the diagonal.
Just one pokes across the diagonal and it is nowhere near the pt.
For proper symmetry, we need another pt in column 1, and we don't have one.
There is then no ship to the right of the carrier or above the carrier.

Continuing carrier in B,
put pt in A1 A2.
Something goes down from B1, and some ship is in A3, which we just showed was impossible.

Put some ship in A1 going down.
This covers B1, and something has to cover A2, which we just ruled out.

Put a ship in A1 running across. It is not the pt.
Another ship is in B1 going down.
Only two ships remain, and they must fill in column 2 and touch the diagonal. @1
3 by 3 + a4 + b pole.

111100
111111
111000
110000
010000
010000

If carrier is in row B, there is nothing above it and nothing in column 1.
It now looks like a 5 by 5 grid.

Put battle below the tail of the carrier, which brings the count in balance.
There is one workable arrangement of sub cruiser pt across the diagonal.
It looks like a square with a notch taken out of it.
The notch can be upper left or lower right, and the square can move up or down the diagonal. @10
5 corner + notch block.

111110
100000
100000
100011
100111
000111

We can't line up all 4 ships below the tail of the carrier;
something has to be vertical and something horizontal.
Let battle run horizontal just below carrier.
We need 3 more below the first square of battle and 2 more below the second square of battle,
and one on the diagonal.
This can be done but it is the previous pattern.

Put sub vertical below the tail of the carrier.
Something is below that, plus two more ships on the diagonal.
That can't work, so let sub run across.
This works in an unexpected way. @2
3 by 3 + two poles.

111110
111000
111110
101000
101000
000000

Next turn to pt.
We still want two more ships on the diagonal so pt vertical doesn't work.
Make it horizontal.
Sub runs below that and leaves battle and cruiser to make a corner on the diagonal. @4
5 corner + bump + 4 corner.

111110
110000
101111
101000
101000
001000

That completes tail of carrier on the diagonal.

Put carrier in row B, whence it starts at B1.
Something is in A2, a ship in the A row.
Let it start in A2.
Let it be at least a sub.
We need to fill C and D 1 and 2, with none or two more ships on the diagonal.
There is one way, if sub and pt are both in row A.
However, we've seen it before;
when we had separated legs of length 5, and then a corner of length 4 put in any of 4 positions.

Next put pt in A2 A3.
Something runs across C, to fill in C1 C2, but we still need D2 and E2, and something else on the diagonal.
That won't work, so let the ship in row A start in A1.
If it is battle, we need C and D 1 and 2, and E2 and something else on the diagonal.
Sub in row A doesn't work out any better.
Try pt, which balances the tail of the carrier.
If another ship is in A next to the pt,
we have to fill in columns 1 and 2 plus something on the diagonal, and only two ships remain.
Let battle run down column 2, but it is longer than we need, and causes trouble.
Let sub fill in column 2, creating a balance.
Battle and cruiser then make a corner. @2
2 by 2 + b pole + 4 corner.

110000
111110
010001
010001
010001
001111

That's it for carrier in row B.

The carrier has to be in row C.
Start it at C1.
Something fills in A3 B3 D3 E3.
Let two ships run across A and B.
Let one start at A1, whence the other starts at B1.
If one is pt we need another to complete column 3.
That leaves one ship to balance below, which doesn't work.
The two ships run to at least column 3.
This would work if we were 7 by 7.
Battle going down column 2 and pt in row C.
But we're not, so this is a dead end.

Let one ship start at A2 and the other at B1.
If any ship goes past column 3, we need to fill in D3, E3, (D1 or D2), and one more square on the diagonal.
This can't work, so let the ships above be pt and sub.
We still can't complete below.

Let the ships start at A3 and B2.
We have to fill in D1 as well as D3.
This doesn't work.

Let both ships start in column 3.
We need two more ships filling out columns 1 and 2, and something in D3 E3, and that's not workable.

Let pt fill A3 and B3.
The other three ships can't fill and balance below.

Let carrier start at C2. This is the last case.
Let a ship start at A1 across,
and let another ship start at B2 or B3, since something has to cover B3.
Another ship runs down from B1.
If the ship in row B reaches B4, I need the last ship to cover D2 D3 E3 F3, which it can't.
Thus B2 is pt, B1 is sub, A1 is battle, and D3 down is cruiser. @1
3 by 3 + a4 + c pole.

111100
111000
111111
101000
001000
001000

Let two ships start at A1 and B1.
The ship in row B can't be pt.
If the ship in row A isn't pt, we need a ship going down from C1.
Cruiser must then cover D3 E3 F3.
This is the same picture as above.
So let pt fill A1.
The B ship is sub or battle, but either way we can't complete the picture below.
That completes a ship in A1 across.

Let a ship run from A1 down.
We need something for A2 and something for B3, two more ships.
That leaves one ship for below, which doesn't work.
so there is nothing in A1.

Put something in A2 across, then something in B1 across, since we must fill B1.
Since we have to fill B3 anyways, B1 cant be pt.
Something fills C1 going down.
We need something for column 3 and for the diagonal, and we are out of ships.
Put something in B1 going down, but we still have to fill B3 across.
One ship left for D2 and column 3.
That finishes a ship in A2.

If A2 goes down it is pt.
Something longer is in B1 down, and that means something is in A3 across.
These have to be battle and sub respectively.
But we have to fill B3 and D3, and it falls apart.
That finishes anything in A2.

If a ship runs at A3 across, I still need something for B3.
If this extends to B4, I need to cover C1 D2 D3 E3 F3, which can't be done with two ships.
The ship in row B is pt, in B2 B3.
The rest can't be balanced.

Put the pt in A3 B3.
Something runs down from C1, and that puts another ship across at A4.
These are battle and sub respectively, and cruiser completes the picture. @1
Cross fork.

001111
001000
111111
101000
101000
101000

Something has to be in B3 across.
Say it starts in B3.
We must cover D2 D3 E3 F3.
We can but there is a ship left over.
Start the ship in B2, which means another ship has to touch diagonal.
Let B2 be pt, leaving battle sub cruiser.
This can work but gives a picture we've seen before.
B2 starting sub or battle doesn't work.
That completes Carrier starting at C2.

The score is 38 out of 38.

It's surprising that some patterns, confined to 6 by 6,
don't fit within our lcm. But there are such. This has k = 38.
111111
000011
000011
000011
011111
000000

*********************************************************************/

/*********************************************************************
t6 uses a 6 by 6 board, t8 uses an 8 by 8 board.
All even numbers, as those are central to my assumptions.
However, the program could be tweaked for an odd board.
I proved all rotations and reflections of an arrangement are distinct,
using the four quadrants, and the odd number of holes in the carrier;
but it's easy to extend this to odd boards.
Spin the board around so that the carrier is horizontal and more than half is in the upper left quadrant,
where each quadrant includes the midlines.
If the carrier straddles the midline, find the battleship,
and reflect the board if necessary so the battleship is on the left.
If the battleship is on the midline, apply the same
criterion to the cruiser, the sub, and finally the pt.
They can't all be on the midline, and thence we have established
an arrangement in standard form.
This would take a bit of programming inside the various placeBoat() routines,
but not rocket science.
After that, I think it likely that the program would run as is.
I made the simple changes for t5, top is 5, 5 by 5 board.
Things aren't quite that simple for t7 t9.

Footprints can have more symmetry on an off board.
Even a 5 by 5 board.
It's possible to arrange the boats like this.

10001
10001
11011
11011
11111

You may want to count these symmetries, the way I count
diagonal symmetries today. Just for a diversion,
here are the 5 by 5 diagonal symmetries.

11111   11111   11111   11111
11110   10110   10000   10000
11110   11110   10111   10011
11100   11110   10111   10111
10000   10000   10110   10111

11111   11111
11001   11100
10001   11111
10001   10100
11111   10100

*********************************************************************/

/*********************************************************************
We proved a footprint can't have rotational symmetry on an even board,
using a parity argument.
Let's consider an odd board.

Let each quadrant include the midline to its right, so they are distinct.
On a 7 by 7 board, the upper left quadrant has 12 holes.
If a pattern coincides with itself after a 90 degree rotation, then each point implies four,
except for the center which is itself.
We need 17 points, so there are 4 in each quadrant.

Put the carrier far from the center and it implies 20 squares - too many.
The battleship implies 16 squares, leaving the center square isolated, which isn't possible.
There is no ship with one square.

Put the carrier or battleship on the midline, pointing down to the center but not on the center.
Once again the carrier implies 20 squares.
Battle implies 16, and might work if it touches the center.
This is a cross of 17 points.
However, quick experimentation shows the 5 ships cannot cover this cross.

Let the carrier poke its nose across the midline, so it isn't wholly contained in the quadrant.
Perhaps 1 square over or perhaps 2.
If it is 3 rows above the center or more, its nose will not touch its tail in the next quadrant over.
That's too many squares.
It's even unworkable for the battle ship, as it leaves the center isolated.

Try two rows above the center.
Let it poke one square across the midline.
There is no overlap, and we consume 20 squares, or 16 for the battleship but the center is isolated.
Poke its nose 2 squares over, which means it is the carrier.
There is some overlap, but 16 squares are implied and the center is isolated.

Put the carrier on the row above the center.
Whether its nose is 1 or 2 squares over, it implies 16 points, and then we need the center.
The second pattern is impossible, but the first one works.
As long as the board is at least 7 by 7, we have one rotational pattern, or two if you count its reflection.

0000100   0000000
0000100   0010100
1111100   0111110
0011100   0011100
0011111   0111110
0010000   0010100
0010000   0000000

Put the battleship on the row above the center, with its nose right on the midline.
This repeats the first pattern above.
Put its nose 1 square over the midline.
This implies a 13 square pattern.
We have to add 1 square to each quadrant,
and we must do so in a way that supports the carrier.
This creates one of the two patterns above.

Both the carrier and the battleship cannot be on the center.
One of them is above the center, in its quadrant, and triggers the conditions above.
That completes the analysis of 90 degree rotational symmetry on an odd board.
We don't have to write software to test for it, we already know the answer.

If you want to adjust this program for a 7 by 7 board,
you have to go all the way up to the placement of the pt boat.
The carrier, cruiser, and sub could straddle the midline,
and the battleship could run down the  midline.
When this symmetry occurs, the pt must be placed on the left.
This was too much work for me to bother with.
*********************************************************************/

/*********************************************************************
There is considerably more leeway in 180 degree symmetry.
By the same parity argument, the center must be present.
The first question is then, how long is the central line?
If the board is big enough, it could be 17 squares long.
All the ships in a row.
This has an overcount of 120, 5 factorial, the ships being in any order.


At first you might think certain lengths are impossible.
15 for example.
That leaves only the pt boat, and we can't cut it in half and put one square on each side of the board.
But try this.
Put pt and carrier in line, then the sub perpendicular, then battle and cruiser.
That is 15 long, with the nose and tail of the sub providing the extra squares.
Sure enough, spin it around and get the same thing.

Put carrier in the center, and we need 6 more squares on either side of the board.
One side has sub and cruiser, the other has battle and pt.
These can be lines of 6, or they can be L shaped.
They can also be far away from the center.
Lots of possibilities.
For even modest boards, you will probably need a computer to count the symmetric footprints.

Can we manage it for the 5 by 5 board?

Put the carrier across the middle.
We don't have room above or below for the line of 6 or the L.

Put the carrier on the second row.
Battle can't be on the top row, that's 9 squares above and that's too many.
Nor can it be on the bottom.
It is probably on the forth row, to counterbalance the carrier.
Something fills in the last square on that row.
Also something is in the center -
either the sub in the middle, or the sub pt line.
This one isn't going to work out, so put battle in the middle.
15 ssquares consumed by rows 2 3 and 4, a single square in row 1, and that won't work.

Finally put carrier on top.
Let battle run vertically down the middle, covering the center square.
Fill in the bottom row, and things fall apart.

Battle is horizontal, and can't be in row 2 or 4 because that is too many squares.
Put battle in the middle row.
Counting the bottom row, we have 15 squares, and need two more.
There is a single square in the second row and it has to be to the right of battle, a boat going down.
It has to be pt, but that means we need another pt below.

Finally battle is on the bottom.
Something fills in the last corner, and something is in the center.
pt in the corner doesn't work.
It has to be sub.
This gives us the two patterns on the 5 by 5 board with 180 degree symmetry.

11111   11111
10000   10100
11111   10101
00001   00101
11111   11111

These are the base footprints; they are then rotated and reflected,
giving 8 footprints with 180 degree symmetry.
*********************************************************************/

/*********************************************************************
What about reflections on a 5 by 5 board?
If a pattern is both a horizontal and vertical reflection, then it also has 180 degree symmetry.
We characterized those above and none of them are their own reflections.
So we are either vertical or horizontal.
On a larger board we can have both.
Put carrier pt and battle in a line, and put sub above and cruiser below.

Look for vertical first.
Put carrier in row 1, and battle in row 3, and 14 squares are implied.
The odd square completes row 3, and the other single square in row 2 has to be from this ship.
This pattern works, and looks like a capital E backwards. @1

If battle is in row 2 or 4 then too many squares are implied.
Put battle in row 5, to counterbalance the carrier.
Something fills the bottom corner.
pt doesn't get us anywhere, so try sub.
This works in one way, and makes something like a capital U on its side. @1

Put carrier in row 2.
If battle is in row 1 or 5, 18 squares are implied.
Put battle in row 3, whence 14 squares are implied.
Fill in the last square in row 3, to make an odd number, and it doesn't complete.
Put battle in row 4 and fill in the last square on that row.
pt pointing down is a bust.
pt pointing up works in 3 ways, as the sisters move across in rows 1 and 5. @3
Sub works, but repeats one of these three patterns.

Finally put carrier in row 3.
Put battle and pt above the carrier, and the sisters below.
There is no way to make them reflections of each other.

11111   11111   11100
00001   00111   11111
11111   00001   00001
00001   00111   11111
11111   11111   11100

Now look for horizontal reflection.
Wherever the carrier is, it is compatible with reflection.
And it provides 1 square on the midline, which must have an odd number of squares.
Put carrier in the top row and battle down the midline.
The other three ships can't balance.
Slide battle to the left, and there is one solution.
It fills columns 2 3 and 4 and looks like a table. @1
Slide battle all the way to the left.
If column 2 contains 2 or 3 squares (below the carrier) we can't make it balance.
If it contains no squares we need full columns in 3 and 5, and we can't do that with the ships remaining.
Put a ship across the midline and that doesn't work either.

Now battle is horizontal, and something fills in its row, and something else is on the midline.
Carrier could be in row 1 2 or 3,
and battle in any of the other rows.

If sub runs down the midline,
keeping carrier on top,
the other two ships can balance,
and this happens with battle in row 2 or row 4. @2
Now there is just one additional ship across the midline.
If it is sub straddling the midline, it is essentially separate from carrier above and from the battle cruiser pt complex below.
There are many combinations here; make sure we don't undercount or overcount footprints. @12
The tail of sub on the midline, or pt on the midline, doesn't work.

There are 20 all together, or 80 if you count rotations.
This is confirmed by the software.
*********************************************************************/

/*********************************************************************
Now we can apply Bernside Polya to the 5 by 5 board, to see
how many footprints there are, grouped together by rotations and reflections.
There are 25176 footprints on the grid.
This is the number that goes with the identity action of the dihedral group.
There are no patterns under 90 degree rotation, so that is 0 + 0.
There are 8 under 180 degree rotation.
We have 24 fixed by diagonal reflections, and 80 fixed by lateral reflections.
(25176 + 8 + 24 + 80) / 8 = 3161.
It surprises me, that there are so many footprints, distinct among rotations and reflections,
when the 5 ships are crammed into such a tiny space.
For comparison, the number of patterns, adjusting for rotations and reflections,
of 17 independent pegs, in the same space, is:
(<25/17> + 2*<6/4> + <12/8> + 4*(<5/1>*<10/8> + <5/3>*<10/7> + <5/5>*<10/6>)) / 8 = 136080.
*********************************************************************/
