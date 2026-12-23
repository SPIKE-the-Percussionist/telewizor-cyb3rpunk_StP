// SPIKE 2026-12-21: the state each cyberpunk pattern keeps in the shared scratch block (see the .ino).
// Kept in this header so the Arduino tool's own function declarations, which it puts at the top of the
// sketch, can already see these types.
#ifndef CYBER_STATE_H
#define CYBER_STATE_H
#include <stdint.h>

struct CyberspaceS { uint16_t ph, a, kick; int8_t lane[6]; uint16_t f[6]; };
struct OpticS { uint16_t t; uint8_t lx, ly, ls4, odd, ap, lockOn; uint8_t h[28]; };
struct TermS { uint8_t row, col, tear, bands; uint16_t addr, acc; uint8_t band[12]; };
struct CircuitS { uint16_t seed; uint16_t p[12]; };
struct RadarS { uint16_t a; uint8_t n; uint8_t ca[14], cr[14], ct[14]; };
struct GlobeS { uint16_t r, t, t2, lon; uint8_t up, sat, upOn, mr[3]; };
struct TunnelS { uint16_t u, t, t2; uint8_t k; };
struct IceS { uint8_t k, flash, ax, ay, dt, spare; uint16_t hp, off; uint8_t d[32][4]; };
struct SignalS { uint8_t f[4], a[4]; uint16_t life[4]; uint8_t n, odd, trig; int8_t burst; };
struct NetS { uint8_t nx[11], ny[11], ring[11]; uint16_t own; uint8_t nl; uint8_t la[22], lb[22]; uint8_t pl[5], pf[5]; };
struct OriginS { uint16_t pos, draw, autoT; int8_t dir; uint8_t hx, hy, handOn, lastSh; };
struct KodokuS { uint8_t i; uint16_t live, n0, acc; uint8_t dx[32], dv[32]; uint16_t dy[32]; };

#endif
