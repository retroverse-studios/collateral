"""The seeded coin, as the 6507 runs it.

A 16-bit linear feedback shift register, the 16-bit form of the one SwipeVerse
uses: shift right, and if a 1 fell off the end, exclusive-or with $B400. That
is two bytes, `rng` and `rng+1`, and a dozen instructions a step.

rand8() steps it 8 times and returns the low byte. below(n) maps that byte to
0..n-1 by (byte * n) >> 8, a multiply by a small constant, so no division.

Every rule says how many coins it draws and in what order (`game.py`). The ROM
must draw them in the same order or the two drift apart.
"""


class Rng:
    def __init__(self, seed):
        self.s = (seed & 0xFFFF) or 1

    def step(self):
        lsb = self.s & 1
        self.s >>= 1
        if lsb:
            self.s ^= 0xB400

    def rand8(self):
        for _ in range(8):
            self.step()
        return self.s & 0xFF

    def below(self, n):
        return (self.rand8() * n) >> 8

    def chance(self, k):
        """True k times in 256."""
        return self.rand8() < k
