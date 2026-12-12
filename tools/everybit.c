/*
 * Absolute 64 terminal edition, Cellular Automaton cartridge.
 * Copyright (c) 2026 ImperishableNEET. SPDX-License-Identifier: MIT
 * See the MIT license distributed with the FS32 Unix tools.
 */
char reg[8];

/* Block, Blinker, Glider, Beacon, R-pentomino. */
char seeds[40] {
	0, 0, 0, 24, 24, 0, 0, 0,
	0, 0, 0, 28, 0, 0, 0, 0,
	0, 0, 8, 16, 28, 0, 0, 0,
	0, 0, 12, 12, 48, 48, 0, 0,
	0, 0, 24, 12, 8, 0, 0, 0
};

seed(k)
int k;
{
	int y;
	for (y = 0; y < 8; y++)
		reg[y] = seeds[k * 8 + y];
}

step(sparks)
int sparks;
{
	char next[8];
	int x, y, a, b, c, left, bit, right, n, alive;

	/* The next word is combinational scratch, committed on this edge. */
	for (y = 0; y < 8; y++) {
		a = reg[(y + 7) & 7];
		b = reg[y];
		c = reg[(y + 1) & 7];
		next[y] = 0;
		for (x = 0; x < 8; x++) {
			left = 1 << ((x + 7) & 7);
			bit = 1 << x;
			right = 1 << ((x + 1) & 7);
			n = (a & left) != 0;
			n = n + ((a & bit) != 0) + ((a & right) != 0);
			n = n + ((b & left) != 0) + ((b & right) != 0);
			n = n + ((c & left) != 0) + ((c & bit) != 0);
			n = n + ((c & right) != 0);
			alive = (b & bit) != 0;
			if (sparks ? !alive && n == 2 :
			    n == 3 || (alive && n == 2))
				next[y] = next[y] | bit;
		}
	}
	for (y = 0; y < 8; y++)
		reg[y] = next[y];
}

show()
{
	char screen[74];
	int x, y, p;
	p = 0;
	for (y = 0; y < 8; y++) {
		for (x = 0; x < 8; x++)
			screen[p++] = reg[y] & (1 << x) ? 'O' : '.';
		screen[p++] = '\n';
	}
	screen[p++] = '>';
	screen[p++] = ' ';
	write(1, screen, p);
}

say(s)
char *s;
{
    char *end;
    int n;

    for (end = s; *end; ++end)
        ;
    while (s < end) {
        n = write(1, s, end - s);
        if (n <= 0)
            exit(1);
        s = s + n;
    }
}

help()
{
	say("\n");
	say("WHAT IS THE ABSOLUTE 64?\n");
	say("\n");
	say("The Absolute 64 is a tabletop arcade machine that never existed. Its\n");
	say("fictional maker, Torment Nexus, LLC, took the 1990s bit wars literally: in\n");
	say("1996 it sold a 64-bit console with exactly 64 bits of writable memory in the\n");
	say("whole machine.\n");
	say("\n");
	say("One 64-bit register is the RAM, the video memory and the save file. The\n");
	say("cartridge holds only read-only logic that computes the next eight bytes. The\n");
	say("display is an 8 x 8 grid of red LEDs, one bit per lamp, clocked at 8 Hz.\n");
	say("\n");
	say("Launch cartridges: Tennis, Growing Snake, Block Drop, Brick Breaker and\n");
	say("Cellular Automaton. $199.99.\n");
	say("\n");
	say("FROM THE HOLIDAY 1996 CAMPAIGN\n");
	say("\n");
	say("\"64 bits. All 64. All at once.\"\n");
	say("\"Octabyte Surge Processing moves the entire writable memory in one\n");
	say("transfer.\"\n");
	say("\"Has everything. Except a ninth byte.\"\n");
	say("\"Scores as high as fifteen.\"\n");
	say("\"Every bit counts.\"\n");
}

main()
{
	char key, tail;
	int got;
	say("Absolute 64 | Cellular Automaton\n");
	say("RETURN Life, s Sparks, 1-5 presets, h help, q quit\n");
	say("1 Block  2 Blinker  3 Glider  4 Beacon  5 R-pentomino\n");
	seed(2);
	for (;;) {
		show();
		if (read(0, &key, 1) != 1)
			break;
		if (key != '\n') {
			do {
				got = read(0, &tail, 1);
			} while (got == 1 && tail != '\n');
		}
		if (key == 'q')
			break;
		if (key == 'h')
			help();
		else if (key >= '1' && key <= '5')
			seed(key - '1');
		else if (key == '\n' || key == 's')
			step(key == 's');
	}
	return(0);
}
