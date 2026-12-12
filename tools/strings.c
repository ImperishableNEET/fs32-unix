/* SPDX-License-Identifier: MIT */
int out[259];

main(argc, argv)
char **argv;
{
    char input[256], prefix[4];
    int count, fd, pos, used, c;

    if (argc > 2)
        fail("usage: strings [file]\n");
    fd = 0;
    if (argc == 2 && (fd = open(argv[1], 0)) < 0)
        fail("strings: cannot open input\n");
    out[0] = 1;
    used = 0;
    while ((count = read(fd, input, sizeof input)) > 0) {
        for (pos = 0; pos < count; ++pos) {
            c = input[pos] & 0377;
            if (c >= 32 && c <= 126) {
                if (used < 4) {
                    prefix[used++] = c;
                    if (used == 4) {
                        putc(prefix[0], out);
                        putc(prefix[1], out);
                        putc(prefix[2], out);
                        putc(prefix[3], out);
                    }
                } else
                    putc(c, out);
            } else {
                if (used == 4)
                    putc('\n', out);
                used = 0;
            }
        }
    }
    if (used == 4)
        putc('\n', out);
    fflush(out);
    if (fd)
        close(fd);
    if (count < 0)
        fail("strings: read failed\n");
    exit(0);
}

fail(s)
char *s;
{
    char *end;

    for (end = s; *end; ++end)
        ;
    write(2, s, end - s);
    exit(1);
}
